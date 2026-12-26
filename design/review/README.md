# TARE · Independent review

[The hearing and rulings](Hearing.md) track objections from the first cut through the current ship designs. The numbered clocks start at the opening of the empty rack. Prologue positions use negative times relative to that event. The cut into shot 46 skips 6.5 seconds of receiver braking. The film keeps its original length.

## See the changes in the picture

[How much light reaches each surface](Photometry.md) · [Geometry](Geometry.md) · [Motion and apparent exhaust position](motion/) · [Which drives light](motion/DriveLight.md) · [Fragment replacement](Fragment.md) · [First print](Press.md) · [Compact download](SmallPrint.md) · [Joins](rushes/) · [Sound](Sound.md)

[Does the launch fit?](Release.md) · [Impact and heat return](Impacts.md) · [Fracture geometry](seams/Surface.md) · [Interior clearance and light leaks](seams/) · [Rotating collectors](flight/Wheels.md)

### New takes

- [Opening collision and deck](FirstReel.md) measures the depth and duration of contact between the two bodies and locates the ejecta on the exposed ridge.
- [Following the attack](Readability.md) compares the two drone flights across cuts and the positions of the districts relative to the carrier.
- [The intake lens](Lens.md) tests the placement of lensed images, the light captured by the horizon and a bright crescent.
- [Escort fracture](rupture/) checks the speed and clearance of the two largest pieces after the first loss.

## What can be checked

- The [M34 flight qualification](Qualification.md) compares the final carrier with the M30 engineering reference. It tests steering hardware in the installed mesh, the changing director speed and whether the small craft can turn on their aft drives alone. Its [replay](flight/replay.sh) leaves the M30 tables intact.
- The [exhibit ledger](Exhibits.csv) collects independent arithmetic and sums from the archived M30 survey. [Alternatives](Alternatives.csv) lists exact mass matches, including combinations that fail the single-frame rule.
- [Geometry](Geometry.md) compares the [flight cache](flight/Meshes.csv) with the glTF exports and the fleet dimensions. The [Gannet check](flight/Gannet.csv) casts from each corner of the registration marks into the wing. [Photometry](Photometry.md) compares the emitting strips, working temperatures, infrared rejection and reflected light.
- [Launch](Launch.csv) checks every scheduled departure time and nearby drone pairs at 10 Hz through the protected 3.2 s and 2.1 s sections. The first craft in each lane and all 16 lighters also receive [track probes](Paths.csv) through the parent mesh. The test follows the centre and eight corners for 0.40 s on drones and 2 s on lighters. Parent articulation is frozen at release. [Doors](Doors.csv) sweeps the envelope of each carrier shutter with inward rays at 1 m intervals. The current run reproduces these three tables exactly.
- [Original](FirstStandoff.csv), [first correction](Standoff.csv) and [current standoff](flight/Standoff.csv) compare how far a vehicle must move outward to clear the carrier. Negative shift indicates free space along the test direction. Each probe projects the detailed vehicle vertices and a grid across its inboard box face onto the parent at 50 ms intervals for 0.25 s. The new channels leave all 24 blue probes without a backing hit in the sampled range. The [converter](flight/standoff.py) records a missing hit with a flag and empty distance fields. The [separate lifter study](../engineering/README.md#why-the-lighters-need-assistance) checks moving envelopes over time.
- The [current lens survey](flight/Lens.csv) repeats the [earlier survey](Lens.csv) over all 120 exposure centres in shot 16 using a 160 × 67 ray grid. Only the carrier, doors and Gannets within 200 m of the camera are traced. Lighting, glare and more distant bodies are excluded.
- The [current cast survey](flight/Sightlines.csv) repeats the [earlier test](Sightlines.csv) in shots 01 through 47 at 8 Hz, increased to 24 Hz for shots 34 and 37–39. Primary pairs compare Sounding and the three passenger districts with other unsplit large ship boxes. Debris, drones, gate structure, split hulls and images are excluded. Lighter pairs receive a separate check in shots 37–39. Counts include repeated times. Distances to intake are projected box clearances in km along the centre line. A negative value is possible while the optical image forms inside its emitter. Camera-box intrusions are fractions of the corresponding hull dimension.
- [Return arc](ReturnArc.csv), [spread](Spread.csv) and [approach](Approach.csv) give a two-body example of the incoming branch. Coordinates are in km and seconds. The arc uses Edda-centred inertial axes. Approach subtracts the moving port position and velocity without rotating the axes. Add the local port origin once to stage a shot. The two transverse axes in the spread table are defined by the code. The sample paths represent particles with chosen arrival conditions. Their count does not estimate mass or number density.

## Reproduce from the project root

The orbital scripts need only Python. The ledger tests use the included design tables. The flight mesh checks require NumPy, the [C++ dependencies](../../BUILD.md), and meshes generated from the same source revision. A fresh build uses `workshop/meshes`. To inspect a frozen production cache instead, point `TARE_MESH_DIR` at that directory and skip the build step. Keep the cache unchanged while the probes run.

```sh
source environment.sh
python3 -B design/review/assay.py --check
python3 -B src/constraints.py --check
make workshop/meshes/complete
python3 -B design/review/flight/mesh.py --check
python3 -B design/review/flight/gannet.py --check
mkdir -p workshop/judge
g++ -std=c++20 -Og -fopenmp -Isrc -Iworkshop/tools/usr/include design/review/sightlines.cpp -o workshop/judge/check -l:libembree4.so.4
export TARE_QUICK_BVH=1
workshop/judge/check launch > workshop/judge/Launch.csv
workshop/judge/check paths > workshop/judge/Paths.csv
workshop/judge/check doors > workshop/judge/Doors.csv
workshop/judge/check offset > workshop/judge/offset.csv
python3 -B design/review/flight/standoff.py --check < workshop/judge/offset.csv
workshop/judge/check lens > workshop/judge/Lens.csv
workshop/judge/check > workshop/judge/Sightlines.csv
for name in Launch Paths Doors
do
    diff -u "design/review/$name.csv" "workshop/judge/$name.csv"
done
for name in Lens Sightlines
do
    diff -u "design/review/flight/$name.csv" "workshop/judge/$name.csv"
done
```

The optional commands below rebuild the three orbital exhibits in place.

```sh
python3 -B design/review/return_arc.py
python3 -B design/review/fragments.py
```

The motion probes use sampled paths. They cannot establish continuous clearance for the entire population. The orbital reconstruction omits perturbations, tides and further collisions. A plausible clast orbit, a reliable prediction and a safe escape corridor are three different claims.
