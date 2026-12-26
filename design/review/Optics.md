# TARE · Neutral camera review

*Historical camera evidence from B13–B17. The three bright rings, the 101° pursuit shutter and the Gannet details described here belong to those tests. The [current craft](Geometry.md) flies with two recessed slots. The [later camera review](NeutralCut.md) covers the replacement silhouette and pursuit framing. See the [new line of sight](flight/Lens.csv) for a geometric retest across shot 16.*

**The new light holds up. The B17 retest clears the breakup in 26.** The most important photographic detail in the new deck and engine shots is the small shadow between a fitting and its support. In B16 the Weir lost those fittings in one frame. They are now visible through the flash.

This review records the B13 midpoint survey of all 50 picture shots, the revised B14 and B15 angles, eight B16 probes and the four B16 motion samples. The neutral plates use camera exposure and the monitor response in [develop.inl](../../src/develop.inl). The raw PFM measurements precede both. No display grade, additional bloom, grain or simulated lens defects were applied for this review.

## B17 retest

**26, frames 96–102 at 720 × 302, 135° shutter.** The bow patch now moves from 58.90 to 61.17 at frames 98–99. It keeps 2,016 pixels above luma 15 at frame 99, up from 604 in the earlier decoded clip. The extra belt has gone. The near pipes persist and the radiator stays hot while the sections open over the next three frames.

**Seven neutral stills at 960 × 402.** The narrower beam in 24 falls from about 52 to 18 bright rows at the same relative position, normalised to the original 338-row height. The small lit bell in 39 falls from 49.2% to 20.3% near-white samples under the same mask, with the unlit centre still at zero. The 47 repeater now has visible cells. The 14 shield remains bright as the amber ribs recede. The silhouettes in 04, red grille in 08 and pale hulls in 46 still read. These comparisons include a change in sample resolution. Only 26 had consecutive frames in this retest.

## The original B16 break in 26

In the 720 × 302 motion sample, compare frames 18 and 19 counting from zero. The rupture occurs around local shot frame 99. Look well to the right of the white flash. A dark transverse belt appears over the pale bow, the spanning pipes over the near heat exchangers disappear and the hot faces drop from yellow to orange together. Across a fixed patch at x 570–618, y 174–215, mean displayed luma changes from **57.95 to 15.05**. For the previous five frames it had changed by less than one code per frame. At the same instant the mean over the whole image rises from 85.8 to 92.2.

Three changes coincide in the test build.

- [Fracture geometry](../../src/fracture.hpp) fills the break with hardware sized from the ship's full bounding box. Intersecting the loaded high-detail Weir triangles with the forward cut at x = 0.283 × 2.84 km gives a vertical range of −141 to +60 m and a transverse range of ±185 m. The box generator can reach +141 m and ±254 m. A conservative starting fit for this cut alone centres the interior at y = −40 m with generator parameters hh = 110 m and ww = 170 m. Including the half-sizes of the generated modules gives about ±55 m and ±87 m around that centre. Check the taper in the actual view.
- [Scene assembly](../../src/production.inl) caps split hulls at detail level 1. The intact Weir mesh contains 168,888 triangles at level 2 and 20,412 at level 1. Its header pipes and journals come from the level 2 fittings. Preserve the same exterior detail through the cut. The [trace setup](../../src/trace.hpp) also skips smoothed corners for split parts. The clipping stage duplicates vertices, so turning on the normal builder alone would miss their original adjacency.
- [Breakup](../../src/effects.inl) resets the temperature control to 1.09. The [incoming Weir](../../src/direction.inl) is at 1.52. Carry the incoming value into the decay for this ship and preserve the hot side of the circuit. The [temperature response](../../src/radiometry.inl) is steep enough for an instant change to stand out in daylight.

The flash itself can be white. At peak, 14,085 of 217,440 pixels have all channels at least 245. The useful retest is whether the bow plate and near manifold remain recognisable while the core is white. A second check after the flash should reveal newly exposed machinery between the pieces.

## What the light reveals

