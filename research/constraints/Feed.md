# Can the swarm get to the door?

**A single queue starting from rest fails.** The exterior flight paths in [Launch.csv](../../design/review/Launch.csv) start with the vehicle already moving. I worked backward from those events to ask whether the last vehicle, the slowest part of the queue and the first closing door could share the same design.

The answer is conditional. There is a continuous, collision-free route for the stated envelopes inside the [gallery cuts](../../src/gallery.inl), given an individually addressed, distributed force on each craft. A fixed force that merely varies with distance fails a separate stress test. No existing propulsion system demonstrates the required type of coupling.

[Reproduce the audit](feed.py) · [131 numerical checks and measurements](feed.csv) · [Source register](sources.psv) · [Production trajectories](../../src/sortie.hpp) · [Camera and vehicle motion](../../src/blocking.inl)

From the repository root, run `python3 research/constraints/feed.py --check` with Python 3.10 or later. Omit the flag to rebuild the table. The program reads the ship register, bay allocations and release checks. It checks key expressions against the C++ scene before reconstructing the motion independently. It tests the analytic cut volumes and vehicle envelopes. It does not trace individual triangles or simulate collision damage. The production code shows the last 350 ms when a full-resolution launch is in shot. The earlier storage and acceleration path is a proposed interior.

## Why the first idea jammed

Each Gannet leaves at 900 m/s. A given port fires every 24 × 0.002985 = 0.07164 s. By the next release its predecessor is already 64.48 m away. So what goes wrong? Give a 38 m body a one-kilometer, uniform-acceleration run from rest and it advances just **1.04 m** in the first 71.64 ms. The next body would start *inside* the previous one. At this cadence a single start position works only if the throw is shorter than about 27.35 m, even before allowing for insertion time, jitter or structure.

The analogous Vane advances 2.33 m versus a 30 m length. The same objection holds. Dividing the time needed to move one body length by the firing interval gives minimum counts of seven and four staggered starts for this counterexample. Those are necessary counts under the assumed motion, with no proof of a valid merge.

A solution with more reserve is to load parallel columns before the emergency, bring each whole column up to a modest feed speed, accelerate each passing craft independently, then move the fast craft sideways into line after they have already separated along the outgoing direction. The framing stays fixed to the parent. Only the selected field region moves. Positive catches hold inactive columns. Continuous retaining rails running across the merge would obstruct this solution.

## The proposed load

All dimensions below are in meters, in the parent frame. Local coordinates are (u, v, s) with s positive toward the exit. The machine nose is held parallel to s during lateral translation. Near handoff it tips slightly into the outgoing curve.

| Quantity | Gannet in Sounding | Vane in one Assize |
|---|---:|---:|
| Count per parent | 6,400 | 2,048 |
| Active mouths / cut galleries | 24 / 24 | 16 / 32 |
| Nominal body width × height × length before roll | 26 × 9 × 38 | 15 × 32 × 30 |
| Column centers across × high | 4 × 5 | 4 × 2 |
| Pitches across, high, along | 29, 12, 43 | 36, 40, 36 |
| Occupancy per column | 13–14 | 16 |
| Rear wall, rearmost and foremost parked centers | 68, 122, 681 | 496, 621, 1,161 |
| Full-width section | 146 × 94 to 700 | 158 × 142 to 1,465 |
| Linear taper to final aperture | 102 × 45 at 1,140 | 54 × 58 at 1,760 |
| End of lining / center release | 1,166.5 / 1,251 | 1,779 / 1,879 |
| Release interval per active mouth | 71.64 ms | 153.60 ms |
| Column feed speed | 30.011 m/s | 29.297 m/s |
| First movement / first release, port clock | 116.101 / 117.490 s | 126.865 / 129.000 s |

Sounding has twelve positions on each flank. Their origins are at x = −2,302 + 278.854 k, y = −74.872, z = 0 for k from 0 to 11. Coordinates u and v run along x and y. The two banks discharge along ±z. Each Assize uses one of two banks of sixteen, centered at y = ±(823 + 199 k) for k from 0 to 7, z = ±82 according to parent. Coordinates u and v run along z and y, with the exit along +x. The other bank is empty. The two red cuts leave just **6 m** of nominal center web between the widest portions. A real design needs local stiffness and route checks before using that web for anything else.

