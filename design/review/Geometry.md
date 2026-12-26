# TARE · Geometry review

**The 38 m Gannet now has two recessed slots in a single graphite wedge.** The earlier pale hull with three circular bells has been retired at all three detail levels. In shot 18 the vehicle rolls past a camera which can see the full shoulder and the narrow cut under the upper lip. The [flight model](../models/needle.glb) and the close views in the [atlas](../../studio/Atlas.html) use the same 115,164 triangles.

**What failed in the first cut?** In shot 47 the brightest part of the Pharos was a twelve-sided amber disc. In 06 a grazing reflection ran across long, rectangular deck plates and stopped at a single bevel. In 26 the five banks of heat exchangers read as a stack of slabs. More panel lines would have left all three clues intact.

Two details stand out in the [NASA station and docking photographs](../../research/Credits.md). Large surfaces can be quite plain. Their edges tell us how the parts connect. Light comes through the truss, lines turn into couplings and a dark opening sits several layers behind its outer rim. Those relationships guided the construction of the flight models.

## Where to look

| Shots | Changes visible in the close views |
|---|---|
| 06, 42 · Sounding | Supply and return lines step down the inside edges of the forks. Brackets hold them clear of open girders. A recessed ranging head sits on a braced mast on each side. The six moving heads turn above fixed bearing races. The short pair stays fixed. |
| 08, 28 · Compact | Slats cross the red emitters. Fasteners, braces and bent copper lines travel with their respective rotating wheels. The outer bearing stays on the hull. |
| 14, 35 · Districts | Clamps interrupt the amber runs on each pressure sector. Rows of recessed dark panes and a few warm lights give the eye a smaller unit to count. |
| 16, 18 · Gannet | The [ceramic spine](../../src/gannet.inl) encloses the timing line. The thin lateral folds carry the thermal returns. Each drive slot has guide strips behind its lip and a collector 786 mm behind the active plane. The hinges are modeled in one position. |
| 26 · Weir | The [five banks per shoulder](../../src/escort.inl) have paired headers and recessed joints. The plug at the side receives the return. A hot bar has a clear emitting surface. Only the damaged side flares. |
| 39 · Sounding | The larger engine rims have 64 segments. Each central hub has 32, up from 12. Vane roots and a second throat ring separate the bright bands between ignition pulses. |
| 47 · Pharos | A 128-segment guard surrounds the forward repeater. Seven inner supports cross behind the amber sectors. The paired side lamps sit inside their own protective hoods. |

## The Gannet close-up

The [measured openings](../engineering/drive/mounts.csv) occupy 6.25 × 1.74 m each. Their centres sit 7.25 m apart, 2.34 m forward of the aft edge. The projected exits are clear from the test plane 10 mm aft of the active surfaces through the rest of the hull. This verifies a path parallel to the axis. It does not imply a free cone at every angle. The fictional drive couples through 21.75 m² of opening. Only **2.87 m²** of that plane carries emissive material in the fine mesh.

Look closely at the orange mark beside K7. A previous version of that small rectangle hovered 58.8–72.3 mm above the wing. On each side the new orange strip, its dark edges and the K7 stencil project onto one support triangle. The cross falls on its own triangle farther forward. Every one of [80 distinct corners](flight/Gannet.csv) sits within 0.001 mm of the intended 1 mm separation at both medium and high detail. This is an offset to avoid coincident triangles. At coarse detail the markings disappear.

