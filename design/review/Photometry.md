# What should still be visible in shadow?

**At the July collision the rings light the side facing away from Edda.** That side received zero light from the sky in the first calculation. The revised estimate is 318 lux. At the August yard an identically oriented test panel, again turned directly away from the planet, gets less than one lux. A single minimum brightness would erase that difference.

This review concerns light reaching the camera before the creative grade. The [physical reference](../physics/Photometry.md) covers the measured stellar spectrum, NASA photographs and temperature scale. The [optics review](Optics.md) checks continuity in the pictures.

## Does the sky in the background also light the machinery?

I integrated [Sky::view](../../src/heavens.inl) over the whole sphere, weighting each direction by projected solid angle. The catalog and direct stellar disk were disabled for this test. The clouds, rings and moons stayed lit. The resulting illuminance applies to a plane with a clear view, before a hull, bracket or local lamp enters the picture.

| Plane normal at first contact in 50 | Integrated sky | Initial approximation | Revised approximation |
|---|---:|---:|---:|
| Toward Edda | 291.6 lx | 406.4 lx | 290.0 lx |
| Opposite Edda | 319.3 lx | 0 | 317.6 lx |
| Toward Rán | 150.0 lx | 208.7 lx | 149.5 lx |
| Opposite Rán | 237.4 lx | 0 | 236.0 lx |
| Ring north | 24.3 lx | 0 | 5.6 lx |
| Ring south | 116.4 lx | < 0.1 lx | 96.9 lx |

At the encounter the camera sits about 11 km above the ring plane. A single light centred on Edda misses the long arc of bright ice behind the camera. I fitted [five directional sources](../../src/radiometry.inl) jointly to the entire July sky with 262,144 sky directions and 768 surface normals. On 1,024 separate normals the error is **7.85 lx RMS**, 14.8 lx at the 95th percentile and 25.6 lx at worst. The pole measurements illustrate the residual error. The fit targets diffuse irradiance. Its broad specular widths are estimates.

The opposite-Edda estimate varies from 322 to 316 lx in the full calculation over the eight-second shot. A fixed set of five weights follows the most important change, the switch to an entirely different viewpoint in the August sequence. At the yard a separate 131,072-direction calculation including moons gave 695 lx facing Edda, against 693 lx from the August approximation. At the receiving terminal the small moon supplies less than 1 lx toward its centre.

**Where contact shadows come from.** The [shader](../../src/shading.inl) traces a ray toward a point on the stellar disk, tests one of the five sky directions in proportion to its incident green light and samples nearby machinery for a diffuse reflection. A polished surface can also trace a reflected ray. A sunlit object in that reflection faces its own stellar shadow test. This is why the gap under a strut can remain black while the next panel returns reflected light.

The indirect estimate has limits. The receiver sees five possible sky directions for diffuse occlusion. Nearby diffuse returns are bounded in range and brightness. A secondary surface receives an open-sky approximation. The [filter](../../src/movie.cpp) combines indirect energy from nearby normals and depths, so a fine seam can still receive too much light. A single reflection cannot reconstruct a chain of mirrors or the interior of a multi-turn duct.

## Could the same carrier actually shed its heat?

**At cruising power the carrier has too much cooling if every circuit stays wide open.** This sensitivity test uses the archived [M30 rated area](../engineering/fitted.csv) of 2.06494 km² after accounting for obstruction and sampling error. At emissivity 0.88 and 1,320 K its capacity is **312.82 GW**. The service load plus the allowance for absorbed heat totals 206 GW. Running every face continuously at that rating would drain a hot store by 106.82 GJ each second. The [M34 flight qualification](Qualification.md) repeats the thermal budget with the revised deck geometry.

The [controller](../../src/blocking.inl) takes the exposed working faces from 1,320 to 1,338 K and back. Their [shader](../../src/radiometry.inl) gives approximately 759–962 cd/m². Direct Planck integration against the CIE observer gives 755–967 cd/m² for grey faces at the same temperatures. The RGB fit approximates this small visible tail. The renderer does not trace infrared photons or solve the temperature distribution.

