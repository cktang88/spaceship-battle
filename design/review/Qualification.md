# TARE · M34 flight qualification

**Sounding can finish the turn on the revised hardware under the film’s field assumptions. The small craft still need support through the last guided pass.** With one steering pad isolated, a further uniform loss of four cells’ worth of area per surviving site is tolerable. A fifth exceeds the force rating. On a Gannet, even enough thrust can leave the machine hundreds of meganewton metres short of turning moment.

[Measurements and comparison](flight/Qualification.csv) · [Replay](flight/replay.sh) · [Extra tests](flight/qualification.py) · [M30 engineering reference](../engineering/README.md) · [Flight geometry](Geometry.md)

The [drive study](../engineering/drive/README.md) grants a reversible connection to Edda, 5 MN and 5 GW per active square metre, 90% usable area and 99.65% conversion efficiency each way. These are fictional ratings. Rigid-body mechanics, heat capacity and the actual locations of the machinery constrain what that connection would have to do. No test here establishes a physical mechanism for it.

## What changed on the carrier?

The M30 and M34 caches each contain 28 models at three detail levels. Of 84 files, 23 differ. Only the fine Sounding changed its triangle count, from 1,487,390 to **1,625,831**. Two aft directors and their fixed surroundings account for all 138,441 added triangles. All 84 files retain their fitted scales, origins, part counts, drive types, pivots, axes and speeds. Among the other 22 changed files the largest vertex coordinate change was 27 mm on the coarse Gannet. The following dimensions use detail 2.

| Aft director | M30 | M34 |
|---|---:|---:|
| Maximum radius about bearing | 317.32 m | 310.09 m |
| Half-sweep at ±0.85 rad | 269.40 m | 248.83 m |
| Half-sweep after doubling face area | 380.99 m | 351.90 m |
| Same enlargement at ±0.50 rad | 276.58 m | 240.84 m |

The 315.14 m service boundary still rules out doubling at full travel. Restricting travel buys 74.30 m of room on M34. The archived bench had also quoted an earlier pair of sweep figures in its explanatory text. Both the text and the calculation now use the selected survey.

**Can the new housing actually swing?** The [bearing core](../../src/build.hpp) spans 228.52 m along X. The [dust cover](../../src/director.inl) outside it measures 299.61 × 280.81 m across 160 vertices on each lip. A cylinder enclosing the full rotation of each aft assembly clears every fixed triangle box by **at least 0.626 m**, allowing 1 mm for numerical and axle alignment error. On M30 that enclosure overlapped 382 fixed triangle boxes per bearing, leaving the test inconclusive. Spheres enclosing all six moving assemblies clear one another by at least 321 m. On the other four mounts possible overlaps lie within 95.55 m of the respective shafts. Bearing internals and flex under load remain open questions.

### The directors slow down

At 255–263 s the [carrier clock](../../src/blocking.inl) loses 2.37 seconds by smoothstep. Its changing rate can increase braking power. The simple constant-rate expression in J07 needs a separate check here.

For each moving head retain J07’s mass split, measure its own radius R, and take K = ½m(0.85 × 0.35 × R)². Write C for the corrected clock, w for its rate and φ = 0.35 C + 0.6 x for the [animated phase](../../src/trace.hpp), with pivot x in km. The shaft energy is bounded by K w² cos²φ. A rigid head has constant inertia about its shaft, so the corresponding bound on absolute power is K |2 w w′ cos²φ − 0.35 w³ sin(2φ)|.

The replay sums magnitudes, checks both one-sided endpoints and pads a 10 ms grid by half a step times a bound on the slope. Outside the correction, rounding the two constant-rate intervals up gives 34 kinetic cycles. Charging the entire eight-second correction at peak in each direction gives **1.113 TW** and **93.29 TJ each way**. The revised ledger allows 1.130 TW, 116.19 TJ of input and 112.96 TJ of return. This checks the shaft drives alone. The carrier’s box inertia assumes balanced machinery and omits moving internal mass and gyroscopic coupling.

## How much redundancy survives?

