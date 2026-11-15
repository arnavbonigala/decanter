#!/bin/bash
here="$(cd "$(dirname "$0")" && pwd)"
conf="$HOME/Library/Application Support/@NAME@/game_dir"
dir="${Y0_GAME_DIR:-}"
[ -z "$dir" ] && [ -f "$conf" ] && dir="$(cat "$conf")"
[ -z "$dir" ] && dir="@DIR@"
dir="${dir/#\~/$HOME}"
if [ ! -d "$dir" ]; then
    dir="$(osascript -e 'POSIX path of (choose folder with prompt "Choose your @NAME@ game folder")' 2>/dev/null)" || exit 0
    dir="${dir%/}"
    mkdir -p "$(dirname "$conf")"
    printf '%s' "$dir" > "$conf"
fi
mkdir -p "$HOME/Library/Logs"
export Y0_DISCORD_APP="${Y0_DISCORD_APP-@DISCORD@}"
exec "$here/y0game" "$dir" > "$HOME/Library/Logs/@NAME@.log" 2>&1
