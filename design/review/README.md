# TARE · Independent review

[Read the hearing and rulings](Hearing.md) for the case against the first cut, the changes it prompted and the counterexamples that still work. The numbered clocks start at the opening of the empty rack. Prologue positions use negative times relative to that event.

## What can be checked

- [Exhibits](Exhibits.csv) collect independent arithmetic and re-additions of explicitly identified engineering samples. [Alternatives](Alternatives.csv) enumerates exact mass matches, including combinations which fail the single-frame rule.
- [Launch](Launch.csv) checks every scheduled departure time and nearby drone pairs at 10 Hz through the protected 3.2 s and 2.1 s sections. The first craft in each lane and all 16 lighters also receive [track probes](Paths.csv) through the parent mesh. The test follows the centre and eight corners for 0.40 s on drones and 2 s on lighters. Parent articulation is frozen at release. [Doors](Doors.csv) sweeps the envelope of each carrier shutter with inward rays at 1 m intervals.
- [Before](FirstStandoff.csv) and [after](Standoff.csv) compare how far an attached vehicle must move outward to clear the carrier. Negative values indicate free space. Each sample projects the high-detail child vertices and a grid across its inboard box face onto the parent. The first result is a historical exhibit. Regenerating the corrected model cannot reproduce the old penetration.
- [Lens](Lens.csv) checks all 120 frames of shot 16 through a 160 × 67 ray grid. Only the carrier, doors and near Gannets are traced. Lighting, glare and more distant bodies are excluded.
- [Sightlines](Sightlines.csv) checks visible cast entries in the numbered shots at 8 Hz, increased to 24 Hz for shots 34 and 37–39. Primary pairs compare Sounding and the three passenger districts with other unsplit large ship boxes. Debris, drones, gate structure, split hulls and images are excluded. Lighter pairs receive a separate check in shots 37–39. Counts include repeated times. Distances to intake are projected box clearances in km along the centre line. A negative value is possible while the optical image forms inside its emitter. Camera-box intrusions are fractions of the corresponding hull dimension. Neither test proves contact between actual surfaces.
- [Return arc](ReturnArc.csv), [spread](Spread.csv) and [approach](Approach.csv) give a two-body example of the incoming branch. Coordinates are in km and seconds. The arc uses Edda-centred inertial axes. Approach subtracts the moving port position and velocity without rotating the axes. Add the local port origin once to stage a shot. The two transverse axes in the spread table are defined by the code. The sample paths represent particles with chosen arrival conditions. Their count does not estimate mass or number density.

## Reproduce from the project root

The two-body scripts need only Python. The other checks use the generated design tables, the film's C++ dependencies and the workshop mesh cache. Preserve the old exhibits before running against a different cut.

```sh
python3 -B design/review/return_arc.py
python3 -B design/review/fragments.py
python3 -B design/review/assay.py
python3 -B src/constraints.py --check
source environment.sh
mkdir -p workshop/judge
g++ -std=c++20 -Og -fopenmp -Isrc -Iworkshop/tools/usr/include design/review/sightlines.cpp -o workshop/judge/check -l:libembree4.so.4
workshop/judge/check launch > design/review/Launch.csv
workshop/judge/check paths > design/review/Paths.csv
workshop/judge/check doors > design/review/Doors.csv
workshop/judge/check offset > design/review/Standoff.csv
workshop/judge/check lens > design/review/Lens.csv
workshop/judge/check > design/review/Sightlines.csv
```

All three motion probes work on sampled paths. None attempts a continuous collision solution for the entire population. The orbital reconstruction omits perturbations, tides and further collisions. A plausible clast orbit, a reliable prediction and a safe escape corridor are three different claims.
