#!/bin/sh
# Exercise the public installer with a disposable user profile.
set -eu
cd "$(dirname "$0")/.."
tmp=$(mktemp -d)
trap 'rm -rf -- "$tmp"' EXIT
export HOME="$tmp/test user"
export XDG_DATA_HOME="$tmp/app data"
export XDG_CONFIG_HOME="$tmp/config"
export XDG_CACHE_HOME="$tmp/cache"
export XDG_RUNTIME_DIR="$tmp/runtime"
mkdir -m 700 "$XDG_RUNTIME_DIR"
mkdir -p "$HOME/.local/bin" "$XDG_CONFIG_HOME"
cp examples/dolphin-tag-dots.ini "$XDG_CONFIG_HOME/"

launcher="$HOME/.local/bin/dolphin-tag-dots"
desktop="$XDG_DATA_HOME/applications/io.github.whogotpwned.DolphinTagDots.desktop"
plugins="$HOME/.local/lib/dolphin-tag-dots/qt-plugins"
module="$plugins/kf6/overlayicon/dolphintagdots.so"
printf 'unrelated\n' > "$launcher"
if ./install.sh; then
    echo "Expected the installer to protect an existing launcher" >&2
    exit 1
fi
grep -qx unrelated "$launcher"
rm "$launcher"
./install.sh
test -r "$module"
test -x "$launcher"
desktop-file-validate "$desktop"
grep -Fxq "Exec=\"$launcher\" %U" "$desktop"
QT_QPA_PLATFORM=offscreen QT_PLUGIN_PATH="$plugins" ./build/testdots

# Use a stand-in to check exactly what the launcher hands to Dolphin.
cat > "$tmp/dolphin" <<'STUB'
#!/bin/sh
printf '%s\n' "$QT_PLUGIN_PATH" "$@"
STUB
chmod +x "$tmp/dolphin"
export PATH="$tmp:$PATH"
printf '%s\n' "$plugins:/example" --new-window "$HOME" > "$tmp/expected"
QT_PLUGIN_PATH=/example "$launcher" --new-window "$HOME" > "$tmp/actual"
cmp "$tmp/expected" "$tmp/actual"
QT_PLUGIN_PATH="$plugins:/example" "$launcher" --new-window "$HOME" > "$tmp/actual"
cmp "$tmp/expected" "$tmp/actual"
./install.sh --uninstall
test ! -e "$launcher"
test ! -e "$desktop"
test ! -e "$module"
cmp examples/dolphin-tag-dots.ini "$XDG_CONFIG_HOME/dolphin-tag-dots.ini"
