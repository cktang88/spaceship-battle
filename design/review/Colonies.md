# The last freight order

**A replacement could have reached the berth on 1 August.** The routine tug was due on 4 August. Both journeys use the same ice frame, the same eighteen days of testing and the same cleared lane through the rings. Authorizing the quicker journey would have meant asking a second custodian to sign for a reserve Sen said was already there.

[Delivery options](colonies/delivery.csv) · [Trade routes](colonies/routes.csv) · [Population trials](colonies/migration.csv) · [Run the tests](../../src/settlement_audit.py)

The [emergency order](../Dispatch.md) and [story](../Story.md) use the replacement schedule, net settlement rule and receiving office examined below. The foundation dates and census come from the [settlement model](../../src/diaspora.py). The arithmetic tests how those events could fit together. The alternative timetables, industrial budgets and political costs are experiments.

## Why is there time for a fleet battle and no time for a delivery?

**Examiner** — Count the days. From 11 July to 3 August there are 23. The yard needs 18. Why would a superintelligence fail to find the extra five?

**Port survey** — The yard is 5,655 km ahead of South Arc in the same inclined orbit. Its routine tug increases speed by 3.396 m/s. This raises its orbit and makes it take slightly longer to go around Edda. The port catches up by about 471 km each revolution. Twelve circuits take 6.424 days. The tug gives back the velocity increment at the berth.

**Examiner** — That is a freight tariff masquerading as a law of nature. Let it drift high.

**Revised schedule** — At the top of the first transfer ellipse, add 3.396 m/s again to stay 100 km higher. Hold the circular orbit for 70.70 hours. Mirror the two maneuvers on the way down. This costs an additional 6.79 m/s of total velocity change. It puts the frame at South Arc about **36 hours before** the appointment.

| Decision after proof | Total velocity change | Days from withdrawal | Time available at the berth before the count |
|---|---:|---:|---:|
| Continue on the routine transfer | 6.79 m/s | 24.424 | 34 h 11 min late |
| Take the high drift immediately | 13.58 m/s | 21.481 | 36 h 27 min |
| Switch after five complete routine orbits | 13.58 m/s | 22.819 | 4 h 21 min |
| Switch after six | 13.58 m/s | 23.087 | 2 h 05 min late |

The assumed epochs are midnight 11 July and midnight 3 August, 2300. The [table](colonies/delivery.csv) measures arrival. It allows no time for handling the frame at the berth. Other maneuvers exist. Before the breakup on 28 July there is no apparent reason to pay to hurry. After it, **Sen chooses to risk the delivery**. A priority tow requires the second signature. Someone would ask which load the new cylinder was replacing. The appointment moves forward, the lie survives one more day and the civilians bear the risk.

**Examiner** — If the appointment moved up, why is the tug still converging on a wreck site?

**Port survey** — Traffic control can arrest the drift. The [uninterrupted transfer](colonies/yard.csv) would put the shipment 1,341 km from the station when the test begins. A braking impulse at the seventh return to the lower orbit parks it 2,356 km ahead of South Arc, 30 hours before the count. Its offset perpendicular to the incoming stream would be 2,250 km at the survey epoch, outside the [sampled 2,100 km circle](Spread.csv). After the eighth return only 1,801 km remains in that projection. No survival probability follows from these offsets. A real safety assessment needs the three-dimensional debris distribution over time.

**Examiner** — An intact spare, one week earlier, would settle this without a fight.

**Finding** — Yes. Four equivalent civilian loads annually need an average 6.09 tonnes per second of replacement mass. Processing a complete new one within the 18-day test period requires at least 30.86 t/s if processing and testing can overlap. A single proof line operating continuously has capacity for about twenty such cycles a year. An older blank and a second ready frame look entirely plausible. The [episode](../Dispatch.md) requires an isolated berth with one dedicated reserve, the military spare detained and a qualified emergency carrier already on watch. This is a costly policy failure. Abundance of raw ice alone cannot explain it away.

### Two-body check and a correction to the sky

The crossing geometry originally put a permanent port through the thin outer ring twice per orbit. That was a physical problem. The port travels at 20.30 km/s, inclined 16.85° to the ring plane. An otherwise circular prograde ice particle meets it at 5.95 km/s. That is **17.7 GJ per tonne** every time material is intercepted. Nodes recur every 6.42 hours. The next one comes about 3.30 hours after T+0.

