# TARE • Which part breaks first?

[Try the interactive tests](Bench.html) · [Read the adversarial hearing](../review/Hearing.md) · [Inspect the calculation](../../src/constraints.py) · [See every competing proposal](alternatives.csv)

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

| Aft pair | Projected reach | Result |
|---|---:|---|
| Installed, ±0.85 rad | 268.31 m | At most 1.380 times the face area inside the strip |
| Double the area, same traverse | 379.45 m | Exceeds the strip |
| Double the area, ±0.50 rad | 276.53 m | Fits, sacrificing 41.2% of angular range |
| Double linear size, ±0.50 rad | 391.08 m | Exceeds the strip again |

Assume 60% of room 22 belongs to heads and the rest to their fixed supports. Divide that share in proportion to the cubes of the eight scales. Geometrically similar heads at twice the area cost 2√2 times the original mass. **The smaller refit works.** Its 774,058 extra tonnes fit the 1,349,262 t foundry allocation. Enlarging all six moving heads costs 1,386,795 t before structural changes. A lighter support design could change that result. Doubling the arms' area alone supplies neither an extra reference nor a second exit for trapped heat.

**Why keep the foundry?** It regenerates shield tiles. Taking out the whole deck leaves only cold spares. Replacing it with more of the room 08 store could add 16 PJ at the adopted density. A second complete room 04 or 08 weighs 2,023,893 t each. Even if the yard finds that mass, two full continuous plants deliver 71.68 TJ in 28 s, against a translational change of 16,068 TJ. Doubling steady heat through fixed area costs a 19% rise in absolute radiator temperature, to 1,570 K. An external plant can shorten charging. It cannot increase the carrier's internal pulse connections or replace its local cooling loops.

This is a design trade. A different yard could build a specialist ship, requalify the frame and give it support ships. None would create another certified ballast stroke at this appointment. The [emergency order](../Dispatch.md) explains the 18-day qualification and the single physical loop.

## J08 • Why does a shield heal while its donor dies?

Closing a hole only re-establishes field continuity. Receiver hardware takes the previous load. A branch in this film can close while hot, accept further work and lose the exit that would empty it.

### First test the whole ship

The 2300 [design line](../log/designs.csv) gives 200 GW standing waste at 1,320 K. For emissivity 0.88 the outward net flux to 3 K is εσ(T⁴ − 3⁴), about 151.5 kW/m². Required direct area is **1.3202 km²**. I cast cosine-weighted rays from the highest-detail models. A ray counts only if it misses the same ship out to 20 km. Each louver credits either its top or the exposed backing once. A slat credits both broad faces, its long edges and its inboard end. The actuated cap and unmarked iron grilles receive zero credit. The cold backing colors in the beauty pass are artistic materials. The calculation assumes the counted surfaces are coupled to the hot circuit and coated to the same emissivity.

| Survey of the parent model | Gross area | Mean direct area |
|---|---:|---:|
| Both broad faces of 48 slats | 1.7425 km² | 0.6840 km² |
| Narrow slat walls and ends | 0.7407 km² | 0.2388 km² |
| Two aft radiator grilles | 0.8775 km² | 0.5296 km² |
| Total credited | 3.3606 km² | 1.4525 km² |
| Four iron shoulder grilles excluded from the sum | 0.4261 km² | 0.3377 km² |
| Weir's ten upper rectangles, separate hull | 0.2280 km² | 0.1636 km² |

The broad faces return 39.26% direct visibility. They would need 75.77% on their own. The base [survey](areas.csv) uses 3,997,696 samples across the two hulls, two independent seeds and four clocks. [Each bank](radiation.csv) uses the lowest clock mean minus three estimated sampling errors. Errors are independent Bernoulli variances within each surface, weighted by area and combined in quadrature. This allowance addresses sampling noise. Unknown coatings, changing temperatures, nearby traffic and multiple reflections remain systematics. Internal re-emission is given no additional credit.