The [station](https://www.nasa.gov/wp-content/uploads/2020/11/iss-7.jpg) and [docking](https://www.nasa.gov/wp-content/uploads/2023/03/iss067e362302.jpg) photographs show how much material identity survives in deep shadow. A few sunlit creases can carry a whole surface. The new 06 and 08 have that variation. In 04 more than half of the lower drum crop is within three display codes of black. Its edge catches and the lit upper hull retain the cylindrical form. Raising the whole black level would wash out the narrow gaps in 06 while doing little to separate the ships in 04.

| Patch | x, y, width, height | P05 | Median | P95 | P99 |
|---|---|---:|---:|---:|---:|
| NASA docking, folded insulation | 404, 924, 83, 118 | 1.5 | 18.8 | 62.3 | 190.0 |
| NASA station, truss | 2390, 2090, 1230, 150 | 73.9 | 201.6 | 245.9 | 247.5 |
| 04 f120, nearest drum roof | 605, 389, 102, 18 | 13.4 | 106.4 | 189.4 | 209.7 |
| 04 f120, same drum below | 605, 419, 102, 22 | 0.0 | 2.8 | 100.8 | 128.3 |
| 06 f96, wiring and clamps | 265, 248, 168, 109 | 0.0 | 33.1 | 95.1 | 160.5 |
| 08 f96, barrel | 433, 207, 89, 81 | 15.1 | 43.1 | 79.4 | 90.6 |
| 18 f72, vent | 421, 257, 160, 40 | 0.0 | 51.2 | 172.4 | 184.7 |
| 47 f108, underside | 615, 318, 86, 45 | 12.1 | 23.2 | 75.2 | 121.3 |

The numbers are percentiles of 0.2126 R′ + 0.7152 G′ + 0.0722 B′ on stored 8-bit channels. The coordinates start at the top left of the original NASA files and the 1200 × 502 neutral plates. They measure visible contrast across patches, including seams and lamps. The photographs have different lighting, exposures and processing. The [photometry study](../physics/Photometry.md) gives the physical light budget.

**Keep the revised angles.** In 05 the carrier's long top plane crosses the world behind it. In 08 the gate separates the front iris from the far arm. The red grille at x 677–695, y 212–243 retains dark divisions and has zero pixels with a channel at 250 or above. In 11 the planet makes the fracture silhouettes legible. The late reveal in 03 works better once the rings pass behind the transport. In 46 the pale districts remain readable as they clear the gate. Preserve the silhouettes in 38 and 41 as pauses between brighter events.

The separate Gannet study for 16 is useful beside the rear view in 18. In profile, a bright seam runs above the two dark vents and breaks where the shoulder steps down. The short pipe on top and the orange clamp tie this unfamiliar silhouette to the engine close-up. Keep some plain metal between these fittings so the change in curvature has room to read.

## Consecutive frames

The four neutral clips each contain 24 frames at 24 fps. I decoded every frame with FFmpeg, inspected contact strips and measured fixed patches in the decoded RGB. Compression, ship motion and changes in the background all affect these values.

- **04** — The right escort remains visible throughout. The standard deviation of integrated luma in the box x 515–614, y 177–217 is 1.45% of its mean. The two smaller ships in the gap retain at least eight and nine pixels at luma 190 or above each frame. Keep the restrained exhaust.
- **08** — The dark barrel holds together as the iris moves. Mean luma at x 251–296, y 134–163 varies gradually from about 45 to 41. The two red panels stay divided into slats.
- **18** — The three rings look dim at f72 in isolation. The pulse just afterwards explains them. In the plume at x 95–139, y 219–291 the mean blue-minus-red code rises from 18 to 33. The supporting struts stay visible and the wing stays steady while the planet rolls. The diagonal white formations crossing the planet persist across frames. The visible sampling defects are fine combs along the crossing background hull and stair steps in the blue tracer. Test those at the intended 101° shutter before increasing the budget.
- **26** — The radiator faces and intervening bars stay distinct up to the fracture. Use the distant nose as the continuity check during the flash.

At four samples, the tested [camera sampler](../../src/movie.cpp) sets the vertical subpixel coordinate equal to normalized shutter time. A thin edge moving down one pixel over the exposure can fall at the same relative height on every sample. A low-cost trial is to swap only the middle two spatial positions, leaving the time sequence and adaptive endpoint pair intact. This breaks the exact correlation. Faster motion still needs more time samples. Check the same wing and crossing hull again before adopting the change.

## Emitter and lens decisions

| Shot | Evidence and recommendation |
|---|---|
| 14 | The pale shield impact retains detail. Just 0.1% of pixels in the central 484 × 163 impact patch reach 250 in any channel. Leave room for the reflected wave. The amber strips read most convincingly where a physical brace interrupts them. |
| 23–24 | On the earlier 808 × 338 midpoint of 24, the gold beam covers about 52 rows above luma 140 near x 600. It hides the second ship. Try reducing the radius of the near link or its broad outer strand in [clockRaid](../../src/blocking.inl) and [seam](../../src/effects.inl). Verify the passing debris still eclipses the second flash. |
| 39 | In the small left bell at x 344–389, y 210–253, 49.2% of blue or white samples have all three channels at least 250. The cold centre bell has zero. The respective raw median luminances are 4.67 and 0.56 scene units. The filter here keeps B > 125 and B > 0.91 R on the neutral monitor. Preserve that ignition contrast. If scatter merges the spokes, reduce near-source scatter or soften the highlight shoulder before lowering the whole exposure. |
| 47 | The near bar on the Pharos is still a solid rectangle. At x 623–667, y 252–282 the amber pixels have identical median and P99 luma of 162.5. A thin cover rail or two retaining clips across the active area would help. Preserve the pair's blink timing. The dark underside and sunlit nose already separate the ship from the clouds. |

These are decisions for the preflight versions. The short clips establish local continuity only. Final shutter angles, later mesh changes, full-length cuts, highlight scatter and the delivery encode require a fresh viewing.
