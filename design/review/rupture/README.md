# Why does Shoal part in two?

At **01:55.375** in the early edit, shot 11 frame 105, five nearly equal blocks bent away from one another. They each had a different rotation and a sustained acceleration tied to their section index. A damage event at the upper return had somehow broken every load path along a 934 m ship at once.

The [incident report](../Hearing.md#j03-and-j05--suppose-neither-side-shoots) gives the immediate reason for the strike. Shoal is drawing the bronze eye to its near stop. The Compact has to interrupt that pull before the remote disposal option disappears. Keeping the propulsion section, sensing bow and their broken relationship recognisable lets the wider view show exactly what stopped working.

The revised [cut](../../../src/fracture.hpp) keeps the five mesh sections. They locate the two damaged utility returns. Sections 1 and 2 move together. Sections 3 through 5 remain attached to the long sensing bow. The oblique joint just aft of the first return opens across the hull. Its centre station is 106.476 m behind midships. A few charred edges catch the light around the opening. The three intact seams keep their original finish and no illuminated webs are inserted there.

The [surface audit](../seams/Surface.md) checks the cuts against the unbroken skin. At all three mesh resolutions only 11,592 interior triangles are exposed to possible view across the two faces. The [bay survey](../seams/Webs.csv) puts the nearest exposed utility face 1.17 m behind this cut. Which faces can actually be seen depends on the camera and the overhang.

## What throws hundreds of thousands of tonnes apart?

The fictional field applies an axial impulse across a failing shear connection. The two vent flashes follow the break. If escaping fluid alone caused this motion, it would have to impart over five billion newton-seconds to each assembly. There is no exhaust model supporting that interpretation.

The [ship register](../../ships.psv) gives 472,000 tonnes for a complete Shoal. The [motion model](../../../src/rupture.hpp) treats the large assemblies as uniform line loads along the keel with an equivalent rectangular cross section 117 m deep. This is half the ship’s overall height. Outriggers occupy much of the nominal envelope. There is no measured internal density map for this fictional vessel.

| In the coasting hull frame | Aft | Forward |
|---|---:|---:|
| Occupied axial interval | −467 to −106.476 m | −106.476 to 467 m |
| Mass | 182,192 t | 289,808 t |
| Centre from midships | −286.738 m | +180.262 m |
| Final velocity | −28.244 m/s | +17.756 m/s |
| Rotation about local Z | +0.035387 rad/s | −0.009330 rad/s |
| Linear impulse | −5.146 GN s | +5.146 GN s |
| Spin angular impulse | +77.187 GN m s | −77.187 GN m s |

For span `L`, depth `D` and mass `M`, the polar inertia here is `I = M (L² + D²) / 12`. Equal and opposite impulses `J` act 15 m above the common centreline. Each assembly rotates by the angular impulse `−15 J` divided by its own inertia. The centres drift along the original axis, so the relative orbital angular momentum is zero. This leaves the two opposing spin terms. The later blast on the other side is a local loss of utility fluid and adds no further scripted kick.

Velocity rises as `3u² − 2u³` with `u` increasing from zero to one over 270 ms. The peak force on each side is **28.59 GN**. After this interval both assemblies coast. The separation costs **118.35 GJ** in translation and **1.73 GJ** in rotation in this frame. These figures cover the two large assemblies. The calculation excludes crushing, heating, chips, escaping fluid and the energy source for the invented field. The drive’s optical return fades with a 132 ms time constant. Its fading light carries no additional scripted thrust.

**Could the web carry that impulse?** A scale check against the [drive study](../../engineering/drive/) helps. Its illustrative 500 MPa axial allowance would require 57.2 m² of sound load-bearing section for the 28.59 GN peak before bending or dynamic amplification. The [central service bay](../seams/M39.csv) is 58 × 64 m, a bounding volume containing mostly open space. A 1% solid fraction across this area would demand 770 MPa. At 5% it would demand 154 MPa. The bay alone does not demonstrate either fraction. Even if all the peak force went through the full rectangle, the eccentric application would add a bending moment of about 429 GN m. An external shear separated across both masses can still impart opposing impulses as their structural connection fails. The story makes this coupling an assumption.

## What if the drive end is heavier?

The mass split is the most consequential engineering assumption here. With 43.6% of the mass aft instead of 38.6%, the same scripted velocities would move the combined centre backwards at 2.30 m/s relative to the programmed coast. If the field still produces 46 m/s relative motion and zero net axial impulse, the velocities need to become −25.944 and +20.056 m/s. Translational energy would rise from 118.35 to 122.80 GJ. The formula for an aft mass fraction `a` is `M a (1−a) v_relative² / 2`. Changing the internal distribution would also require locating the pivots and recalculating inertia.

Varying the equivalent depth alone from 58.5 to 234 m while keeping the scripted axial mass fractions and torque arm changes the aft final angular rate from 0.0381 to 0.0275 rad/s. The corresponding forward magnitude changes from 0.00962 to 0.00833 rad/s. Both extremes retain positive separating rates in the geometric test below.

## Could opposite rotations grind the teeth together?

Test against the actual stepped surface through the ship. Let its axial position be `x = f(y,z)`. The cut profile is piecewise linear across strips. The [probe](check.cpp) checks every triangle edge against the sheet at its ends and each crossed knot, including all three mesh resolutions, both sides, the webs and the outer skin.

Let `s` be the integral of the velocity ramp in seconds. For a point at instantaneous coordinates `(X,Y)` relative to its moving assembly centre, the rate of change of signed axial offset from the stationary tear is

```
d(x − f) / ds = v − ω (Y + X ∂f/∂y)
```

Rotation about local Z leaves `z` and the distance to this axis unchanged. For radial bound `R` and maximum reachable slope `K = max |∂f/∂y|`, the outward rate on either side is therefore at least `|v| − |ω| R √(1 + K²)`. Positive rates give a continuous bound between samples because the sheet itself is continuous, even at a change in slope. Initial floating-point excursions reduce the reported separation by the measured amount on each side.


| Measured over all three mesh tiers | Aft | Forward |
|---|---:|---:|
| Radius from pivot | 216.015 m | 316.343 m |
| Maximum slope in Y | 0.65425 | 0.74597 |
| Minimum outward rate per second of integrated release | 19.109 m | 14.074 m |
| Initial excursion past the torn surface, at most | 0.015 mm | 0.015 mm |

At frame 105, axial travel from the opposing impulses is 80.54 m. Allowing for rotation, the signed axial separation is at least 58.10 m before world-coordinate rounding. This bound applies at equal transverse coordinates on opposite sides of the fixed profile. The Euclidean minimum between arbitrary vertices is a separate quantity. At the first frame centre after release the ideal lower bound is only 0.54 mm, comparable to rounding when adding the much larger world coordinates. Submillimetre contact at the instant of failure is unresolved.

## Does the wider view undo the break?

In the B49 wide take at frame 50, the two sections lined up on screen and masked the opening against Edda’s rings. The end of shot 11 had clearly separated them. In shot 12 the new camera’s axial position changes from −4.187 km to −1.187 km relative to the moving centre. The view now aims 1.20 km along the direction toward the Compact, down from 2.04 km. This leaves the wreck in the lower third while clearing the line of sight across the cut.

The [timing samples](Takes.csv) use zero-based frame numbers in each shot. On every shot 12 frame the test projects the full-detail mesh vertices onto nine screen axes, 12° apart and centred on horizontal. The largest signed gap between the projected intervals is a conservative certificate when positive. A negative value on all nine axes gives no certificate. The measurement uses the 1,920 px lens before optical streaks, exposure integration, field effects or obstruction by a third object. The opening between two corresponding points at the centre of the joint is also listed. Those points can separate even when the silhouettes overlap.

**All 168 frame centres in shot 12 clear this test.** The projection leaves at least 14.72 px between the two full-detail meshes. In the last close view the gap measures 116.68 px. After the camera change it contracts to 14.73 px at frame 0, widens to 42.16 px at frame 48 and reaches 114.27 px by frame 167.

The probe samples all 312 frame centres and evaluates both cameras again at the exact cut instant of 93 s. Both cameras return identical transforms there. Within each surviving assembly every section shares the same transform. Over 252 post-release frame centres the largest mass-centre drift from the scripted coast is 0.38 mm. At each post-release sample and the additional cut checks, one conservative separating axis compares each assembly’s enclosing box with each intact picket’s design envelope. The minimum among 2,368 comparisons is 550.94 m. This is a local check against neighbouring pickets. It excludes chips, tethers, other classes and movement between samples.

## Repeat

Run from the project root after [building the meshes](../../../BUILD.md). The probe needs the three picket meshes, the manifest and the edit. It creates no pictures or textures. The [separate surface check](../seams/Surface.md) also covers other hulls.

```sh
source environment.sh
export TARE_MESH_DIR=workshop/meshes
if test -f workshop/m39/workshop/meshes/picket2.dat
then
    export TARE_MESH_DIR=workshop/m39/workshop/meshes
fi
mkdir -p workshop/rupture
g++ -std=c++20 -O1 -fopenmp -Isrc -Iworkshop/tools/usr/include \
    design/review/rupture/check.cpp -l:libembree4.so.4 -o workshop/rupture/check
OMP_NUM_THREADS=1 workshop/rupture/check > workshop/rupture/takes.csv
```

