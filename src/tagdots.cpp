// SPDX-License-Identifier: MIT

#include <KFileMetaData/UserMetaData>
#include <KOverlayIconPlugin>
#include <QCache>
#include <QDir>
#include <QElapsedTimer>
#include <QFile>
#include <QFileInfo>
#include <QHash>
#include <QMap>
#include <QSet>
#include <QSettings>
#include <QSocketNotifier>
#include <QStandardPaths>
#include <QThread>
#include <QUrl>
#include <sys/inotify.h>
#include <unistd.h>
#include <utility>

// Read metadata and watch the containing folders off Dolphin's GUI thread.
// One watch covers all children, including files that receive their first tag.
class TagReader final : public QObject
{
    Q_OBJECT
public:
    TagReader()
    {
        const QDir icons(QStringLiteral(":/dolphin-tag-dots"));
        for (const auto &name : icons.entryList(QDir::Files)) {
            m_icons.insert(name.chopped(4), icons.filePath(name));
        }
        m_icons.insert(QStringLiteral("dev"), m_icons.value(QStringLiteral("blue")));
        QSettings settings(QStandardPaths::writableLocation(QStandardPaths::ConfigLocation)
                               + QStringLiteral("/dolphin-tag-dots.ini"), QSettings::IniFormat);
        settings.beginGroup(QStringLiteral("Tags"));
        const auto palette = m_icons;
        for (const QString &tag : settings.childKeys()) {
            const QString icon = palette.value(settings.value(tag).toString().trimmed().toLower());
            if (!icon.isEmpty()) {
                m_icons.insert(tag.trimmed().toCaseFolded(), icon);
            }
        }

        if (m_fd >= 0) {
            auto *notifier = new QSocketNotifier(m_fd, QSocketNotifier::Read, this);
            connect(notifier, &QSocketNotifier::activated, this, &TagReader::readEvents);
        }
    }

    ~TagReader() override
    {
        if (m_fd >= 0) {
            ::close(m_fd);
        }
    }

    void lookup(const QUrl &url)
    {
        const QString path = url.toLocalFile();
        watch(QFileInfo(path).path());
        const auto tags = KFileMetaData::UserMetaData(path).tags();
        QStringList result;
        for (const auto &tag : tags) {
            const auto icon = m_icons.value(tag.trimmed().toCaseFolded());
            if (!icon.isEmpty() && !result.contains(icon)) {
                result.append(icon);
                if (result.size() == 3) {
                    break; // Dolphin reserves one of the four corners for version control.
                }
            }
        }
        Q_EMIT ready(url, result);
    }

Q_SIGNALS:
    void ready(const QUrl &url, const QStringList &icons);
    void modified(const QUrl &url);
    void overflow();

private:
    void watch(const QString &dir)
    {
        if (m_fd < 0 || m_lastDir == dir) {
            return;
        }
        const int wd = inotify_add_watch(m_fd, QFile::encodeName(dir),
                                        IN_ONLYDIR | IN_ATTRIB | IN_CREATE | IN_DELETE
                                        | IN_MOVED_TO | IN_MOVED_FROM | IN_MOVE_SELF);
        if (wd < 0) {
            return;
        }
        m_lastDir = dir;
        m_dirs.insert(wd, dir);
        if (m_dirs.size() > 128) {
            inotify_rm_watch(m_fd, m_dirs.firstKey());
            m_dirs.erase(m_dirs.begin());
        }
    }

    void readEvents()
    {
        alignas(inotify_event) char buffer[16384];
        const auto bytes = ::read(m_fd, buffer, sizeof(buffer));
        QSet<QUrl> changed;
        for (ssize_t pos = 0; pos < bytes;) {
            const auto *event = reinterpret_cast<const inotify_event *>(buffer + pos);
            pos += sizeof(*event) + event->len;
            if (event->mask & IN_Q_OVERFLOW) {
                Q_EMIT overflow();
            } else if (event->mask & (IN_IGNORED | IN_MOVE_SELF)) {
                if (m_dirs.take(event->wd) == m_lastDir) {
                    m_lastDir.clear();
                }
                if (event->mask & IN_MOVE_SELF) {
                    inotify_rm_watch(m_fd, event->wd);
                }
            } else if (event->len && m_dirs.contains(event->wd)) {
                const QDir dir(m_dirs.value(event->wd));
                changed.insert(QUrl::fromLocalFile(dir.filePath(QFile::decodeName(event->name))));
            }
        }
        for (const auto &url : std::as_const(changed)) {
            Q_EMIT modified(url);
        }
    }

    QHash<QString, QString> m_icons;
    const int m_fd = inotify_init1(IN_NONBLOCK | IN_CLOEXEC);
    QMap<int, QString> m_dirs;
    QString m_lastDir;
};

class TagDots final : public KOverlayIconPlugin
{
    Q_OBJECT
    Q_PLUGIN_METADATA(IID "org.kde.overlayicon.dolphintagdots")

public:
    TagDots()
    {
        auto *reader = new TagReader;
        reader->moveToThread(&m_thread);
        connect(&m_thread, &QThread::finished, reader, &QObject::deleteLater);
        connect(this, &TagDots::request, reader, &TagReader::lookup);
        connect(reader, &TagReader::modified, this, [this](const QUrl &url) {
            if (m_cache.contains(url)) {
                schedule(url);
            }
        });
        connect(reader, &TagReader::overflow, this, [this] {
            for (const auto &url : m_cache.keys()) {
                schedule(url);
            }
        });
        connect(reader, &TagReader::ready, this, [this](const QUrl &url, const QStringList &icons) {
            m_pending.remove(url);
            const auto *prior = m_cache.object(url);
            const bool changed = prior ? prior->icons != icons : !icons.isEmpty();
            m_cache.insert(url, new Entry{icons, m_clock.elapsed()});
            // Dolphin calls getOverlays() synchronously again when this signal arrives.
            if (changed) {
                Q_EMIT overlaysChanged(url, icons);
            }
        });
        m_clock.start();
        m_thread.start();
    }

    ~TagDots() override
    {
        m_thread.quit();
        m_thread.wait();
    }

    QStringList getOverlays(const QUrl &url) override
    {
        if (!url.isLocalFile() || !url.host().isEmpty() || !url.path().startsWith('/')) {
            return {};
        }
        const auto *entry = m_cache.object(url);
        // Recheck on later visits, even on filesystems without inotify support.
        if (!entry || m_clock.elapsed() - entry->time > 1000) {
            schedule(url);
        }
        return entry ? entry->icons : QStringList{};
    }

Q_SIGNALS:
    void request(const QUrl &url);

private:
    void schedule(const QUrl &url)
    {
        if (!m_pending.contains(url)) {
            m_pending.insert(url);
            Q_EMIT request(url);
        }
    }

    struct Entry {
        QStringList icons;
        qint64 time;
    };
    QElapsedTimer m_clock;
    QCache<QUrl, Entry> m_cache{16384};
    QSet<QUrl> m_pending;
    QThread m_thread;
};

#include "tagdots.moc"