The column index is floor(n/24) mod 20 for blue and floor(n/64) mod 8 for red, where n starts at zero and runs across that entire fleet. Fill rows left to right. This is why each column need only advance one pitch every 1.433 or 1.229 seconds. Every occupied column has its own clock offset.

### The room drawings fail as literal floor plans

| Volume per parent in million m³ | Sounding | Assize |
|---|---:|---:|
| Sum of unrotated vehicle boxes | 56.909 | 29.491 |
| All occupied columns at full pitch including spare positions | 100.558 | 106.168 |
| Schematic department 13 alone | 111.363 | 74.789 |
| Schematic departments 13 and 15 together | 222.725 | 149.577 |
| Active cut volumes including tapers | 303.988 | 402.268 |
| All cuts, including empty banks | 303.988 | 804.536 |
| All cuts as a fraction of the parent's enclosing box | 0.973% | 2.365% |

The red ready stacks alone exceed the volume of the red berth block. Both complete feeds exceed the paired schematic blocks. The [department boxes](../../design/plans/bays.csv) are a way of indexing service mass. Use the actual distributed gallery positions for route fit. Cut volume is the integrated rectangular reservation, including unused clearance and potentially pre-existing void. It is not removed solid material or proof of enough usable internal volume remaining for the other departments. The cuts need a future structural and routing model that excludes those volumes. A second live red bank would require a second inventory and supply network.

## The movement

Define S(x) = 10x³ − 15x⁴ + 6x⁵, with x clamped to [0,1]. For a speed change with zero acceleration at each end use R(x) = 3x² − 2x³ and its integral I(x) = x³ − x⁴/2. x runs from 0 to 1 within each segment.

1. **Start the whole stack.** Move all its centers forward 9 m together over T = 18 / v₀ seconds using displacement T v₀ I(x). Here v₀ is one axial pitch divided by the column period. Continue at v₀ until each center reaches the stationary pickup at 690 or 1,170 m.
2. **Accelerate in separate columns.** Continue to 850 or 1,440 m. For length L, line speed V and T = 2L/(v₀ + V), use displacement T [v₀x + (V − v₀) I(x)]. This takes 0.3441 or 0.8215 s.
3. **Move into line.** Hold the new axial speed. From 850 to 1,102 m or from 1,440 to 1,710 m multiply the initial lateral offset vector by 1 − S(x). Nominal peak lateral values are 332.69 and 251.13 m/s. Body attitude is independent of velocity. An aircraft-style bank would invalidate the clearance test.
4. **Enter the outgoing curve.** Let τ be time relative to release. For −0.12 ≤ τ ≤ 0, x = 1 + τ/0.12. Add a τ² S(x)/2 to the straight center, using the acceleration vector a of the outgoing flight in the parent frame. For the attitude alone, evaluate the outgoing relative orientation at h = τ S(x), then rotate it by the current parent frame. At the join h = 0, h′ = 1 and h″ = 0. This matches the outgoing center and attitude through second derivative without changing launch speed or the measured release event. The later intercept maneuvers are outside this test.

### Why the sweep clears

For each of 14,592 scheduled releases the calculation projects the registered body box, with the local roll derived from the carrier or court attitude and the renderer’s reference-up convention. The code takes the largest transverse extents across all launches. It allocates ±0.10 m total position and fabrication allowance per coordinate per vehicle, plus 40 µs per event for clock rounding and scheduling. These are design tolerances. Actual vehicle accuracy is unknown.

- **Before the merge**, two columns remain separate in u or v. The largest rolled Gannet height is 11.3864 m on a 12 m pitch. After the two 0.10 m allowances the smallest gap is **0.414 m**. The analogous red minimum is 4.465 m. In one column every center translates together until the leading center accelerates. Therefore their separation cannot decrease. Releases use one common clock per column, with no independent speed perturbation counted twice.
- **At the earliest possible merge**, the previous body has reached line speed. The following one is at most one repeat less two clock errors behind in the ramp when testing the smallest separation. Their center separations are at least 61.99 and 93.50 m. These separations cannot shrink during the common axial coast. With allowances for both vehicles' possible tips, there is still 19.79 or 59.30 m of axial clearance. Across the release boundary, enclosing spheres leave more than 17 or 49 m even at the minimum interval. The parent-local outgoing axial velocity is constant or increasing over this short overlap.
- **Along the taper**, split the motion into 2,000 intervals. In each take the largest absolute center offset at the beginning and the smallest wall radius at the forward corner at the end. Both vary monotonically, so these are conservative bounds throughout the interval. Deduct 1.5 m for the largest lining intrusion, including the local change of width over the length of the optical ruler. Minimum residuals are 4.80 m blue and 5.31 m red. At the final parallel run only the centered craft and small tip count.
- **During the tip**, use 2 m of additional allowance per coordinate. The terminal shift is at most |a|·0.12²/2. For rotation, the local parent rates are below 0.008 rad/s during launch. A normalized outgoing tangent turns by at most 0.17 rad/s over this extension. The projection onto the plane normal to the world up axis has magnitude above 0.95. Thus a bound on relative rotation rate per unit virtual time is (0.17 + 0.008)/0.95 + 0.046 + 0.008 + 0.008 < 0.28 rad/s, including the two parent terms and roll. Multiply by 0.12 and the box half-diagonal. The total corner allowance needed is at most 1.87 m blue and 1.73 m red. This bounds displacement, without assuming h′ stays below one.

