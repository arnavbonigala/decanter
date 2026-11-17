#!/bin/bash
set -euo pipefail
game="${1:?usage: unity_runtime.sh <unity game dir> [runtime root]}"
root="${2:-$HOME/Games/runtime/unity}"
cd "$(dirname "$0")/.."
read -r ver hash < <(.venv/bin/python -I -c '
import sys, pefile
pe = pefile.PE(sys.argv[1], fast_load=True)
pe.parse_data_directories(directories=[pefile.DIRECTORY_ENTRY["IMAGE_DIRECTORY_ENTRY_RESOURCE"]])
for fi in pe.FileInfo or []:
    for e in fi:
        for st in getattr(e, "StringTable", []):
            v = st.entries.get(b"ProductVersion")
            if v:
                v = v.decode()
                print(v.split()[0], v.split("(")[1].rstrip(")"))
                sys.exit(0)
sys.exit("no Unity version in UnityPlayer.dll")
' "$game/UnityPlayer.dll")
out="$root/$ver"
if [ -f "$out/.done" ]; then echo "$out"; exit 0; fi
tmp="$root/.dl-$ver"
mkdir -p "$tmp" "$out"
base="https://download.unity3d.com/download_unity/$hash"
fetch() {
    [ -f "$tmp/$2" ] && return 0
    curl -fsSL -o "$tmp/$2.part" "$base/$1" || return 1
    mv "$tmp/$2.part" "$tmp/$2"
}
payload() { (cd "$tmp" && xar -xf "$1" "$2") && gzip -dc "$tmp/$2" | (cd "$tmp" && cpio -id --quiet "${@:3}"); rm -f "$tmp/$2"; }

fetch "MacEditorTargetInstaller/UnitySetup-Mac-Mono-Support-for-Editor-$ver.pkg" support.pkg
payload support.pkg TargetSupport.pkg.tmp/Payload './Variations/macos_arm64_player_nondevelopment_mono/UnityPlayer.app/Contents/Frameworks/*.dylib' './MonoBleedingEdge/etc/*'
fw="$tmp/Variations/macos_arm64_player_nondevelopment_mono/UnityPlayer.app/Contents/Frameworks"
cp "$fw"/libmonobdwgc-2.0.dylib "$fw"/libmono-native.dylib "$fw"/libMonoPosixHelper.dylib "$out/"
mkdir -p "$out/etc" && cp -R "$tmp/MonoBleedingEdge/etc/." "$out/etc/"

fetch "MacEditorInstallerArm64/Unity-$ver.pkg" editor.pkg || fetch "MacEditorInstaller/Unity-$ver.pkg" editor.pkg
payload editor.pkg Unity.pkg.tmp/Payload './Unity/Unity.app/Contents/MonoBleedingEdge/lib/mono/unityjit-macos/*'
mkdir -p "$out/lib/mono"
cp -R "$tmp/Unity/Unity.app/Contents/MonoBleedingEdge/lib/mono/unityjit-macos" "$out/lib/mono/"
for f in "$out"/*.dylib; do codesign -f -s - "$f" 2>/dev/null || true; done
touch "$out/.done"
rm -rf "$tmp"
echo "$out"
