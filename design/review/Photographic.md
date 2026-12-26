# TARE · Photographic review

**Change the direction of the key light first.** At the midpoint of 04, just 1.0% of the visible transport surfaces receive sunlight. On the Assize hulls in 08 the figure is 0.2%. The viewer is reading a few large lamps against broad, almost uniformly shaded surfaces. The deck shadows in 06 show what is possible with this geometry.

This review covers the B12 scene and meshes before the geometry revision. The 72-frame studies are from B7. The [current frames](../screen/) replace the retired lighting studies. The flat camera study preserves the blocking. References to line numbers describe the version tested.

## Same scene, two sun positions

![Eight matched pairs of shots comparing the original lighting with a higher sun](Sunlight.jpg)

I rendered each pair from the same frozen scene at its midpoint. Only the sun direction changes. Each panel is 420 × 176 with two spatial samples and the same grade. Use these small renders to judge light placement. Fine edges, lens scatter, mesh detail and distant lights differ from the full-size production pass.

I favor the higher sun. It reveals the gate's mass in 01 and 02, the three pressure sections in 04 and 14, the starboard wall in 06 and the fighter in 16. It also exposes three problems. The nose in 03 loses its glint. The moon in 08 draws attention away from the red iris. In 16, flat white panels span much of the newly visible side. Adjust the angle of approach in 03, reduce the moon's competing brightness and give the fighter real physical breaks around the wing roots.

## Where the key light goes

For 2,656 [camera samples](../Blockout.csv) spaced three frames apart throughout shots 01–45, I measured the angle between camera forward and the direction to the sun. The median is 39.1°. In 63.8% of the samples the lens points within 45° of the sun. Those views see the back of the illuminated hardware. A few silhouettes are useful. The repetition across the cut hides the differences between the ships.

I traced the nearest surface on one ray per 4 × 4 pixels, with the 1,920 × 804 production camera and mesh detail. At each shot's middle frame, the table measures the share of visible samples on each class facing the sun with an unobstructed path to it. I used the shader's geometric normals, bias and 570 km shadow rays. These are geometric tests before irradiance, lensing, effects, motion blur and grading. Shot 46 has its own sky.

| Shot and surface | Samples | Existing sun | Mirrored sun | Higher sun |
|---|---:|---:|---:|---:|
| 49 tow cage | 11,945 | 6.0% | 21.2% | 45.7% |
| 01 ice cradle | 21,957 | 1.1% | 21.2% | 30.7% |
| 02 gate body | 3,867 | 1.1% | 47.2% | 50.6% |
| 03 transports | 1,817 | 17.3% | 0.2% | 2.5% |
| 04 transports | 4,580 | 1.0% | 10.0% | 24.5% |
| 06 carrier | 48,380 | 30.6% | 59.2% | 73.8% |
| 08 Assize hulls | 16,899 | 0.2% | 10.1% | 12.3% |
| 11 picket | 14,860 | 9.6% | 9.2% | 20.3% |
| 14 transports | 50,416 | 3.0% | 9.6% | 23.9% |
| 16 fighters | 15,456 | 2.4% | 72.1% | 72.6% |
| 17 carrier | 4,405 | 15.8% | 32.1% | 42.7% |
| 26 tenders | 43,605 | 25.5% | 28.4% | 56.9% |
| 28 Assize hulls | 38,025 | <0.1% | 12.8% | 9.8% |
| 41 carrier | 10,050 | 0.1% | 0.6% | 0.4% |
| 45 transports | 1,755 | 2.4% | 39.1% | 37.9% |

The mechanism is especially clear on 08. Of the visible samples, 95.6% face away from the sun and 4.2% face it but lie in shadow. Erasing all cast shadows could recover only those 4.2 points. Keeping crisp hardware shadows and changing the incidence can reveal far more.

The existing direction is proportional to (0.685, 0.39, −0.741). Reflecting it across the plane containing the planet center and pole yields (−0.58670, 0.60616, −0.53699). This preserves phase and ring incidence while moving the illuminated limb.

The **higher sun** uses normalized (−0.38, 0.90, −0.18). It moves the planet's terminator across the visible disk in 02. A frontal trial with normalized (0.22, 0.55, 0.80) lit 93.1% of the picket in 11 and 98.5% of the tender in 26. That leaves little room for shadow shape and puts the planet near full phase. Keep the direction consistent between [the stage](../../src/production.inl#L61) and [sky](../../src/heavens.inl). In 41, where even the higher sun misses the carrier, the nearby well or shield can supply a local highlight.

