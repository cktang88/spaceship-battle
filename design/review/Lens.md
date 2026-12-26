# TARE · Does the intake bend the right light?

**Keep the new foreground test and horizon fill.** In the B47 proofs the Weir keeps its continuous deck through shot 31 and the false string of lights disappears inside the shadow in 42. The sharp crescent through the outer disk in 43 follows Edda’s limb. Blurring the crescent would erase a real change of background.

I compared the B44 and B47 stills at 784 × 328, then tested the [ray code](../../src/gravity.inl) with a [standalone probe](lens/check.cpp). Frame numbers below start at zero within each shot. Coordinates use the upper left of that test gate. The B46 shot 18 plate at frame 138 is 1920 × 804. The additional B48 proofs below use a 1088 × 456 gate. These samples establish the specific corrections below. They cannot establish freedom from flicker throughout the full cut.

## 31 · Why did the deck split before the fracture?

At frames 138, 145 and 152, a discontinuity ran down the Weir at roughly x = 168, 194 and 218 on the middle row. A farther copy of its own vents floated over the hull. Those columns match the sightlines perpendicular to the direction of the intake. The old test took distance to closest approach as the depth of the aperture. At grazing incidence that number tends to zero and allows an immediate second intersection with the foreground hull.

For an eye distance D and a ray at angle θ from the centre direction, three different lengths matter.

| Measurement | Value | Use |
| --- | --- | --- |
| Distance along the ray to closest approach | D cos θ | Construct the impact vector |
| Impact parameter | D sin θ | Select the bending curve and its taper |
| Distance along the ray to the transverse plane through the centre | D / cos θ | Reject nearer hulls and start the outgoing ray |

The centre-to-hit distance on the plane is D tan θ. The 7.89-radius taper ends at **13.831 km of impact parameter** at full opening. Its footprint on this plane depends on the observer. The field also fades at grazing angles. In a synthetic test spanning 0° through 88.9° in 0.1° steps, every surface placed 1 m before the plane stayed visible. Of the same 890 directions tested 1 m beyond it, 521 fell inside the aperture for D = 10 km and critical radius 1 km.

## 42 · Could the second ring be a photon image?

The [Goddard light paths](../../research/plates/light-paths.jpg) show how images of the rear disk can wrap around the shadow. Their projected radii depend on the emitting gas and observer. This particular dotted line came from a numerical discontinuity.

The table stores inverse radius u = Rₛ/r. On a captured path, u approaches 1. The next unfilled sample used to be zero, the value for infinity. Linear interpolation through that gap crossed the entire luminous disk. B47 fills the remaining samples with 1. Of 2,048 rows below critical impact, 1,920 reach the horizon within the tabulated 3.1π radians. The probe checked every later cell in those rows. The remaining paths run out of tabulated angle close to the unstable orbit.

At frame 78 near (453.5, 118.5), the impact parameter is about 0.53276 critical radii. Interpolating the former step would give u ≈ 0.322 on the nearest calculated path, inside the emitting band. Sampling the corrected two-dimensional table gives **0.99912**, well outside it.

| Local frame | Bright points in the B44 shadow | B47 |
| --- | ---: | ---: |
| 38 | 46 | 0 |
| 58 | 59 | 0 |
| 78 | 74 | 0 |

These are pixels with red code ≥ 100 in the upper strip 240 ≤ x < 556 and 0 ≤ y < 158, further restricted to impacts of 0.49–0.68 critical radii. The mask avoids the lit carrier prongs below. Camera poses use exposure centres without vibration. The two proof sets have different display treatment, so the ray test is the stronger evidence.

## 43 · A crescent and a white arc

At y = 240, intersecting the outgoing ray with a unit sphere at [Edda’s bearing and distance](../physics/Photometry.md) puts its limb at the following positions. The test records the direction from the actual lens routine and excludes camera shake.

| Frame | 60 | 70 | 80 | 90 |
| --- | ---: | ---: | ---: | ---: |
| Limb x | 616.29 | 614.10 | 611.81 | 609.37 |

In the B47 neutral monitor images all three channels round to 255 over 2.45–2.47% of shot 43. The corresponding shares in shot 33 at frames 3, 50 and 97 are 3.01%, 3.82% and **5.28%**. Shot 42 rounds to white over less than 0.005% in the three samples. The [monitor shoulder](../../src/develop.inl) reaches the highest eight-bit code at finite radiance. The [exhibition curve](../../src/print.inl) has its own response.

**B48 recheck.** In 28/90 the dark centre stays within the mechanical socket. The distorted image in 29/20 wraps smoothly around the forming disk. The Weir’s spine remains continuous under the shield in 31/96. At 42/140 a faint broad arc is visible between the prongs. The induction wave in [shot 42](../../src/direction.inl) predicts a radius of 605 m and a crest passing through test pixels (410,81), (520,14) and (700,45). All three points fall on the amber arc. It is a foreground effect. Across the upper arc in 33/84 the hot filaments remain distinct. In 43/47 and 43/96 they retain a compact white core surrounded by warm striations. These are different frames and gates from B47, so the table records the new samples separately.

