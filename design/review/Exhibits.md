# Can a reader challenge the verdict?

26 December 2026 · TARE · Contains plot details

[Engineering bench](../engineering/Bench.html) · [Field atlas](../../studio/Atlas.html) · [Hearing](Hearing.md)

The browser notes below describe the earlier independent inspection. Current numerical checks and their scope appear [at the end](#current-flight-hardware).

## One tonne changes the answer

In [Return](../engineering/Bench.html#return), select **+543 t**, focus **Extra active mass** and press the left arrow once. The last stream delivers 458 GJ. The larger bank holds 458.01 GJ. At 542 t it holds 457.94 GJ. The joint fails again. The old page highlighted **Film** throughout, even while the calculation used the altered bank. Now only a matching preset lights up. A custom setting clears the highlight. Each slider also reports its value with units to the browser’s accessibility interface.

The joint opens when the load reaches its limit. Start from **Film** and end coverage 0.38 s early. At 100 GW the remaining 3.82 s of return add 382 GJ to the 38 GJ already present. The new verdict says the joint reaches its 420 GJ limit. The earlier display claimed an excess of 0.00 GJ. Ending coverage 0.40 s early leaves 2 GJ in reserve.

In [Berths](../engineering/Bench.html#berths), choose **Small field** and set **Gradient** to 200 × 10⁻⁶ s⁻². The hull tips extend past the translated region. That breaks the assumption behind the local load estimate, so the bench now reports the geometry problem alone. Restore **Film** and choose **Double gradient** to see the load exceed 0.05 g while the hulls still fit.

I checked all 320 combinations below against the [branch model](../../src/constraints.py). Every verdict agreed. Each displayed break time was within 0.005 s of the calculation.

| Control | Values tested |
|---|---|
| Final return, GW | 70, 90, 91, 100, 120 |
| Extra active mass, t | 0, 542, 543, 1,500 |
| Independent exit, GW | 0, 20, 30, 50 |
| End coverage early, s | 0, 0.38, 0.40, 0.80 |

For the [refit](../engineering/Bench.html#refit), I set the face area multiplier to 1, 1.37, 1.38, 1.39, 2 and 3. Both traverse settings and both choices of head count gave 24 results consistent with the [clearance measurements](../engineering/clearance.csv) and [mass allowances](../engineering/alternatives.csv).

## Following a claim through the atlas

| Test | Observed result |
|---|---|
| Orbit Sounding, zoom in and reset. Open its technical record and test the ballast. | The dry hull weighs 48,000,000 t. One Gannet adds 60 t. Even with 48 t of trim the scale rejects the hull by 12 t. Full load misses by 639,952 t. |
| Isolate bay 25 and trace its history. Return to Fleet, select Pharos under Launch and scrub to the end. | The two banks of eight mounts correspond to 16 departures. They release 256,000 t in all and leave no lighters aboard. |
| In Engineering, select Radiators and Log. Choose 2100 on the plot. | The [reference ship](../log/designs.csv) has 37,844.8 m² of ideal radiating area at 626 K. The notes follow the selected date. |
| Search Settlement for Tau Ceti and inspect its record at 2300. | The [route](../log/ledger.csv) runs through Gl 65A. Tau Ceti opened in 2229 and has [7,073,746 residents](../log/decades.csv). |

## Where the atlas lost information

In the first phone layout, 26.5 pixels disappeared from the left of the 330,050.1 m² tick. On a laptop it still lost 10.6 pixels. Some individual compartment masses lost their leading digit too. In Settlement the 40 ly ring had only its unit visible at the left edge. In Compare the two captions for Sounding and the Weighhouse landed about six pixels apart on the phone, obscuring both estimates.

The atlas author changed the chart margins, hid incomplete distance labels and added a minimum gap between ship captions. The narrow phone scale moved to its own corner. The independent observations here describe the earlier build. A fresh visual check of these four changes is still pending.

## What the review covered

I opened the HTML in offline Chromium 156 with Playwright and inspected screenshots at 1366 × 768, 1920 × 1080 and 390 × 844 CSS pixels. The phone layout used emulated touch. The bench also ran at 320 × 640, 820 × 1180 and 844 × 390. I exercised all 15 presets and the extremes of all 13 controls. All five section links and every local file target resolved in the project tree. On the 390 px phone the main chart labels now render at 12.2 CSS pixels, up from 7.9. The turn chart separates the 260 s tick from zero. The gate drawing keeps the second berth number clear of the axis.

The browser review above used the earlier light direction and hull survey. The [bench template](../engineering/bench.in) retained its presentation changes. That review covered 254 quantities and 78 trials.

An intermediate revision included 266 quantities, 80 trials and 26 checks. Its numerical tests exercised 15 presets and 13 controls after the Rán light changed.

This browser blocked direct file navigation by policy. I loaded the HTML into offline documents and used the atlas’s Canvas 2D fallback. I saw no external web requests. The checks leave other browsers, physical touchscreens, assistive technology and hardware graphics performance untested. The [atlas test guide](../../studio/README.md) covers both rendering paths. Keep the bench’s neighboring files for its notes and table links.

## Current flight hardware

The installed steering pads, launch guides, heat routing and receiving stroke are included in the archived [M30 bench](../engineering/Bench.html). It reports [410 quantities](../engineering/results.csv), [173 trials](../engineering/alternatives.csv) and [45 checks](../engineering/checks.txt). The numerical bench test exercises all 17 presets, 14 controls, eight braking cases and 28 refit combinations, and checks the plotted coordinates. The [M34 flight replay](Qualification.md) recalculates the same tests using the final aft housings. The browser observations above still apply only to the earlier build.

The [independent ledger](Exhibits.csv) records 165 measurements and counterexamples. It includes [36 other exact mass combinations](Alternatives.csv). It re-adds the named survey surfaces and checks the current thrust, energy and receiver figures using the quantities in the engineering tables. The carrier trajectory is integrated separately. The full force allocation and geometric surveys remain inputs. To compare the tables and figures without replacing them, run these commands from the project root.

```sh
python3 -B src/constraints.py --check
node design/engineering/test-bench.js
python3 -B design/review/assay.py --check
```