The [pursuit retest](NeutralCut.md#pursuit-camera-retest) records framing and the earlier occluded lip. For static inspection, use Gannet 09, Slot 10, Spine 11, Hinge 12, Point 50 and Keel 51. The [photometry check](Photometry.md#how-much-should-the-lamps-illuminate) separates reflected highlights, visible rail emission and the unlit area of the drive.

## Edges and reflections

For a circle viewed head-on, the largest inward error of an inscribed polygon is `radius × (1 − cos(π / sides))`. At a projected radius of 54 pixels, the error falls from 1.84 pixels with 12 sides to 0.12 pixels with 48. This example isolates the outline. Smoothing the shading alone leaves that error unchanged.

In the earlier shipyard pass the [mesh builder](../../src/build.hpp) saved the original hull sections while [laying out the armour](../../src/skin.hpp). On large sections it cut back both edges of each 45° chamfer. The resulting sections had 24 points, including narrow coplanar strips to keep the curved reflection out of the broad centre panel. Selected ends gained a rounded return. Small covers gained sloping sides within their original triangle count. The replacement Gannet builds its spine, wing surfaces, lips and guides directly. The [finish](../../src/finish.inl) is evaluated in local three-dimensional coordinates, so a change in the dominant surface axis need not produce a paint seam.

Closed hoops share the vertices at the seam. An open arc retains two end faces. The [shading normals](../../src/normals.hpp) blend neighbouring faces within roughly 35°, weighted by the angle at each corner. Ray intersections and shadow offsets still use the actual surfaces.

I checked a 120 × 20 × 40 test block, a 48-segment hoop and a capped half hoop. All three had paired edges with opposing winding. The block's 168 triangle corners on the broad centre panels and end caps retained their geometric normals. On the complete hoop the largest difference between a smoothed wall normal and the radial unit vector was under 0.00000054 in vector length. The planar ends stayed flat.

## Current geometry budget

One copy of each principal model at highest detail on the [M34 flight build](Qualification.md). Instances share geometry. The [flight cache audit](flight/Meshes.csv) compares the triangle, part and moving-joint counts with the [glTF manifest](../models/Manifest.csv). Export can split vertices at optical seams, so vertex counts need not agree. Sounding gained 138,441 triangles since M30, including two new aft directors on the original pivots.

| Flight mesh | Key | Triangles | Parts | Moving |
|---|---|---:|---:|---:|
| Sounding | sound | 1,625,831 | 7 | 6 |
| Weir | tender | 321,264 | 2 | 1 |
| Shoal | picket | 86,128 | 3 | 2 |
| Gannet | needle | 115,164 | 1 | 0 |
| Pharos | pod | 95,636 | 1 | 0 |
| Cradle | ark | 94,696 | 4 | 3 |
| Assize | judge | 342,338 | 5 | 4 |
| Writ | writ | 175,060 | 3 | 2 |
| Harrow | thorn | 170,714 | 3 | 2 |
| Vane | razor | 28,752 | 1 | 0 |
| The Weighhouse | gate | 459,592 | 3 | 2 |
| Ice cradle | dock | 428,196 | 1 | 0 |
| **Twelve principal models** | | **3,943,371** | **34** | **22** |

Across all 28 models and props, the coarse, medium and fine tiers contain 187,288, 678,945 and 4,458,631 triangles respectively. The flight Gannet occupies 2.58% of the fine total. It has 1,232 and 5,024 triangles in the other two tiers. The [audit](flight/mesh.py) verifies finite positions, valid indices and materials and the registered dimensions of all eleven hulls in each tier.

**One principal mesh still has a collapsed face.** The high-detail Assize has one such black triangle on the fixed part, index 202168 counting from zero. Two vertices coincide at (737.142, 1,327.151, 161.000) m after fitting. It covers no projected area. The other eleven principal assets have none. The four natural-body meshes retain collapsed triangles at their poles. This test does not establish that every component is closed, attached or pressure-tight.

## Original geometry budget

The following measurements record the earlier bevel and fitting pass. They predate the redesigned hulls.

| Mesh key | Previous triangles | Revised triangles | Change | Parts | Moving |
|---|---:|---:|---:|---:|---:|
| sound | 719,012 | 791,804 | 10.1% | 7 | 6 |
| tender | 144,140 | 168,888 | 17.2% | 2 | 1 |
| picket | 102,190 | 107,414 | 5.1% | 1 | 0 |
| needle | 8,882 | 36,642 | 312.5% | 1 | 0 |
| pod | 28,148 | 33,558 | 19.2% | 1 | 0 |
| ark | 289,514 | 324,986 | 12.3% | 4 | 3 |
| judge | 576,366 | 609,224 | 5.7% | 5 | 4 |
| writ | 284,064 | 322,492 | 13.5% | 3 | 2 |
| thorn | 293,810 | 332,174 | 13.1% | 3 | 2 |
| razor | 7,968 | 9,288 | 16.6% | 1 | 0 |
| gate | 438,856 | 459,592 | 4.7% | 3 | 2 |
| dock | 375,384 | 428,196 | 14.1% | 1 | 0 |
| **Twelve principal models** | **3,268,334** | **3,624,258** | **10.9%** | **32** | **20** |

Across all 28 classes, including props, the high tier grew from 3,777,770 to 4,133,694 triangles (+9.42%). The lower tiers retained their totals of 155,512 and 616,352. These are geometry counts. Frame cost also depends on visibility, lighting and sampling.

Shot 18 then put a single bell across much of the frame height. The Gannet accounted for 0.89% of the revised high-tier total. Both lower tiers retained their earlier geometry during that pass.

## Earlier model checks

All 84 model and detail combinations retained their fitted scale, origin, minimum and maximum coordinates on each axis, part order, pivots, axes, drive types and speeds. The 3,091,581 vertices were finite. Triangle indices and finish assignments were valid. The twelve principal models had no zero-area triangles. Four natural-body meshes (`rock`, `hail`, `shepherd`, `visitor`) retained their previous zero-area faces at the poles.

I tested triangle contact on the old high-detail Gannet. Its 36,642 triangles formed one connected assembly when shared vertices and intersecting faces both count as joints. I also compared the centres and radii measured from the [drive recesses](../../src/nozzles.inl) with the design coordinates on all three tiers. Across 267 bells the largest differences were 0.481 mm in centre position and 0.052 mm in radius.

## Flight model checks

The flight survey counts **264 openings** across the three tiers. Each tier has 86 ellipses and two Gannet rectangles. The earlier 267-bell figure belongs to the retired design.

- [Doors](Doors.csv) measured a minimum clearance of 1.210 m across 48 leaf sweeps sampled at 1 m intervals.
- [Paths](Paths.csv) showed no carrier intersections along the centre and eight box corners of the 24 Assembly leaders, 64 Compact leaders and 16 lighters. These probes cover the first 0.4 seconds for drones and 2 seconds for lighters.
- [Standoff](flight/Standoff.csv) gives a minimum sampled Pharos vertex clearance of **2.95 m**, or 2.30 m on the inboard face grid. The [first correction](Standoff.csv) gave 4.13 and 2.39 m respectively. The newer lighter has less clearance. The [moving envelope test](../engineering/README.md#why-the-lighters-need-assistance) supplies a separate 1.52 m lower bound through the first two seconds.
- The same reverse rays found no backing in any of the 24 new Gannet channels within 490 m inward of a sample. The former 61.18 m vertex and 60.55 m grid figures were distances to the old hull. **A clear axial ray cannot establish lateral clearance.** The [feed calculation](../../research/constraints/Feed.md#why-the-sweep-clears) leaves 4.80 m along the blue taper and only 0.414 m between adjacent loaded columns. The [M30 clipping table](../engineering/clearances.csv) and the [M34 repeat](flight/Qualification.csv) find no obstruction of the protected channels across the three detail levels.
- [Lens](flight/Lens.csv) kept the lead Gannet’s centre clear in all 120 frames of shot 16. It occupied 8.75–9.99% of the 160 × 67 ray grid. The M34 repeat added a single carrier hit in each of local frames 8, 9, 10 and 13, counting from zero. All Gannet hit counts held. The [earlier mesh](Lens.csv) occupied 11.46–12.56%.
- [Cast](flight/Sightlines.csv) found no overlaps in 751,232 primary and 60,480 lighter comparisons in shots 01 through 47 at the sampled times.

The [test procedure](README.md) samples particular surfaces, times and sightlines. It cannot rule out every contact between samples. The earlier stills used common lighting to isolate shape changes. Moving highlights, shutter blur and final exposure require the rendered sequence.
