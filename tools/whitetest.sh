#!/bin/bash
cd "$(dirname "$0")/.."
tag=$1
mkdir -p out/shots/bisect
(for t in 158 165 168; do sleep $((t - ${prev:-0})); prev=$t; screencapture -x -R0,140,2270,1140 out/shots/bisect/${tag}_$t.png; done) &
Y0_ASSUME_ACTIVE=1 Y0_AUTOKEYS="60:0d,70:0d,80:0d,95:0d,110:0d" Y0_TIMEOUT=170 Y0_LOG=/tmp/y0b.log Y0_TAIL=0 tools/run.sh >/dev/null 2>&1
wait
for t in 158 165 168; do
    printf "%s " "$(/opt/homebrew/bin/magick out/shots/bisect/${tag}_$t.png -colorspace gray -threshold 88% -format "%[fx:mean]" info:)"
done
echo
