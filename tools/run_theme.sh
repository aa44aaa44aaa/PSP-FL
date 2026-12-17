#!/bin/bash
# run_theme.sh <theme number> <script> <out>: the PC tour with a theme set in settings.txt
cd "$(dirname "$0")/.."
th=$1; script=${2:-tools/s_tour.txt}; out=${3:-shots_t$th}
rm -rf "$out"; mkdir -p "$out"
rm -rf simms; mkdir -p simms; cp -r data/PSPFL simms/PSPFL
[ -d tools/sim_extra ] && cp -r tools/sim_extra/. simms/PSPFL/
printf "theme=%d\r\n" "$th" > simms/PSPFL/settings.txt
PSPFL_SCRIPT=$script PSPFL_SHOTS=$out PSPFL_ROOT=simms/PSPFL timeout 600 ./pspfl_host 2> "$out/stderr.log"
python3 - "$out" <<'P'
import sys, glob, os
from PIL import Image
for f in glob.glob(sys.argv[1] + "/*.ppm"):
    Image.open(f).save(f[:-4] + ".png"); os.remove(f)
P
python3 tools/ui_audit.py "$out"