The earlier 917 K quiet setting failed for a different reason. On the old survey of 1.4371 km² it gave 50.6 GW at rest and 97.9 GW on average through the first 307 s. Even crediting the full surplus later would add 33.18 TJ to the then-estimated 84.63 TJ pulse, exceeding 106.25 TJ. With no surplus credit the same curve requires 118.56 TJ on M30 and **118.53 TJ on M34**. Both calculations grant full emissivity at 917 K.

| M30 test to the latch | Minimum capacity | Heat to store | Unused bank |
|---|---:|---:|---:|
| Fitted carrier | 312.82 GW | 89.88 TJ | 16.38 TJ |
| Isolate the most exposed spar | 258.98 GW | 89.88 TJ | 16.38 TJ |
| Lose that much twice and hold 1,320 K | 205.14 GW | 90.14 TJ | 16.11 TJ |

The [10 ms integration](photometry/temperature.py) pays the whole 71.53 TJ conversion loss and 18.35 TJ shield surcharge. It adds any shortfall below the 206 GW standby demand. It gives no credit for surplus cooling. For the last row the second maximum loss is a stress test. A real second spar would have its own exposure.

### How much can stay bright?

On the [forty-eight slats](../../src/fleet.hpp), each 10 × 29 face contains a 9 × 23 opening in local design units. Six darker bars cover 52% of its length across 95% of its width. On the two aft grilles those proportions are reversed in function. The twenty bars are the visible hot faces and the spaces between them are dark. The [area probe](../engineering/measure.cpp) samples each point once, at the top of a bar or on the exposed backing.

Those visible working patches account for at most **0.74816 km²** of the surveyed planes before obstruction. Even granting them the entire outward hemisphere gives just 113.34 GW at 1,320 K. The [flight replay](flight/replay.sh) repeats the heat-routing calculation with the new obstructions. The range for the concealed bank depends on window exposure.

| Required share of available capacity | M30 | M34 |
|---|---:|---:|
| Standby, 206 GW at 1,320 K | 65.85% | 65.88% |
| Concealed bank alone, same conditions | 46.45–65.85% | 46.48–65.88% |
| Charging, 213 GW at 1,320 K | 68.09% | 68.12% |
| Standby, 206 GW at 1,338 K | 62.35% | 62.37% |

The film does not animate a valve for every section.

**Did we miss other glowing walls?** The [two exterior runs on M34](../engineering/first_hit.csv) include the full dry carrier at clock zero with shutters closed. They count sidewalls, return fittings and unrelated grilles along with the named windows. Direct exposure of the materials RADIATOR and FURNACE comes to 0.795 and 0.797 km². The material GRILLE contributes another 0.2285 and 0.2348 km², at a shader temperature 260 K lower. Treating all of them as grey emitters gives 134.78 and 135.56 GW at the starting temperature, or 142.56 and 143.40 GW at peak on the same geometry. They still leave room for concealed cooling. These are alternate estimates of part of the same outgoing light. Adding them to the M34 rating of 312.69 GW would count some surfaces twice.

### Could a hot black panel look cold?

An opaque black surface in thermal equilibrium is a good emitter in the same directions and wavelengths it absorbs. Painting the back of a hot slat black and setting its own visible emission to zero would violate that relation. In this design the dark material seen by the camera must be a **cooler outer screen**. The hot circuit underneath radiates through an infrared passband. The screen can absorb visible light and emit at its own lower temperature. This is a proposed material requirement for the film.

The [spectral check](photometry/selectivity.py) integrates Planck exitance by wavelength and uses separate temperatures for the two surfaces. Assume the working face emits with emissivity 0.99 from 0.83 to 8 µm and reflects outside that band. Assume the screen transmits 0.985 in that band, absorbs 0.001 and reflects the remainder. Ignore any extra escape after a reflection. The coefficients apply over the working hemisphere.

