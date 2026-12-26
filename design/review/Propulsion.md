# Can Sounding dispense with the planetary link?

**A different ship could.** A reactor breakthrough alone leaves the current stern layout in trouble. Even with instantaneous reversal through any angle at every opening, a generous model of the 28-second turn costs **over 550 PJ** in directed exhaust with one extra vault of feed. The proposed twentyfold store holds 480 PJ. Distributing the engines around the ship changes that result. So would relaxing the turn, using external momentum or carrying more consumables.

[Run both steering tests](propulsion.py) · [Inspect the assumptions](../engineering/propulsion/README.md)

This is an independent check on [the alternatives](../engineering/propulsion/README.md) and [the fitted drive](../engineering/drive/README.md). The 550 PJ result below depends on stated restrictions on moving mass. The planetary connection itself remains a fictional assumption. Conservation checks can reject implementations without establishing that a connection can be made.

## Would a smarter engine pick a different exhaust speed?

Almost certainly on a long voyage. For this particular sprint, an ordinary fixed-speed control law comes surprisingly close to the best possible schedule.

I reconstructed the [filmed cubic](../../src/blocking.inl) from its endpoint positions and velocities. Its acceleration varies linearly from (−8.738, −7.027, −6.467) to (20.477, −42.875, −15.051) m/s². Resolving acceleration parallel and perpendicular to its constant derivative gives a closed integral of √(x² + b²). The path requires 806.084 m/s of accumulated velocity changes, against 778.358 m/s between the endpoints. The integral of squared acceleration is 26,799 m²/s³. Three significant figures suffice for engineering comparisons.

