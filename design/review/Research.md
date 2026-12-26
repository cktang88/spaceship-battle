# Independent review of the evidence and the model

26 December 2026 · TARE · Contains plot details

[Research notebook](../../research/Notebook.md) · [Credits](../../research/Credits.md) · [Ship register](../plans/fleet.csv) · [Historical assumptions](../log/epochs.psv) · [Settlement runs](../log/sensitivity.csv)

## Would the references survive an editor checking them?

All 44 reading links returned pages with matching titles during review. The [download index](../../research/downloads.tsv) resolves to 16 local assets. The three science videos have 456, 585 and 450 frames in accretion, ejecta and orbit order. Only the first has an audio stream. Decoding all 731,136 samples per channel gave zero peak and RMS amplitude. The entertainment links are pointers. I checked their provenance against article text and embedded URLs. I did not treat a hyperlink as evidence that a clip had been screened.

| Challenge | What the source supports | Limit on the inference |
|---|---|---|
| Does the naval example describe a reversal? | [Imperial War Museums](https://www.iwm.org.uk/history/first-world-war/jutland) describes Beatty’s run north toward Jellicoe. [The National WWII Museum](https://www.nationalww2museum.org/war/articles/battle-midway) identifies the carrier that launched the attack on Yorktown. | A useful reveal and a surviving threat are editorial choices. A fleet in free fall has none of the same sea or air constraints. |
| Are the scale figures real? | [CCP](https://www.eveonline.com/news/view/the-massacre-of-m2-xfe) reports 1,304 participating Titans and 257 destroyed. The [FWST report](https://www.eveonline.com/news/view/fury-at-fwst-8-battle-report) describes 69 systems within reach, a distributed sphere and smaller skirmishes. | These are player events. The Halo and Star Citizen community histories are fictional lore. Neither demonstrates practical weapon performance. |
| Why use a moving foreground object? | The [miniatures team](https://www.fxguide.com/fxfeatured/real-and-raw-the-miniature-fx-behind-interstellar/) attached a camera to a breakaway model. The [Maverick interview](https://www.fxguide.com/fxfeatured/flying-top-gun-maverick-with-ryan-tudhope/) describes matching reflections and motion blur. | Test the apparent separation of near and distant motion. The film has its own rigs and trajectories. |
| Does a dark center prove relativistic simulation? | The [lensing paper](https://arxiv.org/abs/1502.03808) solves ray bundles in rotating spacetime. [NASA’s study](https://science.nasa.gov/svs/black-hole-accretion-disk-visualization/) shows multiple images. | TARE uses a spherical lookup and an invented remote coupling. The tidal load and the visible dark image are separate effects. |
| Can the debris tail predict an orbital hazard? | [The Hubble movie](https://science.nasa.gov/missions/hubble/hubble-captures-movie-of-dart-asteroid-impact-debris/) distinguishes an early cone, orbital swirl and sunlight-driven tail. | Only the early directional impulse informs the shot. The six-day [return path](ReturnArc.csv) is a constructed trajectory. No observed density is claimed. |

The first pass found a missing sky-map entry, a motion link unrelated to the named Halo production, an incomplete video credit and an ambiguous explanation of the DART tail. The corrected notebook includes entry 44, the Axis production link from fxguide, and the distinction between early and late ejecta. The credits now include Joseph DePasquale of STScI.

**Reuse boundaries.** Keep the [NASA media guidance](https://www.nasa.gov/nasa-brand-center/images-and-media/), [JPL policy](https://www.jpl.nasa.gov/jpl-image-use-policy/) and [STScI policy](https://www.stsci.edu/copyright) with any external release review. Third-party credits still matter. No endorsement is implied. The [Astronexus catalogue](https://www.astronexus.com/projects/hyg) and derived stellar selections retain [CC BY-SA 4.0](https://creativecommons.org/licenses/by-sa/4.0/) attribution. The [deep-sky texture](https://science.nasa.gov/svs/deep-star-maps-2020/) is a separate source seen from our neighborhood, without a parallax correction for Rán.

## Does the ship inventory close?

The 29 dates cover a 2026 benchmark and every decade from 2030 through 2300. The 36 allocations at each date sum to the assigned mass to the kilogram. The last row matches Sounding including cargo. Each ship type has a distinct list of fitted rooms, equipment and failure responses. The eleven classes represent 15,049 units. Subtract the embedded craft once and the mobile inventory weighs **893,516,000 tonnes**. Including the station brings it to 3,093,516,000 tonnes.

I found four Gannet room centers and 64 fleet service boxes protruding beyond the original convex envelopes. Resizing the layouts in hull axes brought all 321 boxes inside the full-resolution and Studio envelopes at rest. The closest face margin is about 22 mm on the Gannet. All 4,651 within-class box pairs separate. The test covers the outer convex envelope only. It cannot prove that a cavity exists inside a concave shell, that an access route clears a hinge or that a worker can service a fitting. The [launch checks](README.md) address different, external questions.

The original generic weights assigned over five million tonnes per Cradle to machine berths. The revised split puts 301,176 tonnes there and 5,145,098 tonnes in the pressure districts, holding total ship mass constant. Four wards of 500 sealed cells each carry 16 people per cell. Across 12 collars the fastest balanced split has eight moving 167 cells and four moving 166. At 40 seconds per cycle this still takes **6,680 seconds**. All three ships can work concurrently. The 540-second rating covers disconnected pump, pressure and chilled-loop operation. It is a design assumption. The available battery mass alone would give no reason for that deadline.

The technology sequence is an authored scenario. A planning breakthrough, industrial superintelligence and a superluminal seed change what later decades can attempt. The intermediate room percentages interpolate between milestones. The model prescribes ship dimensions, electrical capacity and technology dates. It calculates allotments and ideal idle heat rejection. At 1,320 K the 2300 idle heat requires 1.3202004 km² of effective emission area. The separate [engineering checks](../engineering/checks.txt) test the much larger pulse loads.

## Could the settlement story actually follow the register?

I projected the 357 selected HYG records from epoch 2000 using [Cartesian positions and velocities](https://www.astronexus.com/projects/hyg-details) in parsecs and parsecs per year. Multiplying by 3.26156378 converts to light-years. Distances from Rán are 10.507 ly to Sol, 7.859 ly to Sirius and 5.462 ly to Tau Ceti. The projection freezes this geometry throughout the experiment. It does not integrate Galactic motion or correct catalogue errors.

An independent scalar replay of migration, growth and commissioning matches all 275 annual population totals and every published individual settlement sample. Of the 631,977,015 people living beyond Sol in the reference run, 330,942,027 are accounted for by departures from Sol and 301,034,988 by net natural increase outside it. Internal transfers cancel. The event ledger records seeds and founders. To reconstruct later migration use the annual rule in the code with full-precision site grades.

| Final affiliation | Open systems including Sol | People outside Sol |
|---|---:|---:|
| Solar Compact | 178 | 460,920,901 |
| Rán Assembly | 62 | 116,337,138 |
| Neutral yards | 20 | 54,718,976 |

Sirius founded Rán in 2224 after a 2210 seed. The first annual count combines 51,489 founders with 482,207 subsequent arrivals. By 2300 those founders, 3,813,739 subsequent arrivals in total and 4,928,244 net natural increase account for 8,793,472 residents. The baseline excludes the battle. Moving all 96,000 passengers would leave Rán with 8,697,472 and raise Sirius to 14,578,001 before any other movements.

**Why this route?** Rán has no children in the founding tree. Its only founding connection is Sirius. That supports the story choice of a single passenger route. The model cannot rule out later infrastructure. Of the 259 active founding links, 34 cross a 2300 political boundary. Allegiance is a final weighted assignment to hubs. The experiment supplies plausible jurisdictional friction, while the treaty and betrayal are authored history.

**What could overturn this?** A 20% reach reduction leaves 109 open ports instead of 260. The off-Sol population falls only 10.75% because the same broad migration budget concentrates in fewer ports. Passenger and ballast throughput per route, warfare and return migration are not individually simulated. The no-fold control omits slow human colonization. Even the robotic 2080 scouts at 0.06 c would reach Alpha Centauri only around 2152, after the 2143 fold port in the reference run.

## Repeat the checks

Run from the project root. The two programs read the saved data and leave it untouched. The first command needs only Python. The detailed checks use NumPy and SciPy. The final option adds the Studio mesh cache after a local asset rebuild.

    python3 -B design/review/reconcile.py
    python3 -B design/review/reconcile.py --sky --replay
    python3 -B design/review/frames.py
    python3 -B design/review/frames.py --atlas

The in-memory replay compares all nine generated tables, 3,710 data rows in this cut, including the five sensitivity outcomes. It ignores differences in line endings.