The parent-only minimum after the sampling allowance is 1.4451 km² or 218.93 GW. A second [fitted survey](fitted.csv) adds all 48 separate shutter leaves and 16 attached or departing lighters, with 5,849,088 more rays at seven clocks including a launch and two lighter releases. It keeps the leaves fitted even in distant shots where the film omits them. The working figure falls to **1.4371 km² or 217.71 GW**. [Isolating the worst spar](spars.csv) subtracts its full upper contribution of 0.26545 km² to give 177.49 GW. Using the intact hull's shadowing after a failure is conservative if the rest of the ship stays clean. The Weir's upper grilles, including obstruction from their new headers, can reject 24.62 GW on the same assumptions.

### The severed return in shot 26

The following is a calibrated transient. The operating point and threshold reproduce the staged break. The renderer supplies timings and two distinct locations. It does not compute a pressure failure.

1. **109.30 to 181.30 s.** Earlier work leaves 38 GJ in one shoulder. For the plotted history this accumulates linearly. The final shield return accepts the equivalent of 100 GW from 179.50 to 183.70. That is 420 GJ over 4.2 s. The assumed fixed work per interval is part of the scene's threat. Weakening the strike or accepting a gap reduces it.
2. **181.30 s.** The front of the last packet arrives. A routed 450 m return at 250 m/s gives 1.80 s of delay. The direct separation between the second impact and eventual rupture markers is about 239 m. The assumed route bends around the supporting structure. The stream is a closed return. The 100 GW includes the heat equivalent of arresting its motion. At 70 kJ per kg of usable temperature rise it consumes as much headroom per second as 1,429 t of fresh sink material. That figure is a thermal equivalent, with no such mass leaving the ship.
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

The film's [ray calculation](../../src/gravity.inl) uses tabulated null-ray deflection and equatorial crossings for the *image* of distant luminous gas. The projected impact parameter grows in [three steps](../../src/blocking.inl) to 0.280 + 0.384 + 1.089 = 1.753 km by 214.70 s and contracts from 317.41 s. Deflection falls to zero by 7.89 critical radii, or 13.831 km on the image plane. It applies to rays crossing that plane behind foreground objects. The gate centre is 14.700 km away. A fixed vertex is only 9.633 km from the mouth, so parts of the gate can be seen through this effect. The taper defines neither a spherical exclusion zone nor a force law.

**The mechanical path is the existing return.** The quarantine circuit can apply a differential load through a connected line. One blue return releases. Its mate remains coupled to the intake and transmits force back into the second Weir. Sharing a projected bearing, passing close to the image or lighting up a duplicate signature cannot attach a new hull to that circuit. Sounding later offers its own qualified loop to the one ballast collar. This selective mechanical connection is an explicit invention.

- At **219.958 s** a Shoal's oriented box is 3.407 km from the intake and the connected Weir's is 9.047 km away. Another hull centre can be within 3.86° of the same direction. A Writ subsequently passes within 4.018 km. See the [closest examples](encounters.csv) and [12 Hz cast survey](contacts.csv). These are conservative box distances in the staged cast. Split pieces, drones, lighters and transient debris are excluded. A negative entry marks an absent actor or an inactive test.
- From 213.25 to 225.56 s the second Weir carries 273 m/s initial drift and an added acceleration of (11.22, −7.46, 0.62) m/s². That is 105.21 GN on 7.8 Mt, 1.295 × 10¹² N s of extra impulse, 401.62 TJ of mechanical work and a 1.022 km departure from free coast. A disconnected neighbor keeps its own drift.
- A single half-frame carrying force for the other half transmits roughly 52.60 GN. With a hypothetical 50 GN sustained allowance it is overloaded. If both halves take their own equal share of acceleration, this extra internal reaction disappears. This comparison states a load scale. The fracture time is staged. A validated fracture time would need an actual joint section, constitutive data and a crack model.

## J11 • Where did the impulse go?

