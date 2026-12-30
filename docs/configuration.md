# Color mappings

Dolphin Tag Dots reads `dolphin-tag-dots.ini` in your user configuration directory when the plugin loads. On Linux this is normally `~/.config`. If you set `XDG_CONFIG_HOME`, use that directory instead.

## Start with the example

From the repository root, copy the example if you do not already have a configuration file.

```sh
config_dir="${XDG_CONFIG_HOME:-$HOME/.config}"
mkdir -p "$config_dir"
cp -i examples/dolphin-tag-dots.ini "$config_dir/dolphin-tag-dots.ini"
```

The example reproduces the mappings in the [README](../README.md). You can also create the file yourself.

```ini
[Tags]
Ready for review=orange
Approved=green
Blocked=red
DEV=purple
```

Use one assignment per line under `[Tags]`. The left side is an existing KDE tag. The right side is a palette name. You can override a built-in mapping, including `DEV`. Fully quit Dolphin and reopen **Dolphin (Tag Dots)** after editing this file. Adding or removing a tag in Dolphin takes effect while the window is open.

## Palette

| Name | Hex | Name | Hex | Name | Hex |
| --- | --- | --- | --- | --- | --- |
| green | `#54E09E` | blue | `#4896FF` | purple | `#C092FF` |
| red | `#FF7066` | orange | `#FFA45F` | yellow | `#FFDA69` |
| pink | `#FF87C2` | cyan | `#5EE4EF` | gray | `#C1C9D6` |

Use the names in the configuration file. The hex values document the colors embedded at build time. To change the palette itself, edit the `dot(...)` definitions in [CMakeLists.txt](../CMakeLists.txt) and rebuild.

## How a dot is chosen

1. The plugin reads the tags in their stored order, which can differ from Dolphin's alphabetical display.
2. It trims surrounding whitespace and compares names without regard to case. Unknown names and invalid palette values are ignored.
3. It keeps the first three distinct colors. For example, `DEV`, `Blue` and `Green` give two dots with the defaults.
4. Dolphin places the dots in available overlay slots. A link or sharing emblem can leave fewer than three slots.

To hide the text labels while keeping the dots, open **View → Show Additional Information** and clear **Tags**. Press **Ctrl+M** if the menu bar is hidden.

[Installation and troubleshooting](installation.md) · [Back to the README](../README.md)
