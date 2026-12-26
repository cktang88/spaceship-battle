# TARE · A second look at the joins

The press records each frame’s brightness and its change from the preceding frame. That comparison resets every time a new piece begins. [The checker](check.py) pairs the two images that straddle each of those breaks. It keeps the 50 editorial cuts separate. A complete print has 109 pieces, 474 proofs and 58 joins inside shots.

## Repeat the inspection

Run these commands at the project root, with the Python environment used by the [press](../../../src/process.py). The inspection needs NumPy, Pillow, the camera and print manifests, the press CSVs and the matching 480 × 201 PPM proofs. It requires no video decode.

```sh
source environment.sh
nice -n 14 python3 -B design/review/rushes/test.py
nice -n 14 python3 -B design/review/rushes/check.py
```

Partial runs skip unfinished pieces. For the finished feature, use a fresh output folder and require all the evidence.

```sh
nice -n 14 python3 -B design/review/rushes/check.py --complete --out workshop/final-rushes
```

Supply `--no-sheets` for a faster numerical check. Use `--processed DIR` and `--reels DIR` to review a second cut. An isolated print archive can be checked with `--print-only`, which skips comparison with the original camera manifests. The script writes results under `workshop/rushes` by default. It never removes an older sheet. A fresh directory avoids confusion after retiring takes.

- Start with `overview-*.jpg` to compare consecutive shots. Each image is the proof closest to the middle of its shot.
- Read `coverage.csv` for gaps, near-white and near-black fractions and the range of frame averages. Both film and shot frame numbers start at zero. Divide the film frame by 24 to get elapsed seconds.
- Check `joins.csv` against `joins-*.jpg`. A row with a value under `changed` warrants a look even when motion looks normal. It identifies settings or build hashes that changed at that break. A change to a launch script can change the hash without affecting the shot. Conversely, identical wrappers may call different binaries.
- Read `inspect.csv` alongside `shot-*.jpg`. Each row groups successive frames under one reason and identifies its most extreme measurement. Record numbers correspond to the [print script](../../Print.psv). A transition in the lettering can raise motion or change the fraction of black pixels even when the camera is still. Some flagged frames fall between proofs. Check those in the film.

## What the measurements can establish

The [press](../../../src/press.cpp) computes luma after lettering, before compression, in video codes above nominal black. Here 0 is black and 219 is white. The white fraction includes values from 218 up and black through 1. A high fraction at either end prompts inspection. These are display readings. Radiant power and temperature require a separate [lighting review](../Photometry.md).

For a normal frame, change is the mean absolute luma difference from the previous frame. For a join, it is the same operation on RGB proofs converted to luma. Each proof pixel averages a 4 × 4 patch before rounding to bytes. Positive and negative changes inside that patch can cancel. A smaller value at a join is therefore common. In the right panel of each join sheet, absolute change is amplified eightfold. The listed position is the upper-left corner of the 40 × 64 source-pixel tile with the highest mean absolute change. Tiles at the bottom cover the remaining 36 rows.

The detector compares each change with the median of up to six ordinary steps on either side, stopping at gaps. It looks for repeated luma, a spike above 2.2 times the median plus 0.25 codes, or a dip below 32% with at least 0.08 codes lost. The quiet-join check uses a lower threshold of 10% where the local median exceeds 0.75 codes. A frame-average step over three codes always draws attention. Smaller unusual steps, abrupt black-area changes and large bright or dark regions can also trigger inspection. The still title has separate checks for an empty image, motion during the hold and light leaking into black frames.

Eight tests exercise injected freezes, spikes, unexpected title changes, a missing interval, a stale print and a damaged readback. The full-plan test simulates all 9,216 readings with one-pixel proof substitutes. These are editorial heuristics. Grain can conceal a held image. Averaging can hide a single moving point, and a real impact can dominate the measurements. A complete run verifies coverage and numerical consistency. A person still has to judge the flagged moments and the unflagged images. Use [release validation](../../../src/release.py) for the encoded film.

## First inspection during production

I checked the first 888 printed frames on the initial takes. This covers P1–P3, 01 and the first 72 frames of 02. I reviewed 45 proofs and all five joins. The greatest discrepancy between a proof’s mean and its logged full-frame mean was 0.009 codes to three decimals. Every measured step retained luma change. The two flagged ranges, F266–267 and F269–270, are the rise and fall of the July impact flash.

| Entering frame | Shot | Proof change | Nearby full-size median change | Shift in mean | Where movement is visible |
|---|---|---:|---:|---:|---|
| 96 | P1 | 3.029 | 4.249 | −0.021 | Tow, frame and lower ring bands |
| 288 | P2 | 1.230 | 1.818 | +0.079 | Smaller body leaving the impact |
| 480 | P3 | 6.911 | 8.617 | +0.272 | Station rim sliding behind the fragment |
| 648 | 01 | 4.241 | 5.857 | −0.263 | Lower guide passing the lens |
| 720 | 01 | 3.107 | 4.527 | −0.050 | Empty berth above the rings |

**The first P3 take failed a visual check.** In the original P3 (camera build `8ae1a41071e9`), two bright spots and a curved deposit below them read as a smiling face. The arrangement persists across the join and draws attention away from the yard. The replacement should break up the deposit. Check its rotation at thumbnail scale as well as on the monitor. All five joins passed the numerical screening, including this one.

In a 32-frame crop of the printed collision, the smaller body enters from the top against the ring bands. A warm edge appears at apparent contact. The initial flash obscures that body briefly and the debris opens to the right, with the lit limb of the shepherd still visible at left. This explains the two flagged ranges. Preserve the separate paths after the flash.

The audit on 01 comes close to a moving yellow edge. Across 16 decoded frames near local frame 54 the light runs behind the unit in “0 t.” Both figures stay legible. The empty guide and its warm edge echo the occupied berth in P1. Keep the alignment of the two figures. In 02 a larger risk is sense of scale. The three amber ships are small beside the station. Check the next cut for distinct hulls and clear positions relative to the ring before changing their exposure.

These observations refer to the first five shots in progress. Any replacement take needs a new inspection.
