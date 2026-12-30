<h1 align="center">Dolphin Tag Dots</h1>

<p align="center">
  See your KDE tags as colored dots on files and folders.
</p>

<p align="center">
  <a href="https://github.com/whogotpwned/dolphin-tag-dots/actions/workflows/build.yml"><img alt="Build and test" src="https://github.com/whogotpwned/dolphin-tag-dots/actions/workflows/build.yml/badge.svg"></a>
  <a href="docs/installation.md"><img alt="Linux, KDE Frameworks 6" src="https://img.shields.io/badge/Linux-KDE%20Frameworks%206-3979cc"></a>
  <a href="LICENSE"><img alt="MIT license" src="https://img.shields.io/badge/license-MIT-298162"></a>
</p>

<p align="center">
  <picture>
    <source media="(prefers-color-scheme: dark)" srcset="docs/preview.png">
    <img width="788" src="docs/preview-light.png" alt="Dolphin showing colored dots for Review, Work and other tags. Website has three dots and Inbox has none.">
  </picture>
</p>

<p align="center">
  <a href="#install">Install</a> ·
  <a href="#choose-your-colors">Choose your colors</a> ·
  <a href="docs/installation.md#troubleshooting">Troubleshooting</a> ·
  <a href="CONTRIBUTING.md">Contribute</a>
</p>

Find everything waiting for review by looking for orange. Spot urgent work by its red and blue dots. Dolphin Tag Dots reads the tags you already use in KDE and adds up to three colored dots to each icon.

- **Keep your tags.** The plugin reads KDE metadata and leaves your tags, folder icons and sidebar alone.
- **Use any view.** Dots appear in Icons, Compact and Details views, even with text labels hidden.
- **See changes as you tag.** Linux file notifications update the dots while you work.

## Install

Use a native Linux installation of Dolphin built with Qt 6 and KDE Frameworks 6. The plugin needs a filesystem that supports extended attributes. [Check requirements and manual installation options](docs/installation.md).

<details>
<summary><b>Arch Linux and Omarchy</b></summary>

```sh
sudo pacman -S --needed dolphin git base-devel cmake ninja qt6-base qt6-svg \
  extra-cmake-modules kio kfilemetadata
```

</details>

<details>
<summary><b>Debian 13 and Ubuntu 26.04</b></summary>

```sh
sudo apt install dolphin git build-essential cmake ninja-build qt6-base-dev \
  qt6-svg-dev qt6-svg-plugins extra-cmake-modules libkf6kio-dev libkf6filemetadata-dev
```

</details>

<details>
<summary><b>Fedora KDE</b></summary>

```sh
sudo dnf install dolphin git gcc-c++ cmake ninja-build qt6-qtbase-devel \
  qt6-qtsvg-devel extra-cmake-modules kf6-kio-devel kf6-kfilemetadata-devel
```

</details>

After installing the dependencies, run these commands as your regular user.

```sh
git clone https://github.com/whogotpwned/dolphin-tag-dots.git
cd dolphin-tag-dots
./install.sh
```

Close all Dolphin windows, then open **Dolphin (Tag Dots)** from your app menu. You can also run `~/.local/bin/dolphin-tag-dots`. The installer adds a separate launcher and keeps your default file manager settings intact.

**Try it.** Right-click a local folder, choose **Assign Tags** and add `Green`. Add `DEV` to see a second, blue dot. Removing either tag removes its dot.

## Choose your colors

The nine palette names work as tags immediately. `DEV` also maps to blue. To use your own names, edit `~/.config/dolphin-tag-dots.ini` and restart Dolphin.

```ini
[Tags]
Work=blue
Review=orange
Approved=green
Urgent=red
Personal=purple
```

| Palette | Available names |
| --- | --- |
| Cool | `blue` · `cyan` · `green` · `purple` |
| Warm | `red` · `orange` · `yellow` · `pink` |
| Neutral | `gray` |

Matching ignores case. Two tags with the same color share one dot. Unmapped tags remain available in Dolphin. See the [complete example](examples/dolphin-tag-dots.ini) and [configuration guide](docs/configuration.md).

<details>
<summary><b>See the Details view</b></summary>

![Details view with dots on small icons and tag names in a separate column](docs/details.png)

</details>

## Update or uninstall

From the cloned repository, close Dolphin and run `git pull --ff-only && ./install.sh` to update. To remove the plugin and its two launchers, run `./install.sh --uninstall`. Your tags and color configuration stay in place.

## Compatibility

Tested on Arch Linux with Dolphin 26.08.3, KDE Frameworks 6.32 and Qt 6.12.1. Other applications can occupy some icon corners. Remote URLs and virtual folders are skipped. The screenshots use a custom Omarchy icon theme. Your existing theme determines the folder artwork.

[MIT license](LICENSE) · Independent plugin for [KDE Dolphin](https://apps.kde.org/dolphin/) · [Report a problem](https://github.com/whogotpwned/dolphin-tag-dots/issues)
