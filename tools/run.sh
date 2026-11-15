#!/bin/bash
secs=${Y0_TIMEOUT:-60}
log=${Y0_LOG:-/tmp/y0run.log}
cd "$(dirname "$0")/.."
"${Y0_BIN:-./out/build/y0game}" "${Y0_GAME_DIR:-$HOME/Games/Yakuza0}" > "$log" 2>&1 &
pid=$!
end=$((SECONDS + secs))
while kill -0 "$pid" 2>/dev/null && [ $SECONDS -lt $end ]; do sleep 1; done
if kill -0 "$pid" 2>/dev/null; then
    kill -9 "$pid" 2>/dev/null
    code=124
else
    wait "$pid"
    code=$?
fi
echo "exit $code"
tail -${Y0_TAIL:-40} "$log"
