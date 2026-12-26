# TARE • Which part breaks first?

[Try the interactive tests](Bench.html) · [Read the adversarial hearing](../review/Hearing.md) · [Inspect the calculation](../../src/constraints.py) · [See every competing proposal](alternatives.csv)

**Which hull?** The bench and J07–J11 tables here use the M30 engineering survey. The four Weir distances in J08 use the revised [shot 26 cues](#the-severed-return-in-shot-26) on both hull versions. The [M34 flight qualification](../review/Qualification.md) repeats the tests after the carrier's aft directors and surrounding deck changed. Use its [comparison table](../review/flight/Qualification.csv) for the final sweep, cooling and power figures. The separate [exterior survey](Exterior.md) uses M34.

There are two different losses in the film. At **185.12 s**, a Weir's heat return fails with most of its thermal capacity still intact. A modest refit could have saved it. At **225.56 s**, a different Weir comes apart under a mechanical load while a smaller ship passes much closer to the apparent horizon. The distinction matters. If everything near the black disk had fallen into it, the story would be physically incoherent.

## What is established here

| Evidence | What the reader can check |
|---|---|
| Measured on the film assets | Articulated projector sweep, heat rejection surfaces, distances between actors, turning clearances, carrier attitude and flight paths |
| Calculated from conventional mechanics | Translation and spin work, angular impulse, first-order frame correction, idealized radiation, propagation times and temperature rise |
| Stipulated for the film | Exchange of force with Edda at a distance, a remote image of an accretion disk, precharged field stores, a common fall region for each passenger vessel and a paired crossing to Sirius |

No established theory supplies the machinery in the third row. Conservation of energy and momentum impose useful constraints even after granting those devices. These checks account for the visible local maneuvers. They cannot price the creation of an interstellar passage, prove its stability or establish that either endpoint can exist.

The [room ledger](../plans/bays.csv) assigns masses and functions. A rectangle in that ledger identifies the department responsible for an installation. Some of its hardware lives on the skin or along the full keel. Multiplying the boxes' volumes by a guessed solid density would count empty space and whole assemblies twice. The [hull register](../ships.psv) already includes embarked vehicles. Calculations use kilograms, metres and seconds, with 1 PJ equal to 1,000 TJ and 1 GW sustained for a second equal to 1 GJ.

## J07 • What if the shipyard spends the foundry on a bigger gun?

A projector needs a view of a second clock and an articulated head. An axial piece the length of Sounding is possible in this setting. It trades traverse for reach and points wherever an 8.4 km carrier can afford to turn. Two widely separated craft can keep distinct lines of sight even when one hull or its own exhaust obscures a direction. The carrier still needs an escort to do that.

I tested the harder proposal, doubling the face area of an existing head. In [the actual model](../../src/fleet.hpp) Sounding carries six moving heads in pairs at scales 1.72, 1.32 and 1.20, plus two short fixed heads at 0.85. The [probe](measure.cpp) finds the large aft bearing by its pivot. Each vertex projects onto the transverse axis as a sinusoid of the yaw angle. Testing its endpoints and stationary points gives the entire sweep. Neighboring plates start 41 sketch units from the centreline. Reserving that line for servicing gives a 315.14 m half-width. This test enforces a maintenance clearance. It does not assert a collision where the two parts are at different heights.

| Aft pair | M30 archive | M34 flight | Result |
|---|---:|---:|---|
| Installed, ±0.85 rad | 269.40 m | 248.83 m | Area multiplier limit rises from 1.368 to 1.604 |
| Double the area, same traverse | 380.99 m | 351.90 m | Exceeds the strip |
| Double the area, ±0.50 rad | 276.58 m | 240.84 m | Fits, sacrificing 41.2% of angular range |
| Double linear size, ±0.50 rad | 391.14 m | 340.60 m | Exceeds the strip again |

Assume 60% of room 22 belongs to heads and the rest to their fixed supports. Divide that share in proportion to the cubes of the eight scales. Geometrically similar heads at twice the area cost 2√2 times the original mass. **The smaller refit works.** Its 774,058 extra tonnes fit the 1,349,262 t foundry allocation. Enlarging all six moving heads costs 1,386,795 t before structural changes. A lighter support design could change that result. Doubling the arms' area alone supplies neither an extra reference nor a second exit for trapped heat.

**Why keep the foundry?** It regenerates shield tiles. Taking out the whole deck leaves only cold spares. Replacing it with more of the room 08 store could add 16 PJ at the adopted density. A second complete room 04 or 08 weighs 2,023,893 t each. Even if the yard finds that mass, two full continuous plants deliver 71.68 TJ in 28 s, against a translational change of 16,068 TJ. Doubling steady heat through fixed area costs a 19% rise in absolute radiator temperature, to 1,570 K. An external plant can shorten charging. It cannot increase the carrier's internal pulse connections or replace its local cooling loops.

This is a design trade. A different yard could build a specialist ship, requalify the frame and give it support ships. None would create another certified ballast stroke at this appointment. The [emergency order](../Dispatch.md) explains the 18-day qualification and the single physical loop.

## J08 • Why does a shield heal while its donor dies?

Closing a hole only re-establishes field continuity. Receiver hardware takes the previous load. A branch in this film can close while hot, accept further work and lose the exit that would empty it.

### First test the whole ship

These radiator samples belong to M30. The [flight survey](../review/Qualification.md) uses the same emissivity, clocks, surface definitions and seeds on M34.

The 2300 [design line](../log/designs.csv) gives 200 GW standing waste at 1,320 K. With emissivity 0.88 the net flux to 3 K is εσ(T⁴ − 3⁴), about 151.5 kW/m². Required direct area is **1.3202 km²**.

Two tests must pass at each sampled point on the high-detail model. A short reverse ray must encounter solid backing within 2 cm of the designed surface. A second ray, drawn from a cosine distribution across the outward hemisphere, must miss the ship for 20 km. Each louver counts its top or its exposed backing once. Each slat contributes its broad faces, long edges and inboard end. The operating assumption is a common hot coating on these surfaces. The end actuators and four iron shoulder grilles have no cooling credit.

| Survey | Gross area | Mean direct area |
|---|---:|---:|
| Both broad faces of 48 slats | 1.7425 km² | 1.1730 km² |
| Narrow slat walls and ends | 0.7407 km² | 0.2321 km² |
| Two aft radiator grilles | 0.8775 km² | 0.6729 km² |
| Sounding total credited | 3.3606 km² | 2.0780 km² |
| Four excluded grilles | 0.4261 km² | 0.1692 km² |
| Weir's ten upper rectangles, separate hull | 0.2280 km² | 0.1718 km² |

The broad faces return 67.32% direct visibility. They would need 75.76% on their own. The [base survey](areas.csv) uses 3,997,696 samples across the two hulls, two independent seeds and four clocks. The [fitted survey](fitted.csv) adds all 48 separate lips and all 16 attached or departing lighters, using 5,849,088 samples at seven clocks. Across both surveys 17 samples fail the backing test and contribute zero. [Each bank](radiation.csv) uses the lowest clock mean minus three estimated standard errors. The variance of each sampled fraction is weighted by the square of its surface area. These allowances cover sampling noise. Unknown coatings, temperatures, nearby traffic and multiple reflections remain uncertain. No internal re-emission credit is taken.

The parent alone reaches 313.80 GW after this allowance. The fully fitted working figure is **2.0649 km² or 312.82 GW**. [Isolating the worst spar](spars.csv) subtracts its full upper direct contribution, leaving **258.98 GW**. That still carries the 206 GW standby load including external heating. Subtracting the same maximum twice leaves 205.14 GW. Removing the two aft grilles instead leaves 212.16 GW before the closure masks. This is enough to idle the bare parent but insufficient to certify 213 GW during charging. Running all six shield roots indefinitely would require 323.10 GW.

### The severed return in shot 26

The following is a calibrated transient. The operating point and threshold reproduce the staged break. The renderer supplies timings and two distinct locations. It does not compute a pressure failure.

1. **109.30 to 181.30 s.** Earlier work leaves 38 GJ in one shoulder. For the plotted history this accumulates linearly. The final shield return accepts the equivalent of 100 GW from 179.50 to 183.70. That is 420 GJ over 4.2 s. The assumed fixed work per interval is part of the scene's threat. Weakening the strike or accepting a gap reduces it.
2. **181.30 s.** The front of the last packet arrives. A routed 450 m return at 250 m/s gives 1.80 s of delay. The [strike focus and primary vent origin](../../src/direction.inl) are **269.597 m apart**. Their [distances to the fixed hull](clearance.csv) are 0.045 mm and 0.089 mm respectively. These offsets measure numerical placement on the fitted mesh. The straight line between the two nearest surface points also measures 269.597 m to the nearest millimetre. The assumed route bends around the supporting structure. The stream is a closed return. The 100 GW includes the heat equivalent of arresting its motion. At 70 kJ per kg of usable temperature rise it consumes as much headroom per second as 1,429 t of fresh sink material. That figure is a thermal equivalent, with no such mass leaving the ship.
3. **183.70 s.** The second hit severs the common end of the normal relief and its bypass. Isolation seals the contaminated circuit and stops the source immediately. The already isolated chamber holds 38 + 100 × 2.40 = **278 GJ**. Another **180 GJ** is in transit on the damaged side. Even a hypothetical zero-delay control signal cannot recall it. Other ships can take future work.
4. **185.12 s.** Only 6,000 active tonnes remain thermally reachable. At the assumed heat capacity 140 J/kg/K and a 500 K allowed rise this section reaches its 420 GJ limit after another 1.42 s. A thermally weakened pressure joint opens under existing mechanical load. That removes a structural path. The film shows subsequent separation. This energy would not vaporize a 7.8 Mt ship.

The alternative whole-Weir limit is 41.78 TJ if the entire 596,812 t buffer were active. Allowing 25% for containment and circulation leaves 31.33 TJ. One healthy Weir could accept 100 GW for 313 s with no credit for radiation. Eighteen ideal donors sharing three such streams last 1,880 s. **Rotation is useful.** It keeps the convoy covered. The single damaged shoulder has access to only 1.34% of its own active buffer. Moving a later packet to a new donor does nothing for those last 180 GJ in the old line.

| Choice at the same local joint | Peak or extrapolated energy | Result relative to 420 GJ |
|---|---:|---|
| Disconnect all sources on impact | 458 GJ | Over by 38 |
| Add two upstream roots or a cold donor at impact | 458 GJ | Same pressure chamber |
| Lower the duty to 91 GW | 420.2 GJ | Still over |
| Lower it to 90 GW | 416 GJ | Leaves 42 GJ of the original coverage demand unserved |
| Begin handoff at 183.30 s | 418 GJ | Leaves the final 0.40 s exposed unless already overlapped |
| Relief at 20 GW after reaching 300 GJ | 426.4 GJ | Opens too late |
| Independent 30 GW relief at 300 GJ | 410.6 GJ | Survives |
| Emergency outlet at 25 GW immediately on impact | 413 GJ | Survives if the discharge path is independent |

**The judge found a better ship.** Move another 543 active tonnes next to the affected outlet before departure. That is only 0.091% of installed thermal mass. Equipping all ten shoulders at the same 75% packing fraction needs about 7,240 t of the installed allocation moved forward. A 20% larger local bank gives 504 GJ and 46 GJ headroom here. An isolated relief path is a better defense against still larger pulses. The original ship shared a fitting that looked harmless when both returns were healthy. It was a preventable common failure. [Step through the last seven seconds](branch.csv) or change the conditions in [the bench](Bench.html#return).


## J09 • Does eclipse freeze the shear?

A moving shear in this fiction needs two clocks to observe one another. A blocked link holds the surface at its last agreed position. Blocking the star only reduces illumination. The crewless clocks exchange their own references.

**A screen across the line can work.** One 100 m opaque chord moving across it at 2 km/s gives 50 ms of lost view. Allowing a fictional 10 ms of unconfirmed observations before the clock pair freezes gives a 40 ms hold, assuming the other side has no alternative pair. Light takes 28 μs across Sounding and 0.667 ms one way across a 200 km theater. A neighbor can often restore a reference quickly. A moving target can exploit the pause. Covering one pair does little to another at a different angle. Destroying the single return splice in the story has a longer effect.

**The port is on the sunlit side of Edda.** At Rán the [sky shader](../../src/heavens.inl) places the star along the normalized vector (−0.38, 0.90, −0.18). Edda is 60,000 km in radius at 149,400 km. The star is 95.9294° from its centre, compared with the planet’s 23.6786° apparent radius. These directions apply to the port sequence. Sirius has its own light.

Resolve Edda’s centre along the star direction and perpendicular to it. The components are −15,433.409 and 148,600.706 km. Subtracting the radius gives an 88,600.706 km lateral miss. A purely lateral trip would still leave the ship 15,433.409 km starward of the terminator. The closest exterior point-source shadow begins at the planet's rim. In frozen geometry the limiting distance is

> √(88,600.706² + 15,433.409²) = **89,934.839 km**, or **29.740 hours** at 840 m/s.

Allowing for the outer stellar limb at α = 2 asin(0.00376/2) moves that rim 60,000 sin α km farther away along the shadow axis. Its radius becomes 60,000 cos α km. Full eclipse then requires at least **89,974.245 km** or **29.753 hours**. These are grazing limits, with no safe clearance or braking. The sky uses one camera-relative centre throughout the port. Applying the gate’s physical offset of (38, 1, −4) km to the point-source calculation changes the result to 89,937.704 km.

At the stated light direction the star is 57.4115° above the plane of the reference circular orbit. Even at the closest angular approach its disk clears Edda. Waiting a revolution will never put this port in eclipse while that direction holds. Giving the ship the entire 20.30 km/s orbital speed plus 840 m/s in the favorable direction for 349 seconds gains less than 7,380 km. Earlier staging in a different orbit would still leave the fleet away from the booked crossing. The camera is about 43,300 km above the ring plane. See the judge's [two-body reconstruction](../review/ReturnArc.csv) for debris in inclined orbits.

**A blacked-out ship still warms up.** Spread 200 GW isotropically as a scale check and about 0.398 W/m² crosses a surface 200 km away. Actual panels are directional. This estimate establishes no automatic lock against background, shuttering, aspect or occlusion. A cold sink could hold idle heat for 531 s if used for nothing else. Covering every radiator until latch while doing the work in this film exceeds its capacity. Temporary thermal concealment remains possible.

## J10 • Why does the closer ship survive?

A genuine Schwarzschild shadow with the displayed critical impact parameter of 1,753 m would have a Schwarzschild radius of 2b/√27 = 674.73 m. The implied 0.22846 solar masses would produce a Newtonian acceleration scale of **1.40 × 10¹¹ m/s² at the station centre**. This rules out a local hole.

The film's [ray calculation](../../src/gravity.inl) uses tabulated null-ray deflection and equatorial crossings for the *image* of distant luminous gas. The projected impact parameter grows in [three steps](../../src/blocking.inl) to 0.280 + 0.384 + 1.089 = 1.753 km by 214.70 s and contracts from 317.41 s. Deflection falls to zero by 7.89 critical radii, or 13.831 km in projected impact parameter. For a camera at distance D, the unbent line of sight passes the centre at D sin θ. Its offset on the plane through the centre is D tan θ. The [foreground test](../review/Lens.md) checks the distance to that plane before bending a ray. The gate centre is 14.700 km away. A fixed vertex is only 9.633 km from the mouth, so parts of the gate can be seen through this effect. The taper defines neither a spherical exclusion zone nor a force law.

**The mechanical path is the existing return.** The quarantine circuit can apply a differential load through a connected line. One blue return releases. Its mate remains coupled to the intake and transmits force back into the second Weir. Sharing a projected bearing, passing close to the image or lighting up a duplicate signature cannot attach a new hull to that circuit. Sounding later offers its own qualified loop to the one ballast collar. This selective mechanical connection is an explicit invention.

- At **219.958 s** a Shoal's oriented box is 3.407 km from the intake and the connected Weir's is 9.047 km away. Another hull centre can be within 3.86° of the same direction. A Writ subsequently passes within 4.018 km. See the [closest examples](encounters.csv) and [12 Hz cast survey](contacts.csv). These are conservative box distances in the staged cast. Split pieces, drones, lighters and transient debris are excluded. A negative entry marks an absent actor or an inactive test.
- From 213.25 to 225.56 s the second Weir carries 273 m/s initial drift and an added acceleration of (11.22, −7.46, 0.62) m/s². That is 105.21 GN on 7.8 Mt, 1.295 × 10¹² N s of extra impulse, 401.62 TJ of mechanical work and a 1.022 km departure from free coast. A disconnected neighbor keeps its own drift.
- A single half-frame carrying force for the other half transmits roughly 52.60 GN. With a hypothetical 50 GN sustained allowance it is overloaded. If both halves take their own equal share of acceleration, this extra internal reaction disappears. This comparison states a load scale. The fracture time is staged. A validated fracture time would need an actual joint section, constitutive data and a crack model.

## J11 • Where did the impulse go?

The M30 account below includes the original aft head radius and radiator views. The [M34 replay](../review/Qualification.md) reruns the carrier and its four individual steering outages with the revised measurements.

The blue light marks excited material already in the lane. If a free ship tried to supply Sounding's 3.736 × 10¹³ N s change of momentum by emitting photons, the minimum energy would be 1.12 × 10²² J. The pulse store contains 24 × 10¹⁵ J. Even emptying it removes just 0.267 kg of mass equivalent.

### The reaction partner

Assume a pre-established field can transmit opposite impulse and torque to the bulk of Edda. The local port can close a prepared stroke without waiting for commands from the planet. Signals to its centre take 0.498 s each way. During propagation the field itself must carry the outstanding momentum. A conventional material tether could not do this. The available reactions are coupled to a prepared anchor. Open space offers no equivalent connection.

The model deliberately uses a favorable orbit. At 307.000 s the Edda-centred port position in km is (27,719.643, 55,888.793, 135,751.332) and its velocity in km/s is (19.765405, −3.980501, −2.397211). Choose angular velocity Ω of 0.000142 rad/s around the modeled pole. A lever turning with Edda then matches the port's orbital velocity at the reference instant. This implies a circular orbit of 16.848° inclination, μ = 6.15920 × 10¹⁶ m³/s² and M = 9.22823 × 10²⁶ kg. The illustration uses I = 0.4 MR² for Edda's bulk inertia with R equal to its 60,000 km radius. These are chosen fictional parameters. Visible cloud texture motion is not a measurement of the planet's inertial frame.

For an increment of ship impulse J and angular momentum change ΔL, add to the local kinetic work

> (Vport − Ω × rship) · J − Ω · ΔL

and allow for quadratic planet recoil, bounded by |J|²/(2M) plus |r × J + ΔL|²/(2I). This is a local Newtonian account with an invented force path. It matters which frame takes the reaction. For the turn, relative speed reaches 22.84 m/s. The signed moving-reference term is −272.51 TJ. I discard that benefit and charge **+363.74 TJ** by summing absolute local bounds. Planet recoil is at most 13.42 J for this maneuver after accounting for the linear work term. The orbital tidal allowance adds 0.441 TJ. Another 250 m/s adverse relative speed along the impulse history would break the energy budget. No free acceleration in arbitrary orbits follows from this example.

### How quickly can the wing launch?

It takes 19.10 seconds to release 6,400 Gannets and 19.66 seconds for the four Assizes to release 8,192 Vanes. The [feed study](../../research/constraints/Feed.md) follows the columns into the shared exit. The [flight replay](flights.csv) follows the registered vehicles through the deterministic bend after release. Later combat inserts have no unique trajectory for every vehicle in the edit.

| Whole cohort | Gannets | Vanes |
|---|---:|---:|
| Individual mass and release speed | 60 t at 900 m/s | 52 t at 628 m/s |
| Axial ejection, counted once | 155.520 TJ | 84.001 TJ |
| Lateral merge, each way | 11.53723 TJ | 8.18293 TJ |
| Terminal correction, each way | 0.00526 TJ | 1.15452 TJ |
| Heat from those two reversible stages | 80.94 GJ | 65.48 GJ |
| Post-release translation gain and braking | 427.05 and 326.60 TJ | 843.17 and 652.53 TJ |
| Post-release spin gain and braking | 88.40 and 74.84 GJ | 141.45 and 119.70 GJ |
| Fastest measured exit track | 1.738 km/s | 3.193 km/s |
| Total gross work and return including margins | 1,023.83 and 328.41 TJ | 1,364.54 and 642.41 TJ |
| Electrical debit including losses | 700.17 TJ | 729.17 TJ |
| Converter heat | 4.75 TJ | 7.04 TJ |

The merge and terminal correction cost **11.54248 TJ blue and 9.33745 TJ red in each direction**. Each stage draws W/η and returns ηW, with the difference deposited as heat. The red terminal correction changes speed along the rail as well as across it. The axial cross term explains why it costs more. Opposed blue slots nearly cancel the initial momentum. Each Assize still pays 21.00 TJ of ejection work and would take a 1.17 m/s kick without compensation.

The parent rotates as the vehicle departs. During the final 120 ms the guide uses virtual time h = τS, with S the quintic transition from zero to one. Its rate has magnitude at most one and total variation 23/9. With a 0.28 rad/s relative angular rate cap, an assumed 2 rad/s² virtual acceleration cap and a further 0.1 rad/s² for parent terms, the integral of |ω| |α| mR² bounds the attitude cost. R here is half the box diagonal. Charge 58.88 GJ blue or 63.77 GJ red with no return credit. The much larger release-frame allowance bounds the velocity cross term by absolute axial impulse times parent speed plus 0.008 rad/s times the parent box radius. That costs up to 77.99 and 24.95 TJ even if many ejections cancel. The [angular carry](drive/lanes.csv) at the later handoff reaches 5.46 and 15.52 m/s. Its contribution is already in the sampled post-release track.

Halving the translation interval from 125 to 62.5 ms changes aggregate work and impulse by under 0.54%. The independent angular replay at 31.25 ms shifts totals by under 1.20%. Add 3% to outward work and subtract 3% from braking after release. Also charge the unsigned moving reference, tides and any uncompensated parent recoil.

| Rate check per parent | Sounding | Each Assize |
|---|---:|---:|
| Guide maxima, onsite motion | 31.58 TW | 4.33 TW |
| Moving frame, reference and terminal attitude allowance | 25.00 TW | 3.59 TW |
| Post-release absolute work and impulse bins plus spin allowance | 36.12 TW | 47.88 TW |
| Combined sizing against 100 TW | **92.70 TW** | **55.81 TW** |

The stage counts and per-stage maxima bound the guide rate. Flight rates use measured 62.5 ms bins per parent with separate maxima for braking throughput and reference transport. They cannot certify a shorter spike. The parent path must remain engaged during these exits. A Gannet at the carrier's storage density holds 33.88 GJ against 103.41 GJ of positive work on its hardest measured exit. A Vane holds 33.99 GJ against 274.89 GJ. The individual craft take over after the supported exit. Losing the external return can therefore cost the intercept even when sufficient total charge exists.

### Why the stern alone fails

The [turn replay](turn.csv) differentiates the 279 to 307 s Bézier path. It enters at (190, 0, −2) m/s and joins the outgoing velocity of 840 m/s continuously. The independent attitude is yaw about Y, pitch about the rotated Z, then roll about X. A uniform 48 Mt box with the registered dimensions gives principal moments from m(b² + c²)/12. The code rotates the angular momentum vector back into the port frame at every step. This estimates a distribution. It does not identify the contents of every inaccessible bay.

A stern-only solution already fails during coast. At 267⁺ the body requires 1.18247 × 10¹⁵ N m of torque with no forward thrust. Positive forward force first appears at 280.3165 s and translational power first turns positive at 283.1018 s. Even at the latch, when the net force points only 3.57° away from the bow, the stern alone would need a common forward cone at least 86.60° wide to close the moment balance. The [independent drive study](drive/README.md) solves the loads on five primary rings, six reserve rings, four active shoulder pads and an offset spare. A centered spare overloads. Put the spare 830 m aft and each of the four single-pad isolations has its own feasible dispatch.

| Sounding through physical capture | Positive work | Recoverable work |
|---|---:|---:|
| Translation | 16.23640 PJ | 0.16850 PJ |
| Attitude | 0.25886 PJ | 0.25891 PJ |
| Reference, tides and recoil allowance | 0.36418 PJ | — |
| Gannet deployment and supported tracks | 1.02383 PJ | 0.32841 PJ |
| All moving projector bearings | 0.12167 PJ | 0.11829 PJ |
| Attached loads and sixteen lighter transfers | 0.10000 PJ | — |
| Common converter subtotal | 18.10495 PJ | 0.87410 PJ |
| Simultaneous local traction and braking | 0.47611 PJ | 0.47611 PJ |
| Additional unsigned transport across separate branches | 0.43886 PJ | — |
| **Installed total** | **19.01992 PJ** | **1.35022 PJ** |

Local force can brake one pad while another still draws power. Summing the local positive work before subtracting any brake return adds 0.44374 PJ net and 4.880 TJ of heat to the common subtotal. This includes the local losses at all steering sites. In the [results](results.csv), gross, regen and combined are the pre-steering inputs retained for the independent solver. The final figures use installed_gross, installed_brake, debit and installed_heat.

### Why the lighters need assistance

The 100 TJ allowance covers 32.92 TJ for three spin-ups of attached mass at the bounding radius and 30.94 TJ for sixteen transfers at up to 235 m/s, including the rotating slot and moving reference. The cost calculation still charges the full 100 TJ. For the six moving heads, place all moving mass at the largest measured radius. Oscillating yaw at 0.35 radians of phase per second allows at most 36 positive half-swings through capture, with one unmatched endpoint.

Each Pharos initially inherits its actual moving mount. Across 1.20 s the rate of independent motion rises by smoothstep. Integrating that rate holds the original position and velocity at release and delays free flight by 0.60 s. The first four lighters would overload their own axial rings. The worst 5 ms sample gives 248.89 m/s² against 211.73 m/s² on the pod. A separate 1,000 m² parent shoe for each lighter takes the whole transfer. With 90% active area at 5 MN/m² each supports 4.50 GN versus 3.98 GN measured. Four can overlap, reserving 18 TW at 5 GW per active square metre. At the same hypothetical tonne per square metre these shoes use 16,000 of the 49,316 t remaining in room 03 after steering. Each launcher couples to the external reaction partner. A passive rail would instead transfer significant torque back to Sounding.

The sweep tests place the attached pod 2.30 m from the nearest hull boxes. Each of the sixteen releases keeps at least 1.52 m through the first two seconds and 34.03 m thereafter through 301 s. Four port lighters defer their climb. Their earlier recovery line swept back through the underside as the deck rolled. The last starboard craft also delays its climb. Every pair retains at least 47.23 m through 352 s. The test encloses the fixed triangles, all yaw positions and all lip heights. It subtracts half a time step of possible relative corner motion plus 5 cm for numerical tolerance. Steps are 1/512 s near the shoe and 1/64 s thereafter. The maximum rotational bounds are 0.08 rad/s for Sounding and 0.54 rad/s for a lighter. The centre comparison at six seconds after each cue agrees with the actual film path within 5.2 mm.

After separation the centre velocity approaches its terminal vector exponentially. Its path in velocity space is a straight segment. Splitting that segment at the minimum of squared speed gives positive and negative kinetic work. Paying for both magnitudes up front, including the moving reference and an angular allowance through the end of shot 47, requires at most **1.973 TJ of 3.973 TJ** per lighter. The converter deposits at most 6.91 GJ into 15.99 GJ of local headroom. This assumes the braking path still works. Independent flight peaks at 60.06 m/s². The scripted pressure cells share the applied motion.

In all 216 exposure centres of shot 47 the witness stays at least 39.1 m from the other scene boxes. The moving eye has 173.4 m to the nearest box. At 1,920 × 804 even the enclosing box stays 4.8 pixels inside the frame, and the two amber sources remain 299 pixels inside. This checks projection and separation. Occlusion and brightness still depend on the rendered surfaces.

### Charge and conversion

The continuous 1.28 TW plant supplies only 35.84 TJ in 28 s. A 100 GW dock feed at 93% for 72 hours can put 24.1056 PJ into room 08, capped at 24 PJ. This requires 11.86 MJ/kg of allocated store. The dock rejects 7.53 GW of its own conversion heat. Standing waste of 200 GW, 6 GW of incident and parasitic heat and 7 GW of charging loss give **213 GW against 312.82 GW** of fitted rejection. Using the onboard plant for the same charge gives 220.53 GW and also fits. The energy margin at the dock is tighter. An additional continuous 0.408 GW of leakage over those three days would prevent a complete fill. A partly charged ship can still fly if its remaining supply clears the gross draw.

**How much does the new light cost?** At a stellar temperature of 5,020.38 K and an effective angular radius of 0.00339 rad, σT⁴ sin² α gives 414 W/m². This uses the middle of the visible stellar limb. The eclipse test in J09 uses its outer edge. Project the three visible faces of Sounding’s registered box onto a plane normal to the star. The largest area at quarter-second intervals through latch is 23.81 km² at 250.25 s. At an assumed 35% bolometric absorptance the direct load is 3.45 GW. The emissivity for the ship's cooler infrared spectrum is a separate input.

The upper bound on the box projection at any orientation is the length of the vector of its three face areas, 25.31 km². At 5,098 K with another 10% area allowed for moving hardware, the direct load is 4.29 GW. This leaves 1.71 GW of the 6 GW allowance for reflected light, planetary infrared and parasitic loads. At 70% absorptance direct light alone would exceed that allowance. This sensitivity test does not establish the actual coating or the total diffuse heat load.

A [25 ms body replay](turn.csv) resolves the common translation and spin converter. Its sampled peak including all bearing drives is 2.020 PW, with a separate 2.338 PW ceiling from the control polygon and angular derivative bounds. The [installed branch calculation](drive/forces.csv) resolves simultaneous positive input at **2.025 PW**. Steering redistributes work even when net thrust is zero. Adding all four launch shoes at their ratings to the continuous installed drive bound gives 2.118 PW against 3 PW. This deliberately combines events from different times.

### Where the heat stays

Let F and B be positive work and braking work, η the end-to-end one-way efficiency, and f the fraction of braking work delivered to the return. The electrical debit is F/η − fηB. Heat is F(1/η − 1) + B(1 − fη). The same η covers storage, switching, distribution, conversion and field coupling together. This is an ambitious system requirement. Counting a second 0.35% loss on another stage would break the thermal budget.

At η = 99.65% and full recovery the electrical debit is **17.741 PJ**, leaving at least **6.259 PJ**. Even without recharge in flight, the gross charge requirement is only 19.087 PJ. The converter and return deposit 71.53 TJ. Six shield roots draw 60 GW each over and above 180 GW of service from 109.30 through 266.00 s. A quarter of root work remains aboard. A 93% generating plant brings incremental waste to 117.10 GW, adding 18.35 TJ. This calculation gives no credit for cooling that excess before capture.

| Challenge | Calculated consequence |
|---|---|
| Intact drive | **89.88 TJ** of 106.25 TJ. The sampled 7.093 TW corresponds to 33.4 K/s uniformly spread across the active bank. |
| Lose one spar at the start | 89.88 TJ by the latch. The surviving direct radiator area still rejects the idle load. |
| Lose two maximum-yield spars | 90.14 TJ by the latch, with each assigned the largest measured single loss. |
| Lose any one shoulder and one spar | Across the four [separate dispatches](drive/reserve.csv), at most 17.828 PJ net, 90.45 TJ, 2.184 PW and 7.643 TW. Different cases set different maxima. |
| Sever the hottest pad's thermal return | A quarter-second bridge handles 37.05 GJ. Keeping all 2.434 TJ there requires about 34,773 active tonnes. A functioning path to the shared bank is essential. |
| Lose the feed merge and tip return alone | Another 11.50 TJ, still within the intact bank. Losing the entire steering or chase return fails. |
| Only 95% of braking work reaches the converter | 157.15 TJ, above capacity. A late failure can also exceed a local rate. |
| 0.50% one-way loss | 120.68 TJ, above capacity. |

A 250 ms heat-transfer delay at the full installed rate needs 1.854 TJ spread across local bridges. At the hottest pad, 148.19 GW alone needs 529 active tonnes. The 6.471 TJ total across four steering pads is already in the conversion calculation. These checks assume pre-isolation and a working reserve. A mid-turn fault can interrupt force and heat paths before a spare engages. The calculation does not certify such a switch.

The [loss sweep](loss.csv) puts the integrated thermal cutoff near 0.4298%. The 9 TW transfer bound becomes inconclusive earlier, at 0.4246%. At least 98.783% of braking work must reach the converter even by the integrated test. The [bench](Bench.html#turn) changes loss, recovery, active pads and cooling damage independently.

**At 307.000 s** the ship's centre is still 5.400 km from the optical centre. Transform the actual forward tag at local (4.114, 0.121, 0.510) km into the port frame. It reaches a calibrated acceptance plane 1.29448 km upstream of the image, with 586.89 m transverse offset inside the depicted 780 m ring. Calibration uses the scripted contact time. A 200 m further lateral error would miss. The first visible chips follow at 307.11 s and the large structural split at 308.66 s. No propellant mass is debited before latch. Even the entire charge plus a generous full-plant allowance represents under 0.272 kg of mass equivalent. Trim is ±48 tonnes on a single cold-tested, continuously bonded 48 Mt loop. One remaining Gannet exceeds that margin and also fails the independent empty-deck rule. No amount of numerical mass matching repairs a missing force path.


### At the passenger gate

Three independent passenger saddles use three separately centered regions with a common destination. There is one qualified ballast loop opposite them. The common coordinate acceleration is **386 m/s²**, or 39.36 g. The smooth adjustment of inter-ship spacing from 318 to 328 s adds 17.04 m/s² to Cradle III just after 322 s. Its brief coordinate peak is **41.10 g**. Ordinary rear thrust would be lethal. The story requires a local free-fall region that carries the cells, occupants and enclosing machinery together. It must follow the additional berth motion too.

The [mesh test](clearance.csv) sweeps every relevant vertex around the spin axis. A 1,640 m half-length and 499.58 m transverse radius fit inside a 1,714.40 m sphere. Each moving region has radius 1,900 m. The tightest slot leaves 171.05 m to gate material. The inner radius comes from triangle boxes over all axial rotations. The minimum lateral separation between regions is 892.94 m. A 1,600 m sphere exposes the tips, and a 2,100 m sphere cannot be certified clear.

Allow a gradient of 0.0001 per second squared and a cell limit of 0.05 g. The centre-to-tip residual is at most 0.1714 m/s². Main hull spin at 0.021 rad/s contributes 0.2203 m/s². The sum is 0.3918 m/s² or 0.0399 g. The full end-to-end difference from the gradient can reach 0.343 m/s². The separately rotating service bands are unoccupied. Double the gradient or increase occupied hull spin to 0.03 rad/s and the cell limit fails. Losing the common region would be catastrophic. The gradient and cell limit are fictional design constraints.

### Can the gate open in time?

The 24 cassettes each have six leaves. Their centre plane is 2.70 km in front of the optical field. The axial stack clears station metal by 141.5 m. The nominal separation between adjacent sliding layers is 5.00 m. Each closed leaf must stay inside its 15° sector. The test projects every vertex onto the two bounding half-planes. Opening only increases that distance. The tightest tip has **7.57 mm** to the edge of its assigned sector. This is positive in the model but leaves very little tolerance for flex or a manufacturing error. The eight light sources lie 98.75 m ahead of the actual tower faces and behind the sliding stack. The parked opening clears their axial sightlines by 1,025 m.

At 323.10 s all 144 leaves are parked, with 7.463 km still separating the leading region from the stack and 4.79 s until it reaches the front face. The parked aperture clears the most offset region by 1.858 km. These are independent of the later crossings of the main frame.

| Cradle | Axis offset | Tail at plane | Tail clear of far face | Speed at plane |
|---|---:|---:|---:|---:|
| I | 2.591 km | 330.1944 s | 330.7855 s | 3,371 m/s |
| II | 7.988 km | 330.9425 s | 331.4896 s | 3,660 m/s |
| III | 2.945 km | 331.2887 s | 331.8175 s | 3,793 m/s |

The work through the [three individual tail crossings](berths.csv) is 312.147 PJ. For a conservative test, keep accelerating all three until 332 s. At 4,068 m/s this costs 396.129 PJ. The impulse is 1.853 × 10¹⁴ N s. A free gate of the registered mass would recoil at 84.22 m/s. The Edda connection absorbs that impulse. The test adds 9.153 PJ for the moving reference and tides and charges conversion losses.

| Weighhouse departure | Budget |
|---|---:|
| Passenger pulse | 406.705 PJ |
| Accidental load through the second Weir's line | 0.542 PJ |
| Reserved for the baffles, controls, image receiver and other motions | 10.000 PJ |
| Required at departure before crediting any return | **417.247 of 440 PJ** |
| Peak passenger pulse before controls | 76.573 PW |
| Peak with the scheduled auxiliary service | **76.622 of 80 PW** |
| Heat including quench and auxiliary allowances | **2.569 of 4.531 PJ** |

Assign 4 kg to each square metre of a leaf's bounding rectangle, including tapered voids. This gives 2.018 Mt charged against room 12. For each programmed radial distance L over time T, the smoothstep has peak speed 1.5 L/T, peak acceleration 6 L/T² and peak absolute mechanical power 2√3 mL²/T³. The fastest leaf reaches 3.981 km/s. The greatest acceleration reaches 3,595 m/s² and one element takes as much as 30.28 GN of radial force. The story stipulates a uniform body force on each leaf. The programmed timing pairs opposed sectors, cancelling their ideal net linear impulse. A drive failure on one side would require a different schedule.

Accelerating the leaves takes 4.200 PJ of positive mechanical work and braking takes the same amount back. The electrical supply before recovery is 4.215 PJ and the loss is 29.45 TJ. Both fit inside the existing 10 PJ auxiliary charge and 1 PJ local heat provision. A 10 kg/m² design would exhaust that charge with the baffles alone. A total loss of regeneration would defeat the heat allowance even with the lighter leaves.

An allowance of 48.21 TW over 120 seconds spends the remainder of the auxiliary charge. During opening the sum of the independent maxima for leaves, passengers and controls stays below 19.98 PW. The leaves have stopped by the later passenger peak. Using 5 GW/m², 5 MN/m² and 90% effective coverage as on Sounding requires a minimum gross terminal conversion footprint of 17.03 km². The room 04 mass budget can carry this at a tonne per gross square metre. No detailed thermal plumbing or structural fit for those terminal converters is established.

A 1.90 TW yard feed for 72 hours at 93% supplies up to 458 PJ. Yard infrastructure takes precharge heat. The 440 PJ reserve is 3.48 MJ/kg in room 08. The departure converter must handle about 268 TW of peak heating during translation. A 5% increase in the passenger peak would exceed the bus. At most 10% of auxiliary spending may lodge as local heat.

The gate can also receive the carrier. Its centre-of-mass kinetic energy plus even an untouched 24 PJ store would amount to 40.934 PJ. A 0.35% quench loss on that bound is charged to the gate. No recovered energy is credited to the passenger pulse. Dumping Sounding's remaining 6.26 PJ locally would overwhelm the whole terminal heat bank. A 0.1 s stop would also exceed the 80 PW port rate. The latch takes custody first. A separate matched sink accepting the upper load over the next ten seconds at constant power needs 4.094 PW. This is an assumed transfer capacity. A detailed debris trajectory is outside this calculation.

### A second station at Sirius

The cut to shot 46 skips 6.5 seconds of whole-region braking at the receiving end. Matching the conservative incoming speed of 4,068 m/s to the visible 1,597 m/s at uniform deceleration requires **380.15 m/s² over 18.41 km**. The stroke peaks at 74.23 PW, below the assumed 80 PW receiving rating. Braking in one second fails even on average. Of 335.96 PJ removed, 334.78 PJ returns to a stipulated 400 PJ of empty receiving storage and 1.176 PJ remains as heat.

The actual receiving offsets in [shot 46](../../src/direction.inl) include a 1,730 m longitudinal stagger. The three translated regions clear the ring by at least 3.264 km and each other by only 28.43 m. Flatten the three centres onto one plane and the nearest two regions overlap by 384.75 m. Their common velocity preserves this separation. These checks require matched endpoint frames and independently positioned saddles. An unmatched 10 km/s bulk speed from rest alone would add 2,400 PJ. Neither the stores nor the calculations supply the interstellar passage itself.

## Audit and repeat

The offline [bench](Bench.html) recalculates alternatives immediately. [Results](results.csv) gives the scalar quantities and units. [Checks](checks.txt) lists the comparisons that must pass. [Alternatives](alternatives.csv) compares proposals against named allowances. A passing comparison addresses only the stated constraint. It never establishes an optimum vessel.

From the project root, ordinary Python 3.10 or later reads the archived M30 measurements. The first command leaves them untouched. The second regenerates the derived tables and interactive bench.

```sh
python3 -B src/constraints.py --check
python3 -B src/constraints.py
```

For the M34 flight build, use the [independent replay](../review/flight/replay.sh) from the project root after building the meshes. It puts all fresh measurements and a recalculated bench in a separate workshop directory. To measure another design in place, the commands below overwrite the local survey. Preserve a historical copy first if you intend to compare different cuts.

```sh
source environment.sh
make prep
make workshop/meshes/complete
g++ -std=c++20 -O1 -Iworkshop/tools/usr/include -fopenmp \
  design/engineering/measure.cpp -l:libembree4.so.4 -o workshop/bin/tare-measure
TARE_QUICK_BVH=1 workshop/bin/tare-measure 2048
python3 -B design/engineering/drive/study.py --reuse
python3 -B src/constraints.py
python3 -B design/engineering/drive/study.py --check
python3 -B src/constraints.py --check
```

The optional second argument to the probe selects an existing output directory. The optional third argument selects all, geometry, clearance, motion or flight. Geometry runs the surface, sweep and receipt tests. Motion samples both actor tracks and the quarantine cast. Flight reuses the same single pass of the 62.5 ms trajectories for its 125 ms comparison. If the drive mounting geometry changed, follow the [drive remeasurement procedure](drive/README.md) and solve fresh witnesses with --write before replaying the constraint tables. The ordinary --reuse path only accepts force certificates that still verify.

The probe uses the same articulated model, actor transforms and deterministic launch code as the film. It builds no movie frames. Hardware, math libraries and changed mesh order can shift the last digits of the Monte Carlo survey. The Python replay reads the stored survey. Run the C++ command after geometry or blocking changes.

The optional command `node design/engineering/test-bench.js` checks all 17 presets, the five steering allocations, eight combined braking and cooling faults, 28 refit combinations and the extremes of the 14 controls using the embedded data. It verifies the printed sweep against the underlying measurements, numerical behavior and finite SVG coordinates. Browser typography and layout are outside that test.

### Grounding and limits

The production [research notebook](../../research/Notebook.md) indexes [NASA on thermal control](https://www.nasa.gov/smallsat-institute/sst-soa/thermal-control/), [power](https://www.nasa.gov/smallsat-institute/sst-soa/power-subsystems/), [optical communications](https://www.nasa.gov/mission/deep-space-optical-communications-dsoc/) and the [NASA visualization of a distant accretion disk](https://science.nasa.gov/svs/black-hole-accretion-disk-visualization/). The [ray table](../physics/bending.tsv) underlies the visible bending. [Alcubierre's speculative metric](https://arxiv.org/abs/gr-qc/0009013) motivates the distinction between coordinate motion and measured acceleration. None of these references establishes a realizable drive, releasable artificial gravity, the assumed component ratings or the fictional exchange rules.

