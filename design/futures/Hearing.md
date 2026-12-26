# What slips through a single test?

[Explore the combined histories](Futures.html) · [Independent omissions](omissions.csv) · [Paired results](interactions.csv) · [Timing sweep](timing.csv)

**Delay industrial acceptance by ten years and the treaty can still be signed on time. Twenty years cost the Assembly its founding date. Thirty cost the carrier its fare approval.** That conclusion is conditional on maintaining the same rules about an inhabited port, a ten-year organization period and a fixed closing date. It exposes a distinction between a technology that can arrive eventually and one that can appear in this film.

## Why bother testing substitutes nobody uses on screen?

The primary laboratory receives power in 2090 from the nominal fusion yard. Remove that yard’s fusion source. The stationary distributed fission program supplies a substitute in 2120. The first projected seed moves from 2130 to 2160. The final rerun falls from 260 to 127 populated ports including Sol. Five mobile departments lack a test. The stationary workaround grants no mobile fusion output.

Now remove *only* the distributed fission fallback. All film dates stand. This does not make the fallback worthless. Remove both power routes and the powered ring experiment has no supply. By 2300 the combined loss reaches **22 additional qualifications including the projected seed**, beyond the union of the two single omissions.

The [pair audit](interactions.py) examines all 1,275 unordered pairs among the 51 ordinary prerequisites. For an omitted set X, define L(X) as the tests originally completed by 2300 that no longer complete by 2300. An interaction is an element of L({a,b}) outside L({a}) ∪ L({b}). Eleven pairs produce these additional losses. Seven of them remove the projected seed in addition to effects already visible in single omissions. They are listed in [interactions.csv](interactions.csv). This is a timing and model-dependence statistic. Costs and intermediate delays may interact even when final availability does not.

**What about the specialist factories?** Remove the general planner and the specialized chain still reaches local dispatch in 2090 and industrial production in 2120. Remove only the specialists and the ordinary schedule can use the machine industrial program. Removing both branches also removes the software needed to operate the nominal receiving yard, even if a stationary experiment is physically possible. The added losses reach 37 qualifications, including the projected seed. A crewed fallback would require a separate technical and political history.

## Which clock matters?

The [timing sweep](timing.csv) adds zero through eighty years to industrial qualification. Population and transfer service are recalculated using the same catalog. The plateau below is a consequence of competing dependencies.

| Extra years in the industrial program | Laboratory source | Projected seed | Rán opens | Earliest district office | Dry-fare qualification |
|---:|---|---:|---:|---:|---:|
| 0 | Fusion | 2130 | 2224 | 2250 | 2300 |
| 10 | Fusion | 2140 | 2234 | 2250 | 2300 |
| 20 | Fusion | 2150 | 2244 | 2254 | 2300 |
| 30 | Fusion at a tie | 2160 | 2254 | 2264 | 2304 |
| 40–70 | Distributed fission | 2160 | 2254 | 2264 | 2304 |
| 80 | Distributed fission | 2170 | 2264 | 2274 | 2314 |

A late yard can still assemble the projected package by 2160 if the lab is already working and the industrial line qualifies by 2150. Once the line moves to 2160 it becomes the bottleneck again. The powered bench remains at 2120. An industrial breakthrough in 2050 leaves this particular table unchanged because service and shared acceptance remain separate prerequisites.

The graph supplies earliest permitted dates. It cannot predict political behavior. A four-year delay of the Assembly would require a new treaty calendar even if emergency hardware met its 2300 target. The records of 11 July also depend on permitting a one-signature emergency draw. No reactor efficiency can create that authority.

## Does a physically larger engine solve the four-jet case?

At a 5 MPa force limit a 598.111 GN peak would require 119,622 m² of useful area at the busiest shoulder. Grant 129,600 m² there and the mechanical screen passes. Power per square metre remains a separate limit.

