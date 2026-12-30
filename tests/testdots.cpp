// SPDX-License-Identifier: MIT

#include <KFileMetaData/UserMetaData>
#include <KOverlayIconPlugin>
#include <KPluginMetaData>
#include <QDir>
#include <QFile>
#include <QIcon>
#include <QPluginLoader>
#include <QSettings>
#include <QSignalSpy>
#include <QTemporaryDir>
#include <QTest>

using Metadata = KFileMetaData::UserMetaData;

class TestDots : public QObject
{
    Q_OBJECT
    QTemporaryDir m_temp;
    QPluginLoader m_loader;
    KOverlayIconPlugin *m_plugin = nullptr;

private Q_SLOTS:
    void initTestCase()
    {
        QVERIFY(m_temp.isValid());
        qputenv("XDG_CONFIG_HOME", m_temp.path().toUtf8());
        QSettings settings(m_temp.filePath("dolphin-tag-dots.ini"), QSettings::IniFormat);
        settings.setValue("Tags/Testalias", "purple");
        settings.sync();

        const auto plugins = KPluginMetaData::findPlugins("kf6/overlayicon", {}, KPluginMetaData::AllowEmptyMetaData);
        for (const auto &meta : plugins) {
            if (meta.fileName().endsWith("/dolphintagdots.so")) {
                m_loader.setFileName(meta.fileName());
                m_plugin = qobject_cast<KOverlayIconPlugin *>(m_loader.instance());
            }
        }
        QVERIFY2(m_plugin, qPrintable(m_loader.errorString()));
    }

    void folderTags()
    {
        const auto path = m_temp.filePath("Folder #1 ü");
        QVERIFY(QDir().mkdir(path));
        const auto url = QUrl::fromLocalFile(path);
        Metadata data(path);
        QCOMPARE(data.setTags({"DEV", "Green"}), Metadata::NoError);
        QSignalSpy spy(m_plugin, &KOverlayIconPlugin::overlaysChanged);
        QVERIFY(m_plugin->getOverlays(url).isEmpty());
        QVERIFY(spy.wait(3000));
        QCOMPARE(spy.last().first().toUrl(), url);
        const auto icons = m_plugin->getOverlays(url);
        QCOMPARE(icons, QStringList({":/dolphin-tag-dots/blue.svg", ":/dolphin-tag-dots/green.svg"}));
        for (const auto &name : icons) {
            for (int size : {8, 16, 22, 32, 64}) {
                const auto image = QIcon::fromTheme(name).pixmap(size, size).toImage();
                QVERIFY(!image.isNull());
                const auto center = image.pixelColor(image.width() / 2, image.height() / 2);
                QCOMPARE(center, QColor(name.contains("blue") ? "#4896ff" : "#54e09e"));
                QCOMPARE(image.pixelColor(0, 0).alpha(), 0);
            }
        }
        QCOMPARE(data.tags(), QStringList({"DEV", "Green"}));

        QCOMPARE(data.setTags({"Purple"}), Metadata::NoError);
        QVERIFY(spy.wait(3000));
        QCOMPARE(m_plugin->getOverlays(url), QStringList({":/dolphin-tag-dots/purple.svg"}));
        QCOMPARE(data.setTags({}), Metadata::NoError);
        QVERIFY(spy.wait(3000));
        QVERIFY(m_plugin->getOverlays(url).isEmpty());
        QCOMPARE(data.setTags({"testALIAS", "purple", "unknown", "gReEn", "yellow", "red"}), Metadata::NoError);
        QVERIFY(spy.wait(3000));
        QCOMPARE(m_plugin->getOverlays(url), QStringList({":/dolphin-tag-dots/purple.svg",
                                                           ":/dolphin-tag-dots/green.svg",
                                                           ":/dolphin-tag-dots/yellow.svg"}));
    }

    void initiallyUntagged()
    {
        QFile file(m_temp.filePath("first.txt"));
        QVERIFY(file.open(QIODevice::WriteOnly));
        file.close();
        const auto url = QUrl::fromLocalFile(file.fileName());
        QSignalSpy spy(m_plugin, &KOverlayIconPlugin::overlaysChanged);
        QVERIFY(m_plugin->getOverlays(url).isEmpty());
        QTest::qWait(100);
        QCOMPARE(spy.size(), 0);
        Metadata data(file.fileName());
        QCOMPARE(data.setTags({"green"}), Metadata::NoError);
        QVERIFY(spy.wait(3000));
        QCOMPARE(m_plugin->getOverlays(url), QStringList{":/dolphin-tag-dots/green.svg"});
        QCOMPARE(data.setTags({"not mapped"}), Metadata::NoError);
        QVERIFY(spy.wait(3000));
        QVERIFY(m_plugin->getOverlays(url).isEmpty());
    }

    void skipRemote()
    {
        QSignalSpy spy(m_plugin, &KOverlayIconPlugin::overlaysChanged);
        QVERIFY(m_plugin->getOverlays(QUrl("smb://example.invalid/foo")).isEmpty());
        QVERIFY(m_plugin->getOverlays(QUrl("file://remote/foo")).isEmpty());
        QVERIFY(m_plugin->getOverlays(QUrl("tags:/Green")).isEmpty());
        QCOMPARE(spy.size(), 0);
    }

    void cleanupTestCase()
    {
        QVERIFY(m_loader.unload());
    }
};

QTEST_MAIN(TestDots)
#include "testdots.moc"