| Hot circuit | Below 0.83 µm | From 0.83 to 8 µm | Beyond 8 µm | First-pass effective emissivity |
|---|---:|---:|---:|---:|
| 917 K | 0.00075% | 82.61% | 17.39% | 0.806 |
| 1,320 K | 0.08742% | 92.38% | 7.53% | 0.901 |
| 1,338 K | 0.10063% | 92.62% | 7.28% | 0.903 |
| 1,570 K | 0.44031% | 94.66% | 4.90% | 0.923 |

At 1,320 K the product of emissivity and transmission in the passband must reach **0.95255** to deliver the specified 0.88. The assumed 0.97515 clears that threshold. At 917 K even the perfect passband fails. The estimate counts only energy leaving the hot circuit. It takes no additional credit for the cooler screen.

**Where does the screen dump its own heat?** At 810 K an outward emissivity of 0.92 beyond 8 µm and 48% escape to cold sky allow 2,426 W/m². Even subtracting every visible window from the direct survey leaves an estimated mean escape fraction of at least 50.36% over the remaining masked bank on M34. This requires lateral heat sharing. A deeply shadowed individual slot may have much less sky.

For the 1,338 K case, allow full direct starlight at 440 W/m², blackbody irradiation below 0.83 µm from a hot surrounding hemisphere, 0.1% absorption of the middle band from both sides and an extra 500 W/m² for conducted heat, local sources and long-wave leakage. That totals **1,460 W/m²**. Above 8 µm the inner face must reflect the screen’s emission and other nearby components must be cool or similarly filtered. A hot unfiltered neighbour can invalidate the allowance.

At 810 K even a black screen has a visible luminance of only 0.0115 cd/m². Allowing the screen to select wavelengths to maximise a single RGB channel still yields under 0.26 of the first log code at a camera multiplier of 1.52. It would quantise to black by itself. Reflected light remains visible and a small additional signal can change rounding on an already illuminated pixel.

**The damaged Weir is harder.** It enters shots 25 and 26 at 1,320 K and [only one return](../../src/radiometry.inl) peaks near 1,570 K. Holding the entire shoulder system there would raise the test load to 3,109 W/m², requiring 61.5% escape at 810 K. The survey does not establish that. A finite alternative starts at 760 K and assumes total loss of cooling for all 11 seconds of the overload window. The screen needs 34.2 kJ/m² of storage, or 684 J/(m² K) over that 50 K rise. At an assumed 700 J/(kg K), covering all ten rectangles takes 223 t. This is a separate mass allowance for masks. The failed 420 GJ joint has no access to it.

### Can the ship really absorb only 35% of the starlight?

A dark finish is costly in this orbit. The [MUSCLES spectrum](../physics/Photometry.md) places 42.02% of the incident energy between 380 and 780 nm. A surface absorbing 80% in that interval already takes 33.61% of the total, even with perfect rejection elsewhere. An exposed infrared window may absorb much more. About 49.41% of stellar energy is in the measured interval from 0.83 to 5.5 µm alone. Roughly 0.63% lies outside the tabulated normalization.

