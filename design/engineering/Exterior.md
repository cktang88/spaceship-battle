# What can one smooth coating actually cover?

[Surface budget](skin_budget.csv) · [Incident lines](first_hit.csv) · [Stock by material](stock.csv) · [45 camera settings](inspection.psv) · [Coating evidence](../../research/constraints/README.md) · [Test a different technology](../futures/)

A window that cannot see, a radiator that sees its own reflection and a reaction nozzle that fires into its neighbour have the same problem. A continuous exterior is useful only where the surface can still do its job. That principle shaped the flight vehicles.

## Where does the skin stop?

* **Gannet** carries its clock, power network and two folded hinge lines under one low-reflectance surface. The edge cap is replaceable. There is no crew blister, intake or luminous face across either exit. The 6.25 × 1.74 m rectangles at the back span mostly vacuum. Their thin returns sit deep enough for the upper lip to block much of their light at the rolling camera angle. The original white three-engine sketch was retired.
* **Sounding** has six long fairings above each launch side, each crossing ten physically isolated heat exchangers. At their bases the return lips, lifting rails, optical indexes and shaded backing remain visible. The open paths for outgoing craft and escaping radiation cannot be painted over. Forty-eight shutters close in pairs over the 24 bores. The visible tension supports and a few motion clearances break the continuous surface. The drawing and shader give the protective surface a family of finishes. A pale patch need not be bare metal.
* **The paired aft directors** have a fixed race, a separate rotating saddle and a gap between their guides. Replacing the old thick cover required changing the silhouette, including at grazing angles. The aft break, probe recesses, ceramic lips, nested light traps and guide collars all cast shadows. A strip of incandescent alphabet or a row of rivets would give a false impression of scale. The actual references are the calibrated race and small oblique windows. The higher central collector retains its own two-axis mount.
* **Weir and Shoal** keep their measured vectoring stations. Their central optical return is a narrow, low-duty alignment feature. The side stations can be active in the dark. A field's momentum coupling is independent of the fraction of energy that leaves as visible light. The pale three-disc signature was distracting in the original escort pass.
* **Assize** cannot cover the entire throat. It needs a line of sight across the occupied aperture, and sufficient space to rotate the induction assemblies without colliding. The warm conductor zones cover about 2.8% of its orientation-averaged first-hit surface. Moving a return into the hull for protection would cost a measured field of view.
* **The Weighhouse** has hull-sized stationary joints and a replaceable facing. A sliding gate leaf must clear its neighbour. No mobile skin pattern is painted across this joint. Only working refractory surfaces, optical coatings and moving interfaces take distinct finishes.

Cold plates in vacuum receive direct starlight, light reflected from Edda and its rings, local transient light, and a sampled bounce. Recesses can be truly dark. There is no grey floor light or universal ambient-occlusion vignette. See [radiometry](../physics/Photometry.md), [reflection tests](../review/Photometry.md) and [the separate emission question](../futures/Hearing.md). Gloss and visible albedo are poor proxies for thermal emissivity.

## How much film can the vehicle afford?

Three defensible measurements answer three different questions.

1. **Box area** uses the declared extents. It is the area of a packing crate, useful early in design.
2. **Stock** sums the area of every detailed triangle once, including undersides, overlaps, inaccessible backs and all 48 launch shutters. This intentionally expensive assumption tests a coating operation on disassembled parts.
3. **Exposure** estimates four times the mean first silhouette area over isotropic incident directions. For a convex body it returns its surface area. On a concave hull a deep lip contributes only to the extent it sees open space. A parallel beam in a particular direction requires a separate calculation.

For each fixed hull pose the [probe](exterior.cpp) chooses a uniform direction, then a line through a uniformly sampled point in the perpendicular enclosing disk of radius R. Only its first hit counts. The estimate is 4πR² times the hit fraction. With 196,608 rays per run and two independent seeds on each hull, the complete pass contains **4,325,376 incident lines**. Reported errors combine the two binomial standard errors. They quantify sampling noise alone. A nose-on impact stream, different shutter positions, moving vanes, unmodelled backs and shielding by another vehicle can all change the answer. A zero count for a tiny material can mean that both runs missed it.

