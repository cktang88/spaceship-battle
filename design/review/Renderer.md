# TARE · Renderer hearing

[Render source](../../src/movie.cpp) · [Camera schedule](../Timeline.csv) · [Section planner](../../src/reels.py) · [Motion source](../../src/blocking.inl)

## Does a departing frigate move every beam?

The first version of the crossfire picked endpoints by taking a deterministic number modulo the length of the list of ships still present. A disappearing hull changed the denominator for every shot already in flight.

I tested a fixed line of four Assizes, 72 Writs and 196 Harrows. I removed Harrow 490 and compared the targets selected for 203 potential events, using the same seed on each side of the removal. These are test cases for endpoint selection. A single film frame shows a smaller set according to each event's duty cycle.

| Selection method | Same surviving target | Previous target lost | Unrelated jump |
|---|---:|---:|---:|
| Position in the live list | 1 | 0 | 202 |
| Highest stable score for a hull and event | 202 | 1 | 0 |

The revised rule gives each candidate a score based on the event, class and serial. The highest score survives deletion of any lower-scoring candidate. One test event actually lost its assigned target and chose a replacement. This avoids a coordinated jump of the entire field. Loss of the actual target can still interrupt its own event.

On the passenger line, red targeting points now rest on the near side of a protective ellipsoid. The center of a secondary flash moves outward. The blue formation cannot select its own ward by the special screen-targeting rule. This establishes aiming intent for the illustrated shots. It does not prove every point of every visual arc misses every moving hull.

## Why did a nearby ship vanish?

The background fleet had a clock assigning each ship a time to leave the fight. A disappearance scheduled halfway through a close pass could make a large object blink out. A first pass against the 8 Hz camera plan revealed a risk. I then called the original C++ camera and actor functions 0.1 ms before each scheduled loss. Of 149 active candidates, 25 projected inside the image by center position. These are all the cases with a projected length scale of at least 60 pixels. Scale uses the longest model dimension and the depth of the center. The visible silhouette can be much smaller after foreshortening, clipping and occlusion.

| Shot | Local station time | Ship | Projected scale at 1,920 pixels wide |
|---|---:|---|---:|
| 13 | 101.545 s | Shoal 129 | 125.4 px |
| 17 | 134.872 s | Shoal 44 | 70.0 px |
| 18 | 136.659 s | Shoal 78 | 532.3 px |
| 22 | 156.691 s | Writ 412 | 67.5 px |
| 25 | 179.032 s | Shoal 42 | 82.0 px |
| 30 | 218.186 s | Writ 371 | 100.8 px |
| 34 | 244.254 s | Writ 404 | 74.0 px |
| 34 | 245.849 s | Weir 12 | 68.0 px |
| 36 | 257.934 s | Writ 346 | 74.4 px |
| 36 | 259.063 s | Writ 357 | 73.7 px |

The revised roster checks background losses against the end of each shot. A background ship scheduled to disappear during that shot is absent from its first frame. Staged injuries, physical separation, cuts and ejections still occur at their individually animated times. A separate proximity test on Weir 19 switched during shot 5 near the top edge of frame. The revised shot omits it throughout. Geometric proximity and level-of-detail checks still run on every exposure. A sampled check can miss short events and silhouettes whose centers project outside the image.

The proximity check also flagged Shoal 40 at a projected scale of only 21 px. In frames 30–38 of the first render of shot 2, a bright engine disappears between frames 34 and 35, counting from zero. The center is near pixel (564, 383). The [camera pass](../Blockout.csv) shows the actor count falling from 495 to 494. The risk here comes from contrast even at small size. The revised shot omits this escort from its first frame.

## Does one launch redraw the swarm?

In shot 17, a random offset was generated only after an inspection drone became active. Every subsequent drone in that loop used a different part of the sequence whenever the answer changed. Replaying the 149 candidates at T+135.50 and T+135.75 found 32 active serials that became inactive and 52 surviving serials with changed offsets. The corrected loop always draws the offset. The same test then found zero reversals and zero offset changes. The pilots still travel along their assigned paths.

A similar trap in shot 50 involved ring debris. Testing an exclusion radius after a small orbital translation let a single clast alter the sample sequence of the rest of the ring. The revised [staging](../../src/direction.inl) tests the radius at the instant of impact and then applies the drift. Replaying the start and end of the eight-second shot preserved the roster and assigned sizes.

## What could give a flash a rectangular edge?

The gate flash at the opening of shot 46 has a secondary halo about 203 px in radius at delivery size. Its light at a distance of 212 px from the center is still about 3.96 in linear blue, before exposure and visibility tests. The first [light pass](../../src/plasma.inl) stopped there along one axis. A bloom pass over a hard edge would soften the error and leave its shape.

The light pass now searches a margin of two pixels plus 3.2 times the projected radius. At this gate the resulting margin is about 650 px. The halo kernel ends at 640 px. This check uses the nominal camera at the cut, omitting the subframe shake. The optical blur still follows the complete exposure.

## How many moments does one exposure contain?

Each sampled instant in an action shot has its own camera, actor positions, articulation, traced surfaces, depth-tested streaks and local light. Surface sampling starts with a pair. Pixels that differ or lie beside sharp edges receive additional rays. Thin lights are drawn at every sampled time. The exposure is accumulated before the lens bloom and the display curve.

