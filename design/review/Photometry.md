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

The original quiet setting on Sounding implied 917 K at the face. Even granting the [surveyed 1.4371 km²](../engineering/README.md) at that temperature gives only 50.6 GW. Integrating the earlier control curve over 307 seconds at 10 ms intervals gives 97.9 GW on average. The 206 GW base demand would add 33.18 TJ of stored heat even with full credit for later cooling. Together with the 84.63 TJ pulse allowance that exceeds the 106.25 TJ bank.

The [carrier](../../src/blocking.inl) now holds the exposed working faces between **1,320 and 1,338 K**. Rated rejection starts at 217.71 GW. Keeping the same pulse allowance and taking no credit for extra cooling leaves **21.62 TJ** of headroom. The exposed faces move from approximately 759 to 962 cd/m² before the louver masks. The [Weir](../../src/direction.inl) now enters shots 25 and 26 at the same 1,320 K, so the later one-sided rise remains visible.

This is a consistency test on the temperature control. The engineering survey counts emissive area in the infrared. Visible valves, housings and backing materials need not share that visible emissivity. The calculation assumes the credited faces are thermally coupled and does not resolve transient heat transport through the whole ship.

## How much should the lamps illuminate?

At unit activity, throttle one, phase zero and with the ignition limiter inactive, the actual [emitter function](../../src/shading.inl) gives the following values. To make the scale comparable I also calculated the illumination from a 1 m² circular patch at 10 m, parallel and centred over the receiver. Real lamp areas, directions and baffles vary.

| Source | Luminance | Reference patch at 10 m |
|---|---:|---:|
| White work lamp | 14,961 cd/m² | 149 lx |
| Cold marking | 12,120 cd/m² | 121 lx |
| Compact red marking | 2,379 cd/m² | 24 lx |
| Sounding blue throat | 30,415 cd/m² | 303 lx |
| Assize warm throat | 4,066 cd/m² | 41 lx |

A white marking can stand out against a sunlit wall while a tiny indicator has almost no effect on its neighbour. Moving the same patch out to 100 m cuts its illumination to roughly one hundredth. The renderer uses explicit spill sources for large resolved drive mouths, with occlusion at the lip. Some ignition, gate and fracture effects use unoccluded proxy sources. They can brighten parts that a fully resolved emitter would leave in shadow. The table tests emitter radiance, independent of those proxies.

## Can an ordinary paint chip create light?

The revised flight palette uses material codes inherited from the shipyard models. STEEL and TITANIUM now identify grey and pale dielectric finishes. The external boundary sets the visible reflection even when the hidden structure is metallic. Only copper and gold contacts use partial conductor coverage. The dominant [outer coat](../../src/finish.inl) is continuous in three dimensions. It has small filtered variations in pigment and finish. The visible index and thermal emissivity are independent inputs. The values below were remeasured after that change.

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

Run from the repository root after [preparing the maps and CIE table](../physics/Photometry.md#reproduce-the-measurements). The angular and material tests read the production shader without generating movie frames.

```sh
source environment.sh
g++ -std=c++20 -O2 -Isrc -Iworkshop/tools/usr/include design/review/photometry/bench.cpp -l:libembree4.so.4 -o workshop/transport/judge
workshop/transport/judge workshop/transport/july.f32
python3 design/review/photometry/july.py workshop/transport/july.f32
python3 design/review/photometry/grazing.py
python3 design/review/photometry/temperature.py
python3 design/review/photometry/sirius.py
```

For [the paired plate check](photometry/plates.py), pass a camera CSV and a directory holding matching unexposed PFM and neutral PPM files. The following command makes one fresh sample. It will reflect the current geometry and lighting.

```sh
workshop/bin/tare --shot 8 --w 960 --spp 4 --quality 2 --cpu 1 --csv workshop/transport/test.csv --neutral --linear workshop/transport --dir workshop/transport
python3 design/review/photometry/plates.py workshop/transport/test.csv workshop/transport
```
