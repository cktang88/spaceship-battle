#!/usr/bin/env bash
# Run from the project root. An optional argument reuses the raw folder from
# a previous run after checking cache, actor and probe manifests.
# All outputs stay in scratch.
set -euo pipefail
source environment.sh
root=$PWD
review=$root/design/review/flight
eng=$root/design/engineering
export TARE_MESH_DIR="$(realpath "${TARE_MESH_DIR:-workshop/meshes}")"
export TARE_QUICK_BVH=1
work=$(mktemp -d "$root/workshop/qualification.XXXXXXXX")
echo "Replay in $work"
(cd "$TARE_MESH_DIR" && export LC_ALL=C && sha256sum *.dat) > "$work/sha256.txt"
echo "Mesh manifest $(sha256sum < "$work/sha256.txt")"
(export LC_ALL=C
 sha256sum src/*.{hpp,inl} \
     design/engineering/{measure.cpp,corridors.cpp,drive/measure.cpp,drive/frames.cpp,drive/slots.hpp} \
     design/review/flight/exit.cpp) > "$work/probes.txt"
python3 -B "$review/mesh.py" --check
python3 -B "$review/gannet.py" --check

if [ "$#" -eq 0 ]; then
    raw=$work/raw
    mkdir -p "$raw/drive" "$raw/bare/workshop/meshes"
    cp "$work"/{sha256,probes}.txt "$raw/"
    model=$(realpath "${TARE_MODEL:-workshop/bin/model}")
    echo "Building the bare hull for the steering-pad fit test"
    (cd "$raw/bare" && TARE_BARE_DRIVE=1 "$model" 2> build.log)
    build_probe(){
        echo "Building and running $1.cpp"
        g++ -std=c++20 -O1 -Iworkshop/tools/usr/include -fopenmp "$1.cpp" \
            -l:libembree4.so.4 -o "$work/$2"
    }
    build_probe "$eng/measure" measure
    "$work/measure" 2048 "$raw" all
    build_probe "$eng/drive/measure" drives
    "$work/drives" "$raw/drive"
    TARE_MESH_DIR="$raw/bare/workshop/meshes" "$work/drives" "$raw/bare" geometry
    build_probe "$eng/drive/frames" frames
    "$work/frames" > "$raw/drive/frames.csv"
    build_probe "$eng/corridors" corridors
    "$work/corridors" > "$raw/clearances.csv"
    build_probe "$review/exit" exits
    "$work/exits" > "$raw/exit.csv"
elif [ "$#" -eq 1 ]; then
    raw=$(realpath "$1")
    cmp "$work/sha256.txt" "$raw/sha256.txt"
    cmp "$work/probes.txt" "$raw/probes.txt"
    echo "Reusing measured inputs from $raw"
else
    echo "Usage: bash design/review/flight/replay.sh [previous-raw-folder]" >&2
    exit 2
fi
cmp "$raw/drive/mounts.csv" "$raw/bare/mounts.csv"

# The first drive pass also checks two inequalities against the old J11
# totals. Those totals do not enter the calculation. Replace them with
# fresh results and check the same inequalities again below.
survey=$work/design/engineering
mkdir -p "$survey/drive" "$work/src" "$work/design/"{review/photometry,physics,plans,log} "$work/research/constraints"
cp src/constraints.py "$work/src/"
cp design/ships.psv "$work/design/"
cp design/log/{designs.csv,ports.csv,changes.csv,compartments.psv} "$work/design/log/"
cp design/plans/bays.csv "$work/design/plans/"
cp research/constraints/feed.csv "$work/research/constraints/"
cp design/review/assay.py "$work/design/review/"
cp design/review/photometry/{temperature,selectivity}.py "$work/design/review/photometry/"
cp design/physics/photometry.py "$work/design/physics/"
cp "$eng"/{bench.in,test-bench.js,results.csv,first_hit.csv} "$survey/"
sed -i -e 's/The reference tables record the M30 survey./This replay uses the M34 survey./' \
    -e 's|href="../review/|href="../../../../design/review/|g' \
    -e 's|href="README.md"|href="../../../../design/engineering/README.md"|g' "$survey/bench.in"
cp "$eng"/drive/{study.py,local.py,dynamics.py,moments.csv,forces.csv,three.csv} "$survey/drive/"
cp "$raw"/{clearance,areas,spars,fitted,flights,contacts,positions}.csv "$survey/"
cp "$raw"/drive/{frames,joins,lanes,mounts}.csv "$survey/drive/"
cp "$raw/bare/shoulders.csv" "$survey/drive/"
export PYTHONPATH="$work/src:$PYTHONPATH"
python3 -B "$survey/drive/study.py" --reuse
python3 -B "$work/src/constraints.py"
python3 -B "$survey/drive/study.py" --check
python3 -B "$work/src/constraints.py" --check
python3 -B "$work/design/review/assay.py"
python3 -B "$work/design/review/assay.py" --check
python3 -B "$work/design/review/photometry/temperature.py"
spectra=true
for f in workshop/transport/{cie.csv,eps.fits,Al.yml,Fe.yml,Ti.yml,Cu.yml,Au.yml}; do
    [ -s "$f" ] || spectra=false
done
if [ "$spectra" = true ]; then
    python3 -B "$work/design/review/photometry/selectivity.py"
else
    echo "Optical data absent. Skipping the separate spectral screen test."
fi
node "$survey/test-bench.js"
cp "$raw/clearances.csv" "$survey/"
python3 -B "$review/qualification.py" "$survey" "$raw/bare/workshop/meshes" "$raw/exit.csv" \
    > "$work/Qualification.csv"
echo "New ledger at $survey/results.csv"
echo "Comparison at $work/Qualification.csv"
diff -u "$review/Qualification.csv" "$work/Qualification.csv"
