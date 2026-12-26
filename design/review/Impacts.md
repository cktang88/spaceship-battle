# TARE · Where the light comes from

**Keep the recessed flashes in shots 11 and 26.** Weir's second flash once hid the edge that should have interrupted it. Now that edge stays sharp. Light reaches the sloping panel beside the recess and an orange plume follows.

I compared spaced frames from the B36 survey, B39 ignition and breach studies B40–42 and B44–45. Frames count from zero within each [shot](../Edit.psv). The [earlier review](Optics.md) describes different exposures and geometry.

## What survives the flash?

| View | Observation |
|---|---|
| 11 · Shoal | In B42 at 69 the moving focus has passed the breach. The spray stays attached. At 77 the second flash is a sliver under a dark lip. Its ejecta clear the lip by 81. |
| 14 · Lead ark | In B41 the path reaches the field by 27. The white return hides two forward bays at 39. Their ribs reappear by 51–63. The edge shrinks and cools through 123. |
| 17, 20–22 · Crossfire | The station rim and pale clouds anchor the B36 wide views. In 22 repeated orbs and rings compete with the procession. Side-visible tracks need emitters or scatterers along the path. Their brightness is fictional. |
| 23 · Harrow | The B41 upper vent at 66–73 exposes dark machinery against hot material. The fin masks the second flash. In B42 at 72–80 the crossing brass and blue lines still distract from the moving structure. |
| 25 · Convoy | B40 shields hold the same bright oval between hits. Thinner fields in B41 at 68–108 let the eye follow the crossings. The middle ark passes below frame during its two hits around 73. |
| 26 · Weir | All five near banks remain countable at B41 frame 100. In B42 at 118 the bright point sits deep inside the recess. In B45 a broken orange line crosses the shoulder at 113. The thinning spray uncovers the sloping deck by 148, as it did at 158 in B44. The separation alone is too small to read at this scale. |
| 39 · Sounding | The dark gaps between stations survive ignition at B39 frames 11, 31, 51 and 71. At 720 pixels wide the second glint sits about eight pixels left of its fitted mouth. The [revision](../../src/direction.inl) uses measured lips and the material shader’s [five control times](motion/DriveLight.md). |

The four outer glints appear inside the upper right, upper left, lower right and lower left throats at B42 frames 16, 34, 52 and 70. In B41 all are dark at 88. By 99 the central return is lit. The six small reserves stay dark in these samples. The centre peaks near 96–97, between B41 samples.

The [plate test](impact/plates.py) counts pixels with all RGB channels at least 245. In 11/72, inside 34–62% of width and 20–70% of height, this covers 6,108 of 54,069 pixels in B36 and two of 28,470 in B41. Those surveys differ in size and sampling. The following pairs share 696 × 292 dimensions.

| Shot / frame | Near-white pixels, whole B40 frame | Whole B41 frame |
|---|---:|---:|
| 11 / 78 | 255 | 2 |
| 23 / 73 | 422 | 24 |
| 26 / 100 | 8,017 | 134 |
| 26 / 118 | 1,616 | 23 |

In the last pair the bow patch falls from 241 to 110 mean 8-bit luma. The bevel becomes visible. The fixed patch uses x = 570–618 and y = 174–215 in the 720 × 302 reference frame, rescaled to the plate. Physical luminance requires the [linear illumination model](../physics/Photometry.md).

## Does the effect stay on its source?

The [nine sites](impact/sites.py) lie within 0.43 mm of an M39 detail-2 triangle before the intentional outward offset. In [the effects](../../src/effects.inl), each vent follows its fragment, secondary lamps cast shadows and delayed sparks wait for release. All nine sites registered on the correct body at 250 ms.

At the cut from 11 to 12, Shoal has been breaking up for 3.49 s. The older wide view replaced both jets with one larger spray 200 m below the ship origin. The two views now call [the same rupture](../../src/direction.inl) with the same clock, throttle and ejecta seeds.

An emitting ellipsoid can extend behind the wall. The [valve plane](../../src/plasma.inl) clips the main column and seven subsidiary jets. Rays ending short, stopping on the plane and passing parallel behind it return zero light. A fourth crossing from the exposed side gives transmission 0.768 at 500 ms.

