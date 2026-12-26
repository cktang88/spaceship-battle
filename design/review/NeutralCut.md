# Does the ungraded cut hold up?

**Keep the exposure in the opening wide. Re-stage the escort crossing and the close pursuit camera.** The early screen tests tell the right story about how big the machine is in 02. The geometry of the shot makes the escorts in 04 look attached to the civilian ships. The original pursuit camera crops the interceptor so severely that a better ship still reads as two large holes in front of a wall.

This review covers the first 72 frames each of shots **02** and **04** at 1920 × 804, 24 fps, developed to the neutral monitor before print grain, flare, grade or titles. I inspected all four time samples at frames 0, 23, 47 and 71 together, both opening frames at delivery size and the decoded luminance of all 144 frames. The two 3 s excerpts predate the change to the escort formation. I also inspected the six separate Gannet angles, the [silhouette study](../concepts/Gannet-Shear.png) and the 975-pixel-wide camera proofs of shots 15, 16, 17, 18 and 20. The proofs include the twin-slot conversion, before the pursuit camera moved. Bounds below use the corrected blocking. Changes to actual negative frames should be checked again after rendering.

## What photographs actually constrain

- Look at the [docking photograph](https://www.nasa.gov/wp-content/uploads/2023/03/iss067e362302.jpg). The right edge of the assembly catches a harsh key. The writing remains visible even on a deeply shaded round cover. Inside the recesses the return light dies off much faster. This is a useful check on which angles see the bright planet. A global lift to the black level would also lift the recesses.
- In the [2018 space station photograph](https://www.nasa.gov/wp-content/uploads/2020/11/iss-7.jpg), isolate the antennas against space. The thin curved lip of each dish, narrow stalk shadows and differing reflection directions separate them. In the Gannet the corresponding opportunities are the slit guard, thermal hinge, optical glazing and ceramic returns. An exposed antenna forest would be a poor way to represent those optical cues.
- [Cassini's Saturn](https://assets.science.nasa.gov/content/dam/science/psd/solar/2023/09/i/IMG002314.jpg) and [second eclipse view](https://assets.science.nasa.gov/dynamicimage/assets/science/psd/solar/2023/09/1/185_PIA17172.jpg) show a thin atmospheric limb, a luminous ring system with much broader faint components, and selective illumination across the night side. A backlit mosaic has different illumination and processing from these daylight views of Edda. The widths and ratios in the film have to come from its own atmosphere, star and camera.

The [reference archive](../../research/Credits.md) identifies the local copies and credits. [Physical units at the yard](../physics/Photometry.md) give the stellar illuminance, reflection from the planet and rings, shadow penumbra, and the limitations of the five-direction sky model.

## Early negative checks

The neutral samples are 8-bit 4:2:0 H.264 monitor encodes with BT.709 matrix and limited range. Their transfer metadata was unspecified. I measured the decoded Y′ plane directly with FFmpeg's `extractplanes=y` to preserve the nominal 16–235 video interval. Excursions on sharp compressed edges can exceed that range. The input negative retains separate 10-bit camera-log planes.

| Original sample | 02, approach | 04, three passenger cylinders |
|---|---:|---:|
| Mean fraction at or below code 20 | 74.2% | 87.8% |
| Mean pixels at or above code 219, of 1,543,680 | 521 | 489 |
| Largest count at or above code 235 | 64 | 128 |
| Mean number changing by more than 48 between adjacent frames | 3,153 | 1,931 |
| Largest count of those changes divided by the median | 1.12 | 1.12 |

A large background drives the first row. No shot-wide exposure jump appeared across either three-second sample. A single moving edge can still flicker. To isolate the useful targets I summed max(Y′ − 16, 0) over fixed crops. The variation is the standard deviation divided by the mean. The largest step is an absolute adjacent-frame difference divided by that same mean. Motion through the crop counts.

| Subject | x, y, width, height | Variation | Largest step |
|---|---|---:|---:|
| 02, Weighhouse | 1277, 80, 427, 504 | 2.93% | 0.81% |
| 04, starboard Weir | 1358, 460, 259, 104 | 0.58% | 1.89% |
| 04, upper Cradle, including its escort | 430, 79, 339, 112 | 2.28% | 1.10% |

### Shot 02

The distant fleet, the three amber cylinders, the disk on the right and the rack over the rings remain countable in one image. At HD the partial moon on the extreme right adds another large object just outside the route. At a smaller viewing size it becomes a crescent of gray against black. Leave it dim. Keep the outer rows of ships distinct and avoid a wide halo over the Weighhouse.

**Move the crossing rule to the upper left.** A candidate 640 × 155 field at (1185, 45) cuts into the upper rim of the Weighhouse and reaches code 241. Across the first 72 frames the 678 × 120 field at (82, 45) stays at or below code 40 with a 99th percentile of 19. The placement is reflected in the [print schedule](../Print.psv). Keep the lowest stroke and its shadow at or above y 145.

**Why stop at y 145?** I extended the crop check across the entire nine-second negative. I decoded camera log, applied the neutral monitor curve and recomputed full-range luma. In the last 72 frames an engine climbs into y 164 at frame 191, screen time 41.98 s. By frame 201 its pixels below the planned text reach code 199 and the first pixel above 60 is at y 162. The caption ends at 42.42 s. The smaller box leaves space for the engine and for slight changes of type size. Check the actual line breaks after typesetting.

### Shot 04

At frame 0 the engine of the lower escort in the diagonal appears to be an additional light on the middle cylinder. Its counterpart is tangent to the underside of the highest cylinder. By frame 47 the hulls cross over dark bands. The two ends of the escort line are hardest to perceive precisely when their relative size is meant to explain the load.

I projected the eight corners of each [envelope](../plans/fleet.csv) through all 240 recorded camera settings for the whole ten seconds. The two outer escort boxes overlap civilian boxes in 168 and 152 frames respectively. The rectangle screens for possible tangencies in the image. It cannot establish a collision in space. The first three seconds provide the visual evidence.

**Corrected line.** In [shot 04](../../src/direction.inl) the four Y positions relative to the convoy now follow 1.92 − 0.26 j km for j from 0 to 3. The old values were 0.243 + 0.73 j km. I kept the same axes, velocities, lens, apparent scale and X and Z separation. The smallest axis-aligned image clearance against the three transports and Weir is now 37.84 pixels or more over all 240 camera settings. I also checked the top and bottom margins. The four corrected boxes range from y 219 to 316 on the first frame. The upper and middle transport boxes end and begin at y 194 and 317 respectively, at different X positions. The new line occupies the intervening sky.

### The limb can look convincing and still be too broad

In 02 frame 0, row 245, the outer atmosphere falls from about Y′ 173 at the tangent to 83 at +600 km, 59 at +1,000 km and 36 at +1,800 km. Shot 04 at row 433 gives 174, 84, 60 and 37. I used each recorded lens to reconstruct unit rays **d** and measured tangent altitude as 60,000 km × (‖**d** × **C**‖ − 1) with **C** pointing to the planet center in planet radii. These values come from a display curve, so they cannot be read as linear radiance.

In that version the outside *radiance* terms had e-folding lengths 60,000 / (212, 104, 43) km, approximately 283, 577 and 1,395 km. Using Edda's [gravitational parameter](../engineering/results.csv) gives 17.1 m/s² at the reference level. For a hypothetical 2.3 g/mol hydrogen and helium mix, the isothermal scale height RT/(M g) is 44 km at 210 K and 100 km at 475 K. At small h/R the grazing column through an exponential atmosphere varies approximately as exp(−h/H) √(2πRH). The original outer blue glow needs a separate explanation. A camera halo belongs in the lens model and would affect other bright objects too.

The revised [sky](../../src/heavens.inl) uses roughly 44 and 100 km for the outer components. These are plausible conditional length scales, with assumed color, optical depth and temperature. These choices leave composition, temperature profile and multiple scattering uncertain. Check 02 against 04 after conform. One version of the planet should cross the cut.

## Can a 38 m machine look machined?

The [design study](../concepts/Gannet-Shear.png) has three useful cues. The rear opening sits beneath the thick return of a single housing, a narrow edge catches a star reflection as it turns, and broad shifts in the gloss reveal the extent of each protected face. Its theatrical reflected light is a visual target only where the camera, material and star can give that reflection.

I inspected two iterations of the [twin-slot hull](../../src/gannet.inl) from six directions. The first was 688 × 430 with two samples and the later camera bench was 830 × 490 with five samples. The latter covers 18 mm per pixel at the slot target and 13 mm per pixel at the hinge. The actual slit transit is much faster than a static inspection allows. Fine lines that survive a static probe may flicker in flight.

| View | What holds up | Remaining check |
|---|---|---|
| Whole hull, aft | A low graphite wedge with a separated cooling edge, one recessed housing and a structural center divider. The smooth back reads as one continuous shell. | Fine periodic catches on the fins create broad false waves at small scale. Check the moving side of the slot at intended resolution. |
| Drive mouth | The second model puts individual tongues behind the clear planes. The back goes dark between the guide rails even under a 5% cue. | Verify exposure during the actual pulse and at one detail change. A bright unbroken rectangle hides the depth of the machinery. |
| Spine | The broad roof now runs into both shoulders. Narrow protected windows keep a long sightline. | A floating cap over a raised central ridge would suggest an occupied canopy. Preserve the long shallow relief. |
| Wing fold | The optical cross locates a serviceable thermal coupon. The small roller sets are visible at the macro angle. | In the 830-wide probe the dark hinge line stops in a flat sheet near (353, 217). A recessed stop or protected bearing tongue should close this load path. |
| Point | The facets merge into a sacrificial cap. | At three-quarter view a lone bright band at the tip reads as a lamp. Keep it passive and show the shadow return. |
| Keel | The dark lower window and deep channel separate from the thermal returns. | With a black backdrop the keel needs a turning highlight to show its thickness. Add roughness variation only where the coating or polish changes. |

The pressure to add more detail is strongest on large, smooth patches. **An edge that changes reflection with angle is worth more than another row of labels.** In the first mesh, each call to `Build::face` allocated a new quartet of vertices. The [corner normal code](../../src/normals.hpp) connects faces by shared indices. Seven slices in a fillet could still give seven optical facets, with smoothing across each quad's diagonal alone. Weld the matching vertices *within* a curved strip, keep the intentional hard creases and preserve the two sides of a material break.

### Is the recess open?

[Measurements of the drive](../engineering/drive/README.md) give two independent rectangles 6.25 × 1.74 m, or 21.75 m² combined. At 90% working fraction the force-only peak of 81.376 MN requires 4.157 MN/m² under the fictional field model. This fixes where the cooled guides can sit. The [projection check](../engineering/drive/checks.txt) tests the clear area along the aft path. It places no requirement on visible brightness.

The first slot test at 5% drive returned median RGB (137, 185, 214) in a 93 × 45 patch at (263, 206). It looked like a flat blue display. In the second test a 93 × 50 interior patch at (253, 240) had median black, 95th percentile 13.7, while the lower fins at (270, 318), 138 × 18, ranged from 7.9 to 120.6 between the fifth and 95th percentiles with median 50. These values use 0.2126 R′ + 0.7152 G′ + 0.0722 B′ on the full-range RGB stills. The crops sample the same type of surface at different image sizes. The sparse rails restore the sense of depth at idle. They require separate testing at full power. Seventy-two cells over 6.25 m give a pitch of 86.8 mm. With a 7 mm luminous land at roughly 25 mm per pixel in the close camera, the land is under one-third of a pixel wide before foreshortening. Integrate its covered fraction when unresolved.

### Camera notes from the action proofs

**15, frame 84.** Individual departing machines emerge from the shadow of a real passage. The long pale covers are the weak point. Their large, evenly rounded upper shoulders suggest inflated cushions next to the angular guides. Local changes to the lower seating edge or to the compression line at a clamp would express wall thickness. Keep the broad facing intact.

**16, frame 60.** The glint along the long leading chine makes the side profile readable against black. At this scale the ranks farther out turn into a regular pattern of pale triangles. Inspect the rows at full width during a few consecutive frames for short streaks or a sudden size jump at a detail threshold. The degree of smear here depends on the shutter.

**17, frame 84.** The lower passenger cylinder is nearly tangent to the carrier stern. This briefly suggests it is coupled. The lateral departure on the previous shot has already established the separation. Preserve the edge contrast on both hulls. The pale transit lines in the upper third are conspicuous against black. Only emitting matter, field excitation or a path through illuminated debris should draw a visible stroke. A freely propagating unscattered beam viewed from the side would disappear.

**18, frame 72.** In the first 975-wide proof the wing at (478, 358), 74 × 24, has a fifth to 95th percentile range of 61–66. The central slab at (390, 231), 46 × 22, spans 59–62. The upper spine at (271, 167), 53 × 13, spans 75–105. A large fraction of the frame is gray at nearly constant value. Raising the entire exposure cannot recreate a missing turn of the surface. A bevel at the upper driving lip can. For the trial eye at (−38.5, 16, 25) m and lip at (−18.9, 1.15, 3) m, the local specular half-vector normalize(sun + view) sweeps from (−0.653, 0.758, −0.014) through (−0.538, 0.789, 0.299) to (−0.484, 0.655, 0.580). A broad face pointed straight up is far off this locus. A radius that includes those directions can flash without any emissive material.

**20, frame 60.** The silhouette holds at a much smaller size near the return gate. The rectangular recess and separately identifiable outer folds provide the class recognition. Extra external fittings would have almost no screen area here.

### Pursuit camera retest

The original close camera, using the 94,640-triangle revision, projected the farthest bottom edge to y ≈ 1,259 at the start of 18 on an 804-high image. The observer now begins 39.4 m behind, 16.4 m above and 25.2 m to the side of the center. It aims slightly aft and below center with a horizontal field of view of 58.6° falling to 57.41°. I projected all 322 extreme vertices of the fitted mesh at three clock phases per frame (0.08, 0.50, 0.92) over all 144 frames, using the camera bank before hand vibration. The closest approach to any border was 56 pixels.

| Frame | Horizontal extent | Vertical extent |
|---|---:|---:|
| 0 | 287–1,388 | 56–712 |
| 72 | 296–1,418 | 112–707 |
| 143 | 313–1,447 | 120–698 |

Framing passes the nominal projection test. It cannot certify the shadows, new bevels, contrast during a roll, temporal aliasing or debris crossing a sensitive part of the silhouette. Those need rendered frames. Keep the neutral monitor version beside the eventual print for that comparison.

### Can the camera actually see the new drive lip?

The third geometry pass introduced an upper return with continuous normals along the fillet. I tested four points per triangle on its 88 steel triangles, at each centroid and the three permutations of barycentric weights (0.90, 0.05, 0.05). From both pursuit endpoints, the old lid blocked every one of the 352 samples. Median distances to the first obstruction along the two sets of camera rays were 41.5 and 41.7 mm. No change to the material could bring that detail into view.

Moving the return 65 mm aft and 158 mm up left its aft extremity at −18.997 m. Repeating the test on the fourth fitted mesh showed **344 of 352 samples clear at each endpoint**. In the new vent still at 1,032 pixels wide, a narrow, continuous light catch now turns into a dark underside above the slots. The orange calibration strip near (1,002, 319) still casts a deep displaced shadow. If that is a printed mark, project its color directly onto the coating. If it is a raised part, show where its support meets the face.

A second test on the fourth mesh confirmed the gap. Casting inward along the orange strip normal from the four corners hit the wing at 58.8–72.3 mm. The code offsets by 5 mm from a plane through three corner points, but the two rendered triangles share the other diagonal. The divergence matters on a twisted panel several metres across. Place the entire marking in the plane of a single rendered triangle or split it across their shared edge. Check the crosshair by the same method.

### Flight mesh retest

The [new stencil](../../src/gannet.inl) is positioned in the plane of one actual wing triangle. The cross uses a second triangle. I cast inward from every corner of the orange mark, the K7 serial, both dark edging strokes and the cross on both wings. The [measurements](flight/Gannet.csv) cover 80 distinct corners in the medium model and 80 in the 115,164-triangle close model. The orange corners now sit 0.99937–0.99972 mm off the underlying face. Across all marks the range is 0.99915–1.00023 mm. The 1 mm separation keeps the paint geometry distinct in the renderer. On each side, all corners of each feature reach the same underlying triangle. Projecting a triangle’s corners inside one convex support also bounds its interior. The previous gap is gone. The distant model omits the markings.

The [independent probe](flight/gannet.py) also checks the 21.75 m² drive opening on all three models. The [emitter measurements](Photometry.md#how-much-should-the-lamps-illuminate) give the visible area and intensity of the thin guide strips. Geometry alone cannot establish how smoothly those highlights move on screen.