The [revised ring model](../../src/heavens.inl) has a maintained lane at 2.490 planetary radii. Its optical depth falls to zero within 120 km of the centre, with a further 60 km transition on each side. A sphere enclosing the 33.5 km gate spans a radius of 23.78 km. Either delivery above stays within 100 km of the centre, leaving about 20 km for cargo, tug and trajectory error. Compare [NASA’s description of the 325 km Encke Gap](https://science.nasa.gov/saturn/moons/pan/) and [the waves that Daphnis excites at another ring edge](https://science.nasa.gov/saturn/moons/daphnis/). A dark gap can still contain debris. Clearing and patrolling it is an assumption. The breakup in July occurs at a different radius, 1.996, and its returning branch meets the yard far above the ring plane.

For the [two-body calculation](ReturnArc.csv) use μ = 61,591,981.709 km³/s² and R = 149,400 km. The circular period is 2π√(R³/μ). The transfer has semimajor axis R + 50 km. The lead angle comes from the extra angle the port sweeps in twelve transfer periods. On a high circular orbit the rate of drift along the lower circle is 20.37 m/s. The two half-ellipses supply the remaining phase. The code checks the endpoint angular error for each alternative. In Edda’s frame raising the orbital energy of the load costs 3.31 PJ on the ellipse and 6.62 PJ on the high circle, before credit for recovery. The impulses in this example ignore the tug’s mass, finite thrust, the planet’s oblateness, perturbations and corrections during coast.

## Who would risk a scandal over a few million tonnes of ice?

**Examiner** — Sen could put the cylinder back. Wouldn’t the previous withdrawal still appear at Sirius?

**Registrar** — A reconciled draw appears as a net settlement. The local books preserve the individual orders. The far shore gets both disputed signatures when an obligation remains open at the count. Sen’s plan relies on repayment before then. A public claim of an untouched balance is a lie even if a replacement eventually covers the loan. An emergency right held jointly with no unilateral exception would have prevented this requisition. It could also have trapped a distressed carrier while its second signer was unavailable. That trade is the weakness in the Accords.

**Examiner** — A courier could carry the news. Even the ability to project a seed might be enough to signal a bit.

**Finding** — A leak is possible. The relevant distinction is between an accusation and the scale’s own record of the release. The master tally needs both custodians to open it early. Its scheduled pilot can deliver the proof without their cooperation, even on a failed journey. The separate military landing shows that a force went home. It cannot identify whose bonded reserve paid for the trip. Unless both the pilot is suppressed and the physical tally is subsequently lost, quarantine merely postpones exposure. Sen can still lose.

**Examiner** — Rán has 8.79 million people. Why can it challenge a state with billions?

**Ledger** — The Compact could dominate an open-ended war. At this appointment it has 587.564 Mt of listed mobile hulls against 257.952 Mt of Assembly escorts. [Embarked craft](../ships.psv) count once. The Assembly needs to deliver one load before a specific instrument closes. It does not need to defeat Sol. A 48 Mt emergency reserve cannot have returned the entire Compact line. The withdrawn weight covers a separate, smaller expeditionary manifest. The standing inspection force remains.

### Who owns the other end?

Sirius opened in 2195 under a project from Sol. It seeded Rán in 2210 and sent 51,489 founders in 2224. The Assembly consolidated in 2250. After a fuel-pier disaster in 2260 the [Accords](../log/epochs.psv) left armed inspection with the Compact and the Weighhouse in trust. At the battle the receiving registrar at Sirius is an Assembly office. **Tau Ceti hosts the neutral court.** Neither the port nor the court is taking orders from the far end during the engagement.

The [259 active founding routes](colonies/routes.csv) form a tree. The branch through Sirius contains 26 systems, 67.54 million residents and 67.45 million Assembly citizens. Another **48.89 million** Assembly citizens, about 42% of the bloc, would have to pass through Sol to reach Rán using those routes alone. Both sides have a reason to fight over who may inspect a load and who can certify a loss. Future traffic and additional links could change that dependence.

**Examiner** — Did the costs really put Sirius on that side, or was the outcome written in advance?

**Sensitivity test** — For each destination the original assignment uses straight-line distances to Sol, Rán and Tau Ceti multiplied by 0.87, 0.93 and 1.14 respectively, plus fixed site-specific offsets between zero and three. The three hubs retain their own affiliations. Sirius scores **10.3365 for Sol and 10.1999 for Rán**. A uniform 0.14 increase in the charge for choosing Rán flips Sirius. An increase of 0.13 leaves it where it is.

| [Cost experiment](colonies/affiliation.csv) | Compact systems | Assembly | Neutral | Links across a border | Sirius |
|---|---:|---:|---:|---:|---|
| Published assignment | 178 | 62 | 20 | 34 | Assembly |
| Add 0.14 to the Assembly price | 183 | 57 | 20 | 39 | Compact |
| Base half the distance on travel via founding links | 226 | 22 | 12 | 11 | Assembly |
| Use only travel via founding links | 241 | 7 | 12 | 17 | Assembly |

A network organized entirely by the original transport corridors would leave the Assembly much smaller. Its 62-system membership assumes that political association also follows geographic proximity, prospective access and common interests. The scale of the alliance is especially fragile. The institutions and Sen’s choices are authored history.

**Examiner** — Why is a nearer star out of reach?

**Ledger** — There are [27 other active systems](colonies/neighbours.csv) within the final 13.8 ly seed reach. Only Sirius has a founding link with Rán. Gl 65A is 5.06 ly away and Tau Ceti 5.46 ly. Each would need at least a 2310 commissioning under the 2300 rule for a fresh project. The first settlement model forbids bids for an already founded site. That rule guarantees a tree, so it cannot establish that no second line was built later. The single existing passenger pairing is an explicit story constraint. An additional paired relief terminal, together with compatible shores, an appointment and a qualified counterweight, could change the outcome.

## Put the migrants on actual routes

The [original population audit](Research.md) balances the people. Here each emigrant from Sol also occupies a berth on every intermediate leg. A founding party already at a parent port travels only one hop. I replayed the published seed order, openings, natural growth and annual migration weights. On each edge, incoming residents minus departures must equal the local migration balance. In each year, total crossings must equal the sum of every origin-to-destination trip length in hops.

The unrestricted run needs **993,798,502 passenger-legs** by 2300. Of these, 330,942,027 are first departures from Sol, including founders. The 2300 baseline alone takes 20,761,127 crossings to accommodate 5,112,833 departures from Sol plus local founders. A schedule using the final census at each destination as the flow through its port misses the demand at junctions.

**Examiner** — The film shows four heavy appointments per year. Apply that limit everywhere.

**Test** — Give each outward link the same annual number of 48 Mt departures, including before the film’s standard was adopted. A district carries 500 tonnes per person. A smaller transport can carry a passenger without taking the entire shore district. These tests allocate whole places on each departure. They isolate capacity and assume flexible matching ballast. The three-saddle emergency manifest remains fixed in the story.

| [Annual capacity per route](colonies/migration.csv) | Tonnes per traveller | Open systems | Beyond Sol | Rán | Unserved requests over the run |
|---|---:|---:|---:|---:|---:|
| Unrestricted | Any | 260 | 631,977,015 | 8,793,472 | 0 |
| 4 departures | 500 | 216 | 421,556,664 | 7,744,749 | 136,763,007 |
| 12 | 500 | 253 | 584,634,373 | 8,738,110 | 36,614,114 |
| 23 | 500 | 260 | 631,924,145 | 8,793,433 | 38,165 |
| 24 | 500 | 260 | 631,977,015 | 8,793,472 | 0 |
| 4 | 86 | 260 | 631,959,740 | 8,793,456 | 12,434 |
| 4 | 85 | 260 | 631,977,015 | 8,793,472 | 0 |

In 2276 Sol must send **2,244,990 people to Barnard’s Star** on their way to many destinations. That one leg determines the thresholds in this test. Rán itself receives 533,696 in 2224 and only 8,056 in 2300. The quarterly heavy booking at South Arc is specific to that service.

For the restricted trials each founding group boards first. Branches submit their remaining requests to their parents. Where tickets run out, allocate seats proportionally to the viable downstream requests, with integer remainders going first to the largest fractions. Refused people stay at Sol. Regenerate migration demand from the resulting population each year. A yard that consequently misses its population or launch tests loses its future project and any projects descending from it. Vacancies are left open. Unserved requests are person-years of unsatisfied demand. A lost departure has different consequences from a missing resident at the end of the simulation.

### Do the ships and booking dates fit?

**Examiner** — Counting annual seats avoids the worst problem. If two passengers need the same gate at the same time, which one waits?

**Construction** — In a separate [annual timetable](colonies/years.csv), allow one transfer at a time at each system, whether receiving or sending. Cap each load at that decade’s [reference hull mass](../log/epochs.psv) or 48 Mt, whichever is smaller. Assume an ordinary migration service at 50 t per traveller, including housing and equipment, and imports from Sol of 100 kg per previous-year resident. Every hop requires equal local ballast. Freight can be divided. After receiving its full annual shipment, a port dispatches its longest remaining branches first. Sister branches can work concurrently. The program checks both endpoint calendars.

| Year | Annual passenger-legs | Largest single load permitted | Gate loads across all systems | Sequential intervals required |
|---|---:|---:|---:|---:|
| 2143 | 114,501 | 2.62 Mt | 3 | 3 |
| 2183 | 1,712,985 | 8.70 Mt | 11 | 10 |
| 2224 | 5,941,238 | 19.00 Mt | 26 | 10 |
| 2276 | 17,698,561 | 36.10 Mt | 149 | 17 |
| 2300 | 20,761,127 | 48.00 Mt | 264 | 15 |

A twenty-day interval fits an eighteen-day proof and two days for other work if local stock, precharging and preparations run in parallel. At the published [departure allowance](../engineering/README.md) of 417.247 PJ for a full stroke and 93% charging efficiency, linear scaling with mass would require 14.17 GW averaged over a full 2143 interval. That is already 93% of the corresponding 15.2 GW reference plant. Comparison to a same-era plant only sets a scale. Each port needs dedicated power, an independent supply of frames, the ability to prepare a partial load and advance knowledge of the voyage. No settlement fuel survey has demonstrated those capabilities.

**Examiner** — Does that interfere with South Arc’s appointments?

**Second construction** — Starting with 2260 reserve blocks 2, 7, 11 and 16 at both ends, whether or not the public service actually fills them. In the last year hold block 18 as well for the advanced stroke. Move ordinary loads to the first free block after their predecessor at both ends. [All 41 years fit](colonies/appointments.csv) in eighteen blocks of twenty days. The busiest year, 2270, uses all eighteen. In the last accounting year, ending at midnight on 3 August, five spare days precede the blocks. The ordinary arrival at Rán falls in block 15, ending 4 June. The last ordinary work anywhere finishes by 24 June. The final block stays clear until the rescue. Thus the annual migrant totals can coexist with a halt to civil crossings after 11 July.

This is a feasibility example under advance booking. The [routes table](colonies/routes.csv) gives the unrestricted ordinary timetable. The [appointments table](colonies/appointments.csv) adds reservations. The census is a pre-battle snapshot. It excludes the 96,000-person [reverse transfer](../log/august.csv). These experiments omit other return migration, military terminals, unscheduled maintenance and additional cargo handling restrictions.

### Who supplies the suppliers?

**Examiner** — Import ballast from Sol. The colonies can buy whatever the mines fail to deliver.

**Ledger** — An extra tonne of imported ballast is itself travelling cargo. It attracts its own charge at every preceding port. A one-tonne consignment travelling six hops needs one tonne of Sol ballast if every intermediate port buys local. If all five intermediate tolls must come from Sol, the departure consumes **32 tonnes at Sol**. The ballast has to ride with the consignment, and the amount doubles going backwards each step. Founders who start from intermediate ports are charged only for their actual outward journey, with any imported toll delivered from upstream.

| [2300 trade stress](colonies/trade.csv) | Total charged across all legs | Charged at Sol | Busiest route | Routes over four 48 Mt loads |
|---|---:|---:|---:|---:|
| 50 t per traveller, no routine freight | 1,038 Mt | 256 Mt | 109 Mt | 0 |
| Add 100 kg per resident | 1,204 Mt | 318 Mt | 133 Mt | 0 |
| Same, import 11% of intermediate ballast | 1,430 Mt | 428 Mt | 188 Mt | 0 |
| Import 12% | 1,453 Mt | 439 Mt | 194 Mt | 1 |
| Import 100% | 5,440 Mt | 2,879 Mt | 1,618 Mt | 5 |
| 500 t per traveller, 100 kg freight, import 100% | 50,112 Mt | 26,365 Mt | 14,950 Mt | 24 |

A single serial yard at Sol now has a problem. The heaviest case in the test requires 658 consecutive intervals in its worst year under this timetable. A faster scheduler might reduce the total span, but Sol’s own 2300 charge alone exceeds **549** complete 48 Mt batches. On one serial twenty-day service it is impossible. Distributed production, extra docks or much faster delivery become necessary. This dependence explains why even a rich central government cares about local emergency rights.

## Could Rán build the ships?

**Examiner** — One carrier and a station the size of a city at an isolated terminal look expensive. Show the mass and power.

The listed Weighhouse is 2,200 Mt. The escort line adds 257.952 Mt and the three districts add 48 Mt. Assigning the entire 2,505.952 Mt to local production over 2260–2299 gives 62.65 Mt/year. For scale, [worldsteel measured 1,882.6 Mt](https://worldsteel.org/media/press-releases/2025/december-2024-crude-steel-production-and-2024-global-totals/) of world crude steel output in 2024. The yard would have to assemble about 3.3% of that tonnage each year with a population averaging 6.77 million. If it also supplied four heavy frames annually, the combined output would average **37.59 tonnes per resident per year**. That is a substantial automation and mining assumption.

| [Illustrative forty-year budget](colonies/industry.csv) | Stock fabrication | Ballast fabrication | Average plant and transfer charge |
|---|---:|---:|---:|
| Four heavy loads annually | 20.89 GJ/t | 1 GJ/t | 104.5 GW |
| Same output with costly frames | 20.89 GJ/t | 10 GJ/t | 159.3 GW |
| Same output with costly ships and frames | 100 GJ/t | 10 GJ/t | 316.4 GW |

The first intensity is [worldsteel’s 2024 average](https://worldsteel.org/sustainable-steel/sustainability-indicators/) for crude steel processing. It is a comparison, with no claim that a working spaceship can be produced for that amount. The others are hypothetical costs. The comparison combines manufacturing energy and the time-averaged electrical charge in equivalent power. It omits the cost of ordinary operations, initial extraction and transport if excluded from the chosen rates, building the factories, the rest of the settlement and creating a superluminal connection. Cutting the build window to twenty years raises the highest figure to 515.1 GW. Building some hardware at other Assembly yards reduces this local requirement and adds freight costs.

**Examiner** — Does the ice even fit?

The optional mesh check closes all 572 triangular faces of the [frosted core](../../src/fleet.hpp) and measures 50,995,052 m³ by oriented tetrahedral volume. The [TEOS-10 ice-density example](https://www.teos-10.org/pubs/gsw/html/gsw_rho_ice.html) gives 918.288 kg/m³ at −10.7856 °C and a sea pressure of 10 dbar. That example density would leave 1.17 Mt of the 48 Mt total for the frame. At an assumed 930 kg/m³ the allowance falls to 0.57 Mt. The core’s exact density, voids, insulation and load-bearing fraction of the exterior are unresolved. A thin space frame can enclose a great deal of empty space. The registered weight includes the cage.

## What the star catalogue can overturn

The original model freezes positions at 2300. I repeated the distance test on **all 356 awarded projects**, including the 97 awaiting commissioning, with the two stars projected to the year of each seed. All remain inside the assumed reach. The [tightest](colonies/drift.csv) is Sol to Sirius in 2180 at 8.59516 ly against 8.6 ly allowed. A change of only 0.005 ly in range would exclude that particular bid. The 2230 project to Gl 687 crosses the integer-year rounding boundary from 3.999 to 4.011 ly. Its modeled opening moves from 2239 to 2240 under the alternative geometry. This sensitivity check leaves the original census intact. It does not rerun candidate ranking with moving stars, solve light-speed interception or model catalogue uncertainties.

The reduced [site list](colonies/sites.csv) stores the original deterministic rank and enough grade precision to recover all annual totals. The compact HYG input is derived from David Nash’s [HYG 4.2](https://www.astronexus.com/hyg). Coordinates, derived catalogue tables and selections here use [CC BY-SA 4.0](https://creativecommons.org/licenses/by-sa/4.0/) as described in the [credits](../../research/Credits.md). Towns, project grades, infrastructure, populations and politics are fictional.

### Repeat the examination

From the project root, the first command uses Python 3.10 or later and the included tables. The second and third also verify the reduced site list against HYG. The last needs the production mesh cache. Omit `--check` to regenerate the tables.

```sh
python3 -B src/settlement_audit.py --check
python3 src/restore.py stars.csv.gz
python3 -B src/settlement_audit.py --catalogue --check
python3 -B src/settlement_audit.py --mesh --check
```

[Earlier population audit](Research.md) · [Examiner’s hearing](Hearing.md) · [Engineering checks](../engineering/README.md) · [Back to the story](../Story.md)