The replay compares the hull before installation with the installed triangles. All five [pads](../../src/traction.inl) occupy new geometry. Each has 144 cells on a 20 m pitch and at least 51,840 m² of projected live area. The offset spare’s frame clears the nearest launch channel by 21.22 m. The 168 [channel checks](../engineering/corridors.cpp) cover 24 Assembly and 32 Compact openings at three levels of detail. A separate [rotation test](flight/rotors.py) encloses every moving assembly on those two ships through a full revolution. Even allowing the full channel widths all the way out, the nearest moving hardware clears by over 418 m on Sounding and 32 m on Assize.

The [archived channel survey](../engineering/clearances.csv) submitted 133,522 faces to clipping. Repeating the test with the same executable on both caches produced **133,526 faces and zero intrusions on each**. Four fine Assize openings each contributed one extra candidate compared with the archive. The change in the recorded count cannot be attributed to the M34 refit.

All 264 [drive openings](../engineering/drive/mounts.csv) measured the same as on M30. Five of Sounding’s eleven stern rings carry the forward load. The [later lighting test](motion/DriveLight.md) checks those same five against the pressure curve and the timing of their luminous returns.

**How much of the apparent limit comes from sampling?** The [original calculation](../engineering/drive/reserve.csv) covers the gaps between 5 ms samples by adding up to 5.22 GN to a measured force. With two cells’ worth of area lost at each surviving site, that estimate gives 5.027 MN/m² against a rating of 5. A failed upper bound leaves the question open.

I repeated all four outages with the [same controller and derivative bound](../engineering/drive/dynamics.py). Start with 25 ms intervals and put every acceleration jump on an edge. Check the exact jump values too. An interval’s peak cannot exceed its midpoint value plus half the width times the force derivative bound. Bisect every interval which could still exceed the largest observed force by more than 0.10 GN. The largest observation was **251.7636 GN at 279 s with fore −Z isolated**. No interval can exceed 251.864 GN.

Reduce area uniformly on each working site, keeping the point of application fixed. Each 360 m² unit represents one cell’s contribution. The bounds include measured variations in the projected cell areas and the nominal drawing sizes. Values below are rounded outwards.

| Further loss per surviving site | Worst required force density | Electrical upper bound |
|---|---:|---:|
| One cell | 4.890–4.893 MN/m² | 4.831 GW/m² |
| Two cells | 4.924–4.927 MN/m² | 4.865 GW/m² |
| Four cells | **4.995–4.998 MN/m²** | 4.935 GW/m² |
| Five cells | **5.031–5.034 MN/m²** | 4.970 GW/m² |
| Assigned | 5 MN/m² | 5 GW/m² |

Five cells exceed the force rating even at the witnessed load. The study starts with the faulty site already isolated and its mass still aboard.

**Move the damage into a corner.** At 279 s with fore −Z isolated, disconnect the 2 × 2 block in the +X, +Z corner of each remaining site. With uniform pressure across the surviving cells, each centre of force shifts 4 m aft and 2 m toward −Z. Repeating the same allocation about those centres takes fore +Z to **5.0036 MN/m²**. Four cells can therefore be too many when the damage is concentrated.

One possible correction at that instant is to add 1 GN along the line from aft −Z to fore +Z at the forward site, with an equal opposite force at the aft site. The pair adds zero force and zero torque. Peak pressure falls to **4.9981 MN/m²**, and the electrical loads fit. This is a single feasible instant. It supplies no recovery schedule for the whole turn.

### A failed braking return

The [radiator probe](../engineering/measure.cpp) repeated 3,997,696 samples on the parent and tender, then 5,849,088 on the fitted carrier. It rejected 17 samples for missing local backing. The fitted estimate uses the lowest of seven two-run means after subtracting three estimated standard errors. A finite set of clocks cannot bound every intervening orientation.

| At 1,320 K | M30 | M34 |
|---|---:|---:|
| Credited fitted area | 2.06494 km² | 2.06405 km² |
| Intact rejection | 312.82 GW | 312.69 GW |
| Lose the highest-yield spar | 258.98 GW | 258.82 GW |
| Subtract that yield twice | 205.14 GW | 204.94 GW |
| Heat to store through capture, intact | 89.88 TJ | 89.84 TJ |

