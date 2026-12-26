# Can the stern actually turn Sounding?

**The five main rings are large enough for the forward push under the proposed field rating. All eleven together fail to steer the ship from the stern.** At latch the required force points only 3.57° off the bow. Applying it four kilometres behind the centre would produce far too much turning moment. Balancing the six components with forward-only steerable forces at the measured mounts would require at least one direction **86.60° or more** off the bow, even with unlimited thrust.

The design uses four buried, reversible steering pads and an offset spare. The field has to be engaged before the first ignition flash. Its reaction partner, power supply and common heat bank are those of [the J11 account](../README.md#j11--where-did-the-impulse-go). This is an inverse problem in a fictional system. Mechanics constrains what the connection has to do. It supplies no working design for the connection.

[Measured mounts](mounts.csv) · [Applied forces](forces.csv) · [Torque and steering bounds](moments.csv) · [Losses and alternatives](faults.csv) · [Reserve dispatch](reserve.csv) · [Numerical checks](checks.txt)

These tables preserve the M30 reference survey. See the [M34 flight qualification](../../review/Qualification.md) for the revised bearing and cooling allowances, the measured steering faces in the installed mesh and a separate check of the last turn on each small machine.

## How large is a drive?

Measure the recess, disk and throat ring in the fitted mesh with [the film's mount finder](../../../src/nozzles.inl). Each nominal bell of sketch radius a becomes an ellipse of semiaxes a sᵧ and a s_z after the separate axis fits. Its transverse footprint is A = πa²sᵧs_z. The quoted diameter is 2√(A/π). The outer luminous ring encloses 0.738² A, about 54.46% of that area. The hub, separate disk, gaps and webs interrupt the light. Neither area is a measurement of open exhaust flow or load-bearing wall section.

| Hull | Length, m | Registered t | Mouths | Gross m² | m² per 1,000 t | Axial test, m/s² |
|---|---:|---:|---:|---:|---:|---:|
| Sounding | 8,400 | 48,640,000 | 11 | 659,246 | 13.55 | 61.0 |
| Weir | 2,840 | 7,800,000 | 3 | 128,751 | 16.51 | 74.3 |
| Shoal | 934 | 472,000 | 3 | 12,958 | 27.45 | 123.5 |
| Gannet, slot specification | 38 | 60 | 2 | 21.75 | 362.50 | 1,631 |
| Pharos | 172 | 16,000 | 4 | 752.81 | 47.05 | 211.7 |
| Cradle | 3,280 | 16,000,000 | 9 | 240,411 | 15.03 | 67.6 |
| Assize | 3,580 | 57,200,000 | 18 | 856,768 | 14.98 | 67.4 |
| Writ | 1,990 | 4,060,000 | 18 | 86,473 | 21.30 | 95.8 |
| Harrow | 535 | 339,000 | 18 | 15,925 | 46.98 | 211.4 |
| Vane | 30 | 52 | 2 | 30.13 | 579.51 | 2,608 |
| Weighhouse | 4,120 | 2,200,000,000 | 0 | — | — | — |

The last column tests the same **5 MN per active m²** and **90% usable footprint** on each registered mass with every ring active. It ignores steering, electricity, heat, duty cycle, frame loading and occupants. This chosen test rating measures force transferred per area of interface. A separate test allows 5 GW/m² of bidirectional electrical handling. Neither figure comes from a known material. Cradle's 386 m/s² departure is a station service. The station's 33,500 m transverse structure has a different mechanism.

Sounding is 221 Gannet lengths but carries the mass of about 811,000 Gannets. Per tonne the twin-slot Gannet gets 26.7 times the gross drive area. Assize is 43% as long as Sounding yet carries 18% more mass. Its 5,460 m tall body explains why length alone is misleading. The [full comparison](fleet.csv) also gives beam, height, diameters and room 01 mass per footprint. The verifier checks the mouth count at all three detail levels, counting one example per class. The low-detail Shoal footprint differs by 19.5%. All sizing uses detail 2.

### What physically fits?

The [carrier model](../../../src/fleet.hpp) has one 479.39 m equivalent centre ring, four 344.56 m outers and six 149.81 m auxiliaries. The five main footprints total **553,484 m²**. The six others add 105,761 m². Once the decks are empty, 48.000 Mt at 49.84 m/s² requires 2.39234 TN just before capture. Its forward component is 2.38770 TN.

- The axial rating implies a minimum gross area of 2.38770 × 10¹² / (0.9 × 5 × 10⁶) = **530,600 m²**. With the same proportions the five diameters could shrink only 2.09%. The minimum usable fraction at fixed diameter is 86.28%.
- Halve the rating and the diameters must grow by 38.47% for the same five-ring job. With centres fixed, the upper and lower outer footprints already touch at 4.35% growth. Plumbing and collars consume additional space.
- At 80% usable area the five require 5.392 MN/m². If the field acts only inside the luminous envelopes at 90% coverage, they require 8.801 MN/m². The whole collar must participate or the load must move elsewhere.
- For a conventional rear push, accelerating just the forward half at the final axial scale would transmit roughly 1.20 TN through a middle cut. Even a hypothetical 500 MPa net axial allowance implies about 2,392 m² of effective section. A distributed body force matching 99% of that demand would leave about 24 m² on the same test. This neglects bending, buckling, vibration, joints and safety factors.

## Can steering close all six equations?

Differentiate the [flight cubic and independent attitude](../../../src/constraints.py). In body axes, F = m Rᵀa and T = Iω̇ + ω × Iω. The uniform 48 Mt rectangular inertia, registered dimensions, centre at the model origin and prescribed centre track follow J11. The calculation checks the torque independently against the time derivative of port-frame angular momentum. It excludes the individual release impulses, internal moving masses and flexible modes. A separate inertia sweep tests sensitivity.

Each bell at rᵢ applies fᵢ. Require Σ fᵢ = F and Σ rᵢ × fᵢ = T. The two right columns below are **separate** optimizations on all eleven mounts, with no help from the buried pads. One bounds the minimum forward steering angle without a load ceiling. The other permits any direction, including reversal, and minimizes the largest |fᵢ|/(0.9 Aᵢ).

| Time, s | Forward TN | Total tilt | Least forward cone | Least reversible MN/m² |
|---|---:|---:|---:|---:|
| 267⁺ | 0 | pure torque | infeasible below 90° | 7.992 |
| 279⁺ | −0.135 | 102.53° | infeasible | 28.462 |
| 281 | 0.071 | 83.76° | 89.980–89.981° | 30.451 |
| 283.2 | 0.303 | 65.58° | 89.913–89.915° | 30.727 |
| 285.84 | 0.580 | 47.94° | 89.813–89.815° | 28.480 |
| 294 | 1.356 | 15.43° | 88.49–88.51° | 10.183 |
| 299⁻ | 1.765 | 6.83° | 6.83–6.87° | 3.744 |
| 299⁺ | 1.765 | 6.83° | 88.28–88.30° | 12.634 |
| 307⁻ | 2.388 | 3.57° | 86.60–86.63° | 10.741 |

The 299 s reversal of the verdict is real in the script. The pitch ramp ends with continuous rate and a jump in angular acceleration. At 267⁺ the torque reaches 1.18247 × 10¹⁵ N m during coast. At 279⁺ the pads must act alone. The [engagement cues](../../../src/ignition.inl) begin at 279.240, 280.050, 280.852, 281.662 and 282.780 s. Each group ramps over 0.42 s. The force first acquires a positive forward component at 280.3165 s. The translation first gains kinetic energy at 283.1018 s. The [revised drive light](../../review/motion/DriveLight.md) uses the pressure on five active faces. A brief starting glint can precede positive force. The six smaller rings stay in reserve.

The test treats the commands as ideal, including both sides of sudden changes. A finite actuator would need advance commands and a softened trajectory. As a scale check, averaging the translated path over a centred 100 ms box bounds the position and speed changes by 0.021 m and 1.25 m/s using the peak acceleration. That estimate leaves the timing and attitude of a redesigned controller open.

### Why trust a minimum?

[The solver](local.py) gives two independently checkable witnesses. Let Bᵢ take a local force in TN to its force and moment in TN and 10¹⁵ N m, using positions in km. Let b be the requested six-vector. Any virtual displacement d gives a lower bound on peak loading of

> (d · b) / Σ [(0.9 Aᵢ / 10⁶) |Bᵢᵀd|].

The upper bound is an explicit balanced force allocation. The gaps are below 0.001 MN/m². For steering, a feasible combination of 32 forward rays at each station gives the upper angle. At the lower angle, let u = Bᵢᵀd. The test requires uₓ + tan(θ) √(uᵧ² + u_z²) ≤ 0 at **every** station and d · b > 0. No positive combination can then produce b. The [force rows](forces.csv) and [dual vectors](moments.csv) let the verifier check those inequalities without trusting a solver status.

## A distributed force path

The [fitted installation](../../../src/traction.inl) has shoulder centres at (+2700, +90, ±680) and (−2700, −90, ±680) m. The fifth centre is (−830, 0, 0) m. Each 320 × 180 m working rectangle has 16 × 9 cells of 20 m pitch. Projecting one active face per cell gives 51,840 m² within 1 m² of mesh precision. Each site can transfer 259.2 GN under the stated test. At an assumed 1 t/m² of working footprint, the five cost 288,000 t of room 03's 337,316 t. Of the remaining 49,316 t the sixteen Pharos launch shoes use 16,000 t. That leaves 33,316 t for trim equipment and connections. This is a mass allocation, with no measured component technology behind it.

**The first placement failed.** At (+2800, +200, ±800) m, only 40,375 of 58,101 vertical columns per fore rectangle intersected the bare ship on both sides. Each revised rectangle passes all 58,101 columns at 1 m spacing and the coarser 2 m grid. Minimum measured bracket depth is 180.02 m at the fore sites and 378.42 m at the reserve. This checks the [outer envelope](shoulders.csv). Voids or other internal equipment can still intervene.

The [built frames](frames.csv) measure about 320.46 × 13.30 × 180.46 m including webs and braces. Their nearest approach to any of the 24 [Gannet channels](../../../src/gallery.inl) is **21.22 m**. The spare's diagonal brace reaches 6.651 m below centre. The guide roof is 74.872 − 47 = 27.872 m below centre. An enclosing-box lower bound and a vertex-to-guide upper bound agree to within a centimetre.

### Which loads go where?

Distribute positive axial force over the active main area in proportion to the five cue ramps. Six small rings are held in reserve. The four pads share the remaining force equally. Subtract the stern's torque and the torque of this equal share. For the remaining moment H, with pad positions dᵢ measured from their active centroid, add

> [(Σ (|dᵢ|² I − dᵢdᵢᵀ))⁻¹ H] × dᵢ

to each force. These additions sum to zero and produce H. This rule minimizes the sum of squared correction forces. It can differ from the minimax solution. The points describe equivalent loads on an extended field. For the mass to follow, that field must couple through the frame and its contents.

The nominal peak is 200.32 GN per pad near 285.84 s. At 90% coverage this calls for at least 44,515 m² of working rectangle per loaded site. Doubling the assumed moments of inertia raises the sampled peak to 251.50 GN. Moving the assumed centre of mass by 50 m along any one axis raises the worst tested peak to 207.97 GN. These [alternatives](faults.csv) test loads and flux only.


### Why put a spare 830 m aft?

At 279⁺ no primary has engaged yet. With any one shoulder absent, even the best reversible allocation over the other three needs **5.086 to 5.426 MN/m²** depending on which one failed. The [three-pad certificates](three.csv) use the same lower and upper tests as the stern. Putting a spare at the ship centre would still ask up to 292.38 GN of a single site under this controller. Moving it aft shares the higher demand after an aft failure while keeping enough leverage in the fore-failure case.

| Site isolated throughout | Largest sampled site, GN | Upper bound, GN | Spare peak, GN | Spare heat, TJ | Extra debit over J11, PJ | Extra heat over J11, TJ |
|---|---:|---:|---:|---:|---:|---:|
| None | 200.32 | 212.62 | 0 | 0 | 0.444 | 4.880 |
| Aft −Z | 250.45 | 255.11 | 229.42 | 1.493 | 0.524 | 5.450 |
| Aft +Z | 251.74 | 256.41 | 229.71 | 1.606 | 0.530 | 4.764 |
| Fore −Z | 251.76 | 256.99 | 184.89 | 1.049 | 0.504 | 5.032 |
| Fore +Z | 246.38 | 251.61 | 185.31 | 1.077 | 0.503 | 4.989 |

On the aft +Z outage the spare takes (−3.30, −181.12, −141.25) GN near 285.26 s. Across the four outages its highest sampled bidirectional demand is 35.31 TW and its peak converter heat is 123.22 GW. The 5 ms survey bounds site force at 256.99 GN, leaving **2.21 GN** against the assigned limit. A [finer replay on M34](../../review/Qualification.md#how-much-redundancy-survives) reduces the upper bound to 251.864 GN on the same control law. Each run starts with a known, electrically isolated fault. Failover time, damage in flight, two simultaneous site outages, broken continuity and lost physical mass are outside this claim.

A different fault affects the stern. Losing outer ring 8 raises the remaining mains to 5.764 MN/m². Engaging the six auxiliary rings brings this to 4.687. Losing the centre still needs 5.542 with all six. Capping the ring load and routing the excess forward force to the pads fits that sampled case with four healthy shoulders. These comparisons assume the metal stays attached.

## What does the extra control cost?

For each equivalent site use Pᵢ = fᵢ · (v + ω × rᵢ). The sum agrees with F · v + T · ω. A pad can brake while another draws power. Relative to J11's separate translation and spin converters, book all additional positive cycles and their paired braking separately. On the intact schedule this adds 0.47611 PJ in each direction. At each instant also charge any excess of Σ |fᵢ| (|v_match| + |Ω_Edda| |rᵢ|) over J11's common reaction allowance. This adds 0.43886 PJ with no return credit. These are conservative costs for independent branch conversion, with the same 99.65% one-way efficiency and working recovery as J11. The columns marked ‘over J11’ use the common loop as the baseline. The installed totals in [J11](../README.md#j11--where-did-the-impulse-go) already include these costs.

The four active pads account for 6.47 TJ of the branch heat on this basis. One pad can demand 42.47 TW and put out 148.19 GW of heat. At the assumed 70 kJ/kg thermal headroom a quarter-second delay needs 529 t of active local buffering. Holding the hottest pad's whole 2.434 TJ locally would need 34,773 active tonnes. This requires access to the ship bank and rapid distribution. The converter loss already includes that heat.

| Rate check | Intact sample | Intact continuous bound | Worst single-pad outage bound | Assigned |
|---|---:|---:|---:|---:|
| Power per active m², GW | 4.061 | 4.353 | 4.895 | 5 |
| Bus throughput, PW | 2.025 | 2.101 | 2.166 | 3 |
| Heat transfer, TW | 7.093 | 7.352 | 7.581 | 9 |

The bounds cover the specified body motion, moving reference, turn tide and simultaneous projector bearings. They exclude separate launcher pulse peaks. To cover unsampled instants, [the calculation](dynamics.py) bounds the first three angle derivatives on every smooth interval. It bounds the slope of each pad load by differentiating the force split and using the norm of the torque-to-force map. Each largest observation gets half the grid interval times the slope. The 25 ms grid respects all angular acceleration breaks. The reserve test tightens the terminal pad grid to 5 ms. Energies are numerical integrals. Halving 50 ms to 25 ms changes extra cycling and reference work by under 0.1%.

## Do the small machines work the same way?

[The replay](lanes.csv) follows all 6,400 Gannets and 8,192 Vanes from [launchOf](../../../src/sortie.hpp) through the deterministic [actor track](../../../src/blocking.inl) until dropout or six seconds past the ribbon. Rail acceleration inside the parent precedes this test. Subsequent independent inserts have no unique continuation. Three spacings give a check on missed peaks.

| After release | Gannet | Vane |
|---|---:|---:|
| Largest sampled acceleration at 125, 62.5, 31.25 ms, m/s² | 1,177 / 1,261 / 1,307 | 1,177 / 1,261 / 1,306 |
| One-sided acceleration on a surviving final pass, m/s² | 1,356.27 | 1,356.05 |
| Required force on that pass, MN | 81.38 | 70.51 |
| Minimum gross face at 90% coverage, m² | 18.08 | 15.67 |
| Impulse with negative forward component | 43.96% | 45.96% |
| Largest sampled pitch magnitude | 65.07° | 65.59° |
| Largest sampled turn rate, rad/s | 2.393 | 2.358 |
| Uniform-box peak sampled torque, MN m | 31.30 | 42.55 |

The missed acceleration has a direct check. After all other bends have ended the added displacement is 0.413 k t smoothstep(t / 4.33) km along a fixed unit vector with a per-actor coefficient k. Its acceleration just before the ramp ends has magnitude 413 k × 6 / 4.33 m/s². This is a witnessed demand, with no claim that a larger unsampled value elsewhere is impossible.

**The Gannet revision uses two rectangular slots.** Each 6.25 × 1.74 m working rectangle supplies 10.875 m². The resulting requirement is 4.157 MN/m² on available area. The earlier [three-ring design](prior-gannet.csv) had 25.064 m² total and required 3.607 MN/m². Its two smaller rings alone gave 13.370 m² and failed at 6.763 MN/m². The Vane pair gives 30.134 m² and needs 2.600 MN/m². A pair of point forces can independently control at most five of six force and torque components. Separate trim or an extended field remains necessary. Both machines need reverse or distributed force on their tracks.

The [mount survey](mounts.csv) identifies the measured version in the shape column. For rectangles, r_y_m and r_z_m hold fitted half-spans. Use 4 rᵧ r_z directly. The [clearance test](slots.hpp) clips every triangle to the full rectangular prism beginning 10 mm aft of the emitting face. Summed projected area counts overlaps repeatedly. A new slot survey requires less than 0.0001 m² of possible obstruction per aperture at every detail level. A saved ellipse row refers to the earlier geometry.

At the rail exit the inherited velocity includes the rotating parent's contribution of up to 5.46 and 15.52 m/s. Independent cubic fits agree within 0.028 m/s. [Rate checks](joins.csv) extrapolate the angular velocity on each side of nine joins plus the two special bank transitions of Gannet 1837. The worst mismatch on the 7.8125 ms test is 0.00867 rad/s. These probes check sampled motion. They provide no material or controls certification.

## Could conventional engines do it?

The acceleration integral is 806.08 m/s. The endpoint velocity difference alone is 778.36 m/s. Use the former for an ideal rocket that must follow the bending path, with final dry mass fixed at 48 Mt. The [source register](../../../research/constraints/sources.psv) gives the ratings and their limits.

- **C20–C22 and C87.** At 452 s vacuum specific impulse, 4,432.61 m/s effective exhaust speed implies 9.573 Mt expended. The final peak alone takes 1,049,815 RS-25 thrust equivalents. The listed engine masses total 3.702 Mt against 3.036 Mt in room 01. Treating each catalogue diameter as a circular installation envelope gives 4.902 km² before packing, versus 3.720 km² for the entire transverse box. Pressure thrust and architecture matter. Catalogue diameters cannot determine nozzle exit areas.
- **C23.** Scaling 5.4 N at 99 kW gives 43.86 PW and at least 709.35 PJ even ignoring the extra moving propellant. At 5.3 to 5.5 N the peak ranges from 44.69 to 43.06 PW. An ideal nonrelativistic collimated beam with power P and thrust F has effective speed at most 2P/F. At the central rating this gives at least 1.067 Mt of propellant and 717.21 PJ with variable mass. At 60% beam efficiency the minima rise to 1.791 Mt and 722.51 PJ. The experiment supplies a ratio at one operating point. This extrapolation is a counterfactual.

[All scalar results](sizing.csv) · [Other propulsion trades](../propulsion/) · [Structural caveats C18 and C39](../../../research/constraints/sources.psv)

## Reproduce the tests

Use the [project prerequisites](../../../BUILD.md) from the project root. The default check reads saved measurements and verifies explicit force and torque witnesses, including the lower bounds. The second command resolves the optimizations from scratch and replaces the derived tables.

```sh
source environment.sh
python3 -B design/engineering/drive/study.py --check
python3 -B design/engineering/drive/study.py --write
```

After a Gannet change alone, set TARE_MESH_DIR to the refreshed mesh directory and run `bash design/engineering/drive/refresh.sh`. It requires the rectangular geometry, verifies the projected openings, retains the bare-hull shoulder survey and rechecks the carrier certificates. If the positions of the carrier mounts change, compute new force and torque witnesses with `--write` after remeasurement. Even a small shift can invalidate the old load intervals. The following build omits the added traction frames from the surface probe so that they cannot certify themselves. The frames are measured independently. No film frames are generated.

```sh
source environment.sh
dir=design/engineering/drive
root="$PWD"
work="$root/workshop/drive_repeat"
mkdir -p "$work/workshop/meshes"
g++ -std=c++20 -O1 -Iworkshop/tools/usr/include src/model.cpp -o "$work/model"
(cd "$work" && TARE_BARE_DRIVE=1 ./model)
g++ -std=c++20 -O1 -Iworkshop/tools/usr/include -fopenmp "$dir/measure.cpp" -l:libembree4.so.4 -o "$work/measure"
TARE_MESH_DIR="$work/workshop/meshes" "$work/measure" "$dir"
g++ -std=c++20 -O1 -Iworkshop/tools/usr/include "$dir/frames.cpp" -o "$work/frames"
"$work/frames" > "$dir/frames.csv"
python3 -B "$dir/study.py" --write
python3 -B "$dir/study.py" --check
```
