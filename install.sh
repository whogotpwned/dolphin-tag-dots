#!/bin/sh
# Install or remove the plugin for the current Linux user.
set -eu
cd "$(dirname "$0")"

prefix="$HOME/.local/lib/dolphin-tag-dots"
module="$prefix/qt-plugins/kf6/overlayicon/dolphintagdots.so"
launcher="$HOME/.local/bin/dolphin-tag-dots"
apps="${XDG_DATA_HOME:-$HOME/.local/share}/applications"
desktop="$apps/io.github.whogotpwned.DolphinTagDots.desktop"
marker='# Dolphin Tag Dots launcher'

case "${1-}" in
    --help|-h)
        echo "Usage: ./install.sh [--uninstall]"
        exit 0 ;;
    --uninstall|'') ;;
    *) echo "Unknown option. Use ./install.sh --help." >&2; exit 2 ;;
esac

for file in "$desktop" "$launcher"; do
    if [ -L "$file" ] || { [ -e "$file" ] && ! grep -Fxq "$marker" "$file"; }; then
        echo "An unrelated launcher exists at $file. Leaving it unchanged." >&2
        exit 1
    fi
done

if [ "${1-}" = --uninstall ]; then
    rm -f -- "$module" "$launcher" "$desktop"
    rmdir "$prefix/qt-plugins/kf6/overlayicon" "$prefix/qt-plugins/kf6" \
        "$prefix/qt-plugins" "$prefix" 2>/dev/null || :
    echo "Removed Dolphin Tag Dots. Your tags and configuration are unchanged."
    exit 0
fi

# Quote the absolute executable path in the desktop file. Avoid field codes
# or special characters with a second meaning to desktop entry parsers.
case "$HOME" in
    /*) ;;
    *) echo 'HOME must be an absolute path.' >&2; exit 1 ;;
esac
case "$HOME" in
    *['"$%\`']*|*'
'*) echo 'Use the manual install for this home directory name.' >&2; exit 1 ;;
esac

cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release -DBUILD_TESTING=ON
cmake --build build --parallel "${CMAKE_BUILD_PARALLEL_LEVEL:-2}"
ctest --test-dir build --output-on-failure
cmake --install build --prefix "$prefix"
install -Dm755 packaging/dolphin-tag-dots "$launcher"
mkdir -p "$apps"
cat > "$desktop" <<END
[Desktop Entry]
$marker
Type=Application
Name=Dolphin (Tag Dots)
Comment=Browse files with colored dots for KDE tags
Icon=org.kde.dolphin
Exec="$launcher" %U
Terminal=false
Categories=Qt;KDE;System;FileTools;FileManager;
END
echo "Close Dolphin, then open Dolphin (Tag Dots) from the app menu."
echo "Or run $launcher"