| Four equally enlarged shoulder faces | Requirement |
|---|---:|
| Combined active footprint | 518,400 m² |
| Aggregate jet output at 5 GW/m² and perfect conversion | 2.592 PW |
| Translation-only minimum peak from the continuous exhaust bound | 18.948 PW |
| Necessary factor over the illustration, even with optimal translation | 7.31× |
| Directed peak of the explicit four-jet candidate | 28.204 PW |
| Mean density across all four faces at that peak | 54.41 GW/m² |

The 5 GW/m² comparison transfers a local interface rule from the [fictional field installation](../engineering/drive/README.md) to an alternative hull. It is an explicit extra hypothesis. A jet that transports energy through its exhaust may use an entirely different face limit and thermal path. A technology claiming those gains must qualify them. The busiest enlarged face reaches about 54.41 GW/m² of directed output. At 99% conversion the electricity delivered there must reach about 54.96 GW/m² if conversion is local.

The [ion study](../engineering/propulsion/README.md) gives the translation-only floor. The [independent four-jet test](../review/Propulsion.md) starts at T+279, treats all feed as concentrated at the centre until instantaneous ejection and carries no independent steering authority from other mechanisms.

## Does the ship arrive at T+279 with its turn already paid for?

**Yes.** That is the surprising limit of the otherwise successful 473.56 PJ candidate. Its first state supplies orientation and a rotating ship with 0.258 PJ of spin. The nose has already pitched through much of its sweep. The lighters have left their shoes. Move the jet handover five seconds earlier, keep the exact earlier attitude, and even during zero translation the shoulders must exert a couple.

In [the release clock](../../src/sortie.hpp), the sixteenth Pharos begins its departure at 267.29 + 7 × 0.748 + 0.254 = 272.78 seconds. The [speed ramp](../../src/blocking.inl) finishes 1.2 seconds later. Test a propulsion handover then, with earlier actions paid for separately. A different ship could use a separate torque system through this interval. Nothing requires it to switch at this exact instant.

| Jet handover | Optimistic lower bound, PJ | Store plus ongoing generation, PJ | Fixed-speed candidate, PJ | Assessment at 99% conversion |
|---:|---:|---:|---:|---|
| 272.78 s | 489.090 | 480.044 | 497.546 | Synthetic dry replay, launch exchange omitted |
| 273.98 s | 480.125 | 480.042 | 488.433 | Small deficit in this budget |
| 274.00 s | 479.975 | 480.042 | 488.281 | Better control unresolved |
| 275.00 s | 475.412 | 480.041 | 483.591 | Better control unresolved |
| 276.00 s | 471.770 | 480.040 | 479.841 | Candidate fits the energy account |
| 279.00 s | 465.654 | 480.036 | 473.561 | Reproduces the 28-second candidate |

These are **electric inputs** through T+307. A lower bound is a necessary expense, never a promised operating point. The attainable fixed-speed allocation is one policy among many. In each row the initial dry angular velocity and prescribed trajectory are supplied, the 480 PJ store is full, and the entire 1.28 TW plant can augment it. No launch exchange, idle loads, feed transfer time, charge losses or terminal stroke are debited. Earlier rows use the same dry body even during launch. The model can test only the consequences of handing that given state to four ideal jets.

**A lower bound is only as strong as the account it bounds.** At 273.98 seconds the gap is 0.083 PJ, about 0.017% of the offer. The spinning dry body holds 0.213 PJ. If some of that motion could be captured and returned, the gap in the lower bound could disappear. The explicit candidate still overruns by 8.39 PJ. Roughly 99.018% conversion instead of 99% would also remove this particular exclusion. A different moment of inertia, nozzle centre, feed momentum or control history needs a new test. The footage and fictional material properties do not support timing claims at the hundredth of a second.

**Why don't the ships all use wheels?** An internal wheel can delay the need for external torque. That is an effective objection to starting the jets so early. It needs room for angular momentum, a power path for spin exchange and somewhere to dump momentum before reuse. If another machine can provide the recorded motion until T+276 without depleting this store, then this test already offers a jet allocation within the enlarged energy budget. It still needs a credible outward exhaust path, tankage, frame, heat sink, weighing and station service.

