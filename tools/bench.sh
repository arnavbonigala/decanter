#!/bin/bash
set -e
route=${1:?usage: bench.sh ROUTE_FILE [seconds]}
secs=${2:-20}
cd "$(dirname "$0")/.."
keys=${Y0_KEYFILE:-/tmp/y0keys}
log=${Y0_LOG:-/tmp/y0bench.log}
shots=${Y0_SHOTS:-/tmp/y0shots}
mkdir -p "$shots"
pkill -9 y0game 2>/dev/null || true
: > "$keys"
Y0_KEYFILE=$keys Y0_ASSUME_ACTIVE=1 Y0_TIMEOUT=${Y0_TIMEOUT:-1800} Y0_LOG=$log tools/run.sh >/dev/null 2>&1 &
until grep -q "present #" "$log" 2>/dev/null; do sleep 1; done
while read -r cmd arg; do
    case "$cmd" in
        ""|\#*) ;;
        wait) sleep "$arg" ;;
        until) until grep -q "$arg" "$log"; do sleep 1; done ;;
        skipuntil)
            for i in $(seq 40); do
                p=$(grep " fps," "$log" | tail -1 | grep -o "passes [0-9]*" | cut -d" " -f2)
                [ "${p:-0}" -ge "$arg" ] && break
                for k in 1b 45 25 45 45; do echo "$k" >> "$keys"; sleep 0.6; done
                sleep 2
            done ;;
        shot) screencapture -x -R0,140,2270,1140 "$shots/$arg.png" || true ;;
        *) echo "$cmd $arg" >> "$keys"; sleep 0.6 ;;
    esac
done < "$route"
start=$(grep -c " fps," "$log" || true)
sleep "$secs"
grep " fps," "$log" | tail -n +$((start + 1)) | awk '{f+=$3; g+=$6; n++} END {if (n) printf "avg %.1f fps, gpu %.1f ms/frame over %d samples\n", f/n, g/n, n; else print "no samples"}'
screencapture -x -R0,140,2270,1140 "$shots/final.png" || true
grep -c "y0 crash\|y0 fatal" "$log" | sed 's/^/crashes: /'
pkill -9 y0game 2>/dev/null || true
