#!/bin/bash
set -euo pipefail
cd "$(dirname "$0")/.."
game=${1:-games/yakuza0}
name=$(sed -n 's/^name=//p' "$game/app.conf")
ident=$(sed -n 's/^id=//p' "$game/app.conf")
dir=$(sed -n 's/^default_dir=//p' "$game/app.conf")
app="out/$name.app"
rm -rf "$app"
mkdir -p "$app/Contents/MacOS" "$app/Contents/Resources"
cp out/build/y0game "$app/Contents/MacOS/y0game"
discord=$(sed -n 's/^discord=//p' "$game/app.conf")
sed -e "s|@NAME@|$name|g" -e "s|@DIR@|$dir|g" -e "s|@DISCORD@|$discord|g" tools/app_launcher.sh > "$app/Contents/MacOS/launch"
chmod +x "$app/Contents/MacOS/launch"
exe=$(sed -n 's/^exe=//p' "$game/app.conf")
src="${Y0_GAME_DIR:-${dir/#\~/$HOME}}/$exe"
[ -f "$src" ] && .venv/bin/python tools/exe_icon.py "$src" "$app/Contents/Resources/icon.icns" >/dev/null || true
cat > "$app/Contents/Info.plist" <<PLIST
<?xml version="1.0" encoding="UTF-8"?>
<!DOCTYPE plist PUBLIC "-//Apple//DTD PLIST 1.0//EN" "http://www.apple.com/DTDs/PropertyList-1.0.dtd">
<plist version="1.0"><dict>
<key>CFBundleName</key><string>$name</string>
<key>CFBundleDisplayName</key><string>$name</string>
<key>CFBundleIdentifier</key><string>$ident</string>
<key>CFBundleExecutable</key><string>launch</string>
<key>CFBundleIconFile</key><string>icon</string>
<key>CFBundlePackageType</key><string>APPL</string>
<key>CFBundleShortVersionString</key><string>0.1</string>
<key>LSMinimumSystemVersion</key><string>13.0</string>
<key>LSApplicationCategoryType</key><string>public.app-category.games</string>
<key>NSHighResolutionCapable</key><true/>
<key>GCSupportsGameMode</key><true/>
</dict></plist>
PLIST
codesign --force --deep -s - "$app" >/dev/null 2>&1 || true
echo "$app"
