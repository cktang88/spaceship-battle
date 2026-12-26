# Could the reaction jets make the appointment?

[Alternate histories](../futures/Futures.html) · [Power and steering](Propulsion.md) · [Earlier starts](../futures/Hearing.md) · [The weighing rule](../Dispatch.md)

**Four point forces can fly the last 28 seconds. Four circular outlets at those same points can fire into each other.** This objection survives removal of all the surrounding hull. Move the engines onto staggered outriggers and the result changes again. That ship could take over five seconds earlier within the electrical budget. Its steering machinery, structural supports and terminal service still need work.

The film uses buried field bearings that exchange momentum with Edda, so the filmed carrier needs no such exhaust path. The alternatives below keep the recorded motion, an unoccupied carrier after the last launch, the same dry mass and the same appointment. [Run the checks](alternatives.py) to reproduce the numbers.

## A packet that meets the other engine

Keep [the four fitted centres](../engineering/drive/frames.csv), the 48 Mt dry inertia, the extra 1.68658 Mt of expendable mass and the fixed-speed allocation from the [independent steering study](propulsion.py). Give each outlet 129,600 m² of active area in a circular disk perpendicular to its instantaneous thrust. Its active radius is 203.11 m. Grant perfectly parallel flow over the entire disk at 23.579 km/s. There is no plume widening or attraction after emission in this test.

At **T+296.550 s**, emit a packet from the forward positive-Z disk. Choose the starting point so the packet crosses the moving centre of the aft positive-Z disk. Its required launch radius is **167.49 m**, comfortably inside the active face. It arrives at **T+296.779 s**. In this model the aft installation has to admit a fast stream through its own working face. A real plume would also need a clearance allowance around the machinery.

In the nonrotating local frame let P be the position of the forward centre at emission, V the translating dry centre’s velocity, n the thrust direction, u the effective exhaust speed and Q(s) the position of the aft centre s seconds later. Solve

~~~text
offset(s) = Q(s) − P − s (V − u n)
offset(s) · n = 0
~~~

The second equation puts the emitting point in the instantaneous disk. A length below its radius supplies the witness. This uses the same translating-centre convention for exhaust momentum as the point-force comparison. It includes rotation of the target during transit. A different local feed velocity, a nozzle that redirects the stream downstream, or a hollow emission pattern requires a new test.

A second packet emitted at 304.650 s from a radius of 195.96 m reaches the same aft centre at 304.879 s. Shrinking both disks to the original 51,840 m² even leaves an off-centre collision. A packet emitted 84.08 m from the forward centre at 296.550 s reaches a point 83.73 m from the aft centre. Both radii fit inside the smaller disk.

