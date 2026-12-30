# Contributing

For a bug report, include your distribution, Dolphin and Qt versions, the active view, and the smallest set of tags that reproduces the issue. Mention whether a refresh or a full restart changes the result. Use example files and remove personal names and paths from screenshots.

## Develop locally

Follow the [build instructions](docs/installation.md#build-and-try-without-installing), then run the integration checks from the repository root.

```sh
./tests/install.sh
```

Install `desktop-file-utils` first for `desktop-file-validate`. The script uses a disposable home directory, checks a path containing spaces, protects an unrelated launcher, validates the desktop file and runs the tests against the installed plugin. It also checks that uninstall preserves the mapping file.

## Source map

- [src/tagdots.cpp](src/tagdots.cpp) implements KDE's [KOverlayIconPlugin](https://api.kde.org/koverlayiconplugin.html). The GUI thread returns cached icon names immediately. A worker reads KFileMetaData tags and monitors parent directories with inotify.
- [src/dot.svg.in](src/dot.svg.in) defines the dot outline. CMake generates and embeds an SVG for each palette color.
- [tests/testdots.cpp](tests/testdots.cpp) loads the plugin through KDE discovery, assigns real extended attributes to temporary files, checks live updates and renders the dots at several sizes.
- [install.sh](install.sh) manages the per-user installation. [packaging/dolphin-tag-dots](packaging/dolphin-tag-dots) launches Dolphin with the plugin directory in its search path.

Keep filesystem reads off the UI thread. For a new mapping rule, include a test for a tag change and one for removing the tag. For visual changes, check both small and large icons in Dolphin.