The blue light marks excited material already in the lane. If a free ship tried to supply Sounding's 3.736 × 10¹³ N s change of momentum by emitting photons, the minimum energy would be 1.12 × 10²² J. The pulse store contains 24 × 10¹⁵ J. Even emptying it removes just 0.267 kg of mass equivalent.

### The reaction partner

Assume a pre-established field can transmit opposite impulse and torque to the bulk of Edda. The local port can close a prepared stroke without waiting for commands from the planet. Signals to its centre take 0.498 s each way. During propagation the field itself must carry the outstanding momentum. A conventional material tether could not do this. The available reactions are coupled to a prepared anchor. Open space offers no equivalent connection.

The model deliberately uses a favorable orbit. At 307.000 s the Edda-centred port position in km is (27,719.643, 55,888.793, 135,751.332) and its velocity in km/s is (19.765405, −3.980501, −2.397211). Choose angular velocity Ω of 0.000142 rad/s around the modeled pole. A lever turning with Edda then matches the port's orbital velocity at the reference instant. This implies a circular orbit of 16.848° inclination, μ = 6.15920 × 10¹⁶ m³/s² and M = 9.22823 × 10²⁶ kg. The illustration uses I = 0.4 MR² for Edda's bulk inertia with R equal to its 60,000 km radius. These are chosen fictional parameters. Visible cloud texture motion is not a measurement of the planet's inertial frame.

For an increment of ship impulse J and angular momentum change ΔL, add to the local kinetic work

> (Vport − Ω × rship) · J − Ω · ΔL

and allow for quadratic planet recoil, bounded by |J|²/(2M) plus |r × J + ΔL|²/(2I). This is a local Newtonian account with an invented force path. It matters which frame takes the reaction. For the turn, relative speed reaches 22.84 m/s. The signed moving-reference term is −272.51 TJ. I discard that benefit and charge **+363.74 TJ** by summing absolute local bounds. Planet recoil is at most 13.42 J for this maneuver after accounting for the linear work term. The orbital tidal allowance adds 0.441 TJ. Another 250 m/s adverse relative speed along the impulse history would break the energy budget. No free acceleration in arbitrary orbits follows from this example.

### Launch and turn

The [flight replay](flights.csv) samples every release and the deterministic ribbon that follows it, including its out-of-plane bend. Positive and negative kinetic increments use the local port frame after release. Initial ejection uses the moving parent's frame. Energy for the later independent combat inserts has no one-to-one trajectory in the edit and is outside this test.

| Flight cohort | Ejection | Later positive work | Later braking | Fastest measured exit track |
|---|---:|---:|---:|---:|
| 6,400 Gannets at 60 t and 900 m/s | 155.52 TJ | 427.09 TJ | 326.64 TJ | 1.738 km/s |
| 8,192 Vanes at 52 t and 628 m/s | 84.00 TJ | 843.16 TJ | 652.52 TJ | 3.193 km/s |

Blue launches span 117.49 to 136.591 s, averaging 8.14 TW. Opposed slots nearly cancel initial momentum. Each of the four Assizes pays 21.00 TJ and would take a 1.17 m/s kick without compensation. The red and blue stores are independent. A Gannet store at carrier density holds 33.88 GJ. Its costliest measured post-release one-way track needs 103.36 GJ. For this reason the prepared departure field continues to supply the scheduled exit track. The return path brings braking energy back to the larger machine. The smaller craft spend their own sinks on their subsequent independent passes. This is another demanding assumption. Losing that path could cost the intercept.

Two finite-difference spacings, 125 and 62.5 ms, disagree by less than 0.55% on totals. The calculation adds 3% to positive track work, subtracts 3% from available braking and charges an unsigned allowance for the moving anchor. It includes release alignment, tide and parent recoil. The resulting blue allocation is +0.934 and −0.317 PJ. Red is +1.334 and −0.633 PJ across four parents. Its combined modeled converter loss is 6.90 TJ. The release speeds are boundary conditions. The off-camera acceleration inside each launch station is unresolved. Half-second power bins test group rates, without claiming a peak at an individual contact.

