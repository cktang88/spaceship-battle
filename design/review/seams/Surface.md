# Do the two halves still meet?

The same break is cut twice, once for each moving section. The hull survives in its own materials up to the torn edge. A narrow strip of the actual skin chars. Its replacement has to use the same surface area as the underlying strip.

The [surface check](area.cpp) starts from the [repaired fleet cache](../flight/Wheels.md) and runs the production clipper on 18 hull, articulation and distance combinations. Weir appears twice because the first loss and the later opening into the intake freeze the heads at different angles. The check separates all newly exposed webs from the clipped original and tests two things.

1. The sum of the outer triangle areas after splitting must stay close to that of the original complete hull, including its internal faces. The sum uses double precision. The source coordinates and intersections use the single precision of the production tracer.
2. For each edge, the check evaluates the section boundary at both ends and at every intervening profile knot. Between those points the signed distance along the keel is linear. A triangle's extrema therefore occur at a vertex or one of those edge crossings. This catches an inward bend that a vertex test could miss.

## Measurements

[All eighteen runs](Surfaces.csv) cover 3,095,050 source faces, 4,005,886 after cutting, and 1,028,352 additional interior faces across the tests. Repeated meshes contribute once per run. Worst area discrepancy is **0.207 parts per million**. The largest excursion of a face beyond its own section is **1.086 mm** on the 8.4 km carrier, rounded upward. The test returns failure above 2 mm or an area change over 80 ppm. The second bound allows for the mesh writer discarding degenerate fragments near triangle tips.

Shoal retains five mesh sections to place its returns. Only the second joint opens. The other three boundaries have exactly the same transform on each side and retain the original skin materials. The revised ship has 11,592 interior triangles across the two exposed faces, down from 41,736 across eight. The [motion audit](../rupture/) tests both assemblies through the change of camera.

The initial build reached **7.242 mm** on Sounding. Two compilers or optimization paths could round a large phase argument differently at adjacent strips. The [new profile](../../../src/fracture.hpp) evaluates both phases in double precision. It keeps the same knots and the same source of spatial variation.

The test checks the entire section at the instant of separation. It cannot prove watertight topology, detect every possible area-preserving overlap, or resolve later collisions. See [the independent bay audit](README.md) for the additional fixed and rotating geometry tests.

## Repeat

From the project root, build the [optional wheel cache](../flight/Wheels.md) and run the following with the build toolchain. Different processors can affect the last few digits.

```sh
source environment.sh
export TARE_MESH_DIR=workshop/wheels/meshes
mkdir -p workshop/seams
g++ -std=c++20 -O2 -march=native -Isrc -Iworkshop/tools/usr/include \
    -ffast-math -fopenmp -fno-math-errno -fno-trapping-math -Wno-volatile \
    design/review/seams/area.cpp -l:libembree4.so.4 -o workshop/seams/area
workshop/seams/area > workshop/seams/surfaces.csv
```