**How bright is the spill?** At age 26 ms, Weir’s primary lamp gives about 450,000 lux at 100 m and 50,700 lux at 1 km on a normal, unobstructed receiver. On the [yard scale](../physics/Photometry.md#rán-sets-the-exposure) multiply the stellar 35,682 lux by 18.02 / 1.316893 and by R² / (R² + d²), using R = 340 m.

For a [rough energy check](impact/spill.py), extend the lamp law beyond its programmed distance fade. The inverse-square coefficient gives an equivalent luminous intensity. Assume equal intensity in every direction, before obstruction. Integrating the four vents gives 279 billion lumen seconds. The longer preheating cue adds 334 billion. Their combined equivalent is **6.13 GJ** at an assumed 100 lm/W or 0.90 GJ at the 683 lm/W theoretical ceiling. This check covers the light cast on the set. The visible jets and streaks have separate brightness controls, so it cannot close the energy budget.

The [lighting pass](../../src/shading.inl) tests one ray to the lamp centre. The radius softens falloff but supplies no penumbra. Overlapping jets composite in construction order. Streaks test opaque depth, ignore attenuation by intervening jets and inherit some rotation from the parent vent. The colour is authored. It cannot establish a plasma temperature.

## Does Harrow eclipse the second flash?

In B42 frame 81, Writ’s white point clears the foreground edge. Harrow misses all 49 test rays on every sampled frame from 66 to 86. The intermediate B45 eye moved (26, 12, −30) m. At 78–84 a narrow edge lies beside the bright source. By frame 96 the expanding fan still leads back to a small, bright contact. The two dimmer drive mouths retain dark centres and the sixteen distracting soft spots have gone.

**B46 sight line.** The [camera](../../src/direction.inl) now moves (95, −23, −100) m. I traced the final rays across a disc of radius 8.2 m at the contact against the clipped M39 hulls, nearby debris and clock hardware. Harrow’s fourth section interrupts all 49 rays from 66 through 81. On 80 and 81 it lies 596 and 576 m ahead of the source on the central ray. All rays clear Harrow by 82. Individual chips cross the central ray at 83 and 86. These are geometric samples at frame centres. Diffuse spill, jets and shutter motion can still reveal a hidden source.

The [fragment motion](../../src/effects.inl) now draws transverse velocity samples in an explicit order. The old constructor could swap them across compilers. That moved the foreground edge far enough to change the result.

## Can one pulse interrupt an unrelated one?

In B40, shot 22 jet 80 switched six times during one event. At 25/76 two jets disappeared at ages 0.18 and 0.15 seconds. A per-frame limit assigned jets in list order. The [engagement](../../src/blocking.inl) now selects events by serial and cycle, evaluates pressure at onset and anchors the first return to the endpoint. Shield hits have local reactions. The scripted strike in 14 produces no hull fragments.

The [timing test](impact/events.cpp) samples 504 frame centres at 24 fps with the shields in place. A new jet older than one frame plus 1 ms is late. Disappearance before 0.90 s is early. The fastest cycle expires at 0.976 s. Events already live at a cut count toward the total. Neither edit boundary is a failure.

| Shot | Jet runs | Late / early | Peak jets | Peak distortions | Ward hits in train order |
|---|---:|---:|---:|---:|---|
| 22 | 25 | 0 / 0 | 8 | 6 | 2, 6, 2 |
| 25 | 7 | 0 / 0 | 2 | 8 | 3, 3, 3 |
| 27 | 0 | — | 0 | 1 | None |

These counts cover the engagement routine only. The fleet, eight staged bursts in 22 and drone losses are omitted. Shot 27 evaluates declining pressure at onset but supplies no jet continuity evidence here.

A pulse reaches the target at phase 0.83 / 2.12. Its return starts at phase 0.42, about 48–168 ms later. This delay describes local response. It gives no measurement of propagation speed. The field shader evaluates the first visible ellipsoid crossing. Far-side events can remain hidden even outside the opaque hull.

## What can the broken Weir afford?

The first [heat return](../engineering/README.md#the-severed-return-in-shot-26) reaches its 420 GJ threshold at 185.12 seconds. A pressure joint opens. The second Weir at 225.56 seconds has a separate failure mechanism.

For a check, distribute 7.8 million tonnes uniformly per metre of keel. Clip the nominal [cut stations](../../src/fracture.hpp) to the ship ends at ±0.5 lengths. The five mass fractions are 0.174, 0.212, 0.172, 0.225 and 0.217. Give them indices h from −2 to 2. The weighted mean of h is 0.099 and its variance is 1.991199.

- B40 gave adjacent pieces 55.286 m/s of relative axial velocity. This component alone required 23.74 TJ in the centre of momentum, over 56 times the joint threshold.
- The revised speed is 0.53 × (h − 0.099) m/s along the keel. Net axial momentum change vanishes for these assumed masses. The RMS speed is 0.748 m/s. Half the mass times the mean squared speed gives **2.18138 GJ**, or 0.519% of the threshold.
- A smooth 0.32 s release adds 84.8 mm of relative displacement at the end of the ramp. At the end of the shot, 3.88 seconds after the failure, the release alone contributes **1.9716 m**. B41 still included small transverse components. The estimate uses the axial revision.

**What if there is more mass amidships?** As a sensitivity test, taper the mass per metre in proportion to 1 − 4x², with x in ship lengths from the centre. Integrating this distribution over the five intervals gives a mean index of 0.122. The centring correction must change with it. Relative energy falls to 1.46 GJ. The [room ledger](../engineering/README.md#what-is-established-here) assigns ownership of equipment but cannot tell us which piece carries each kilogram.

**What keeps it moving?** The old path demanded 10.93 GN at failure and ran 9.90 m off a free coast by 189 s. The [revision](../../src/blocking.inl) follows the release tangent (186.805, −18.397, −32.288) m/s. Each section centre inherits its velocity from [the pre-existing rotation](../../src/production.inl). The pieces keep turning at (3.471, −0.236, 2.306) mrad/s as their centres coast. This adds 18–20 mm of separation along the original keel.

**Can one crack do that?** The threshold is a thermal inventory. Mechanical work needs a source. Summing the momentum changes of the first three pieces gives the largest impulse across any division, **2.543 GN s**. The peak slope of the ramp is 1.5 / 0.32 per second, implying 11.92 GN. The hypothetical [500 MPa allowance](../engineering/drive/README.md) would require 23.84 m² of net load path there.

The last nominal division is 1.06 km along the keel from the failed shoulder. Even at an assumed 5 km/s a stress wave needs at least 0.21 s to reach it, about five frames. All four openings start together. Independently preloaded joints tripped by a common isolation signal could explain this staging. The animation does not solve crack propagation or account for plastic work.

**What about the debris?** The [vent](../../src/effects.inl) revision cuts solid debris to a tenth of its former linear scale. The largest dimension drops from 20.7 to 2.07 m. The fastest piece travels 635 m/s relative to the valve. Fill all 86 bounding boxes with 2,500 kg/m³ material and the estimate is 32.2 tonnes and **2.00 GJ** of translation. Treating rounded fragments as ellipsoids lowers this to 1.13 GJ. With the box estimate, the sum of momentum magnitudes is 9.60 MN s, enough for at most 1.23 mm/s of whole-ship recoil. This excludes spin and unresolved spray.

**Would that explain all four casualties?** [Shoal](rupture/) separates into two intact assemblies during a 270 ms impulse and then coasts. Harrow and Writ keep accelerating after release. The quadratic displacement in [the breakup routine](../../src/effects.inl) adds a term of magnitude 1.04 × factor² × |tide| × (0.53 + 0.40 × sample) to each outer section’s acceleration. With the scene’s kilometre units converted to metres, its possible range is 39–69 m/s² for Harrow and 25–43 m/s² for Writ. The corresponding scenes require continued work by the fictional field. The short light from a vent cannot explain those trajectories.

## How long should the light last?

The contact flash begins rising 120 ms before release, about three frames of preheating. The spray starts only after release. The local column multiplier falls to 6.08% after one second and 0.635% after two. Its projected area grows. At fixed viewing distance a crude proxy for total light is the product of that multiplier and the squared jet radius. It peaks near 0.77 s. By the 4.7 s cutoff this product is 0.41% of peak. It ignores opacity, source orientation, changing internal structure and the aperture. The cutoff removes a faint residual in this approximation.

Solid fragments can remain luminous on a different clock. A grey sphere radiating freely to a cold sky takes approximately

```text
t = density × heat capacity × radius × (1/T_final³ − 1/T_initial³) / (9 × emissivity × σ)
```

to cool between two temperatures. For an assumed density of 2,500 kg/m³, heat capacity of 800 J/(kg K) and emissivity 0.88, a droplet of radius 1 mm cools from 1,570 K to 1,200 K in 1.43 seconds. A 1 cm radius gives 14.3 seconds. The [visible luminance](../physics/Photometry.md#when-a-radiator-becomes-visible) falls from about 14,052 to 123 cd/m² over that temperature interval. This simple bound neglects phase changes, self-shielding and external heating. Rapid fading is credible for fine droplets. A single expiry time for gas, molten spray and metre-scale fragments would require further justification.

## Repeat the checks

From the repository root, point `TARE_MESH_DIR` at the M39 production meshes. The display comparison uses local workshop plates. Only the site check and the optional eclipse test need mesh files.

```sh
source environment.sh
export TARE_MESH_DIR=workshop/meshes
if [ -d workshop/m39/workshop/meshes ]
then
    export TARE_MESH_DIR=workshop/m39/workshop/meshes
fi
mkdir -p workshop/sparks
nice -n 14 python3 -B design/review/impact/sites.py
nice -n 14 python3 -B design/review/impact/plates.py
nice -n 14 python3 -B design/review/impact/spill.py
nice -n 14 g++ -std=c++20 -O0 -fopenmp -Isrc -Iworkshop/tools/usr/include design/review/impact/events.cpp -o workshop/sparks/recheck -l:libembree4.so.4
nice -n 14 workshop/sparks/recheck
TARE_QUICK_BVH=1 nice -n 14 workshop/sparks/recheck --eclipse
```