M34 spends **17.741 PJ of 24 PJ** on the mission account. The sampled peak is 2.025 PW. Including four simultaneous lighter launches takes the continuous upper bound to 2.1183 PW. With a steering pad and one cooling spar already isolated the largest results over all four choices are 17.8275 PJ, 90.41 TJ and 2.184 PW. The highest instantaneous heating bound is 7.644 TW against 9 TW of transfer capacity.

The intact thermal bank holds 106.25 TJ. Losing twice the largest measured spar contribution leaves a deficit against 206 GW of standby demand and adds 0.324 TJ in 307 s. An actual second spar can have a different exposure.

Now isolate the aft −Z steering pad as well. This schedule gives the tightest braking margin. Each joule of braking missed by the converter adds 0.9965 J to the nominal onboard loss if all that energy stays aboard. **If 99% of braking energy reaches the converter, the bank receives 104.55 TJ. At 98.8% it receives 107.31 TJ and overflows.** These figures concern total heat. Without the time of failure, local transfer rates remain unknown.

## Could the interceptors disconnect earlier?

The [exit replay](flight/exit.cpp) follows each scripted release to dropout or six seconds beyond the ribbon. It matches the [published aggregate work](../engineering/flights.csv) at both 125 and 62.5 ms. Later battle inserts do not supply continuous tracks. The table uses the finer step.

| Test in the local port frame | Gannet | Vane |
|---|---:|---:|
| Guided exits | 6,400 | 8,192 |
| Room 08 at carrier storage density | 33.88 GJ | 33.99 GJ |
| Greatest rise from an earlier kinetic minimum | 83.53 GJ | 252.57 GJ |
| Exits exceeding that store with perfect recovery | 6,400 | 8,118 |
| Still over after favorable allowances | 3,385 | 5,440 |
| Room 09 heat headroom | 162.49 MJ | 171.94 MJ |
| Greatest local conversion heat | 599.40 MJ | 1,813.77 MJ |

A machine may refill its store while slowing. Even with perfect recovery it must supply the largest rise in kinetic energy from any earlier minimum. To challenge this estimate, reduce that rise by 3%, grant a favorable reference contribution using 103% of the interval’s sampled absolute impulse, and credit 40 seconds of tides and the entire peak sampled spin energy. This sensitivity test still leaves thousands short.

