#!/bin/bash
secs=${Y0_TIMEOUT:-60}
log=${Y0_LOG:-/tmp/y0run.log}
cd "$(dirname "$0")/.."
perl -e 'alarm shift; exec @ARGV' "$secs" ./out/build/y0game "${Y0_GAME_DIR:-$HOME/Games/Yakuza0}" > "$log" 2>&1
code=$?
echo "exit $code"
tail -${Y0_TAIL:-40} "$log"
