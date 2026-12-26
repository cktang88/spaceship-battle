# Can Sounding empty the magazines in nineteen seconds?

**The schedule fits if all 24 mouths work.** The energy account covers the launch. The largest unresolved engineering question is how a guide pushes one whole vehicle, misses its neighbour by less than half a metre and carries the reaction into the ship.

## How much has to happen before the first release?

The [scene](../../src/blocking.inl) can show the last 350 ms before release. The [earlier interior motion](../../research/constraints/Feed.md) is a proposed mechanism. On that plan the stacks start moving at 116.101 s. The [release clock](../../src/sortie.hpp) runs from 117.490 to 136.591 s.

One Gannet departs every 2.985 ms across the ship. Each mouth gets 71.64 ms, and each of its 20 parallel columns gets 1.4328 s to advance one 43 m pitch. Sixteen mouths dispatch 267 vehicles each and eight dispatch 266. Of 480 columns, 160 hold fourteen vehicles and 320 hold thirteen.

At 900 m/s the nominal spacing at one mouth is 64.476 m. The [exterior check](Launch.csv) found 64.462 m minimum. Inside, the [feed calculation](../../research/constraints/feed.csv) allows 40 µs of timing error per event and 10 cm per vehicle per coordinate. Its tightest stacked gap is 0.414 m. At the merge the axial gap exceeds 19.79 m. The doors have over 273 ms of opening reserve and 292 ms before closure.

**One dead mouth defeats the timing.** Even allowing instant redistribution, simultaneous starts at 117.490 s and the full last-tail reserve, each working mouth gets at most 271 departures at the published cadence. That leaves at least 167 aboard. The early abort can stop a queue if its brakes survive. Even [one retained Gannet](../engineering/results.csv) leaves the carrier 60 t over its dry target. Clearing the ship would require extra time and a route out of that gallery.

## Who takes the impulse?

Each [60 t machine](../ships.psv) gains 54 MN s axially, equivalent to 754 MN per mouth averaged over a cycle. The two flanks discharge 172.8 GN s apiece in opposite directions. Paired releases are staggered by 2.985 ms. The zero net kick in [J11](../../src/constraints.py) describes the ideal axial sum. **The lateral merges can reinforce one another.**

Take 117.323247 s, before any release. In fixed carrier axes, the first 94 vehicles are merging from the same lower row. For serial n from 0 through 93, use the feed's quintic S, phase x = (0.2788025 − 0.002985 n)/0.28 and starting offsets (29 × (⌊n/24⌋ − 1.5), −24) m. Multiply each offset by 1 − S(x) and differentiate in time. Summing mass times velocity gives **+482 MN s along Y**. Summing mass times acceleration gives **−8.15 GN along X**. The ship and guide take the opposite reaction. Without external compensation the vertical term alone corresponds to about 9.9 mm/s of carrier motion at 48.64 Mt. Holding the scripted pose needs a load path and attitude control.

At the axial ramp midpoint each Gannet needs 227.56 MN. Its [own two slots](Qualification.md#force-at-the-wrong-end-of-the-machine) can supply only 97.88 MN under the fictional face rating. The distributed guide is essential. The [exit replay](Qualification.md#could-the-interceptors-disconnect-earlier) also finds that all 6,400 machines exceed their individual 33.88 GJ stores in the local port frame, even with perfect recovery. The parent connection must continue into the bend.

## Where does the heat go?

At 99.65% efficiency the 155.520 TJ axial work leaves **546.23 GJ** of converter heat. The reversible merge and terminal correction add 11.54248 TJ × (1/0.9965 − 0.9965) = **80.94 GJ**. These centre motions therefore cost 627.17 GJ of heat, already included in the [4.745 TJ wing account](../engineering/results.csv) with supported flight.

The [M34 mission](flight/Qualification.csv) uses 89.84 of 106.25 TJ of heat storage. Dumping just 5.1% of the wing's 328.41 TJ braking work aboard instead of recovering it adds 16.69 TJ, beyond the remaining 16.41 TJ without extra cooling. The [92.70 TW estimate against a 100 TW target](../engineering/README.md#how-quickly-can-the-wing-launch) includes flight measurements in 62.5 ms bins. Shorter power spikes, local heat transport and field isolation remain open tests.
