# What if electric propulsion keeps improving?

**A fast jet is a good way to buy range with less propellant. Sounding has to buy 28 seconds of acceleration.** Those are different trades. At fixed directed jet power, raising exhaust speed *reduces* available thrust. At fixed thrust, raising speed increases beam power. Even a perfect electric engine faces that choice.

[Try the competing designs](Propulsion.html) · [Follow the measurements and literature](Sources.md) · [Reproduce the calculation](compare.py) · [Inspect the actual fitted drives](../drive/README.md)

The numbers below describe one invented 2300 emergency, with a 48 million tonne (Mt) terminal mass. They do not predict 2300 technology. There is no evidence for the film’s momentum link. The comparison deliberately gives competing engines advantages including perfect steering through solid hull, no radiative or plume damage, and no extra structure. Passing one screen does not establish a flightworthy engine.

## What must the drive actually do?

At T+279 s the carrier has released its interceptors and return craft. A ring occupies the far end of its route. To present the correct mass and orientation at T+307, Sounding first brakes across its own bow, curves downwards and ends moving at 840 m/s. A straight-line impulse from the start to the final velocity is 778 m/s. Following the filmed path costs **806 m/s**. The [motion trace](samples.csv) includes direction as well as speed. The camera and the thrust calculation use the same cubic.

| Quantity | Demand or allowance | Meaning |
|---|---:|---|
| Peak acceleration | 49.84 m/s² | About 5.08 Earth gravities at the centre, assuming the port frame |
| Peak force | 2.392 TN | At the end of the dry dive |
| Largest angle off the bow | 102.53° | Initially the force points partly backwards |
| Electric plant | 1.28 TW | Continuous rating, less hotel and other loads |
| Pulse reservoir | 24 PJ, 3 PW | A separate fictional energy store and switch rating |
| Full available thermal buffer | 106.25 TJ | Before the earlier fighting has used part of it |
| Five primary openings | 553,484 m² | Actual fitted ellipses. The 90% useful fraction is a scenario assumption |

Tare is weighed **at exit**. The spacecraft must still deliver its 48 Mt after consuming propellant. Room 05 already contributes 1.68658 Mt to this mass. In the comparisons that use one vault equivalent, **an extra 1.68658 Mt** of consumable matter has been added before the run. The gross mass at T+279 becomes 49.68658 Mt. At embarkation it would have been 50.32658 Mt, including 6,400 Gannets and 16 Pharos. This does not give that mass anywhere to go in the existing vessel. Emptying the existing vault instead would miss the 48-tonne trim tolerance by a factor of 35,137. The dry ledger includes ballast, structures and reserve equipment.

## Ionic and plasma engines

