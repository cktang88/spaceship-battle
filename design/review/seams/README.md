# What stops the wreck glowing through the bow?

A ragged opening needs an interior. An unbroken ship must still have its axial sight line, moving clearance, feed corridors and thermal separation. A single generous rectangular cap would light the centre of the Compact's hollow collectors, obstruct the launch channels and bridge Sounding's two prows.

Three tests use fitted body coordinates at the instant a hull separates. The companion [area check](Surface.md) compares exterior faces through the split. These tests do not integrate later collisions of the moving pieces.

## What did the inspection change?

The first cap proposal put a bright centre behind both of Writ's rotating rings. The fitted forward reserve needed to move from y = ±280 m to ±304 m. The revised box leaves 7.648 m to the widest historical moving assembly and 23.518 m to the tighter current envelope. The Shoal's forward web was narrowed to clear the taper even on its coarsest mesh. Two off-axis boxes take Sounding's divided bow. Upper and lower bays avoid both the flight channel and the fifth field frame.

The internal mesh keys are `sound` for Sounding, `tender` for Weir, `picket` for Shoal, `thorn` for Harrow and `writ` for Writ. The [current mesh survey](M39.csv) has 87 rows covering 29 distinct boxes at three levels of detail. Fifty boxes clear an independently closed component. The other 37 clear a locally intact component with open edges elsewhere. The [previous proxy survey](M34.csv) had eight more closed components before the medium collectors were machined to clear their rotating shoes.

| Hull | Least margin to supporting skin, m | Least allowance to listed machinery, m | Least x recess behind the tear, m |
| --- | ---: | ---: | ---: |
| Sounding | 68.413 | 30.000 | 8.1291 |
| Weir | 41.905 | — | 3.5511 |
| Shoal | 3.156 | — | 1.1736 |
| Harrow | 5.205 | 40.161 | 0.7051 |
| Writ | 10.855 | 23.518 | 2.3907 |

The [web survey](Webs.csv) counts all 325,424 candidate triangles on both sides of the four available cuts on the five hulls. Only joint 2 opens on Shoal. The [surface check](Surface.md) counts the triangles actually emitted. Each triangle fits a single bay and stays entirely on its own side. The same interiors serve every mesh tier. The [consistency check](verify.py) matches the design boxes to the production builder.

## Where can a cassette fit?

[prism.cpp](prism.cpp) reads the three real cached meshes for each of Sounding, Weir, Shoal, Harrow and Writ. It takes the entire volume from 3.5% of hull length before each nominal cut to 3.5% beyond it. The present profile can move by at most 1.99% of length and the backing projects at most another 1.4% behind it. The transverse footprint is the **full** allowance in the build, even where the actual web stops short. Dimensions in the table are in metres.

* Split fixed triangles into components by edge or vertex connectivity. For each prism seek a frame that brackets the whole box. Count odd intersections among eight oblique rays from the centre. Reject fewer than five. For each component, count unoriented incidences on every edge.
* Test the volume against every triangle of that component on all 13 candidate separating axes. Grow the prism equally along x, y and z until contact. A positive margin measures how far the axis-aligned box can expand along all three coordinates at once. The selected component favours closed edges among those clearing the box.
* A cut component can surround the local cross section and be open farther down the ship. Report this explicitly. Check it against known excavations separately, including 24 launch corridors, buried traction frames and rotary casings. Rectangular allowance envelopes depend on the dimensions in `src/gallery.inl`, `src/traction.inl` and `src/custody.inl`. The bound over the opposing cutter bore is the circumscribed radius of its polygon. The moving collectors have an x-axis pivot at y = z = 0, so the full axial run and greatest radius of every fitted point bound their motion at any phase. This also covers earlier uncorrected proxies. The rotation comparison covers the two opposing cutters only. The sentinel for a hull with no listed excavation is its own length in metres.

This is a volume test against a supporting skin. It does not require the underlying exterior assembly to be a closed manifold. In a machined opening, odd-parity counts help identify the surrounding body but cannot prove complete optical closure. The test cannot rule out pinholes or interference between a web and an unrelated buried bracket. No fabrication tolerance or structural load rating follows from this clearance.

## Can a rib cross the true torn boundary?

