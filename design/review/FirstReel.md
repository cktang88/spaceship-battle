# TARE • First 70 seconds

**Retake the impact first.** The two bright lobes outlive the event that created them. They pull the eye back to the moon when it should follow the departing body. Fixing the geometry also changes how much debris the collision can plausibly release.

This is a record of the first assembled [opening](../../movie/TARE-Opening.mp4) and its subsequent tests. The player and source may contain newer takes. Times below run from the first picture of P1, following the [edit](../Timeline.csv). The 1,920 × 804 print contains 1,680 frames at 24 fps. I examined 17 full-size frames and four runs of nine consecutive frames beginning at 1.40, 12.40, 26.10 and 64.20 seconds. The rankings require a defect to persist across a run and to remain apparent at another point in the shot. This was a sample of the print. A single freeze-frame detail does not qualify.

## Retakes in order of impact

### 1 • P2, Visitor, 8–16 s

At 12.40 and 12.90 s a pair of round orange clouds holds over the unlit limb, with a thin arc visible beyond the rock. The departing visitor moves down and right. The round light stays behind. The resulting figure eight suggests a stationary source of combustion. Hot ejecta can radiate in vacuum. The important tests are where that material started, where it is moving and how rapidly its light falls away.

The [staging](../../src/direction.inl) now brings two high points into brief contact. The [effects](../../src/effects.inl) and [gas](../../src/plasma.inl) should put the brightest light in the narrowing gap, let it travel with the expelled material and leave two different trajectories readable in reflected sunlight. In the first neutral retake at 824 × 344, frame 119 still showed a golden arc. The subsequent 1,056 × 442 study showed a compact white contact at 77, the surviving visitor at lower right at 95 and an open, asymmetric fan at 119. The arc was gone. Large boulders still dominated the fan at 150.

The next study at 1,060 × 444 used the smaller debris and slower rotation tested below. The white contact survived in frame 77, the two tracks remained easy to follow in 95, and 119 now showed luminous streaks separated from the moon by clear sky. At 150 the large boulders have gone. Most visible flecks at this size are still incandescent. **Recheck the revised spray in motion**, especially whether the cold material still carries the eye into P3.

