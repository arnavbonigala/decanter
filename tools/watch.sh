#!/bin/bash
log=${Y0_LOG:-/tmp/y0bench.log}
for i in $(seq 1 "${1:-16}"); do
    sleep "${2:-6}"
    p=$(pgrep -x y0game) || break
    rss=$(ps -o rss= -p "$p")
    fp=$(footprint "$p" 2>/dev/null | awk '/phys_footprint:/ {print $2 $3; exit}')
    last=$(grep ' fps,' "$log" | tail -1 | sed -E 's/.*\] ([0-9.]+) fps, gpu ([0-9.]+).*passes ([0-9.]+).*/\1\/\2\/\3/')
    echo "rss $((rss / 1024))MB footprint $fp | $last"
done
