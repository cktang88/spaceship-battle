# Light at Weighhouse 4

**A white panel facing Rán receives about 35,700 lux.** Turn its normal toward Edda and put the panel in stellar shadow, with a clear view of the planet. The clouds and limb supply about 311 lux and the rings another 380. Turn it away from Edda and this source nearly vanishes. Inside a bay the brightest object in view may be a sunlit wall a few metres away.

These figures apply to the yard at the start of the battle. The [July encounter and the arrival at Sirius](../../src/direction.inl) have different skies. All ratios below refer to light before exposure, lens effects and display conversion. The numerical studies are independent of the camera and hull shaders.

## Rán sets the exposure

The [NASA Exoplanet Archive](https://exoplanetarchive.ipac.caltech.edu/TAP/sync?query=select+pl_name,st_teff,st_tefferr1,st_rad,st_raderr1,st_lum,sy_dist,pl_orbsmax,st_refname+from+ps+where+hostname=%27eps+Eri%27&format=csv) lists a solution from [Rosenthal et al. 2021](https://doi.org/10.3847/1538-4365/abe23c) with an effective temperature of 5,020.38 ± 57.69 K and a radius of 0.759106 ± 0.011816 solar radii. With [IAU nominal constants](https://arxiv.org/abs/1510.07674) this implies about 0.330 solar luminosities.

**Edda is fictional.** Its distance follows from the [angular size chosen for the film](../../src/heavens.inl). The middle of the stellar limb is at a chord length of 0.00339 on the unit sphere. Using α ≈ 0.00339 rad gives a diameter of 0.388° and a distance of 1.041 AU. The real planet ε Eridani b in the same archive lies much farther out, around 3.4–3.5 AU. At 3.5 AU the stellar flux would fall to about 37 W/m².

| Quantity | Calculation | At the yard |
|---|---|---:|
| Distance | Stellar radius / sin α | 1.041 AU |
| Irradiance across all wavelengths, perpendicular surface | σ T⁴ sin² α | 414 W/m² |
| Fraction between 380 and 780 nm | Integrated spectral flux / total flux | 42.0% |
| Photopic luminous efficacy | 683 × integral of normalized spectral flux times the CIE eye response | 86.2 lm/W |
| Direct illuminance | Irradiance × luminous efficacy | 35,682 lx |
| Luminance of a perfect diffuse white facing the star | Illuminance / π | 11,358 cd/m² |
| Disk-averaged stellar luminance | White luminance / sin² α | 988 million cd/m² |

At fixed apparent radius the quoted temperature interval gives **395–433 W/m²**. The archive's alternative 5,098 K yields 440 W/m². Scaling the independent MUSCLES bolometric flux at Earth by the squared distance ratio from 3.2026 pc to 1.041 AU gives 394 W/m². A useful working interval is 390–440 W/m² for this choice of orbit. The star's outer antialiased edge is used separately for the [full eclipse calculation](../engineering/README.md#j09--does-eclipse-freeze-the-shear).

The optical calculation uses the [MUSCLES v22 spectrum of ε Eridani](https://archive.stsci.edu/hlsps/muscles/v22/v-eps-eri/) normalized by its tabulated bolometric flux. Its visible band combines a small Hubble STIS G430M interval with a PHOENIX photospheric model. Integrating this spectrum against the [CIE 1931 two-degree observer](https://doi.org/10.25039/CIE.DS.xvudnb9b) gives linear RGB **(1.186, 0.964, 0.813)** at unit luminance using sRGB primaries. A pure blackbody gives 33,853 lux and (1.210, 0.961, 0.767). The comparison indicates the scale of the approximation.

The [production key](../../src/production.inl) has linear RGB (1.480, 1.290, 1.103) and luminance 1.316893, a little closer to neutral. For calculations here a unit diffuse reflector normal to the key returns that RGB. **One unit of scene luminance corresponds to 8,625 cd/m²** on this scale. The stellar photosphere sits 16.4 stops above diffuse white. Its camera image uses a capped core to control lens scatter. The separate directional source provides the illumination.

## Edda and its rings

Edda has radius 60,000 km at 149,400 km from the gate. Its angular radius is 23.679°, solid angle 0.529 sr and projected solid angle divided by π is (1/2.49)² = 0.16129 on an Edda-facing receiver. The unit vector toward Rán is proportional to (−0.38, 0.90, −0.18). Star and planet are 95.929° apart in the yard sky. The phase angle at Edda is 84.071°. A depleted band at 2.49 planetary radii protects the port at the two crossings of the ring plane. The clear half-width is 120 km with a further 60 km taper on each side. The gate sees the rings from 16.85° above their plane and Rán lights them from 56.76° above it.

[The sky integral](skylight.cpp) samples equal solid angles over the sphere. For a white diffuse receiver of normal **n** the reflected scene color is the sum over incoming directions **d** of

```text
L_sky(d) × max(n · d, 0) × ΔΩ / π
```

A second evaluation sets cloud and limb brightness to zero while leaving the foreground rings in place. Subtraction isolates the visible planet. Stars, the stellar disk, lens halo and both moons are excluded. On the plane facing Edda, adding the two moons changes illuminance by about one lux. This integral describes unoccluded open space. A wall or the next louver can remove much of it.

| Receiver normal | Disk and limb, % of direct key | Rings, % of direct key | Total illumination from Edda and rings |
|---|---:|---:|---:|
| Toward Edda | 0.872 | 1.066 | 691 lx |
| Away from Edda | 0 | 0.0002 | < 0.1 lx |
| Toward Rán | 0.103 | 0.042 | 52 lx |
| Away from Rán | 0.015 | 0.666 | 243 lx |
| +X | 0.007 | 0.214 | 79 lx |
| −X | 0.254 | 0.526 | 279 lx |
| +Y | 0.0007 | 0 | < 1 lx |
| −Y | 0.175 | 0.964 | 407 lx |
| +Z | 0 | 0.010 | 4 lx |
| −Z | 0.837 | 0.722 | 556 lx |

The strongest entry in this table is 5.69 stops below the stellar key. The disk supplies a slightly cool reflection. The warm rings span much of the lower sky and leave the combined light close to neutral. For an Edda-facing plane the integrated RGB is approximately **(0.02680, 0.02533, 0.02352)**. A sunlit neighbor with diffuse reflectance 0.6 filling one quarter of the receiver's projected hemisphere can supply roughly 5,350 lux. A local reflected ray can matter more than the entire planet.

### Independent bounds

A smooth Lambert sphere gives a simple check. For every ray hitting the sphere, use the outward surface normal **q** at the near intersection and radiance proportional to ρ max(**q** · **s**, 0), with **s** toward the star. This handles the curved horizon at the actual distance. About **59.2%** of the projected disk is daylit. For an Edda-facing receiver the integral is **0.03204 ρ** times the key. Varying the assumed diffuse reflectance ρ from 0.2 to 0.65 gives 0.64–2.08%. The cloud shader's 0.872% is equivalent to ρ ≈ 0.27 at this view. That equivalence includes the limb and ring shadows. A planetary Bond albedo averages over directions and wavelengths. A geometric albedo refers to full phase. For scale, [NASA's Saturn fact sheet](https://nssdc.gsfc.nasa.gov/planetary/factsheet/saturnfact.html) lists 0.342 and 0.499 respectively.

For a separate ring check, take the same vertical optical depth τ and integrate once-scattered light through a plane layer. The incidence and exit cosines relative to the ring normal are μ₀ and μ. On the illuminated side, with an isotropic phase function and unit single-scattering albedo, the normalized radiance is

```text
π L / E_star = ¼ × μ₀ / (μ + μ₀) × [1 − exp(−τ (1/μ + 1/μ₀))]
```

With Edda blocking the far side and casting a hard shadow this gives 2.038% of key on the same receiver. The shader gives 1.066%, corresponding to a scattering factor of 0.52 under this approximation. Forward scattering, clumping and multiple scattering change that factor. The [Cassini backlit plate](https://science.nasa.gov/resource/in-saturns-shadow/) illustrates how strongly phase affects the appearance of a ring.

### A five-direction approximation

[The fit](fit_lights.py) uses one clamped cosine for the planet and four for the rings. Each row contributes RGB × max(**n** · **d**, 0). The weights include solid angle, the factor 1/π and stellar color. Use them for diffuse reflection. A polished surface needs a separate directional lookup because a source can occupy many degrees of sky.

| Source | Direction toward source | Linear RGB weight |
|---|---|---|
| Edda | −0.276979, −0.193893, −0.941110 | 0.0103691, 0.0120335, 0.0129155 |
| Ring 1 | −0.195711, −0.977845, −0.074267 | 0.0039250, 0.0034317, 0.0029301 |
| Ring 2 | −0.820249, −0.375658, −0.431361 | 0.0073434, 0.0060973, 0.0049833 |
| Ring 3 | +0.477238, −0.644104, −0.597808 | 0.0070169, 0.0058043, 0.0047279 |
| Ring 4 | −0.261078, −0.710961, −0.652972 | 0.0054475, 0.0041831, 0.0031721 |

The reference uses 1.5 million sky directions, a 0.0004 rad footprint and 1,024 training normals. On 1,554 separate normals the luminance error as a percentage of direct key is **0.0216% RMS, 0.0503% at the 95th percentile and 0.1050% maximum**. Relative errors in near-black patches can be large. These tests omit local occlusion and interreflection.

Increasing the reference to six million samples moves the Edda-facing total from 1.9375% to 1.9384%. At 1.5 million samples and 360 seconds of cloud motion it is 1.9378%. Varying the footprint from 0.00002 to 0.0008 rad yields 1.9336–1.9393%. A static approximation is reasonable during the yard sequence.

## What the hull returns

A transparent binder with refractive index 1.5 reflects about 4% at normal incidence. Pigment supplies much of the remaining visible color. Bare conductors return light through a colored specular lobe. The table uses measured complex refractive indices and the normal-incidence Fresnel power fraction ((n−1)²+k²) / ((n+1)²+k²), integrated against the ε Eridani spectrum.

| Bare surface | Photopic fraction | Reflected / incident linear RGB |
|---|---:|---|
| Aluminium | 0.914 | 0.908, 0.916, 0.922 |
| Iron | 0.516 | 0.529, 0.513, 0.494 |
| Titanium | 0.586 | 0.616, 0.580, 0.542 |
| Copper | 0.690 | 0.912, 0.623, 0.519 |
| Gold | 0.780 | 1.011, 0.732, 0.353 |

The red value above one for gold comes from the signed RGB color transform. Spectral reflectance remains below one. Clamp or gamut-map the RGB result for a bounded shader. Oxides, paint, roughness and grime all affect flight hardware.

[NASA RP-1121](https://ntrs.nasa.gov/citations/19840015630) gives solar absorptance and room-temperature thermal emittance of 0.17 and 0.92 for Z-93 white paint, 0.96 and 0.88 for NS-7 carbon black paint, and 0.16 and 0.03 for buffed aluminium. [NASA's thermal-control guidance](https://www.nasa.gov/smallsat-institute/sst-soa/thermal-control/) explains why both dark and white paints can reject heat. These are reference coatings under solar illumination. The hot circuit in the story requires a separate material assumption.

### When a radiator becomes visible

The [engineering study](../engineering/README.md) assumes emissivity 0.88 and 1,320 K at the working faces. For this optical estimate assume the same emissivity across the visible band. Integrating Planck radiance with the CIE observer shows why a single hot bank can stand out even in stellar daylight.

| Temperature | Emitted power per face | Visible luminance | Emissive scene RGB, negatives clipped |
|---:|---:|---:|---|
| 1,000 K | 49.9 kW/m² | 2.36 cd/m² | 0.0013, 0.00001, 0 |
| 1,200 K | 103.5 kW/m² | 123 cd/m² | 0.056, 0.003, 0 |
| 1,320 K | 151.5 kW/m² | 755 cd/m² | 0.320, 0.028, 0 |
| 1,400 K | 191.7 kW/m² | 2,146 cd/m² | 0.863, 0.093, 0 |
| 1,570 K | 303.2 kW/m² | 14,052 cd/m² | 5.106, 0.769, 0 |

Raising the temperature from 1,320 to 1,570 K doubles thermal power per area while increasing visible luminance almost nineteenfold. A louver, its backing and the hidden hot face may sit at different temperatures. The film's activity controls are staging variables. These numbers give a scale for actual emitting faces.

### Practical lights

A circular diffuse aperture of radius a and luminance L facing a parallel receiver at axial distance d gives **E = π L a² / (d² + a²)**. With a 1 m² aperture and scene RGB (23, 26, 27) × 0.458 × 0.76, the luminance is about 76,400 cd/m². This is a 240,000 lumen floodlight, giving 761 lux at 10 m and 7.6 lux at 100 m, or 2.13% and 0.021% of the key. A small luminous label can clip on camera while contributing very little to a distant hull. For an oblique aperture, the projected source area and the receiver cosine both matter. The calculation assumes no baffles or beam optics.

## Through a camera

Two NASA plates show how much detail survives on either side of a hard shadow. These are edited JPEGs with EXIF intact. The numbers are median display codes using Rec. 709 weights on the stored channels. Coordinates in [the measurement script](photometry.py) refer to the original pixel dimensions.

| Plate | Capture | Selected medians on a 0–255 scale |
|---|---|---|
| [ISS067-E-362302](https://www.nasa.gov/wp-content/uploads/2023/03/iss067e362302.jpg) · [local file](../../research/plates/docking.jpg) | Nikon D4, 56 mm, f/11, 1/500 s, ISO 200, EV100 14.89 | Open sky 1, folded insulation 23, shaded skirt 56, sunlit skirt 243 |
| [Station in 2018](https://www.nasa.gov/wp-content/uploads/2020/11/iss-7.jpg) · [local file](../../research/plates/station.jpg) | Nikon D3X, 70 mm, f/8, 1/640 s, ISO 200, EV100 14.32 | Open sky 4, right array 41, left array 94, radiator 245 |

On the lower pale skirt in the first plate, inverting only the sRGB display curve gives a ratio of 22.6 between the two patches. The original tone curve, exposure processing and angles of the surfaces are unknown. This measures displayed contrast. Earth fills a different fraction of the sky and the photographs cannot calibrate Edda's albedo.

**Shadow sharpness.** The full geometric transition behind a straight edge, measured on a perpendicular receiver, is about twice the gap times tan α. At gaps of 1, 10 and 100 metres that is 6.8 mm, 6.8 cm and 68 cm. At a 40° horizontal field of view and 1,920 pixels, a 68 cm transition spans about 1.8 pixels at 1 km and 0.09 pixels at 20 km. Close contact remains sharp. The [shutter](../../src/movie.cpp) separately integrates motion. A 145° shutter at 24 fps lasts 1/59.6 s, appreciably longer than either ISS exposure.

**Why the sky goes black.** Using the [visual magnitude zero point](https://arxiv.org/abs/1405.4209) of 2.54 × 10⁻⁶ lux, a magnitude-zero point concentrated in one centre pixel at that field of view contributes at most 0.00205 scene luminance. Magnitude three gives 0.000129. Optical spread and motion distribute this energy further. A field of visible stars in a bright exterior is an exposure choice.

The [NASA SVS 4851 map](https://svs.gsfc.nasa.gov/4851/) encodes a linear image with stylized stellar footprints. In the [local Earth-view catalog](../../research/Credits.md), the 15 sampled stars brighter than magnitude one have median peak texture luminance 2.01. The 357 sampled stars from magnitude four to 4.5 have median peak 1.78. The fainter stars take up fewer texels. A background-subtracted 11 × 11 texel aperture at each position gives median multipliers of 9.8 × 10⁻⁶ and 2.0 × 10⁻⁶ respectively to match total point-source flux. This spread precludes a single physical scale factor. The film retains extra visibility in the brightest cores. This check concerns the supplied chart as seen from Earth. It omits the change of viewpoint to Rán.

## Reproduce the measurements

Run from the production root after preparing the [reference media](../../research/Credits.md) and the sky, moon and cloud buffers. The spectral script uses NumPy, with Pillow for the JPEG measurements. The angular integral uses the renderer's GLM headers. The fit uses SciPy. Downloads go into the workshop and the spectral script checks their SHA-256 digests. Omit the two optional switches to run the spectral estimates without local plates or sky maps.

```sh
export OPENBLAS_NUM_THREADS=1 OMP_NUM_THREADS=1
python3 design/physics/photometry.py --fetch --plates --stars
g++ -std=c++20 -O2 -Isrc -Iworkshop/tools/usr/include design/physics/skylight.cpp -o workshop/transport/skylight
workshop/transport/skylight 1500000 .0004 0 workshop/transport/model.f32
python3 design/physics/fit_lights.py workshop/transport/model.f32
workshop/transport/skylight 6000000 .0004 0
```

The sky arguments give the number of directions, angular footprint in radians, scene time in seconds and optional binary output for the fit. Small numerical differences and different ordering of ring directions are possible across compilers and solver versions.

**Data credits.** MUSCLES v22, [MAST collection](https://doi.org/10.17909/T9DG6F), [CC BY 4.0](https://creativecommons.org/licenses/by/4.0/), [France et al.](https://doi.org/10.3847/0004-637X/820/2/89), [Youngblood et al.](https://doi.org/10.3847/0004-637X/824/2/101) and [Loyd et al.](https://doi.org/10.3847/0004-637X/824/2/102). The [release notes](https://archive.stsci.edu/hlsps/muscles/hlsp_muscles_readme.md) describe the model splice and bolometric correction. CIE 2019, [colour matching functions](https://cie.co.at/datatable/cie-1931-colour-matching-functions-2-degree-observer). Optical constants from [Rakić 1995](https://doi.org/10.1364/AO.34.004755) and Johnson and Christy [1972](https://doi.org/10.1103/PhysRevB.6.4370) and [1974](https://doi.org/10.1103/PhysRevB.9.5056), via the [refractiveindex.info database](https://refractiveindex.info/). Stellar catalog comparison uses David Nash's [HYG 4.2](https://www.astronexus.com/hyg), [CC BY-SA 4.0](https://creativecommons.org/licenses/by-sa/4.0/), and the [Gaia coordinate transformation](https://gea.esac.esa.int/archive/documentation/GDR3/Data_processing/chap_cu3ast/sec_cu3ast_intro/ssec_cu3ast_intro_tansforms.html). The catalog-derived measurements carry the same share-alike terms.