## What survives at viewing size

01 calls for sunlight on an empty berth. The brightest features are orange edges and a circular target. In the wide view in 02 the blue engines stand out more than the ships. The three matching transports in 04 look like batteries. In 08 only two red squares, a circle and a moon register. The white ball behind a gray extrusion in 11 draws attention away from the actual cut.

06 has the most convincing hardware. The mast and turret cast shadows that tell us how high they stand above the deck. A long solar reflection makes the deck look metallic. Keep these cues when opening up the starboard wall.

The flat camera study uses a [limited materials palette](../../src/movie.cpp#L150) and a disk for the planet. It omits production shading. Repeated silhouettes, uniform gaps and uninterrupted edges survive into the shaded images.

## What the photographs show

* In the [NASA station photograph](https://www.nasa.gov/wp-content/uploads/2020/11/iss-7.jpg) the viewer can distinguish metal trusses, different solar-cell surfaces and nearly white radiators from a distance. The two pairs of arrays have different brightness despite sharing a construction. Their edges and the framed gaps within them remain readable. Most of the backdrop is quiet.
* In [ISS067-E-362302](https://www.nasa.gov/wp-content/uploads/2023/03/iss067e362302.jpg), the foreground is largely in shadow. Look at the red-brown insulation above the port, the very thin white glint on its strut and the reflected blue in the collar. Black gaps separate parts. The skin of the dark pressure vessel has long folds related to the tension around its endcaps. These are three distinct spatial patterns of reflection on neighboring objects.
* In the [Cassini image of Saturn](https://assets.science.nasa.gov/content/dam/science/psd/solar/2023/09/i/IMG002314.jpg), the bright arcs stop at the opaque disk. A thin rim, a broad dim band of light reflected from the rings and their shadows describe the curvature. The black area above them occupies most of the planet. It is useful for judging edge width and occlusion. Its solar phase, processing and exposure differ from this fictional orbit.

The local files and full credits are in [Reference media](../../research/Credits.md). These references use different exposures. Their pixel values cannot calibrate the fictional irradiance or camera response.

## What is measurable on screen

The display measurements use the middle frame of each 960 × 402 six-sample B12 survey, before JPEG compression, and the original NASA JPEGs. Values are Rec. 709 weighted **display codes** on a 0–255 scale. I used the pixels' stored values without inverting their tone curves. Coordinates give the top-left and excluded bottom-right corners.

| Region | Coordinates | P05 | Median | P95 | P99 |
|---|---|---:|---:|---:|---:|
| NASA docking, dark folded insulation | 404,924 to 487,1042 | 1.5 | 18.8 | 62.3 | 190.0 |
| NASA station, central truss | 2390,2090 to 3620,2240 | 73.9 | 201.6 | 245.9 | 247.5 |
| 06 shaded wall | 471,170 to 589,196 | 29.8 | 38.1 | 49.9 | 60.1 |
| 08 shaded hull | 548,66 to 621,124 | 17.4 | 33.1 | 47.7 | 58.0 |
| 08 red square | 465,151 to 479,166 | 210.0 | 213.4 | 215.0 | 215.8 |
| 04 blank sky | 748,47 to 946,257 | 12.1 | 16.9 | 22.0 | 24.9 |
| NASA docking, blank sky | 625,330 to 966,402 | 0.1 | 1.0 | 1.0 | 3.0 |

In the 08 square all 210 sampled pixels have at least one channel at 250 or above. In the wider iris region (471,145 to 570,254), 15.3% do. The sources have little inner gradation. The real vessel's dark insulation includes both sharp glints and black creases within the same patch of shadow.

I decoded both three-second, 1,920 × 804 studies at 24 fps with FFmpeg. Across all 72 frames of 04, a 534 × 272 box at (830,514) around the lower transport has 2,940–3,185 warm pixels between the fifth and ninety-fifth percentiles (R > 161 and R − B > 60). The bright hoop pattern persists as the hull turns. The same dark side dominates all six views sampled at half-second intervals.

In the retired 02 study, mean display luma in a 10 × 10 patch at (559,378) drops from 52.6 to 22.7 between frames 34 and 35. This supports the earlier [escort finding](Renderer.md). It does not test the replacement render. The retired still from 26 has a hard rectangle around the flare. A fresh B12 render at frame 103, width 760, four samples and 145° shutter shows a continuous halo. Retire the old still from quality approval.

## Changes in the scene, in priority order

1. **Expose a face to the sun.** Choose one direction for the orbit. Move the camera or rotate the hull where an important plane still faces away. Keep the [hard shadows](../../src/shading.inl#L151) on ribs and decks. The sky's solar disk has angular radius about 0.0034 radians. At normal incidence a blocker 100 m from a receiver would cast a penumbra roughly 0.68 m wide. Where this exceeds a pixel, sample the disk over the existing exposures. Contact edges stay sharp.
2. **Separate reflected light from ambient fill.** The [ambient path](../../src/shading.inl#L159) adds at least 24.4% of the planet's bounce color even on faces pointing away from it. A blocked sample keeps 60% of the ambient response. The short reflection tests the next normal against the sun without checking its shadow. [Shots 07–12](../../src/direction.inl#L23) raise the fill by 82%. At 2.49 planetary radii the planet subtends a 23.68° angular radius. The disk falls completely below a local surface horizon when the normal points more than 113.68° from its center. Cache low-resolution irradiance from the lit planet and rings, weighted by orientation and visibility. Reuse the short secondary ray to estimate light reflected from nearby, directly illuminated metal with a shadow check. Check consecutive frames for grain in the recesses.
3. **Let lights illuminate hardware.** Retain the continuous amber bands in the [fleet register](../ships.psv), partly occluded by clamps and hatches. On 08 and 28, recess a smaller hot center behind the vanes. [Glowing mesh surfaces](../../src/shading.inl#L77) can contribute to the camera without lighting the parts around them. Approximate large sources with a few occluded lights fixed to the moving assembly. Localize the [temperature term](../../src/shading.inl#L209) to individual bays. In 26 let one set of fins become visibly hotter than its neighbors before rupture.
4. **Fit engine light to the bells.** In [lightdrive](../../src/production.inl#L220), even a half-frame fighter gets a bright round point. Its scale is 0.91 × 0.137 × hull length, or 4.74 m on a 38 m Gannet. The fitted central nozzle has radii 2.56 and 1.46 m. Two other nozzles sit outboard. Use their fitted transforms and recessed throats separated by cool metal. Keep the expanding plume faint. Crossfade integrated flux between the [distant proxy](../../src/blocking.inl#L273) and full model. Both can contribute between 2.55 and 5.26 px of projected ship length.
5. **Make material changes visible at shot distance.** The [material table](../../src/core.hpp#L101) clusters metallic values in the middle. The [BRDF](../../src/shading.inl#L48) retains one third of diffuse reflection at full metal. Separate diffuse ceramic and paint, angle-dependent metallic reflections and tension folds in insulation. [Face normals](../../src/trace.hpp) expose facets on turned walls. Smooth those walls, preserve hard lips and increase radial segments on near silhouettes. At 150 px projected radius, the maximum chord error is 0.18 px at 64 segments and 2.88 px at 16.
6. **Show the effect of an impact on its surroundings.** The [shield](../../src/plasma.inl#L12) adds blue light to camera rays over the entire cylinder in 14. Concentrate that energy in a traveling front with a dark wake. Carry its hue onto nearby metal. In 11 and 26 silhouette ejecta against the hot core. Let it recede quickly enough to show torn edges and shadows.

## Lens and display pass

The [seven bloom weights](../../src/develop.inl#L60) sum to 0.423 before the brightness gate, glow multiplier and streak. Reduce the three widest contributions first. Reserve streaks for a few intense flares. Preserve a dark joint beside a bright plate.

The same glow control affects emission and scatter. The current no-post path still applies a display curve and changes saturation. Compare identical linear frames with bloom off, a narrow core, then wider scatter. Hold exposure, saturation, vignette and transfer fixed. Test at 1,920 × 804 because each blur level occupies more of a small preview.

Lower [stellar radiance](../../src/heavens.inl#L75) for bright exterior shots. Keep faint navigational stars in the darkest views. Preserve the planet's narrow rim, ring shadows and occlusions. Check narrow highlights through a roll. A gradual transition between texture mip levels and a grazing-incidence footprint should help control shimmer.

## Acceptance test

In a reduced, desaturated still of 04, the pressure hulls and escorts should remain distinguishable with the light strips off. In 08 a viewer should be able to tell which two surfaces rotate and which structure surrounds them. In 16 the housing should interrupt the luminous exhaust, and the eye should find the lead fighter before counting the swarm. In 26 the direction of heat transfer should be clear before the explosion. Across all four, compare the same framing with emission, reflected light and bloom individually toggled. The strong 06 shadow should remain convincing throughout.