[webs.cpp](webs.cpp) calls the production builder for both sides of each seam. For each triangle it requires that all corners fit a single prism. Convexity then includes the whole triangle. The signed distance along x to the cut is linear within each strip of the transverse coordinate. A triangle's least recess occurs at a corner or where an edge crosses a strip boundary. Evaluating all of those catches the case where every original vertex is on the right side but an edge bridges the wrong side of a kink. Negative recess is intrusion. The numerical reporting threshold is 1 mm.

## Why did the same exterior cut miss by seven millimetres?

The old sinusoid evaluated its second phase using two single-precision products. Whether a compiler rounded the seed term on its own or contracted its product and the sum into one instruction mattered at roughly 1,400 radians. [phase.c](phase.c) isolates those two rounding choices. On Sounding the same station 3, knot −5 differs by 7.148 mm before other rounding error. The revised builder evaluates both phases and their sines in double precision, then stores the profile as before. The full exterior check reduced the worst hero Sounding excursion from 7.242 mm to 1.085 mm and Weir's from 1.252 mm to 0.389 mm.

## Is an intact bulkhead light-tight?

[escape.cpp](escape.cpp) traces from the centre and the eight corners of each prism, with the corners inset 1% from the walls. Each position emits six axis-aligned rays and 2,048 more in a spherical Fibonacci distribution. Only stationary, two-sided triangles block rays. A rotating collector or an adjacent fragment cannot mask a missing wall. This is deliberately a stronger requirement than invisibility in the final camera. It samples the unsplit mesh before adding webs or removing material.

[The open-corner test](Optics.csv) found **119 clear paths in 1,608,282 probes**. Every escape came from the fourth Writ cut. The fixed skin alone allowed three in the highest tier and 116 in the medium tier. These are real sight lines through the collector aperture. The test deliberately removes the rotating assembly and sends rays from the bounds of an empty volume, well outside the actual heated face locations.

[The follow-up](writ.cpp) restores both rotating assemblies at their stop time of 171.338 s and installs both opposing innards. For every triangle with the hot finish or grille finish, it samples 512 directions from the centroid and targets the centre of exposure for each of the final 64 camera positions of shot 24. The camera check uses the centroid plus three points 93% of the way to the triangle corners. It freezes all pieces at separation to distinguish a view down a pre-existing opening from a sight line that develops when pieces pull apart. The first of the 64 positions is just before the separation and is included as an extra check.

[All six restored tests](Writ.csv) gave **zero escapes** in 1,345,536 rays from actual hot faces and **zero direct hot-face views** in 672,768 camera rays. The [regression check](optics.py) flags escapes outside the investigated corner cases and visible hot faces along the sampled camera path. The result supports keeping the collector open. It cannot rule out a much smaller path between samples, indirect illumination or a view caused by later relative motion.

## Reproduce

From the repository root after building the [repaired collector cache](../flight/Wheels.md) and sourcing `environment.sh`, set `TARE_MESH_DIR` to the directory holding the 15 relevant `.dat` files. Compile and run each check with one CPU thread.

```sh
export TARE_MESH_DIR=workshop/wheels/meshes
mkdir -p workshop/seams
d=design/review/seams
g++ -std=c++17 -O1 "$d/prism.cpp" -o workshop/seams/prism
g++ -std=c++20 -O0 -Iworkshop/tools/usr/include "$d/webs.cpp" -o workshop/seams/webs
workshop/seams/prism "$TARE_MESH_DIR" > workshop/seams/prisms.csv
workshop/seams/webs workshop/seams/actual.csv > workshop/seams/webs.csv
python3 -B "$d/verify.py" workshop/seams/prisms.csv workshop/seams/webs.csv workshop/seams/actual.csv
g++ -std=c++17 -O0 -Iworkshop/tools/usr/include "$d/escape.cpp" -l:libembree4.so.4 -o workshop/seams/escape
gcc -ffp-contract=off "$d/phase.c" -lm -o workshop/seams/phase
workshop/seams/phase
g++ -std=c++20 -O0 -Iworkshop/tools/usr/include "$d/writ.cpp" -l:libembree4.so.4 -o workshop/seams/writ
workshop/seams/writ > workshop/seams/writ.csv
# The open-corner stress test exits 1 when it finds any open line.
workshop/seams/escape "$TARE_MESH_DIR" workshop/seams/prisms.csv > workshop/seams/escapes.csv || test "$?" -eq 1
python3 -B "$d/optics.py" workshop/seams/escapes.csv workshop/seams/writ.csv
```