[Hubble's DART sequence](../../research/Credits.md) gives a useful example of directional ejecta. The frame examined 1.5 s into that clip was already about 3½ hours after the collision. It provides no calibration for the colour, duration or peak intensity of this fictional first flash.

### 2 • 05, The insurance, 61–70 s

The six protective arches on Sounding flash almost the same broad white rectangle during the climb. At 64.20 s the repetition reads as a set of glossy keycaps. It persists through the change of angle towards 68.90 s. A neutral study of frame 86 preserved the effect. A half-kilometre bridge over ten separate exchange cassettes needs some indication of how it transfers load into the dark gallery below.

Keep the outer cover continuous. Confine the tight reflection to the rolled lip and bring the bearing returns into relief by their own shadows. The [candidate upper cowl](../../src/bay.inl) gives the forward face a shallow slope, a tighter bend over the back, a darker ceramic face and recessed edges. **See the [B52 stills](#b52-still-review) below.** Check the same upward sweep for a moving edge highlight and a readable dark return. A global exposure cut would also erase the gallery interior.

### 3 • P1 and 01, The first receipt and Sun on an empty floor

At 1.40 and 6.90 s the frost and longitudinal cage establish a 2.4 km cargo core well. The alternating pale and dark collar blocks look like solid cubes. Their broad faces have little bearing detail for fittings roughly 89 × 43 × 43 m in size. In the reverse view at 26.10 and 31.80 s, long saturated amber bars on the empty jaws dominate the load surfaces. On the inspected dock mesh, 119 drawing units along the axis span about **732 m**, using the fitted scale of 6.155 m per unit. Lighting the entire strip takes away one of the few cues to the size of an individual lock.

In [the cargo and dock models](../../src/fleet.hpp), taper the clamp shoes into their seats and leave a narrow visible bearing slot. Give the long edge a reflective registration mark with small active indicators at the locking points. Keep the towing eye, frost and uninterrupted spans. Test both angles with the same material change. This also preserves the recurring amber destination in 03.

## What to keep

The [new P3 clast](Fragment.md) reads as a broken slab, about 79 m across. At 17.0, 20.1 and 23.4 s its broad planes and shadowed faults distinguish it from the 4.7 km visitor. In 02 at 38.5 s the convoy and station remain separated. The reverse in 03 at 44.3 and 48.4 s keeps the empty guides legible. In 04 at 55.1 s the differently lit district silhouettes survive the print.

The [ISS docking and station photographs](../../research/Credits.md) help judge shadow under a loaded joint and the small area occupied by bright fittings. The Bennu views help distinguish broad facets from contact darkness. Cassini's backlit rings were photographed under different conditions. Their brightness cannot set our camera gain. Use the [illumination measurements](Photometry.md) to evaluate the changing ring and planet fill. The neutral comparisons above test whether shapes and highlights persist through printing. They do not measure absolute radiance from the encoded film.

## Contact and ejecta audit

The [mesh probe](firstreel/graze.cpp) measures two rigid bodies on the prescribed track. Zero is 11.147 s on screen. Relative speed is 12.43 km/s. The early track used a tangent offset of 8.831 km and a time shift of 130 ms. The new track uses 10.110 km and 35 ms. Changing that passage to a graze allowed the main body to keep its silhouette as it left.

| Track and visitor mesh | First negative gap | Last negative gap | Samples with overlap | Deepest radial overlap |
| --- | ---: | ---: | ---: | ---: |
| Early, tier 2 | −210 ms | +515 ms | 146 of 191 | 1,363 m at +210 ms |
| Revised, tier 2 | −15 ms | +120 ms | 20 of 191 | 39.3 m at +65 ms |
| Revised, tier 1 | −35 ms | +130 ms | 23 of 191 | 51.4 m at +100 ms |

The probe samples every 5 ms from −350 to +600 ms. It transforms each visitor vertex into the moon's frame, rejecting vertices outside a bounding sphere. An outward ray from the original fitted centre then measures the distance to the first moon triangle in that direction. Negative radial gaps indicate overlap. There are gaps between the first and last negative samples. This method can miss an edge crossing or contact between samples. The numbers describe overlap of undeformed meshes. They cannot predict crater depth, surface failure or recoil.

The moon stays at tier 2. At impact, [the renderer](../../src/production.inl) estimates the visitor's size at 168 pixels in a 1,920-wide picture, above the 145-pixel threshold for tier 2. The 1,060-wide proof gives 93 pixels and selects tier 1. The first sampled overlap in that proof comes 20 ms earlier, almost half a frame. Judge the contact timing at the full camera resolution.

The early emission point lay 307 m inside the moon. To check the revised sources, I took each plume’s moving base 5 and 10 ms after release and extrapolated the constant velocity back to launch. The first sits 2.9 m above the local surface at zero. The second sits 5.0 m above it at +70 ms. Both times fall within sampled overlaps. The renderer offsets the lamp that illuminates nearby faces from these gas emission sites.

For a cohesionless uniform sphere at the assumed density 900 kg/m³, balancing equatorial centrifugal acceleration against surface gravity gives a critical period of √(3π/Gρ), about 3.48 hours. The early visitor rotated once in 51 seconds and the moon once in 24 minutes. Sustaining either spin would require material strength. The revised periods are 4.59 and 8.31 hours respectively. Real surface slopes, internal friction and cohesion could shift both limits.

### How large are the fragments?

The initial fan assigned each rock a uniform linear multiplier between 0.169 and 5.1. Volume scales with the cube of that multiplier. Applying its expected cube to the 418 shard and 209 hail meshes at the coarse level gives 7.210 km³ of material, compared with the fitted visitor's 32.211 km³. That much debris alongside two intact bodies was hard to defend.

The revised fan uses `0.044 + 0.559 u⁶` for uniform `u` from 0 to 1. The two blast calls scale their solids by 0.095 and both chip sprays by 0.115. The probe reads the scene before camera culling. It measures all 434 short-spray solids and 627 fan rocks twice, treating every mesh at one detail level at a time.

| Mesh detail | Total volume | Largest spray fragment | Largest fan fragment | Translational energy |
| --- | ---: | ---: | ---: | ---: |
| Coarse, tier 0 | 3,083,691 m³ | 19.9 m | 85.9 m | 13.77 PJ |
| Fine, tier 2 | 2,986,608 m³ | 19.9 m | 85.9 m | 13.33 PJ |

The total is about 0.009–0.010% of the visitor volume. Volume uses signed tetrahedra with an absolute value per mesh. Fragment length is the longest fitted box dimension. Translation uses positions one second apart at +1 and +2 s in the moon's rest frame, with the same assumed density as above. Neither row represents the renderer's exact mixture of detail levels. The tally excludes unresolved dust, vapour, thermal and rotational energy. It cannot close a full collision budget or establish which rocks return. The [orbit calculation](return_arc.py) and [fragment survey](fragments.py) address separate questions.

### Reproduce the measurement

From the project root, install the [C++ prerequisites](../../BUILD.md) and run the following in Bash. This builds the mesh cache if needed. The test reads the current P2 poses, emitter positions and solids directly from the scene. Its early comparison path is preserved in the probe. It requires no image maps or film renders.

```sh
source environment.sh
make prep
make workshop/meshes/complete
g++ -std=c++20 -O2 -march=native -fopenmp -Iworkshop/tools/usr/include \
  design/review/firstreel/graze.cpp -l:libembree4.so.4 -o workshop/bin/graze
workshop/bin/graze
```

The test checks for a short, shallow overlap at both visitor detail levels, two exposed origins within 12 m of the surface, a largest clast under 90 m and less than 0.1% of the visitor's volume represented as visible ejecta. Those limits are production checks for this shot. More destructive encounters call for different limits.

## B52 still review

**Keep the revised contact and the six flush covers.** This check used neutral stills at native size with enlarged crops. Motion and compression remain open.

**P2.** The gap is dark at frame 74. The white core in 77 touches both silhouettes. By 82 the warm reflection on the visitor and the plume above the ridge explain the split. In 88 and 95 a narrow spray follows the visitor down and right. At 183 the last flecks are barely visible. Check that fade into P3 on the release encode. The thin outer edge of the rings looks dotted at this resolution. Check for shimmer before adjusting its sampling.

**05.** At frame 86 the brightest part of each of the three rightmost covers moved from the face to the lip. Peak grey levels fell from 219, 246 and 250 to 154, 154 and 152. These are 8-bit display values, taking the highest nine-pixel horizontal median through each centre in the 1,056- and 1,104-wide proofs. The narrow bend and dark joints carry the scale. The next surface to fix is the large pale vent housing immediately forward, conspicuously rounded in 48, 112 and 168. Lower its crown and set the grille into a shadowed recess. Keep the surrounding coating smooth.

**Launch continuity.** At 15/84 the joints land on the bay dividers and the shaded exchange banks remain visible. At 16/56 check the bright drone rim for crawling pixels. At 17/13 the dark covers leave the launch paths easy to follow. Keep their separation on the wide cut.