These tests use free particles after emission. A real hot plasma needs its own expansion, interaction and surface-pressure model. See [the NASA plume-flow example, C26](../../research/constraints/Index.md) and [magnetic nozzle studies P07–08](../engineering/propulsion/Sources.md#p07).

## A different ship can win the work test

The [earlier handover](../futures/Hearing.md) at T+273.98 leaves the original four positions about 0.083 PJ short even at a lower bound on the required work under the stated 99% conversion model. A larger lever can reduce the thrust needed for a given moment, although it also moves mass outward. Test both effects.

For independent signs s and k, place the four centres at **s(3500, 700, 700) + k(0, −2200, 2200) metres** in the same bow, up and transverse coordinates. Seen from the bow, the forward and aft pairs lie on parallel lines offset from the centre in opposite directions. Keep 95% of the uniform dry box and redistribute the other 5% equally among the four points. Each station then represents 600,000 t. The centre of mass stays fixed. Recompute the full dry inertia tensor including its off-diagonal terms, then solve for forces and moments again.

| Same attitude and arrival | Original centres | Diagonal outriggers |
|---|---:|---:|
| Jets take over | 279.00 s | 273.98 s |
| Common exhaust speed | 23.579 km/s | 23.658 km/s |
| Input at 99% conversion | 473.56 PJ | 476.75 PJ |
| Electrical power just before latch | 28.49 PW | 28.58 PW |
| Busiest active face just before latch | 4.62 MPa | 4.62 MPa |
| Unspent part of the 480 PJ charge | 6.44 PJ | 3.25 PJ |
| Exhaust meets another working face | Two direct hits found | Cleared in the test below |

The fixed-speed policy at the **same** 273.98 s start uses [488.43 PJ at the original centres](../futures/shoulder.csv). Thus the geometry and inertia change saves 11.68 PJ in this policy. Both cases begin with a full store and the required angular velocity. The comparison grants the earlier maneuver, launch work, instantaneous feed, a completely controllable exhaust and a route away for 99% of non-jet losses. The outrigger case still leaves about 47.68 TJ locally. The available heat capacity at handover depends on how the ship handled launch and the earlier battle.

### Will a packet ever clip a different station?

Use the whole [8,400 × 1,420 × 2,620 m reference box](../plans/fleet.csv) as an obstruction. Enclose each outlet in a sphere of radius 214.10 m, including its inactive 10%. The new arrangement needs **about 6.23 km in both transverse dimensions** to enclose those spheres, compared with 1.42 km height and 2.62 km beam on Sounding. This is a different silhouette. It would need another berth and flight-clearance review.

In this test every parallel outgoing packet clears every **other** outlet sphere by at least 990 m and the original box by at least 500 m until latch. The pressure bound is 4.79 MPa and the electrical bound is 30.05 PW. These statements apply to the four working faces and the box. The calculation leaves out their supports, nearby vehicles, intersections between two exhaust streams, passage through the source's own nozzle and conditions after custody.

The [probe](alternatives.py) uses the following margins to cover time between samples.

1. Recalculate the torque as Jα + ω × Jω, with J = 0.95 J₀ + (0.05 M / 4) Σ (|r|² I − r rᵀ). At each point apply one quarter of the translational demand and the linear, zero-sum [least-squares torque correction](../engineering/drive/dynamics.py). Integrating the common-speed mass history at 10 ms and 5 ms changes input work by less than 0.00001 PJ.
2. For clearance, allow **every** remaining central feed mass from zero through R. Use a midpoint force f at half the feed inventory, with direction n. A change of mass adds at most R|a|/8 to a single force and at most R|a × n|/8 perpendicular to n. Add the maximum fixed-mass force slope times half the cell duration to both allowances. The ratio of the perpendicular allowance to the remaining positive axial component bounds the tangent of the directional error, hence also its unit-vector chord.
3. Split the cells at every acceleration jump. Use 0.5 ms before translation and 5 ms after. For each lever multiply the torque slope bound by the norm of its correction matrix. The [angular derivative limits](../engineering/drive/sizing.csv) give a torque slope bound ‖J‖(β + 3ωα), with β, ω and α the bounds on angular jerk, speed and acceleration. During translation add (M + R)(|jerk| + ω|a|ₘₐₓ)/4 for the changing demand in rotating axes.
4. Compare each nominal ray with all other centres and the box in the emitting frame. Allow half a second of travel at up to 24 km/s times the chord error. Add the launch radius, target motion from the maximum rotation rate, and ½aₘₐₓt² for translation relative to the departing particle. Expand all three box half-widths by this allowance. A ray must miss even this enlarged box. Beyond half a second, a speed of at least 23 km/s already puts the particle beyond the diameter of the enclosing sphere with the acceleration allowance, and the gap continues to grow through latch.

### Which conditions still matter?

**Steering.** At 299 s the original four-jet allocation changes one direction by 11.74° across the angular-acceleration jump. At 279 s the outrigger allocation changes one by **153.65°** as the opening couple gives way to translation. A single finite-speed mechanical gimbal cannot follow either discontinuity exactly. Separate pre-aimed channels, switched electromagnetic deflection or a smoothed flight path would need a new force and exhaust test. [Test P03](../engineering/propulsion/Sources.md#p03) establishes a historical starting point for vectoring. Its measured angles and rates impose no ceiling on a future design.

**Beam spread.** Suppose the mass flow and axial momentum stay the same but all particles now occupy a thin conical shell at angle θ to their commanded direction, uniform in azimuth. Particle speed has to increase by 1/cos θ and kinetic work by 1/cos² θ. Even before checking clearance again, the outrigger case exhausts the 480 PJ store at **4.72°** if 99% of the electrical input reaches particle motion. This is a particular velocity distribution. A plume with a wide, faint tail can have a different energy penalty.

**Supports.** At latch, each outrigger transmits about 568 GN after subtracting the force needed to accelerate its assigned mass. The shortest straight links back to the box span 1,775 or 2,198 m. Size independent axial links by static equilibrium, ignoring their own inertia. Each load path needs material mass at least force × length divided by allowable stress per density. The sum of those force-length products is 4.52 × 10¹⁵ N m. Even assigning all 1.349 Mt of [department 02](../plans/bays.csv) to these links would require about **3.35 MJ/kg** of allowable specific strength, before joint losses or buckling. This estimate uses the triangle inequality and the shortest distance to any attachment. The actual member directions can be worse. Moving that much hardware into the arms changes the inertia again. [C16–18 and C39](../../research/constraints/Index.md) describe why a material rating alone cannot qualify the assembled frame.

**Weighing.** At latch the fitted-centre case passes 101,463 t/s. Just **0.473 ms** of flow held back at that rate uses the entire ±48 t trim allowance. This is an inventory sensitivity. A tank that empties by design or a predictable wet residue included in the certified tare changes the cutoff problem. An unplanned 60 t remnant exceeds the trim, and a vehicle with a living occupant would independently fail the [custody rule](../Dispatch.md).

## What would exponential progress have to buy?

Keep the measured [Advanced NEXT point 2B](../engineering/propulsion/Sources.md#p01) as the starting ratio. Allow identical ion species, constant conversion efficiency and complete freedom to alter the grid and its electricity supply. Set the geometric allowance at **90% of the five large stern footprints**, or 498,136 m². That usable fraction explains the difference from the [whole-face comparison](../engineering/propulsion/numbers.csv). Ignore vectoring and torque here to isolate a translational requirement.

| Ion change | Required grid area divided by allowance | Peak electrical power | Electrical work |
|---|---:|---:|---:|
| Starting point | 1,481,346 | 59.81 PW | 979 PJ |
| 20× current per area | 74,067 | 59.81 PW | 979 PJ |
| 20× exhaust speed | 74,067 | 1,196 PW | 19,358 PJ |
| Both | 3,703 | 1,196 PW | 19,358 PJ |

The 60 PW switch could just pass the starting case. The 480 PJ reservoir cannot pay for its 979 PJ. Even increasing the 1.28 TW plant twentyfold supplies just 0.717 PJ during those 28 seconds. At perfect efficiency the original-speed beam would still require [653 PJ of directed work](../engineering/propulsion/jets.csv). Slowing the exhaust and entraining more feed changes that answer, as the 23.66 km/s proposal demonstrates. A longer voyage can favor the [ion ferry](Propulsion.md) with its higher exhaust speed and lower propellant consumption.

For the opposite challenge, let compounding continue unabated. Hold the final task fixed. Double grid current density at the original speed and double continuous power per kilogram of **whole ship** from the [2026 reference](../log/designs.csv), 110 kW on 420 t. Assume all generated power goes to the thrusters. These are two independent inventions. Their calendar entries below use the same illustrative doubling period for easy comparison.

| Doubling period | First observation with sufficient grid density | First observation with sufficient power per kilogram |
|---|---:|---:|
| 10 years | 2240 | 2250 |
| 12 years | 2280 | 2300 |
| 13 years | 2300 | After 2300 |
| 15 years | After 2300 | After 2300 |

The probe checks the 29 observation years against 2 raised to (year − 2026) / period. The required increases are 1.481 million for the grid and 4.758 million for steady specific power, about 1.246 MW per kg of whole dry ship. A 13-year doubling thus buys the projected grid in time without buying the supply. A 12-year doubling buys both of these scalar requirements. There is **no empirical forecast** behind either duration. These are first dates a ratio could meet the final demand. The dates do not put Sounding in service then.

Even that second path needs a waste route. At the starting efficiency about 326 PJ leaves the directed-work account. Only 0.033% of that could stay aboard even with an empty 106.25 TJ bank. The remaining beam, hot products and other losses need harmless exits. Neutralization, grid erosion and duty cycle remain separate [demonstrations P04–06](../engineering/propulsion/Sources.md#p04). At the start of the actual turn the resultant points 102.53° off the bow. The density and power tests say nothing about that direction.

## Does the passenger gate also need Edda?

The [departure ledger](../engineering/README.md#at-the-passenger-gate) gives a 1.8528 × 10¹⁴ N s passenger impulse and 84.22 m/s of recoil if the whole station is free. A free station would miss its assumed holding tolerance. A separate moving load could accept the opposite momentum while the optical frame stays put.

Assume the local acceleration field survives loss of planetary traction and can act in equal and opposite pairs over 36 km. Give each passenger axis two independent 250 Mt masses, one 30 km to either side in the transverse Z direction. Start each at rest in the plane of the gate. The largest distance from passenger to corresponding mass during the stroke is 35.62 km. Each receives half the opposite axial force. Their combined line of action coincides with the passenger’s line, cancelling both net force and moment even during the different berth adjustments. Every centre lies over 22 km from the station axis. The proposal adds **1.5 billion tonnes of external equipment**, about 68% of the registered station mass. Unqualified loose ballast in separate loads would supply no continuous, proof-tested passenger fare.

Integrate the [three passenger paths](../../src/constraints.py) against their unaccelerated 208 m/s coasts from 318 to 332 s. The recoil displacement of each pair is the extra distance of its passenger times 16/500. The three travel **617.6, 640.3 and 663.0 m**. Their terminal speed is 123.52 m/s. Keep the old moving-reference allowance in the budget. Add recoil work J²/(2m) and a peak allowance of maximum force times terminal recoil speed, both divided by 0.9965 for conversion.

| Departure | Original ledger | With moving loads | Capacity |
|---|---:|---:|---:|
| Electrical work | 417.25 PJ | 428.73 PJ | 440 PJ |
| Electrical rate | 76.62 PW | 78.97 PW | 80 PW |
| Heat | 2.57 PJ | 2.61 PJ | 4.53 PJ |

At Sirius the 6.5 s deceleration would give an independent equal-size set 79.07 m/s and 4.69 PJ, reaching 1.44 PW of mechanical transfer. This energy would reduce the available braking return if supplied directly from the incoming ships. Recovering the masses after either stroke needs a route to dispose of their momentum. Reeling them straight back into the station would give it the missing recoil.

This example tests the passenger stroke alone. It still needs distant force control, new attachment and heat paths, clear volume for moving loads, an independent carrier sink and a plan for the rest of the fleet. It illustrates why a different civilization could build a working departure around an industrial port even after abandoning planetary traction. It does not recover the exact battle by changing one invention.

## Repeat the review

Run from the project root in the [production environment](../../BUILD.md). The [probe](alternatives.py) uses NumPy, the recorded body motion and the published station and drive data. It reads the inputs without regenerating the fleet or the viewer.

~~~sh
source environment.sh
nice -n 16 python3 -B design/review/alternatives.py
~~~
