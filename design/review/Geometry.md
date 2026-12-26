# TARE · Geometry review

**The giveaway was the light on the edges.** In shot 47 the brightest part of the Pharos was a twelve-sided amber disc. In 06 a grazing reflection ran across long, rectangular deck plates and stopped at a single bevel. In 26 the five banks of heat exchangers read as a stack of slabs. More panel lines would have left all three clues intact.

Two details stand out in the [NASA station and docking photographs](../../research/Credits.md). Large surfaces can be quite plain. Their edges tell us how the parts connect. Light comes through the truss, lines turn into couplings and a dark opening sits several layers behind its outer rim. Those relationships guided this pass.

## Where to look

| Shots | Changes visible in the close views |
|---|---|
| 06, 42 · Sounding | Supply and return lines step down the inside edges of the forks. Brackets hold them clear of open girders. A recessed ranging head sits on a braced mast on each side. Each projector turns above a fixed bearing race. |
| 08, 28 · Compact | Slats cross the red emitters. Fasteners, braces and bent copper lines travel with their respective rotating wheels. The outer bearing stays on the hull. |
| 14, 35 · Districts | Clamps interrupt the amber runs on each pressure sector. Rows of recessed dark panes and a few warm lights give the eye a smaller unit to count. |
| 16, 18 · Gannet | Each [engine bell](../../src/gannet.inl) has a 56-segment rolled lip, curved cooling tiles and a recessed hub. Clamps support a feed and a narrower return line. A framed outlet, access hatch and protected marker follow the taper of each wing. |
| 26 · Weir | A common pipe joins the five banks on each shoulder. Short risers, journal ends and triangular supports give each bank a visible connection to the ship. |
| 39 · Sounding | The larger engine rims have 64 segments. Each central hub has 32, up from 12. Vane roots and a second throat ring separate the bright bands between ignition pulses. |
| 47 · Pharos | A 48-segment tapered shoulder meets a stepped retaining ring. Eight dividers cross an amber annulus around the recessed lens. The side repeaters retain their original timing. |

## Edges and reflections

For a circle viewed head-on, the largest inward error of an inscribed polygon is `radius × (1 − cos(π / sides))`. At a projected radius of 54 pixels, the error falls from 1.84 pixels with 12 sides to 0.12 pixels with 48. This example isolates the outline. Smoothing the shading alone leaves that error unchanged.

The [mesh builder](../../src/build.hpp) saves the original hull sections while [laying out the armour](../../src/skin.hpp). On large, close-view sections it then cuts back both edges of each 45° chamfer. Each new cross section has 24 points, including narrow, coplanar strips that keep the curved reflection out of the broad centre panel. Selected ends get a rounded return. Small covers get sloping sides within their original triangle count. The close Gannet view uses full bevels on the upper covers and folded fins on the aft louvers. The [fittings](../../src/fleet.hpp) go on last so that automatic plating leaves their optics and pipe runs clear.

Closed hoops share the vertices at the seam. An open arc retains two end faces. The [shading normals](../../src/normals.hpp) blend neighbouring faces within roughly 35°, weighted by the angle at each corner. Ray intersections and shadow offsets still use the actual surfaces.

I checked a 120 × 20 × 40 test block, a 48-segment hoop and a capped half hoop. All three had paired edges with opposing winding. The block's 168 triangle corners on the broad centre panels and end caps retained their geometric normals. On the complete hoop the largest difference between a smoothed wall normal and the radial unit vector was under 0.00000054 in vector length. The planar ends stayed flat.

## Geometry budget

Counts are for one copy of each highest-detail model. Repeated instances share the mesh.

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

Shot 18 puts the camera close enough for a single Gannet bell to fill much of the frame height. The high-detail version of this 38 m craft accounts for 0.89% of the revised high-tier total. The other two Gannet meshes are unchanged.

## Checks against the production layout

All 84 model and detail combinations retained their fitted scale, origin, minimum and maximum coordinates on each axis, part order, pivots, axes, drive types and speeds. The 3,091,581 vertices were finite. Triangle indices and finish assignments were valid. The twelve principal models had no zero-area triangles. Four natural-body meshes (`rock`, `hail`, `shepherd`, `visitor`) retained their previous zero-area faces at the poles.

I tested triangle contact on the high-detail Gannet. Its 36,642 triangles form one connected assembly when shared vertices and intersecting faces both count as joints. I also compared the centres and radii measured from the [drive recesses](../../src/nozzles.inl) with the design coordinates on all three tiers. Across 267 bells the largest differences were 0.481 mm in centre position and 0.052 mm in radius.

- [Doors](Doors.csv) measured at least 1.21 m of clearance across 48 leaf sweeps sampled at 1 m intervals.
- [Paths](Paths.csv) showed no carrier intersections along the centre and eight box corners of the 24 Assembly leaders, 64 Compact leaders and 16 lighters. These probes cover the first 0.4 seconds for drones and 2 seconds for lighters.
- [Standoff](Standoff.csv) gave minimum sampled vertex clearances of 61.18 m for the Gannets and 4.13 m for the Pharos craft. The corresponding box-face grids gave 60.55 m and 2.39 m.
- [Lens](Lens.csv) kept the lead Gannet's centre clear in all 120 frames of shot 16. It occupied 11.46–12.56% of the 160 × 67 ray grid.

The [test procedure](README.md) samples particular surfaces, times and sightlines. It cannot rule out every contact between samples. I also compared stills with the original lighting to isolate the shape changes. Moving highlights, shutter blur and the final exposure need to be judged in the rendered sequence.