The 35% value in the [charging test](../engineering/README.md#charge-and-conversion) is a sensitivity assumption. Under a hotter 5,098 K star, allow 10% beyond the maximum projected box, charge every named hot face the full direct beam and assign 35% absorption elsewhere. Direct absorption becomes **5.250 GW**. Keeping a 35% mean on that whole enlarged silhouette would require 26.1% or less elsewhere. This deliberately overstates exposure by facing both sides of the slats to the star at once. For scale, the [dry M34 hull](../engineering/first_hit.csv) has a measured orientation-averaged silhouette of 11.98 km², against the stressed 27.84 km² box.

**Try to break the remaining 0.750 GW.** Sum the five yard sky sources at their individual best orientations. At an assumed 86.2 lm/W and full absorption, their 864 lx costs 0.279 GW on the enlarged box. Use the same maximum projected area for every direction across Edda’s 0.529 sr disk. With uniform blackbody brightness at 200 K, its infrared adds 0.425 GW, leaving only 0.046 GW for other loads. At 230 K the total exceeds 6 GW by 0.273 GW. The crossover in this deliberately severe combination is about 205 K. No thermal map of Edda or measured absorptance for the fictional coatings is available. The 6 GW allocation is conditional, and crossing it consumes some of the larger cooling margin.

The filter example establishes a possible energy balance with demanding assumptions. It does not demonstrate a material that maintains those properties over this band, over all emission angles or after damage. The visible shader also approximates the hot faces with an RGB fit and a separately evaluated reflection model. The calculation does not enforce detailed spectral balance at every view angle in the film.

## How much should the lamps illuminate?

At unit activity, throttle one and phase zero, a [test fixture](photometry/bench.cpp) samples the [emitter function](../../src/shading.inl) at the local origin of each hull. To make the scale comparable I also calculated the illumination from a 1 m² circular patch at 10 m, parallel and centred over the receiver. Real lamp areas, directions and baffles vary.

| Source | Luminance | Reference patch at 10 m |
|---|---:|---:|
| White work lamp | 14,961 cd/m² | 149 lx |
| Cold marking | 12,120 cd/m² | 121 lx |
| Compact red marking | 2,379 cd/m² | 24 lx |
| Sounding blue material at the origin | 30,415 cd/m² | 303 lx |
| Assize warm throat | 4,066 cd/m² | 41 lx |

On Sounding the [flight controller](motion/DriveLight.md) overrides the cold and blue materials aft of x = −4 km. Five stern outlets show pressure-dependent returns and six remain dark. The 30,415 cd/m² value describes the reference material only.

A white marking can stand out against a sunlit wall while a tiny indicator has almost no effect on its neighbour. Moving the same patch out to 100 m cuts its illumination to roughly one hundredth. The renderer uses explicit spill sources for large resolved drive mouths, with occlusion at the lip. Some ignition, gate and fracture effects use unoccluded proxy sources. They can brighten parts that a fully resolved emitter would leave in shadow. The table tests emitter radiance, independent of those proxies.

**How bright is the new Gannet?** The [fixture test](photometry/bench.cpp) queries a point on a real 7 mm guide near the middle of the starboard slot. In metres the location is (−16.66, −0.36, 3.6395). Hold the electrical oscillation at phase zero and sample the throttle commands for the lead craft in [shot 18](../../src/direction.inl). These values exclude reflected light and any excited material behind the craft.

| Throttle | Emission on the guide |
|---:|---:|
| Off | 0 cd/m² |
| 0.033 in pursuit | 28 cd/m² |
| 0.129 during the pulse | 267 cd/m² |
| 0.470 in a stronger burn | 5,018 cd/m² |
| Full command | 10,676 cd/m² |

The [mesh test](flight/gannet.py) sums just the luminous material. Of the 21.75 m² drive opening, the fine model contains 2.869 m² of guide strips and rails. The rails nearest the lips operate at an average of 11.366% of the centre gain. At equal phase that makes the whole assembly as bright as 1.274 m² of central strip, before shadowing and foreshortening. The earlier coarse and medium tiers gave 0.587 and 1.350 m² by the same test. The [switches](../../src/production.inl) at 38 and 145 in projected size could therefore change integrated emission. The [revised guides](../../src/gannet.inl) carry the same combined width at all distances. In the M39 cache the coarse, medium and fine effective areas are 1.27407, 1.27407 and 1.27408 m². Geometric occlusion and finite sampling can still change their appearance. The test excludes the separately drawn wake and samples no moving pixels.

## Can an ordinary paint chip create light?

The revised flight palette uses material codes inherited from the shipyard models. STEEL and TITANIUM now identify grey and pale dielectric finishes. The external boundary sets the visible reflection even when the hidden structure is metallic. Only copper and gold contacts use partial conductor coverage. The dominant [outer coat](../../src/finish.inl) is continuous in three dimensions. It has small filtered variations in pigment and finish. The model treats visible index and infrared emissivity as separate inputs. The values below were remeasured after that change.

The white-furnace test surrounds the surface with unit radiance from every direction. A passive surface should return at most one in every channel. I integrated the actual [BRDF](../../src/radiometry.inl) using 8,192 cosine-weighted incident samples for the diffuse term and 8,192 GGX half vectors for the glossy term. The table gives the largest channel. At a viewing cosine of 0.01 the eye is about 0.57° above the plane.

| Surface | Face on | Cosine 0.2 | Cosine 0.01 |
|---|---:|---:|---:|
| Medium ceramic (STEEL) | 0.231 | 0.362 | 0.482 |
| Pale ceramic (TITANIUM) | 0.395 | 0.558 | 0.704 |
| Glass | 0.042 | 0.353 | 0.756 |
| White coating | 0.751 | 0.848 | 0.940 |
| Bright polished white, before limit | 0.942 | 1.220 | 1.506 |
| Same sample, after limit | 0.379 | 0.665 | 0.958 |

All ten unmodified material presets tested stayed under one. A stress case with diffuse reflectance 0.94 and roughness 0.188 failed. The specular lobe grew at a grazing view while much of the diffuse return remained. The [new limit](../../src/radiometry.inl) scales the pigment channels together on white, bone, frost and stone. It leaves the standard white unchanged. An independent [sweep](photometry/grazing.py) of 24 roughnesses and nine viewing angles left at least 0.0066 of diffuse reflectance below its estimated limit. This is an empirical bound on the tested coating model.

## Can the same star size work at Sirius?

At Rán the stellar half-angle is 0.00339 rad. At the receiving port the key gives 56,641 lux. A 9,800 K blackbody at that illuminance has a half-angle of **0.00120 rad**. Retaining the yard disk would imply about 452,000 lux. At the centre of a 1,920-pixel frame with 58.9° horizontal field of view the new stellar diameter is about 4.1 pixels. The [sky](../../src/heavens.inl) and shadow rays use the same half-angle. The 9,800 K value is a working approximation. The disk image itself remains capped for the camera.

## Does the negative preserve a neutral inspection?

I checked **7,520,640 pixels** across eight 1,200 × 502 probes and seven 960 × 402 retests, before the late temperature and July sky changes. All linear RGB values were finite and nonnegative. Applying the recorded exposure and the neutral monitor response reproduced each ungraded PPM within one 8-bit channel code. The [ten-bit log conversion](../../src/negative.hpp) and inverse also changed the monitor reconstruction by at most one code. No exposed channel exceeded the upper bound of 256 in those 15 frames. These checks precede video compression and exclude the bright stellar core and the largest flash peaks.

At unit camera multiplier an 18% linear gray corresponds to 1,553 cd/m². With an assumed reflected-light meter calibration constant of 12.5 this is EV100 13.60. A 165° shutter at 24 fps gives an equivalent T/15.4. This is a useful exposure comparison to the NASA photographs. The virtual aperture does not model diffraction or a physical sensor.

## Repeat the checks

Run from the repository root after [preparing the maps and CIE table](../physics/Photometry.md#reproduce-the-measurements). The angular and material tests read the production shader without generating movie frames. Use `workshop/transport/judge --fixtures` for lamp, coating and temperature checks alone.

```sh
source environment.sh
g++ -std=c++20 -O2 -Isrc -Iworkshop/tools/usr/include design/review/photometry/bench.cpp -l:libembree4.so.4 -o workshop/transport/judge
workshop/transport/judge workshop/transport/july.f32
python3 design/review/photometry/july.py workshop/transport/july.f32
python3 design/review/photometry/grazing.py
python3 design/review/photometry/temperature.py
python3 design/review/photometry/selectivity.py
python3 design/review/photometry/sirius.py
```

For [the paired plate check](photometry/plates.py), pass a camera CSV and a directory holding matching unexposed PFM and neutral PPM files. The following command makes one fresh sample. It will reflect the current geometry and lighting.

```sh
workshop/bin/tare --shot 8 --w 960 --spp 4 --quality 2 --cpu 1 --csv workshop/transport/test.csv --neutral --linear workshop/transport --dir workshop/transport
python3 design/review/photometry/plates.py workshop/transport/test.csv workshop/transport
```