The [turn replay](turn.csv) differentiates the 279 to 307 s Bézier path. It enters at (190, 0, −2) m/s and joins the outgoing velocity of 840 m/s continuously. The independent attitude is yaw about Y, pitch about the rotated Z, then roll about X. A uniform 48 Mt box with the registered dimensions gives principal moments from m(b² + c²)/12. The code rotates the angular momentum vector back into the port frame at every step. This estimates a distribution. It does not identify the contents of every inaccessible bay.

| Sounding, up to physical capture | Work or allowance |
|---|---:|
| Translation gain and braking | +16.23640 and −0.16850 PJ |
| Attitude gain and braking | +0.25886 and −0.25891 PJ |
| Upper reaction and tide costs | +0.36418 PJ |
| Launch and initial Gannet tracks, including anchor margin | +0.93386 and −0.31684 PJ |
| All projector bearings, conservative cycle allowance | +0.11980 and −0.11647 PJ |
| Attached loads and sixteen lighter releases | +0.10000 PJ allowed |
| Total gross and recoverable work | **+18.01311 and −0.86072 PJ** |

The 100 TJ envelope allows three full angular spin-ups of the embarked mass at the bounding radius, plus 235 m/s apiece for departure. After separation each lighter trims on its own equipment. All heads are charged as if their full moving mass were at the outer radius of the largest articulated head. Oscillating yaw at 0.35 radians of phase per second gives at most 36 positive half-swings of kinetic energy through capture, including one unmatched endpoint.

The continuous 1.28 TW plant could supply 35.84 TJ over the last 28 seconds. A 100 GW dock feed charging at 93% for 72 hours can put 24.1056 PJ into room 08, capped at 24 PJ. This requires 11.86 MJ/kg of allocated store. The dock rejects 7.53 GW of its own conversion heat. The ship allows standing waste of 200 GW, 6 GW of incident and parasitic heat and 7 GW of charging loss. **213 GW fits the fully dressed 217.71 GW rejection budget.** The same charge from the ship's own plant gives 220.53 GW. With all services running the isolated charge requires about 89 hours instead.

The dock test leaves 4.71 GW of cooling margin. If absorbed sunlight, warm surroundings and other external loads together exceed 10.71 GW, the ship must shed service load or slow charging. A first-bounce survey cannot certify environmental performance throughout the entire orbit.

**How much does the new light cost?** At a stellar temperature of 5,020.38 K and an effective angular radius of 0.00339 rad, σT⁴ sin² α gives 414 W/m². This uses the middle of the visible stellar limb. The eclipse test in J09 uses its outer edge. Project the three visible faces of Sounding’s registered box onto a plane normal to the star. The largest area at quarter-second intervals through latch is 23.81 km² at 250.25 s. At an assumed 35% bolometric absorptance the direct load is 3.45 GW. The emissivity for the ship's cooler infrared spectrum is a separate input.

The upper bound on the box projection at any orientation is the length of the vector of its three face areas, 25.31 km². At 5,098 K with another 10% area allowed for moving hardware, the direct load is 4.29 GW. This leaves 1.71 GW of the 6 GW allowance for reflected light, planetary infrared and parasitic loads. At 70% absorptance direct light alone would exceed that allowance. This sensitivity test does not establish the actual coating or the total diffuse heat load.

The peak measured turn draw including simultaneous bearing drives is **2.020 PW** on a 3 PW bus. The analytic ceiling is 2.338 PW. It bounds translational derivatives by the control polygons, angular rates and accelerations by smoothstep extrema and the reference mismatch by orbital geometry. The sampled and analytic tests answer different questions. The 25 ms turn step resolves the shape of the demand. The ceiling covers unsampled instants. Two comparisons against the 50 ms integration and the film's [actual poses](positions.csv) are included in [the tests](checks.txt).

### Where the heat stays