NASA’s Advanced NEXT integration study gives a useful operating point in [Table 3](Sources.md#p01). Its 36 cm ion beam delivers a calculated 330 mN at 3,401 s specific impulse with a reported 40 mN/kW. These correspond to 33.35 km/s effective speed, 3.24 N per square metre of active grid and roughly 67% effective jet efficiency before the power processor. A nested Hall thruster demonstrated 5.4 N at 99 kW in a different experiment. Its best measured thrust per watt and a high specific impulse from another setting cannot simply be multiplied.

At the ionic operating point **all** 1.28 TW buys about 51 MN. An idealized 48 Mt vehicle at constant mass would accumulate the impulse over about 8.75 days, before allowances. This might suit a cargo tug. The filmed route also requires acceleration in a specified direction at a specified time. The 28-second dive would need roughly 60 PW at its peak using the tested ratio. A 20-fold increase in grid current density saves area. It does not save energy unless a different change raises efficiency or reduces the speed of the exhaust.

| Free-exhaust candidate | Effective jet speed | Added reaction mass | Directed jet work | Notes |
|---|---:|---:|---:|---|
| Chemical comparison | 4.43 km/s | 9.57 Mt | 94 PJ | Vacuum RS-25 speed reference. Chemical heat supplies the jet |
| Nuclear thermal comparison | 8.92 km/s | 4.54 Mt | 181 PJ | 910 s design point from a 2009 Mars study |
| Ion grid at point 2B | 33.35 km/s | 1.17 Mt | 653 PJ | Roughly 979 PJ electric input using the tabulated ratio |
| 20× beam current density | 33.35 km/s | 1.17 Mt | 653 PJ | Same speed, same efficiency, 20× thrust per active area |
| 20× exhaust speed | 667 km/s | 58,000 t | 12,900 PJ | At fixed particle mass flux, 20× thrust density but 400× beam power density |
| 20× both speed and flux | 667 km/s | 58,000 t | 12,900 PJ | 400× thrust density and 8,000× power density |
| Direct product case | 1,000 km/s | 38,700 t | 19,400 PJ | Generous charged-product or plasma example. No demonstrated engine |
| 400× exhaust speed | 13,300 km/s | 2,900 t | ≈258,000 PJ | Sensitivity at 4.45% of light speed. Precision limited by classical mechanics |

[Exact model rows](jets.csv) include mass throughput, peak power and the footprint assuming every square metre is active. Chemical and nuclear-thermal work is a kinetic equivalent, **not** a demand on a battery. All effective exhaust speeds are treated as ideal axial momentum per lost mass. With plume dispersion or unaccelerated feed the same net impulse can require even more energy. Scaling current assumes constant particle mass per charge. A real grid encounters space charge, neutralization, sputtering, erosion, thermal gradients and launch-volume limits.

For a constant effective speed u, the ideal rocket equation gives initial mass M exp(D/u), where M is terminal mass and D = ∫|a|dt. F = ṁu and the directed jet needs P = Fu/2. Total ideal jet work is (M₀ − M)u²/2. In the 400× sensitivity, treating effective u as relativistic momentum per total lost mass raises work by about 0.05% for a perfectly collimated material exhaust and onboard energy source. The last digits of the CSV are for reproduction. The table gives only the scale of the outcome.

## Could an engine vary exhaust velocity continuously?

**Yes, and that is a stronger alternative.** Imagine the engine can change particle speed, propellant flow, working medium and direction freely on each instant. The following lower bound applies to an ideal Newtonian single-stage vehicle ejecting onboard reaction mass, without external momentum, stage pickup or energy recovery from the lost matter. It omits the extra force needed for attitude control.

For positive mass-flow rate f, let a denote the magnitude of the vehicle acceleration, m its remaining mass, q = 1/m and P the directed power leaving in the exhaust in the instantaneous vehicle frame.

~~~text
f = −dm/dt       ma = fu       P = fu²/2
dq/dt = f/m² = a²/(2P)
Δq = 1/M − 1/(M + propellant)
D² = (∫ a dt)² ≤ (∫ P dt) (∫ a²/P dt) = 2 E Δq
E ≥ D²/(2 Δq)        peak P ≥ (∫ a² dt)/(2 Δq)
~~~

The first bound is achieved when P follows |a|. The second uses constant jet power. These are **different schedules**. The [frontier](frontier.csv) checks both integrals independently at 32,769 samples. A single vault equivalent yields the following.

* **Minimum jet work** is 459.4 PJ. The optimal speed runs from 22.94 to 23.75 km/s as mass falls. This schedule peaks at 28.41 PW.
* **Minimum peak power** is 18.95 PW. Running it flat for the entire turn costs 530.5 PJ.
* **Even unlimited propellant** cannot quite do this run with 15.59 PJ or less under these rules. An ideal 24 PJ jet still needs about 89.1 Mt extra mass.
* **A fusion or mass-conversion breakthrough** could bypass the electric store entirely. 459 PJ has a rest-energy equivalent of 5.11 kg, which is neither a fuel mass for any specified reaction nor the reaction mass required for thrust. The conversion plant, its duty cycle, losses, product capture and emission directions still have to close.

The equality cases deliberately grant perfect collimation and instantaneous throttle. External beams and matter streams use another budget. The photon limit is considered separately below.

## Give the alternative every improvement it earns

Increasing **both** the pulse store and bus rating twentyfold gives 480 PJ and 60 PW. This alone does not improve jet efficiency, area or heat capacity. An ideal minimum-energy jet now fits the electrical caps. Its flow approaches 101,000 tonnes/s. At 90% usable area, the five stern mounts would see 4.80 MN/m² and about 57.0 GW/m² of useful jet power at peak. The latter is **11.4 times** the film’s local interface-power rule. Different interfaces are allowed in the alternative design.

| Test of an otherwise ideal 20× plant | Electrical work | Non-jet energy | Fraction of loss that can stay on board |
|---|---:|---:|---:|
| 95% efficient | 483.6 PJ | 24.18 PJ | 0.44% and the store is short |
| 99% efficient | 464.1 PJ | 4.64 PJ | 2.29% |
| 99.65% efficient | 461.0 PJ | 1.61 PJ | 6.59% |
| 99.99% efficient | 459.46 PJ | 45.95 TJ | 100% if at least this much buffer remains |

We grant the *whole* buffer above, which flatters the competitor. It is not all available after fighting. Local loss is a separate variable. A hot exhaust can carry waste away. Divergent kinetic energy, radiation escaping freely, hot neutral products and heat stored in discarded hardware are all possible paths, each with consequences for directionality, nearby craft and what the camera sees. A 99% conversion with just 1% of the lost energy retained would leave 46.4 TJ. **That is a viable thermal counterexample** if this much capacity is actually accessible and the other margins can be obtained. A mechanism claiming that all loss exits through already counted directed jet energy is double counting. See [the switch tests](switches.csv).

A best-case refill of 459.4 PJ at the full 1.28 TW would take nearly 100 hours before charging losses. A 100 GW charge circuit at 93% takes roughly 57.2 days. The film uses a 72-hour loading window. A 20× plant changes the first figure, a 20× charge circuit changes the second. A 20× bus alone changes neither.

## Direction matters before any of these gains

At a 10° vector limit, the stern cannot supply the commanded resultant for about 17.6 seconds. Even a 90° limit misses the first 1.32 seconds. These are generous translation-only [cone tests](steering.csv). They allow arbitrary thrust magnitudes within the cone. A 105° cone covers all required directions but a gimballed flow through the ship would be a disastrous installation. The moment calculation [tests the actual lever arms](../drive/README.md). Even if the stern can reverse, the off-centre torque exceeds the rating.

That drives the protected shoulders. Four vector stations carry the missing lateral force and torque. A fifth spare fits 830 m aft of the centre. It covers a single isolated failure in this schedule if it is selected before the turn. Automatic recovery from any sudden late fault is not proven. The hardware only works under the fictional ability to exchange reaction with Edda. With that assumption removed, an alternative hull needs clear side and forward exhaust sectors, scheduled tugs, a different rotation plan, or an earlier start.

### A second team tried to make stern steering work

An [independent calculation](../../review/Propulsion.md) grants every one of the eleven stern apertures any thrust direction, no cone limit, no feed pumping power, and no interference. It even lets the ship transfer propellant internally. With one vault equivalent, an initially co-rotating load, and a bound on the momentum of moving feed equivalent to that whole load at 400 m/s, it still needs **at least 560 PJ**. Moving that limit up to 500 m/s still gives 519 PJ. This argument is conditional on the specified dry inertia, mass distribution and momentum budget. An external torque source or a sufficiently large independent momentum store changes it.

The same team found a competing design that closes the ideal force and moment equations. Put four jets on the shoulders, run them at 23.579 km/s, and spend 468.8 PJ on the exhaust. Even at 99% efficiency this fits the 20× store. At 5 MPa one loaded shoulder needs at least 119,622 m² compared with 51,840 m² in the film, plus somewhere to route an uninterrupted exhaust. A wider hull would be a credible starting point. That result is a useful design alternative for a culture without access to Edda's fields.

## Light and external reaction

A photon rocket can avoid carrying heavy reaction mass. At the final acceleration the outgoing beam requires P = Fc, about 717 exawatts, with about 11,600 exajoules radiated over this path. Perfect external reflection halves the beam power at the sail in the ideal normal-incidence, low-speed limit. An external source still must maintain aim, clear the hull, handle momentum and deliver **359 exawatts**. If every joule absorbed turns to onboard heat, the fraction of incident energy that may be absorbed is at most 1.83 × 10⁻⁸ under the deliberately generous whole-bank bound. Using the five stern footprints for that sail implies roughly 648 TW/m² at peak. A sail area independent of the engine apertures changes intensity, not the total photons required.

A moving stream of externally supplied matter exchanges more momentum per joule at low relative speed. It also requires a corridor and a source. It is expressly outside the onboard-rocket proof. A steady yard transport would have time to arrange one. A damaged carrier in an occupied, changing line of approach would have far less.

## What would keep improving after 2026?

The [29 dated growth tests](growth.csv) use the evolving reference hulls in [the decade ledger](../../log/epochs.psv). Starting from the 2026 beam-area reference, each family reaches 1×, 20×, 400× or an intentionally unbounded doubling every decade by 2300. The latter would give a ludicrous 177 million-fold grid density. Every curve at a given date gives the same **constant-mass, all-plant impulse time**, because the power and beam efficiency stay fixed. That exposes what the assumed improvement actually buys. It is not a claim that grids endure those fluxes, that successive vehicles are the same craft, or that all electricity can be devoted to propulsion.

An independent advance in plant specific power would change the acceleration. A separate breakthrough in thermal transport could remove the dominant installed-mass penalty. A distant momentum partner could replace much of the jet apparatus. The film chooses the latter for emergency battle loads and keeps reaction devices for disconnected operations. There is no mandatory white plume in vacuum, no reason a thrust-carrying contact must glow, and no need for a large swivelling exhaust on a buried vector station.

## Reproduce

~~~sh
source environment.sh
OPENBLAS_NUM_THREADS=1 python3 -B design/engineering/propulsion/compare.py
python3 -B design/engineering/propulsion/exhibit.py
python3 -B design/engineering/propulsion/verify.py
~~~

The last command needs Chromium and Python Playwright. The viewer has no runtime dependencies. To update its outlines from a fresh model build, generate three orthographic grids per hull. The optional importer uses OpenCV and NumPy to trace their boundaries.

~~~sh
mkdir -p workshop/orthos
g++ -std=c++20 -O2 -Iworkshop/tools/usr/include -fopenmp \
    design/engineering/silhouettes.cpp -l:libembree4.so.4 -o workshop/bin/silhouette
TARE_QUICK_BVH=1 workshop/bin/silhouette workshop/orthos 960
python3 -B design/engineering/propulsion/exhibit.py workshop/orthos
~~~

The script reads the fitted openings, the assigned masses and plant loads, and the pose derivatives. It checks the rocket work integral, closure of both variable schedules, the right and left endpoint accelerations, and the limit cases. See [the independent technical review](../../review/Propulsion.md) for qualifications.