## How was the lower bound obtained?

Use the same [body motion](../engineering/drive/dynamics.py), inertia and [derivative limits](../engineering/drive/sizing.csv) as the turn study. The calculation prices directed exhaust in the ideal point-force convention used in the [original jet comparison](../review/Propulsion.md). It gives no credit for returned mechanical work through moving feed, spin recovery or external support.

1. Take **M = 48 billion kg** and **R = 1,686,577,653 kg** of additional feed. Hold the dry inertia fixed. Concentrate remaining feed at the centre until instantaneous ejection through any of four ideal point jets. Let m be the current mass, a the required body-frame translational acceleration and τ the required dry torque. At each instant the forces fᵢ sum to ma and their moments sum to τ.
2. Write Γ = Σ|fᵢ| and h = Σhᵢ = −dm/dt for total thrust magnitudes and outgoing mass rate. Ideal directed jet power is P = Σ|fᵢ|²/(2hᵢ). Cauchy gives Γ² ≤ 2hP. Integrate Γ/m and apply Cauchy again. The resulting integral J satisfies **J² ≤ 2 E Δq**, where E is directed jet energy and Δq = 1/M − 1/(M + R) is the maximum integral of h/m². This allows independent time-varying exhaust speeds and splitting the feed arbitrarily.
3. In body coordinates use e = (2700,90,0)/A and n = (−90,2700,0)/A with A = √(2700² + 90²) metres. Let k be the third axis, D = 680 metres and L = √(A² + D²). The four shoulders are rᵢ = ±Ae ± Dk. Before T+279 there is no net translation demand. Torque components along e and k require n-directed forces. Their summed magnitudes must reach α = max(|τ·e|/D, |τ·k|/A). Torque along n needs in-plane force magnitudes summing to at least β = |τ·n|/L. The triangle inequality applied to those two force budgets gives Γ ≥ √(α² + β²). Divide by M + R for a conservative contribution to J.
4. During translation use any two dimensionless vectors s and z such that |s + z × rᵢ/L| ≤ 1 at every jet. Dotting each such vector into its force shows **Γ/m ≥ s·a + z·τ/(mL)**. Divide positive torque terms by M + R and negative terms by M. Also consider the independent bound |a|. This prices thrust and steering together without charging the same force twice.
5. A numerical optimizer suggests directions every 0.25 s. Rescale and check every constraint with slack before using a suggestion. Only feasibility is needed. Split the time integral at acceleration discontinuities, use 0.125 ms midpoints, and select a valid fixed projection for each cell. Subtract δ²/4 times a derivative limit for each cell of width δ seconds. That factor is the integral of distance from the midpoint.
6. Before the dive the derivative limit is |τ′|ₘₐₓ / [D(M + R)] from the two diagonal projections. During translation use |a′|ₘₐₓ + |z| |τ′|ₘₐₓ/(LM). Bound the rotating acceleration derivative by the inertial acceleration change divided by 28 seconds plus maximum spin rate times peak acceleration. The piecewise choice of denominator for torque is continuous at zero. These allowances cover temporal quadrature, while the assumptions about geometry and feed remain separate uncertainties.
7. For the attainable comparison split translation equally, add the zero-sum minimum squared-force correction for torque and iterate the mass history at a common exhaust speed. Check the force and moment residuals. Compare the input energy at 1 and 2 ms spacing, and reproduce the [independent test](../review/propulsion.py) at T+279. Peak flux is sampled and can change with cadence.

[Ten handovers with all margins](shoulder.csv) · [Source](shoulder.py) · [Inspect the live controls](Futures.html#takeover)

Run the following from the project root. The paired qualification audit uses the Python standard library. The turn audit uses NumPy and SciPy in the [project environment](../../BUILD.md).

~~~sh
python3 -B design/futures/interactions.py --check
source environment.sh
OPENBLAS_NUM_THREADS=1 python3 -B design/futures/shoulder.py --check
~~~