Let F be gross positive work, B braking work, η the one-way efficiency and f the active fraction of the recovery connection. The electrical debit is F/η − fηB. The heat deposited locally is F(1/η − 1) + B(1 − fη). Unused electrical energy stays in the store.

At η = 99.65% and full recovery, the debit is **17.219 PJ** and the residual allocation is at least **6.781 PJ**. Converter losses total 66.28 TJ. The six feeder roots are budgeted at 60 GW electrical each, over and above 180 GW service. They operate at full equivalent duty from 109.30 through 266.00 s, deliberately longer than some visible runs. A quarter of their supplied work remains as local heat. Add the cost of a 93% generating plant and the incremental waste is 117.10 GW, or another 18.35 TJ. Exported field work goes to remote receivers, including the damaged return discussed above.

- **84.63 TJ** fits the 106.25 TJ active bank. The pulse needs distributed deposition. A 7.07 TW measured thermal peak implies 33 K/s if spread across all active material. The assumed thermal connections take 9 TW. A quarter-second delay alone would need 1.77 TJ of local headroom. Reaching only 75% of the nominally active material fails.
- **93.38 TJ** fits if the highest-yield spar stops working at T+0 and the hull stays intact. This leaves roughly 452 seconds of additional idle operation at the same deficit. Losing actual metal could invalidate the dry tag long before that.
- **113.17 TJ** at 0.50% one-way loss fails. The cutoff is about 0.464%. Letting 5% of the braking work miss the return also fails. [Sweep both sides of that boundary](loss.csv).

**At 307.000 s** the ship's centre is still 5.400 km from the optical centre. Transform the actual forward tag at local (4.114, 0.121, 0.510) km into the port frame. It reaches a calibrated acceptance plane 1.29448 km upstream of the image, with 586.89 m transverse offset inside the depicted 780 m ring. Calibration uses the scripted contact time. A 200 m further lateral error would miss. The first visible chips follow at 307.11 s and the large structural split at 308.66 s. No propellant mass is debited before latch. Even the entire charge plus a generous full-plant allowance represents under 0.272 kg of mass equivalent. Trim is ±48 tonnes on a single cold-tested, continuously bonded 48 Mt loop. One remaining Gannet exceeds that margin and also fails the independent empty-deck rule. No amount of numerical mass matching repairs a missing force path.


### At the passenger gate

Three independent passenger saddles use three separately centered regions with a common destination. There is one qualified ballast loop opposite them. The common coordinate acceleration is **386 m/s²**, or 39.36 g. The smooth adjustment of inter-ship spacing from 318 to 328 s adds 17.04 m/s² to Cradle III just after 322 s. Its brief coordinate peak is **41.10 g**. Ordinary rear thrust would be lethal. The story requires a local free-fall region that carries the cells, occupants and enclosing machinery together. It must follow the additional berth motion too.

The [mesh test](clearance.csv) sweeps every relevant vertex around the spin axis. The longest half-axis is 1,640 m. The maximum transverse envelope is 499.28 m, giving a 1,714.32 m enclosing sphere. Each translated region has radius 1,900 m. Even the tightest slot leaves 171.05 m to the conservative inner gate radius. This inner radius comes from triangle boxes carried through all axial rotations. The minimum lateral separation between regions is 892.94 m. A 1,600 m sphere exposes the tips. A 2,100 m sphere can no longer be certified clear. A common region for the whole group would also have to contain the large separation of their longitudinal ends.

Allow a gradient of 0.0001 per second squared and a cell limit of 0.05 g. The centre-to-tip residual is at most 0.1714 m/s². Add 0.021² × 499.28 = 0.2202 m/s² from the rotating hull. The total 0.3916 m/s² is 0.0399 g. The full end-to-end difference from the gradient can be 0.343 m/s². The separately rotating service bands are unoccupied. Double the gradient or increase occupied hull spin to 0.03 rad/s and the cell limit fails. A failed region would be catastrophic. Neither the gradient nor the tolerated value is a medical finding.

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
| Reserved for controls, image receiver and untracked motions | 10.000 PJ |
| Required at departure before crediting any return | **417.247 of 440 PJ** |
| Peak passenger pulse including the reaction allowance | **76.573 of 80 PW** |
| Heat, including quench and control allowances | **2.569 of 4.531 PJ** |

