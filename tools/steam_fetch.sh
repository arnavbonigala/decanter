#!/bin/bash
set -euo pipefail
if [ $# -lt 3 ]; then
    echo "usage: $0 <steam-app-id> <install-dir> <steam-username>" >&2
    echo "downloads the Windows build of a game you own, using your own Steam login" >&2
    exit 2
fi
app=$1 dest=$2 user=$3
tool="${Y0_STEAMCMD_DIR:-$HOME/.local/share/y0/steamcmd}"
if [ ! -x "$tool/steamcmd.sh" ]; then
    mkdir -p "$tool"
    curl -fsSL https://steamcdn-a.akamaihd.net/client/installer/steamcmd_osx.tar.gz | tar -xz -C "$tool"
fi
mkdir -p "$dest"
dest=$(cd "$dest" && pwd)
"$tool/steamcmd.sh" +@sSteamCmdForcePlatformType windows +force_install_dir "$dest" +login "$user" +app_update "$app" validate +quit
ls "$dest"/*.exe >/dev/null 2>&1 || { echo "no .exe in $dest; download failed or the account does not own app $app" >&2; exit 1; }
echo "Windows build of app $app is in $dest"
