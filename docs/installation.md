# Installation and troubleshooting

## Requirements

- Linux with a native Qt 6 build of [Dolphin](https://apps.kde.org/dolphin/).
- A C++17 compiler, CMake 3.22 or newer and Ninja.
- Qt 6 Core, Gui, Test and SVG support, KDE Frameworks 6 KIO and KFileMetaData development packages.
- A filesystem with user extended attributes. The tests use temporary files, so your temporary directory needs this support too.

The [quick install](../README.md#install) lists package commands. The per-user installer targets a native installation. Sandboxed packages such as Flatpak have separate plugin paths and runtimes. Dolphin 5 and non-Linux systems are outside the current build target.

## Per-user install

Run `./install.sh` from the checkout as your regular user. It configures a Release build in `build/`, runs the test suite with Qt's offscreen platform, then installs these files.

| Location | Purpose |
| --- | --- |
| `~/.local/lib/dolphin-tag-dots/qt-plugins/kf6/overlayicon/dolphintagdots.so` | Plugin with embedded SVG dots |
| `~/.local/bin/dolphin-tag-dots` | Launcher that extends `QT_PLUGIN_PATH` for the process it starts |
| `$XDG_DATA_HOME/applications/io.github.whogotpwned.DolphinTagDots.desktop` | App menu entry, normally under `~/.local/share/applications` |

The installer leaves the [optional configuration](configuration.md) untouched. To keep using your existing shortcut, point it at `~/.local/bin/dolphin-tag-dots`. An ordinary Dolphin process started first can handle new windows before the plugin loads. Close those windows before testing.

## Build and try without installing

From the repository root, run the following in a terminal.

```sh
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build --parallel 2
ctest --test-dir build --output-on-failure
QT_PLUGIN_PATH="$PWD/build/plugins${QT_PLUGIN_PATH:+:$QT_PLUGIN_PATH}" dolphin --new-window "$HOME"
```

For a custom location, use `cmake --install build --prefix "$HOME/.local/lib/dolphin-tag-dots"`. This installs the module alone. Add the following lines before the final `exec dolphin` in an existing launcher.

```sh
dots="$HOME/.local/lib/dolphin-tag-dots/qt-plugins"
export QT_PLUGIN_PATH="$dots${QT_PLUGIN_PATH:+:$QT_PLUGIN_PATH}"
```

Only add a directory you control to the plugin path. The path must contain `kf6/overlayicon/`. If you package the module for a distribution, place it in the matching Qt 6 plugin directory under `kf6/overlayicon/`.

## Troubleshooting

| Symptom | What to check |
| --- | --- |
| Tag text appears without dots | Close Dolphin completely and start **Dolphin (Tag Dots)**. Try a built-in tag such as `Green` on a local folder. |
| No tag menu | Check Dolphin's context menu settings and your distribution's Baloo widgets package. The plugin reads tags, while Dolphin provides the tagging UI. |
| Only some dots appear | Check [mapping and slot rules](configuration.md#how-a-dot-is-chosen). Try a folder without a link or sharing emblem. |
| Colors stay unchanged after editing the INI file | Check the `[Tags]` section, then restart Dolphin. Tag changes and configuration edits use different refresh paths. |
| A tag change takes time to appear | Press **F5**. The plugin watches up to 128 directories with inotify. Mounted filesystems may provide limited notifications. |
| The build cannot find KF6 or Qt | Install the development packages for Qt 6 and KDE Frameworks 6. Check that the selected Dolphin build uses the same Qt installation. |
| Metadata tests fail | Set `TMPDIR` to a writable local directory with extended attribute support and retry. |
| Icon tests fail | Check that the Qt 6 SVG icon engine is installed. On Debian 13 and Ubuntu 26.04, install [`qt6-svg-plugins`](https://packages.debian.org/trixie/amd64/qt6-svg-plugins/filelist). |

For a plugin loading trace, start the launcher from a terminal with `QT_DEBUG_PLUGINS=1 ~/.local/bin/dolphin-tag-dots`. Search for `dolphintagdots.so`. Remove private paths from any log excerpts before posting them.

## Update and uninstall

Close Dolphin first. From the checkout, run `git pull --ff-only` and then `./install.sh` to rebuild against your installed libraries. To remove the per-user installation, run `./install.sh --uninstall`. If you edited your own launcher, remove the extra lines too. You can keep or delete your INI file independently of the plugin.

[Back to the README](../README.md)