A prepared yard feed of 1.90 TW for 72 hours at 93% supplies up to 458 PJ. Yard infrastructure takes precharge heat. The 440 PJ reserve is 3.48 MJ/kg in room 08. The departure converter must handle about 268 TW of peak heating during the translation. A 5% increase in the electrical peak would exceed the bus. Controls and cleanup must avoid that peak. The independent 10 PJ allocation is a ceiling chosen for the story, with at most 10% lodged as local heat. It is not a simulated impact history.

The terminal can accept the whole carrier as a return load. Its center-of-mass kinetic energy plus even an untouched 24 PJ store would amount to 40.934 PJ. The gate heat account includes a 0.35% quench loss on that bound and takes no credit for the recovered energy toward the passenger pulse. A local dump of the carrier's residual 6.78 PJ would exceed the terminal heat bank. Exchange into separate return storage or export through the paired loop is essential.

At Sirius the visible speed is 1,597 m/s. In matched endpoint frames the conservative common end speed gives 335.96 PJ of braking, with 334.78 PJ recovered into a stipulated 400 PJ of empty receiving storage and 1.176 PJ left as heat. An unmatched 10 km/s bulk speed from rest would add 2,400 PJ for this mass. The film assumes frame matching and a separate paired-station service. The calculation cannot supply that service from the listed stores.

## Audit and repeat

The offline [bench](Bench.html) recalculates alternatives immediately. [Results](results.csv) gives the scalar quantities and units. [Checks](checks.txt) lists the comparisons that must pass. [Alternatives](alternatives.csv) compares proposals against named allowances. A passing comparison addresses only the stated constraint. It never establishes an optimum vessel.

From the project root, ordinary Python 3.10 or later reads the included measurements. The first command leaves them untouched. The second regenerates the derived tables and interactive bench.

```sh
python3 -B src/constraints.py --check
python3 -B src/constraints.py
```

To repeat the mesh measurements after a design change, use the same C++ dependencies and model cache as the picture. These commands overwrite the local survey. Preserve a historical copy first if you intend to compare different cuts.

```sh
source environment.sh
make prep
make workshop/meshes/complete
g++ -std=c++20 -O1 -Iworkshop/tools/usr/include -fopenmp \
  design/engineering/measure.cpp -l:libembree4.so.4 -o workshop/bin/tare-measure
workshop/bin/tare-measure 2048
python3 -B src/constraints.py
python3 -B src/constraints.py --check
```

The probe uses the same articulated model, actor transforms and deterministic launch code as the film. It builds no movie frames. Hardware, math libraries and changed mesh order can shift the last digits of the Monte Carlo survey. The Python replay reads the stored survey. Run the C++ command after geometry or blocking changes.

The optional command `node design/engineering/test-bench.js` checks all 15 presets and the extremes of the 13 controls using the embedded data. It verifies numerical behavior and finite SVG coordinates. Browser typography and layout are outside that test.

### Grounding and limits

The production [research notebook](../../research/Notebook.md) indexes [NASA on thermal control](https://www.nasa.gov/smallsat-institute/sst-soa/thermal-control/), [power](https://www.nasa.gov/smallsat-institute/sst-soa/power-subsystems/), [optical communications](https://www.nasa.gov/mission/deep-space-optical-communications-dsoc/) and the [NASA visualization of a distant accretion disk](https://science.nasa.gov/svs/black-hole-accretion-disk-visualization/). The [ray table](../physics/bending.tsv) underlies the visible bending. [Alcubierre's speculative metric](https://arxiv.org/abs/gr-qc/0009013) motivates the distinction between coordinate motion and measured acceleration. None of these references establishes a realizable drive, releasable artificial gravity, the assumed component ratings or the fictional exchange rules.

