#!/bin/bash
# Run from the project root with TARE_MESH_DIR set to the refreshed meshes.
# Geometry only. The saved bare-hull test excludes all five pad installations.
set -e
source environment.sh
dir=design/engineering/drive
work=workshop/drive_refresh
mkdir -p "$work"
g++ -std=c++20 -O0 -DTARE_MOUNTS_ONLY -Iworkshop/tools/usr/include -fopenmp \
  "$dir/measure.cpp" -l:libembree4.so.4 -o "$work/mounts"
"$work/mounts" "$work"
python3 -B "$dir/study.py" --refresh "$work"
python3 -B "$dir/study.py" --check