The blue doors have a full-open gap of 96 m between the two leaves. The slowest slot gives 0.274 s of advance opening before the conservative nose arrival. The last tail clears at least 0.293 s before closure. The red ready value comes from the scheduled clock cue only. The red model uses fixed open exits.

**What if a blue door never opens?** Test the opening deadline per slot, allow 10 ms to diagnose the failure, then slow the entire local trajectory clock from unit speed to zero over 0.44 s with 1 − R(x). This advances the queue only another 0.22 s along its pre-cleared paths. Reserve before contact is at least 39.1 m. The price is a conservative acceleration bound near 7,064 m/s² and an independent way to brake, absorb energy and hold each craft afterward. This is a possible early abort if those functions survive. It gives no assurance after a late door closure or complete loss of propulsion. A single retained Gannet also invalidates the dry crossing. The correct fallback then is to abandon that attempt or successfully reroute and reweigh.

## The mechanism is the hard part

A literal stationary acceleration profile applied point by point would be disastrous. When a blue center reaches pickup, its nose 19 m farther forward would already see **3,629 m/s²** while the tail would still see zero. For red the analogous discrepancy is **864 m/s²**. A conventional moving shoe would instead need to handle about 228 or 94 MN peak force per vehicle, ignoring bending and attachment detail. Neither performance is demonstrated.

The proposed workaround is specific to the fictional physics. A fixed generator tracks an entire vehicle with a nearly uniform body force and transfers the reaction to its parent. Unselected neighbors must remain unaffected even across the 0.414 m minimum gap. This is a much stronger spatial control claim than moving a sealed passenger district. An inert test train that disturbs an adjacent held mass, a bent hull that breaks field lock, or a failed independent stop would disqualify the design. Nothing in [C40–45](sources.psv) supports this force law. Those sources establish why deployment interfaces, clearances and release modes are separate tests.

| Motion term | 6,400 blue craft | 8,192 red craft |
|---|---:|---:|
| Axial center energy at release | 155.520 TJ | 84.001 TJ |
| Lateral merge work, positive and then negative | 11.53723 TJ each way | 8.18293 TJ each way |
| Terminal center adjustment, positive and negative totals | 0.00526 TJ each way | 1.15452 TJ each way |
| Added heat at 99.65% in each direction | 80.94 GJ | 65.48 GJ |
| Feed-only positive input bound **per parent** | 31.58 TW | 4.34 TW |

The axial release work is already in [J11](../../design/engineering/README.md). Do not add it twice. For a merge offset r and duration T, peak transverse speed is 1.875r/T and peak acceleration is (10/√3)r/T². Summing the temporary kinetic energy by the actual column count gives the lateral row. The tip's velocity perturbation is a·0.12·g′(x) for g(x) = (1 − x)² S(x)/2. The two nonzero extrema follow from g″ = 0. The calculation includes the axial cross term V·δv, which is why red costs far more despite its smaller terminal acceleration. Loss for work W each way is W(1/η − η), assuming efficient return. With no return, even the blue lateral term alone costs 11.58 TJ of dumped heat.

The feed power bound counts all vehicles that can be in each stage simultaneously, multiplies by mass times peak speed times peak acceleration, divides by efficiency and sums the noncoincident maxima. It covers motion of the centers relative to their parent. It excludes the cost of generating and isolating the invented fields, torque for the attitude change, structural flex, nonideal moving reference forces, the receiving plant and post-release maneuvering. It is a sizing test, not a measured drive rating.

