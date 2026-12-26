# What survives the launch and pursuit?

**Keep the Gannet silhouette and the camera distance.** The glint running along its leading edge in shot 16 and the narrow return above the drive in 18 describe the same machine. The two changes most likely to hold up on a large screen are the revised carrier covers in the wide and a correction to the detached blue wakes below the Gannet at the end of 18.

I inspected the neutral monitor excerpts from production build `1807bcc547c7` at 1920 × 804, 24 fps. Frame numbers start at zero within each shot. The samples cover all 120 frames of 16, the first 72 frames of 17 and all 144 frames of 18. I decoded all 336 frames, sampled full-size color frames and examined all 45 available `ins30/individual` stills at 1024 × 668. The study numbers below refer to those stills. I compared them with the `m33` bearing, five `m34` views at 896 × 584 and selected `ins35` finish tests. The later models are absent from this footage.

## 16 · Eject

The long silver edge strengthens through the handoff between clips at frames 47 and 48. For each column in x 430–689, take the brightest pixel from y 146–400 and average those maxima. The result rises from 145.4 to 152.3 at the join, peaks at 229.0 at frame 62 and falls as the craft banks. The largest step between frames 44 and 80 is 9.5 codes. It reads as sunlight moving over the chine.

The belly nearly vanishes during the last 37 frames. In x 564–732, y 289–357 the minimum fraction of pixels at or below Y′ 20 is 98.7%. The rings behind the hull and the narrow edge still describe its volume. Check the lower outline after printing, particularly at frame 107. A stronger black crush could erase the last return from the belly.

I followed one smaller Gannet in the diagonal rank from (1377, 245) at frame 48 to (1734, 764) at frame 92. Its projected width above Y′ 36 stays between 78 and 83 pixels. Over a moving 124 × 80 window the sum of max(Y′ − 16, 0) rises on every frame, from 44,367 to 84,275. The largest step is 2.12% of the median. The brightest border pixel is 17. This target shows no sudden change in apparent size or brightness. The test says little about the smallest, unresolved craft.

In the first ten frames the bright vertical strips of the fast-moving launch wall have several edges. The repeated outlines are localized to the passing wall and its work lights. The leading hull stays clear. I would leave the camera move alone.

## 17 · Six thousand four hundred

In frame 0 the critical row runs from about (700, 646) to (981, 526). The pale covers above the launch ports catch more light than the small machines flying past them. Each looks like a cushion tens of pixels wide. Individual joints on the dorsal mechanism span only a few pixels. A seating edge and a darker sidewall on each cover can therefore change the apparent size of the entire ship. A fine inscription on the deck will be lost.

In the right-hand background, the three bright drive mouths of the escort stay inside x 1029–1120, y 604–645 through frame 71. The median step in the sum of max(Y′ − 155, 0) is 1.59% of its median value. The 95th percentile is 4.72% and the largest step is 6.12% into frame 61. The moving escort shrinks in projection. Its total highlight signal falls gradually. I see no reason to turn down these lights to cure flicker.

At frames 10 and 23 the six blue points overhead are particularly conspicuous. These are the false pilot images in the [flight plan](../../Dispatch.md). At frame 71 a passenger carrier and two small hulls begin to line up with Sounding’s exhaust at lower left. The separate blue shield around the cylinder still gives the eye a boundary. Preserve this contrast through the print.

## 18 · Outrider

The revised pursuit camera resolves the framing concern in the [earlier study](../NeutralCut.md). The nose, both folds and the spine stay in view. The escort slides behind the left side as the ring plane rolls. At frame 107 its three bright exhausts belong clearly to the passing ship. The Gannet has two dark rectangular openings under a single projecting lip.

**The escort below K7 loses its wakes.** Follow the small silver ship under the trailing edge. At frame 119 its three blue plumes sit against the white mouths. As the orange wave crosses them, the mouths deflect down and right and the plumes keep drifting left. By frame 138 there is more than half a ship length between the two centers. At frame 143 the three plumes are still hanging in space.

| Blue centroid relative to the white points, pixels | f119 | f128 | f131 | f135 | f138 | f143 |
|---|---:|---:|---:|---:|---:|---:|
| Left | 9.6 | 11.6 | 19.3 | 47.1 | 51.0 | 41.8 |
| Up | 1.0 | 2.3 | 9.4 | 28.9 | 35.7 | 27.9 |

The white sample uses the leftmost cluster above Y′ 180. The blue sample uses Cb near its local maxima. The subsampled chroma and bright specular points only give approximate centers. The maximum separation is about 62 pixels at frame 138. In the reviewed build [surface rays](../../../src/production.inl) passed through the phase fronts in `shifts`. The [spray projection](../../../src/plasma.inl) received only `wells` from the [camera pass](../../../src/movie.cpp). The later [direction correction](../../../src/deflection.inl) addresses that discrepancy. Check the attachment in fresh footage, especially if the escort’s mouths are now too dim for this tracker.

**The drive pulse is barely visible.** The throttle in [shot 18](../../../src/direction.inl) rises from 0.033 to 0.129. At full resolution a thin blue line and a few vertical teeth emerge in each opening. The lower grille and the metal return above the two openings dominate. At smaller sizes the pulse disappears. This exposure supports a quiet bank. It cannot establish how bright the same drive looks at full power.

| Median monitor Y′ | f0–71 | f79–113 | f120–143 |
|---|---:|---:|---:|
| Lower rail, left | 17.2 | 26.7 | 17.2 |
| Lower rail, right | 17.3 | 27.2 | 17.2 |
| Guide strip region, left | 17.1 | 19.6 | 16.8 |
| Guide strip region, right | 16.7 | 18.7 | 16.5 |