| Maximum samples | Evaluation order | First pair's time center | First pair's position in pixel |
|---|---|---:|---|
| 4 | 0, 3, 2, 1 | 0.5 | 0.500, 0.500 |
| 6 | 1, 4, 2, 3, 0, 5 | 0.5 | 0.500, 0.500 |
| 8 | 2, 5, 0, 3, 4, 1, 6, 7 | 0.5 | 0.438, 0.500 |

The original eight-sample option paired 1 and 6. Their spatial average was 0.5625, 0.8125. The revision removes a five-sixteenths pixel vertical offset at the boundary between quick and full sampling. It leaves a one-sixteenth pixel horizontal offset for that option. The six-sample pattern centers both axes.

A pixel left at two samples keeps the second depth sample for later light tests. A very thin, fast edge crossing only the unsampled times can escape detection. In particular, a black hull against dark sky can have a large depth change with a small brightness change. This is a limitation of the adaptive pass.

At 24 fps a 165° opening corresponds to 19.10 ms of exposure. The camera log's time column is the center of the editorial frame. Its production camera columns describe the first sample on or after that center. With six samples at 165° the difference is 1.59 ms. Shot 16 stages the machine's flight at 3/8 of the normal rate for its five editorial seconds. July's two archival observations also have an editorial position independent of their calendar date.

## Are sections aligned at the joins?

All 3,072 samples in the initial [camera pass](../Blockout.csv) have finite values, correct shot identifiers and the expected three-frame spacing. All forward and up vectors have length within 0.000001 of unity. Their largest absolute dot product is below 0.00000111 after CSV rounding.

I enumerated the default work plan and obtained 109 independent sections. Together they cover all 9,216 master positions exactly once. Each section starts at a whole second. The two July records and the approach shot have render identifiers 49, 50 and 51 and precede shot 1 on screen. Sorting filenames numerically would put them at the wrong end.

A worker reserves a section with a file lock, sends RGB data directly into the encoder, checks the picture dimensions, frame rate, frame count and camera records, then publishes the section metadata last. A stopped attempt without a published record can be repeated. Any completed record must be invalidated explicitly if its shot changes. A complete camera audit and a final decode after assembly are still separate tasks.

The raw RGB frames would occupy 42,679,664,640 bytes if all were stored at once. Streaming avoids that requirement. Eleven static texture buffers have file lengths matching their expected dimensions. The mapped loader allows workers to share the same file-backed pages. The bending table is privately generated when a requested shot can use it. Its zero initialization matters because some ray families terminate before reaching the end of the table.

The first completed intermediate I inspected contained 72 frames over exactly 3.000 seconds. Its 1,920 × 804 image uses limited-range 10-bit 4:4:4 H.264. The renderer maps floating-point light into dithered 8-bit RGB before sending it to the intermediate encoder. The extra precision in the intermediate avoids some rounding in color conversion. It cannot restore extra scene information beyond that first display mapping.

A small encoder test exposed an easy metadata mistake. On this machine the ordinary output flags preserved the BT.709 matrix but omitted primaries and transfer information. Repeating the test with the same explicit settings on the encoder itself produced BT.709 for all three fields. The delivery file needs its own probe after encoding.

## Reproduce the endpoint and scheduling checks

Run from the project root. The example uses the class numbers and integer mixing function in [core.hpp](../../src/core.hpp) and the event seed form in [blocking.inl](../../src/blocking.inl). Using a fixed phase index of 71 isolates the selector from the animation clock.

```python
import csv, math, sys
sys.path.insert(0, 'src')
import reels

with open('design/Blockout.csv') as f:
    cameras = list(csv.DictReader(f))
assert len(cameras) == 3072

def vector(row, key):
    return tuple(float(row[key + '_' + axis]) for axis in 'xyz')

for i, row in enumerate(cameras):
    shot = reels.shots[int(row['shot'])]
    assert shot['in'] * 24 <= i * 3 < shot['out'] * 24
    assert int(row['frame']) == i * 3 - 576
    assert all(math.isfinite(float(x)) for x in row.values())
    f, up = vector(row, 'forward'), vector(row, 'up')
    assert max(abs(math.hypot(*v) - 1) for v in (f, up)) < 1e-6
    assert abs(sum(x*y for x,y in zip(f, up))) < 1.11e-6

chunks = list(reels.jobs({}))
frames = []
for number, start, count in chunks:
    first = reels.shots[number]['in'] * 24 + start
    frames.extend(range(first, first + count))
assert len(chunks) == 109 and sorted(frames) == list(range(9216))

def h(x):
    x &= 0xffffffff
    x = ((x ^ (x >> 16)) * 0x7feb352d) & 0xffffffff
    x = ((x ^ (x >> 15)) * 0x846ca68b) & 0xffffffff
    return x ^ (x >> 16)

def old(ids, seed):
    return ids[h(seed) % len(ids)]

def stable(ids, seed):
    return max(ids, key=lambda p: h(h(seed) ^ h(p[0] * 65537 + p[1])))

line = [(6, n) for n in range(4)]
line += [(7 if n < 72 else 8, n + 345) for n in range(268)]
reduced = [p for p in line if p != (8, 490)]
for score in (old, stable):
    same = lost = changed = 0
    for j in range(203):
        seed = 84 * j + 71
        x, y = score(line, seed), score(reduced, seed)
        if x == y:
            same += 1
        elif x == (8, 490):
            lost += 1
        else:
            changed += 1
    print(score.__name__, same, lost, changed)
```
