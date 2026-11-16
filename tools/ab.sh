#!/bin/bash
cd "$(dirname "$0")/.."
route=${ROUTE:-games/yakuza0/booth.route}
rounds=${1:-2}
shift
for r in $(seq 1 "$rounds"); do
    for cfg in "$@"; do
        sleep "${COOL:-60}"
        res=$(env $cfg Y0_NO_DISCORD=1 tools/bench.sh "$route" "${SECS:-25}" 2>&1 | head -1)
        tail=$(grep ' fps,' /tmp/y0bench.log | tail -6 | sed -E 's/.*\] ([0-9.]+) fps, gpu ([0-9.]+).*passes ([0-9.]+).*/\1\/\2\/\3/' | tr '\n' ' ')
        echo "[$cfg] $res | $tail"
    done
done