| Shot / frame | All channels ≥ 253 | All channels at 255 |
| --- | ---: | ---: |
| 28 / 90 | 0.009% | 0.001% |
| 29 / 20 | 0.022% | <0.001% |
| 31 / 96 | 0.004% | <0.001% |
| 33 / 84 | 0.332% | 0.012% |
| 40 / 72 | 0.061% | 0.021% |
| 42 / 140 | <0.001% | <0.001% |
| 43 / 47 | 0.688% | 0.313% |
| 43 / 96 | 0.729% | 0.359% |

The camera predicts Edda’s edge in the larger 43 proofs at x = 858.73 and 843.63 along y = 333.47. In the actual monitor pixels on row 333, the first strong blue rise occurs at columns 858 and 843. The blue value there steps from 24 to 72 in frame 47 and from 13 to 90 in frame 96. Those two measurements agree with the predicted limb to within one pixel. The same deflection applies to all three channels. A coloured change of background is expected, while chromatic dispersion would require another mechanism.

## Which way does the gas move?

The [Goddard reference](../../research/plates/lensing.jpg) and [alternate inclination](../../research/plates/annulus.jpg) are scientific visualizations. They inform the relative placement of the approaching side and the upper and lower disk images. They supply no absolute exposure for this invented intake.

The disk uses azimuth atan2(x, y). Advancing phase therefore moves its texture along −N × r for disk normal N. With radial impact direction n and camera ray d, the sign of the approach is N · (n × d), equivalently n · (d × N). In a nearly edge-on symmetric pair of rays the B47 approaching side was brighter, with equal background transmission of 0.31 on both sides. Averaging across 128 phases prevents a bright filament deciding that comparison.

Two secondary cues ran backward in B47. The narrow rim weighted n · (N × d), and the [infall streaks](../../src/effects.inl) advanced along +N × r. B48 reverses the rim cross product and both the phase increment and tangent of the streaks. The probe tests the disk transfer directly. It excludes the separate streak pass.

For radius r in Schwarzschild radii, B48 uses local orbital speed β = 1/√(2(r−1)) outside r = 3. The local velocity projection enters the denominator of g, the observed-to-emitted frequency ratio. Its numerator √((1−1/r)(1−β²)) combines gravitational and transverse redshift. The velocity is held at 0.5 c for the inner taper. That short extrapolation represents plunging gas only approximately.

The probe checks g independently using coordinate angular velocity Ω = 1/√(2r³) in units of c/Rₛ. For signed axial photon angular momentum λ per unit energy, g = √(1−1.5/r)/(1−Ωλ). Holding the local emission sample fixed allows the red channel to recover g from its cubic weight. Across nine combinations of orbit and viewing direction, the B48 probe found a maximum absolute difference in g of 2.61 × 10⁻⁷. This is a specific-intensity approximation. A frequency-integrated intensity transforms with g⁴, and a real filter would integrate a shifted source spectrum. The warm palette, emissivity and initial colour remain art direction.

## 40 · Can we read the descent?

In B48 frame 72 the carrier falls against black sky between several smaller craft. At 1088 pixels across, its aft profile is visible but the nose merges into the traffic. Darkening the sky further would do little. The revised [camera](../../src/direction.inl) moves above the plane, putting the bow against the bright upper arc. At the opening the three passenger centres project to approximately (370,166), (321,318) and (199,66) on the left, with the exchange centre at (709,86).

At model second 286 the predicted bow is 1.54 critical radii from the aperture axis, falling to about 0.96 by the end of the shot. I sampled the lens along lines through the carrier at five transverse offsets from −540 to +540 m, excluding the carrier and the rest of the sky. Mean disk luminance behind midships rises from under 0.000001 in the original layout to 0.078. Two kilometres forward it reaches 0.230. This tests the source of silhouette contrast. The final frame also depends on foreground ships, the gate, hull lighting and motion blur.

## Limits and regression test

The [story](../engineering/README.md#j10--why-does-the-closer-ship-survive) establishes a remote optical image. The aperture, taper, local lighting, disk emissivity and the amount of light assigned to later crossings are artistic assumptions. Three disk crossings are allowed. The table solves a non-spinning exterior. It does not transport a physical gas spectrum through a fluid simulation.

The angular test uses the first integral (du/dφ)² = 1/B² − u² + u³, where B is impact in Schwarzschild radii. It locates the outer turning point by bisection and integrates from infinity to that point with an endpoint substitution, independently of the production time steps. Over 513 logarithmically spaced probes per range, the largest absolute deviation before the artificial taper was 0.000411 rad for 1.025–7.89 critical radii and 0.00980 rad within the strongly suppressed 1.000011–1.025 band. The suppressed band spans multiple turns of the light path. The test gives sampled errors, without guaranteeing a continuous bound.

For the separate moving-field case, I checked B46 shot 18 at frames 3, 44, 85, 126 and 138. The graphite Gannet’s two recesses and common lip stay in one silhouette. The second bevel below the earlier plate’s lower return is gone in the full-size frame. See the [silhouette review](Silhouette.md) for the prior failure.

Run from the repository root with a C++20 compiler and GLM from the [build setup](../../BUILD.md). The probe builds only the lookup table. No textures, meshes or saved frame cache are needed.

```sh
g++ -std=c++20 -O2 -Iworkshop/tools/usr/include design/review/lens/check.cpp -o /tmp/tare-lens-audit
/tmp/tare-lens-audit
```