**Try cutting the link at ribbon arrival.** Give every machine a fresh charge and a cold bank there. The remaining track alone exceeds the ideal store on 23 Gannets. At the specified efficiency with conversion heat retained locally and no cooling, 1,062 Gannets and 431 Vanes overrun their heat banks. At 125 ms the corresponding counts are 21, 1,036 and 410. The [mission account](../engineering/README.md#how-quickly-can-the-wing-launch) keeps the parent connection through this interval.

### Force at the wrong end of the machine

The Gannet’s two 6.25 × 1.74 m slots supply 21.75 m². The Vane’s two elliptical faces supply 30.13 m². On the last pass the peak net force alone requires 4.16 and 2.60 MN/m² of live face respectively, within the 5 MN/m² rating. The [31.25 ms samples](../engineering/drive/lanes.csv) put translation and spin at 44.64 GW on a Gannet and 50.97 GW on a Vane, within 97.88 and 135.61 GW of nominal handling. These samples omit reference transport and cannot establish continuous peaks.

At the last bend, the extra displacement is 413 k t smoothstep(t / 4.33) metres along a fixed direction. Just before 4.33 s, the acceleration magnitude is 6 × 413 k / 4.33. A five-point backward difference at 0.25 s intervals agrees within 0.54 m/s². The nose rate vanishes there, leaving axial roll, so the gyroscopic term vanishes for the uniform box. If h is the horizontal length of the unnormalized aim vector at this instant, differentiating the nose and roll laws gives |α| ≤ 1.44 + 6 k / (4.33² h) rad/s².

Allow reversible force in any direction anywhere on either opening. About their common midpoint b, the required moment on axis j is at least |(b × ma)ⱼ| − Iₘₐₓ |α|. The available moment is at most each opening’s force rating times its greatest distance from that axis, summed across both openings. Bounding an ellipse by its rectangle favors the drive.

| Last pass | Gannet | Vane |
|---|---:|---:|
| Tracks still active | 3,894 | 4,946 |
| Fail even this generous test | 3,119 | 732 |
| Strongest example, zero-based serial | 3080 | 7179 |
| Required moment, lower bound | 578.12 MN m about Z | 426.90 MN m about Y |
| Available moment, upper bound | 85.15 MN m | 385.40 MN m |
| Minimum extra force elsewhere inside the hull box | 13.70 MN | 1.35 MN |

The last row sums force magnitudes and grants the most favorable possible lever arm. A field that directly transmits a couple could evade that force requirement. Either interpretation requires control beyond the two aft faces. The marks on the stern alone cannot explain the turn.

## Where the model stops

**The Compact’s counterrotating wheels clear at full detail.** Enclose each wheel in a cylinder at its outermost vertex radius. Expand the cylinder by the same distance axially and radially, clip the fixed triangles to that axial slab and check their projected distance from the spin axis. This bounds clearance at every phase. The [replay](flight/rotors.py) subtracts 1 mm from the result.

| Fine model | Axial gap between wheels | Lower bound to fixed hull |
|---|---:|---:|
| Assize | 38.27 m | 4.75 m |
| Writ | 18.22 m | 1.45 m |
| Harrow | 4.76 m | 0.58 m |

**M34 has a separate flaw in the middle-distance models.** At clock zero the simplified wheels intersect on all three classes. On Assize, edge 1 of triangle 1087 in part 3 pierces triangle 1074 in part 4 at (1167.55, 505.81, 183.39) m. These indices start at zero. The coarser geometry cannot serve as manufacturing evidence. The [mesh audit](Geometry.md) also records one collapsed face on the fine Assize.

The [separate wheel repair](flight/Wheels.md) clears all six simplified wheels through a full revolution. It changes three of the 84 files. The closest remaining gap to a fixed surface exceeds 0.690 m on Harrow. The comparison above and the original [mesh counts](flight/Meshes.csv) retain the unmodified M34 measurements.

**The Weighhouse leaves need tight alignment.** The closest nominal sector margin is 7.57 mm. Checking the 24 rotations of all six layers at every detail level leaves over 5.18 mm to the sector plane after allowing for rounding of the stored transforms. The calculation grants 5 mm of radial interpolation error and an absolute sine and cosine error of 2⁻²³. The margin increases as a leaf opens. Thermal distortion and elastic deflection could erase it.

## Reproduce the survey

Use the [build prerequisites](../../BUILD.md), NumPy, SciPy and Node.js. From the repository root, build the geometry and run the replay.

```sh
source environment.sh
make workshop/meshes/complete
bash design/review/flight/replay.sh
```

To test an existing cache, set `TARE_MESH_DIR` and `TARE_MODEL` to its mesh directory and matching model executable. The script prints a temporary workshop directory containing the raw measurements, a recalculated bench and a fresh comparison. Pass its `raw` folder as the one argument to rerun the calculations after checking the cache and probe manifests. With both mesh caches available, run `python3 -B design/review/flight/mesh.py --compare PATH_TO_M30_MESHES` for the per-part comparison.

The [J07–J11 tables](../engineering/) and [published bench](../engineering/Bench.html) remain the M30 reference. The comparison starts with all **79 changed values out of 410** under their [original keys](../engineering/results.csv), plus the three matching radiator sample counts. Blank M30 cells denote additional tests. The replay reuses the archived local force allocations and their dual witnesses, then validates their inequalities against the measured mounts and forces. The separate [optical check](Photometry.md#could-the-same-carrier-actually-shed-its-heat) reads the existing M34 exterior samples. Its spectral test runs when the [offline data](../physics/Photometry.md#reproduce-the-measurements) are available.

The manifests below are SHA-256 digests of the output of `export LC_ALL=C && sha256sum *.dat` inside each mesh directory. Compiler options, floating-point libraries and ray traversal can change exact comparisons. Review any differences against the measurements.

| Cache | Manifest |
|---|---|
| M30 | `4fcfe028a0c61f42fd3e8e5558bdb63247d32a3d2ba91b16eb73f1900865f329` |
| M34 | `0f021185ed62ef3d9130dbc4887bd91425135b762cc376211f67ffb211cc5327` |