For terminal mass M = 48 million tonnes and expendable mass R = 1.68658 million tonnes, write Δq = 1/M − 1/(M + R). With no external momentum the ideal translational minima are D²/(2Δq) in energy and ∫|a|²dt/(2Δq) in peak power, where D = ∫|a|dt. The [schedule derivation](../engineering/propulsion/README.md#could-an-engine-vary-exhaust-velocity-continuously) checks out. The two minima require different power schedules.

| Ideal thrust through the centre | Jet work | Peak jet power | Consequence |
|---|---:|---:|---|
| Vary speed for minimum energy | 459.415 PJ | 28.41 PW | Leaves 20.6 PJ before losses |
| Fix speed at 23.342 km/s | 459.461 PJ | 27.92 PW | Costs 0.010% more energy and trims peak power by 1.7% |
| Vary speed for minimum peak | 530.54 PJ | 18.95 PW | Misses 480 PJ even at perfect efficiency |

Extra digits here expose differences within the model. The fixed-speed option would pass both electric caps at 99% conversion. If 99% of its losses escaped, roughly 46 TJ would stay aboard, peaking near 2.82 TW. The full 106 TJ buffer and 9 TW transfer rating would accommodate that heat **if accessible at the right time**. Earlier loads, feed hardware and clearance remain open. At peak the five usable faces must pass about 56 GW/m², over eleven times the field interface assumption. A new engine may have a new limit.

Room 05 already contributes to M. Burning its contents without replacement spoils the [arrival ledger](../plans/bays.csv). R is extra inventory. Room 02 needs a force path, 03 needs moment authority, 04 needs a loss path and 05 needs feed volume. These are distinct entries in the [compartment study](../../research/constraints/rooms.psv).

## Why can't the tail simply turn farther?

At T+279 the required force points 102.53° off the bow. Applying the lateral component over four kilometres behind the centre generates a large moment in the wrong direction. Other stern outlets must fight it across a much shorter lever arm.

I reconstructed the three rotations from the shot and recovered the [force and torque samples](../engineering/drive/moments.csv). For the following test, grant all eleven [fitted openings](../engineering/drive/mounts.csv) at once, no startup delays, unlimited local power, full reversal, no hull interference and arbitrary splitting of the exhaust. All their elliptical faces fit inside a sphere of radius 1,011 m around b = (−4163, −75, 0) m in body axes.

**First approximation.** If the feed sits at the centre until instantaneous ejection, let F be the required dry force, T the dry torque and q the current mass divided by M. The sum of thrust magnitudes must exceed or equal both |F| and |T − b × qF| / 1011. Even minimizing the latter over 1 ≤ q ≤ 1 + R/M independently at each time gives about 55 trillion N·s of summed impulse. Its kinetic cost is at least impulse²/(2R), about 896 PJ. A moving feed system could change the instantaneous force and torque, so that number alone would be a weak basis for ruling out the ship.

**Stronger test.** Allow the extra feed to move anywhere inside the full hull box. Its initial speed relative to the translating dry centre is bounded by 200 m/s, enough for rigid rotation even at the corners. During the turn allow the sum of mass times speed of all feed still aboard to reach R × 400 m/s. This is an explicit allowance for internal momentum, including accelerated material in ducts. It permits a fraction to travel much faster. Assume the dry hull is rigid with the [adopted box inertia](../../src/constraints.py), no independent flywheel or expelled ballast, and no outside support. Every outgoing packet receives its last impulse at a stern face. Ignore tides as in the free-rocket study.

Take any vectors s and y with |s + y × r| ≤ 1 at each outlet r. A packet with momentum p can contribute at most |p| to the weighted impulse s·p + y·(r × p). Through T+287 take y along (0, 0.71, −1) with length 1/1011 per metre and s = −y × b. From T+298 use unit forward s and zero y. A linear blend over the intervening eleven seconds preserves the bound. This choice tests the required moment first and forward momentum later without counting the same exhaust twice.

In a nonrotating frame translating with the dry centre, each kilogram still aboard also feels the inertial force −a. For a feed parcel at x with relative velocity v, differentiating (s + y × x)·v produces a weight derivative (Ds + Dy × x)·v. The additional term (y × v)·v vanishes. Here D rotates a body vector into its inertial derivative, Ds = s′ + ω × s. Internal forces and couples cancel on summing over the whole vehicle. Thus the following deductions give a conservative lower bound on the outgoing sum of absolute packet momenta.

| Integrated quantity | Trillion N·s |
|---|---:|
| Required dry contribution ∫(s·F + y·T) dt | 53.106 |
| Allow most helpful feed position and mass for the inertial force | −0.240 |
| Allow most helpful initial feed momentum | −2.829 |
| Allow most helpful internal motion as the weights change | −6.551 |
| Remaining outgoing impulse | 43.485 |

Cauchy’s inequality gives about **561 PJ** in the translating frame. The fictitious force can supply at most R × 400 × D, under 0.55 PJ. Initial dry spin and feed motion together hold under 0.30 PJ. Even granting recovery of both leaves a wide gap. The bound at 500 m/s internal allowance still gives roughly 519 PJ before those credits. No conclusion follows here for unlimited stored momentum, long magnetic nozzles redirecting the exhaust outside the sphere, a different inertia distribution, or additional outlets near the bow.

The [verification script](propulsion.py) uses midpoint samples split at the attitude and weight knots. Maxima of the convex norms over the hull box occur at its corners. The 10 ms, 1 ms and 0.25 ms grids agree within 0.001 PJ. This tests numerical convergence. Uncertainty in the feed model dominates.

## Can distributed reaction jets actually win?

**Yes, in the ideal point-thrust comparison.** Turn the four existing shoulder locations into independent jets. Split translation equally among them. Add the minimum squared-force correction for the desired torque with zero net additional force. Use all R at a common fixed exhaust speed. This explicitly follows the rotation as well as the path.

The solution needs **23.58 km/s, 468.8 PJ and 28.2 PW**. At 99% conversion, 473.6 PJ fits the enlarged store. Retaining 1% of the losses means finding room for 47.4 TJ. The worst shoulder reaches 598 GN. At 5 MPa it would need nearly 120,000 m² of usable face against the installed 51,840 m². That rating is a design choice. Changing the local technology or spreading the jets over larger bearing surfaces could rescue the alternative. These buried coordinates give lever arms only. A real installation still needs outward clearance, load paths, tanks and feed transit.

Forces include the decreasing mass of the extra feed, treated as concentrated at the centre with instantaneous transfer. The [four-jet solver](propulsion.py) iterates the mass history using the fraction of total impulse expended by each midpoint. The common speed is total impulse divided by R. It checks net force, moment, convergence and the face limit. Run both tests from the project root.

~~~sh
source environment.sh
OPENBLAS_NUM_THREADS=1 python3 -B design/review/propulsion.py
~~~

## Where can a different technology win?

**Ion transport wins on duration and resources.** At [Advanced NEXT point 2B](../engineering/propulsion/Sources.md#p01), 330 mN divided by 40 mN/kW implies 8.25 kW. The table and supply rating support millinewtons despite an inconsistent unit in the report prose. Grant the whole 1.28 TW plant to similar thrusters and the 1.17 Mt propellant option takes about 8.85 days for the same scalar velocity budget, including mass loss. A 94% processor pushes that to 9.42 days. A twentyfold improvement in current per area reduces the required active grid at this power from 15.8 to 0.79 km². That could fit a redesigned ferry. Following the original path still requires approximately 60 PW. The [dated curves](../engineering/propulsion/growth.csv) vary beam density separately from power per kilogram.

**Fusion can bypass charging.** A direct exhaust could exploit locally generated energy immediately. At 1,000 km/s just 38,700 tonnes of feed suffice for translation, at the price of 19,400 PJ of jet work. An engine could entrain slower reaction mass to trade some of that advantage for lower power. [Plasma detachment studies](../engineering/propulsion/Sources.md#p07) and [fusion concepts](../engineering/propulsion/Sources.md#p09) leave conversion, radiation, pulsing, capture and heat transport unresolved. Even the ideal slow jet's 5.11 kg rest-energy equivalent says little about reactor size.

**External infrastructure can change the problem.** A single perfect reflection demands incident power Fc/2, peaking near 3.59 × 10²⁰ W. Absorbing 18 parts per billion over the turn would use nearly the entire thermal bank. Repeated external reflections can reduce fresh source power while maintaining the cumulative light striking the sail. An internal closed cavity cannot supply net impulse. A [beam heating propellant](../engineering/propulsion/Sources.md#p12) buys energy delivery instead. A moving stream of external matter could exchange momentum at much lower relative speed. These options deserve a separate route and source budget.

**Design decision.** Keep the buried fore and aft steering stations for this emergency. Show the separation of forces in the timing of the turn before the main stern pulse. A visible plume would require a radiating medium and an exposure calculation. The size or brightness of a cluster of exhausts alone gives no evidence of maneuvering authority.
