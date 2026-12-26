# Does the new Gannet hold up in close-up?

**Keep the graphite wedge.** The [first closed version](../concepts/GannetFlight.png) put three white-edged cylinders across nearly the entire rear. Its overlapping covers repeated the same curves. In the [replacement study](../concepts/Gannet-Shear.png) and [flight model](../plans/needle-study.png), the eye follows the insulated spine to the nose. One narrow lip shelters both drive slots. The divider and short orange witness remain visible from the [pursuit camera](../screen/README.md#flight-geometry).

I examined one 1920 × 804 neutral plate from shot 17, two from shot 18 on B38, the earlier 900 × 378 proof of 18/138 and the three close inspections below. I checked the spine, point, slots, cuff and carrier at enlarged scale before the print pass.

| Detail | What survives |
|---|---|
| [Rear slot](../screen/Aft.jpg) | The floor comb, bright return and divider carry most of the depth. At thumbnail size the recesses can look empty. Filling them with light would erase those depth cues. |
| [Forward point](../screen/Leading.jpg) | The aperture merges with its shadow. The uninterrupted faces beside it and the ramp above the stern still look computer drawn. A grazing reflection on the edge and a weaker one on the adjoining face would help. |
| [Thermal cuff](../screen/Fold.jpg) | K7 and the cross separate the bare faces. The hinge ends cast alternating shadows. Their cylinders resolve in the inspection. K7 denotes a recovery class that several machines may share. |
| [Swarm](../../research/constraints/Feed.md) | The strings could pass for lights in a still. At 900 m/s and 71.64 ms between releases, 38 m bodies have 64.48 m centre spacing. The close launch in 16 lets us read the tightly packed rows in 17. |

## Should the whole wing fold?

The [gallery](../../research/constraints/Feed.md#the-proposed-load) reserves 26 × 9 × 38 m before roll. A pitch of 29 × 12 × 43 m leaves 3, 3 and 5 m between stored boxes.

A single rigid moving wing would bind. Take the knee points (x, y + 1.12h, knee) of [foil rows](../../src/gannet.inl) 2 through 6 on one side. Successive axes differ by 3.70°, 5.16° and 1.41°. The middle knee lies 0.657 m off the end-to-end line. The paired hinge seats on each straight section can serve individual thermal panels. Only the closed position is modelled.

## Why is there no engine flare during the roll?

In [shot 18](../../src/direction.inl) the centre travels straight at 1,329 m/s in the port frame. Roll changes by 1.33 radians over six seconds with progress 3u² − 2u³, where u is elapsed seconds divided by six. Peak angular speed is 0.3325 rad/s and peak angular acceleration is 0.2217 rad/s². Braking starts halfway through.

Distributing 60 t uniformly through the box gives roll inertia 60,000 × (26² + 9²) / 12 = 3,785,000 kg m². Peak rotational energy is 209 kJ. Peak torque is 839 kN m. Opposed vertical forces at the slot centres 7.25 m apart require **115.7 kN per slot**, or 11.82 kPa over 90% of a 6.25 × 1.74 m face. That is 0.24% of the fictional rating. This requires transverse force and an external reaction partner. Axial jets alone produce zero roll torque. The visible guide pulse is an optical choice.

## Can the others follow?

The camera stays 49.56–51.45 m from the Gannet’s centre and over 26.5 m from its enclosing box. Each of the 27 neighbours is at least 102.41 m away along local Z. For one-based indices i < j, let d = j − i, b = 0.077 (|j − 7| − |i − 7|) and r = ((j − 1) mod 4) − ((i − 1) mod 4). In kilometres the X separation is at least 0.117d + 0.04b − 0.182 |sin(d/2)| and the Z separation is |−0.136r − 0.37b|. Across 351 pairs the shortest combined bound is 110.767 m. Subtracting the box diagonal leaves **63.85 m** between enclosing spheres. This excludes the separate launch tracks, other ships and debris.

**20 of 27 followers need extra steering.** For position (x, y, z) relative to the rolling leader, with z fixed, use the leader’s signed roll rate ω and acceleration α. The inertial acceleration expressed in this rolling basis is

```
a = (x″, y″ − αz − ω²y, 2ωy′ + αy − ω²z)
```

Rotate by the negative of the follower’s additional roll angle and convert to m/s² for body acceleration. In the uniform box model, rotation about X requires zero Z torque at the centre. About the slot midpoint B = (−16.66, −0.36, 0) m, this requires |(B × ma)z|. With at most 0.87 m of leverage, even a reversible field at 5 MN/m² over 90% of both faces provides only [85.15 MN m](Qualification.md#force-at-the-wrong-end-of-the-machine).

Across 144 exposure centres, 20 paths exceed this bound at least once. At frame 143, follower 24 needs (55.11, −210.63, −179.66) m/s², hence 16.94 MN of force and **211.73 MN m** about that axis. The [mission ledger](../engineering/README.md#how-quickly-can-the-wing-launch) treats these placements as a close insert without individual continuity to the launch roster.

**What would suffice?** Give the distributed guide a third load centre 20 m forward of B. Let F = ma and M = Iα − B × F, using the follower’s roll acceleration here. Apply G = (0, Mz/20, −My/20) at the new centre. Give each aft slot half of F − G and add ∓Mx/7.25 along Y for the ±Z slot. Summing forces and moments about B recovers F and M.

The largest transverse offset is under 1,082 m. In the rotating frame transverse speed and acceleration are bounded by 70 m/s and 70 m/s². Put v = 4u(1 − u). Then α² + ω⁴ = (1.33/6)²(1 − v) + (1.33/4)⁴v⁴ ≤ (1.33/6)² for the leader. Inertial transverse acceleration is bounded by 70 + 2 × 0.3325 × 70 + 1,082 × 1.33/6 ≤ 356.394 m/s². Axial acceleration stays below 91 × 0.87² m/s². Force bounds are 21.384 MN transverse and 4.133 MN axial.

Thus |G| ≤ 0.833 × 21.384 + 0.018 × 4.133 < **17.89 MN**. The net transverse remainder is below 3.65 MN and |Mx| below 8.03 MN m. Each slot needs less than 3.59 MN. A hypothetical 4 m² guide at 90% coverage allows 18 MN, a narrow margin. This checks the load only. It assumes a working external reference and leaves structural strength and energy availability open.

## Did the wave copy the hull?

In the revised B38 negative at 18/138, the small escort under K7 has lost the detached blue image identified in the [first motion review](motion/README.md#18--outrider). A second, less conspicuous error remains. At x = 800 the lower edge of the Gannet lies near y = 601, yet a bright duplicate of the return continues below it. Tracking the stepped lip to the right reveals a second bevel and a second lower corner. Coordinates refer to the 1920 × 804 plate from its upper left.

A direct sightline misses the nearby Gannet and reaches a field farther away. Its redirected continuation must start at that field. Retracing all the way from the camera in the new direction admits a second encounter with the ship, even though that part of the light path has already been tested. The revised [field query](../../src/gravity.inl) returns the near limit for each direction change. The [camera pass](../../src/production.inl) starts its new intersection test at the nearest such limit. This is a visibility correction within the existing apparent-direction model. It does not integrate a curved photon path.

The [ray audit](motion/foreground.cpp) repeats the test at the centre of each of the 144 exposures. Its fixed 247 × 176 crop starts at (740, 479). On the early field track, frame 138 has 32,398 direct hits, 11,074 bent directions and 6,518 spurious second hits. The near limit removes all 6,518 without changing the direct hits. Across the shot it removes 68,367 false hits and leaves 5,539,701 direct hits alone. Repeating with the later field track gives zero redirected rays in this crop even before clipping. The early-track replay is important because the current staging alone would no longer expose the error.

## Does the recessed outlet read?

The guide check isolates the leader and traces the centre of each of 72 references at 32 heights on each side. A hit counts if the first surface is the guide material within 10 mm of the reference point. Counts below are per frame, out of 2,304 positions per side. They measure line of sight. A visible conductor can still be narrower than a pixel.

| Flight camera | Port | Starboard | Minimum top clearance | Minimum bottom clearance |
|---|---:|---:|---:|---:|
| Early | 176–484 | 204–564 | 56 px | 92 px |
| Lower | 987–1,316 | 1,178–1,545 | 102 px | 192 px |

The upper rail remains behind its lip. Between 47 and 57 of the 72 lower marks are visible on each side. The lower eye exposes the deep return without adding a backlight. The dry faces retain the same coating.

### Repeat the test

Build the [working scene](../../BUILD.md) first. Run these commands from the project root. The replay uses only the two earlier staging includes. Both versions call the same current intersection code.

```sh
source environment.sh
g++ -std=c++20 -O2 -march=native -ffast-math -fopenmp -Iworkshop/tools/usr/include \
    design/review/motion/foreground.cpp -l:libembree4.so.4 -o workshop/bin/foreground
workshop/bin/foreground --early-guides > workshop/early-guides.csv
workshop/bin/foreground --guides > workshop/current-guides.csv
workshop/bin/foreground > workshop/current-crop.csv
git show 3e8c1ba:src/blocking.inl > workshop/old-flight.inl
git show 978ac9b:src/direction.inl > workshop/old-direction.inl
g++ -std=c++20 -O2 -march=native -ffast-math -fopenmp -Iworkshop/tools/usr/include -Iworkshop \
    -DTARE_BLOCKING='"old-flight.inl"' -DTARE_DIRECTION='"old-direction.inl"' \
    design/review/motion/foreground.cpp -l:libembree4.so.4 -o workshop/bin/early-foreground
workshop/bin/early-foreground > workshop/early-crop.csv
```