I projected the [drive geometry](../../../src/gannet.inl) at the exposure center, including the short camera kick at 2.51 seconds. The samples omit subpixel hand vibration and exposure blur in the projection. The actual footage contains both. Each rail value takes the brightest mean along five parallel traces one pixel apart. The guide value averages all five traces near the base of the uprights. A ray from the camera must pass under the opening at x = −18.916 m, y = 0.907 m to reach the plane at x = −16.66 m. That edge alone leaves at most 13% of a guide’s height visible at frame 0 and 35% at frame 143. The sidewalls and center divider can hide more.

**The grille is close to the sampling limit.** The median lower fin spacing perpendicular to the long edges drops from 2.21 to 1.99 pixels in the left slot and from 3.05 to 2.76 in the right. The tip width is just 10.6% of that period. Fine bright dots form short moving bands on the left, particularly near frames 35–47. Across a four-pixel strip along each bank of tips, the median change from frame to frame is 0.73 codes on the left and 0.63 on the right. Neither bank changes by more than 5.5 codes in a single step. The disturbance stays inside the grille. If it survives print, average the projected coverage of adjacent vanes where their spacing falls below two pixels. Keep the sharp outer lip.

## Does the hardware survive closer inspection?

**Sounding, studies 01–08.** The nested drive liner in 08 and the outboard supports in 05 have a clear order of parts. At the same 0.78125 m per pixel nominal scale, the `m33` retest of 04 replaces the shiny square box and thick luminous fork with a low split head, exposed rotary race and a fine light along one rail. The `m34` retest adds a rear joint, a narrow opening on the cover and collars at both fork roots. This gives the head an intermediate scale between the full turret and its fine rails.

In `m34` study 01 the darker set of six covers gives the launch row less prominence. In 03 the underside has a clear seating edge. The lower rim around the comb in 06 and the darker side frames in 07 help separate the layers. The broad uninterrupted radius on the comb pedestal still feels oversized in isolation. Keep the revisions and judge the covers in the shot 17 wide before adding more detail.

The brushed finish in `ins35` adds a useful direction to the deck and bearing in 04. On the much larger curved pedestal in 06 it makes visible swirls along the highlight near x 50–320, y 380–435. Reduce the broad ripples there if the camera comes this close.

**Gannet, studies 09–12 and 50–51.** The protective lip, offset hinges, beveled nose and tiny recovery code establish a manufactured surface. The left hinge seam stops mid-panel in study 12. A stop at the end of the joint would improve a macro view. During the pursuit the mark and the hinge line are already hard to distinguish. Preserve the uninterrupted shape of the spine.

**Other ships.** The Weir and Shoal still have circular drives. Their silhouettes and working surfaces are distinct at full scale in 13, 15, 32 and 42. In the later `ins35` view of 13 the three white disks have given way to dark, deeply recessed collars. The optical return in 36 and recessed mirror in 45 give much stronger depth cues than the original light bars in 40 and 46. On the opposing side, the smooth red and black projections in 26 repeat the same rounded corners across several component sizes. Where those parts fill the frame, one joint between a fixed socket and a moving head would convey more about their size than a brighter light.

## Repeating the measurements

From the project root, with the five neutral excerpts available in `workshop/neutral`, run

```sh
source environment.sh
nice -n 13 python3 -B design/review/motion/measure.py
```

The [measurement script](measure.py) reads the original 8-bit Y′ and Cb planes from the five compressed excerpts. Its windows and thresholds apply to the original framing and lights. Black is nominally 16 and white is 235. These measurements describe monitor visibility. They include motion, compression, occlusion and the display transfer. Integrated code values cannot establish the radiant power of a drive.

## Follow-up · The image moves, so must the wake

The source with three points in the old photograph is **Shoal 123**. Weir 12 is closer and its entire stern is outside the frame. The [registration test](inverse.cpp) originally searched for Weir, which yielded no witness even when the aggregate check passed. The test now requires all three projected exit locations on the right hull. The centre location moves from (743.84, 630.54) to (784.68, 666.26) in the 1,920 × 804 survey. This is a ray location at frame centre on a reduced mesh. The broad, displaced colour patches in the earlier movie have different centroids.

The [inverse calculation](../../../src/deflection.inl) changes the launch direction of an emission ray to reconnect it with its solid source after the camera ray crosses a front. Both endpoints have finite depth. A separate check places a nearer light in front of the deflector at 161 screen positions. Its location and intensity stay fixed.

| Frame 138 exit | Direct projection, px | Displaced projection, px | Round-trip error, angular pixel equivalents |
|---|---|---|---:|
| 1 | 743.84, 630.54 | 784.68, 666.26 | 0.00274 |
| 2 | 748.12, 618.33 | 789.18, 655.95 | 0.00503 |
| 3 | 745.60, 643.65 | 784.51, 676.76 | 0.00020 |

The test visited every third frame of 14 selected shots, measuring 902,990 in-frame mouth samples whenever a phase front was present. It sent no wake for 5,909 unresolved directions and softened 119 returns. The largest retained angular error was 1.374 pixel equivalents. This optical proxy follows one image and suppresses solutions that fail to converge. It cannot account for every possible secondary image at a fold. It does not measure the registration of a wake through the separate Schwarzschild aperture.

```sh
source environment.sh
g++ -std=c++20 -Iworkshop/tools/usr/include -O1 -march=native -ffast-math -fopenmp design/review/motion/inverse.cpp -l:libembree4.so.4 -o workshop/bin/inverse
TARE_QUICK_BVH=1 workshop/bin/inverse
```

For the carrier's separate pressure and lighting check see [How many stations should light?](DriveLight.md).