For scale, the last column charges every triangle a 100 µm facing at an assumed density of 3,000 kg/m³. This spends 0.3 kg/m² from department 24, which must also pay for the dust screen, attachments and repair stock. It is a stress test of an extravagant application method. No material discovery is asserted.

| Hull | Department 24, t | Stock, m² | Effective exposure, m² | 100 µm share |
|---|---:|---:|---:|---:|
| Sounding | 2,361,209 | 427,596,975 | 47,930,598 | 5.43% |
| Weir | 386,823 | 24,604,437 | 6,063,935 | 1.91% |
| Shoal | 29,796 | 1,841,775 | 599,166 | 1.85% |
| Gannet | 3.889 | 2,770 | 1,339 | 21.37% |
| Pharos | 640 | 129,532 | 33,455 | 6.07% |
| Cradle | 723,414 | 69,193,764 | 9,381,585 | 2.87% |
| Assize | 2,207,426 | 289,681,387 | 40,733,441 | 3.94% |
| Writ | 208,800 | 36,207,358 | 6,302,633 | 5.20% |
| Harrow | 20,635 | 3,811,227 | 682,864 | 5.54% |
| Vane | 3.821 | 5,773 | 1,676 | 45.32% |
| Weighhouse | 107,396,592 | 8,967,019,070 | 1,005,687,820 | 2.50% |

**Gannet is the revealing case.** Its first-hit estimate is 1,339 ± 4 m². A millimetre of the assumed ceramic over that effective area would cost about 4.02 t. Even this proxy exceeds the entire 3.889 t department. Coating every triangle would cost 8.31 t. A 25 µm film on every triangle costs 208 kg. A tougher leading cap and a thin continuous optical facing elsewhere are far easier to defend than a millimetre on every part. The small vehicle is the poor place to assume unlimited mass for armour.

**Sounding has a different problem.** The same 1 mm test on all modelled triangles consumes 54.33% of the department. Replacing a kilometre-long surface because one cell failed makes little operational sense. A continuous film over a compliant support may permit local removal and re-deposition while the subsurface retains individual failure boundaries. Its 47.931 ± 0.157 km² exposure is not a radiator rating. Opposing fins see one another, a thermal face may be turned away from the cold sky, and the far-infrared spectrum is decisive. The [constraint hearing](../../research/constraints/README.md) quantifies thermal strain and alternative surfaces.

## Reproduce the measurements

Run from the project root after [building the meshes and maps](../../BUILD.md). The geometric tables use the detailed flight meshes. Each close inspection is an actual ray-traced view. A field angle of zero selects an orthographic camera. Otherwise the recorded pixel scale is at the aim point. Each row records the light direction, exposure in stops, mechanical clock in seconds, drive throttle, heat and local light controls. In this test fixture the star can be moved for inspection even if that angle never appears in the cut. Mean luminance is computed over hits before the monitor curve and excludes the black surround.

```sh
source environment.sh
export TARE_QUICK_BVH=1
D=design/engineering
mkdir -p workshop/inspection
for tool in stock exterior inspect
do
  g++ -O2 -march=native -Iworkshop/tools/usr/include -std=c++20 -fopenmp "$D/$tool.cpp" -l:libembree4.so.4 -o "workshop/bin/$tool"
done
workshop/bin/stock > "$D/stock.csv"
workshop/bin/exterior > "$D/first_hit.csv"
python3 -B "$D/skin_budget.py" --check
workshop/bin/inspect "$D/inspection.psv" workshop/inspection 1024 668 4 1 > workshop/inspection/measure.csv
python3 -B "$D/gallery.py" workshop/inspection --table
```

Open `delivery/Exterior.html` offline. A click enlarges a plate around the pointer. Drag to pan, and use the arrow keys to change views. With system Chromium and Playwright available, `python3 -B design/engineering/check_gallery.py` checks all 45 images and their native scales at five window sizes.

The area checks are sensitive to retessellation, thickness and compiler rounding. The radiometric images show the covered configuration at inspection distance. The [atlas](../../studio/) exposes the buried departments and motion, and the [motion review](../review/motion/) records where a moving camera can defeat a convincing still.
