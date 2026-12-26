# TARE · Compact wheel repair

The original [M34 survey](../Qualification.md#where-the-model-stops) found the two simplified wheels intersecting on Assize, Writ and Harrow. The repair changes **only the three middle-distance models**. The close views, distant models, drive openings, joint centres and signed rotation speeds stay unchanged.

[Three replacement hashes](WheelProxies.csv) · [Repair tool](../../../src/wheels.cpp) · [Independent checks](wheels.py) · [Original mesh inventory](Meshes.csv)

## Where the overlap came from

The [simplified shoes](../../../src/fleet.hpp) are 47 modelling units long, centred 40 units apart. Their swept volumes overlap by seven units along the shaft. Independent scales along Y and Z also turn the wheels into ellipses in fitted space. Their edges pass through the fixed collector backs.

The repair cuts the same 16-sided bores as the [fine models](../../../src/custody.inl), expressed about each fitted pivot. Scaling the transverse coordinates makes each running surface round in metres. Shortening the rear portions of the shoes from 23.5 units to 8.8 leaves the forward light stations at their original axial positions. The closest approach between simplified wheels then spans 6.4 modelling units, including the light overhang.

| Hull | File | Triangles | Gap between wheels | Clearance to fixed faces |
|---|---|---:|---:|---:|
| Assize | `judge1.dat` | 59,202 | 39.987 m | ≥ 5.559 m |
| Writ | `writ1.dat` | 34,317 | 19.051 m | ≥ 2.648 m |
| Harrow | `thorn1.dat` | 34,269 | 4.976 m | ≥ 0.690 m |

The [verifier](wheels.py) reads the serialized meshes independently of the modelling code. For each wheel it finds the outermost vertex radius and the axial extent. The [clearance calculation](rotors.py) enlarges this entire cylinder, clips fixed triangles to the expanded axial slab and computes their distance from the shaft. This covers every phase of rotation. The lower bound to the hull includes a 1 mm deduction. Both columns are rounded down to whole millimetres. The checks also preserve the original wheel topology and materials, verify the original crossings, check the gap to the other moving parts and reject collapsed faces.

The revised middle tier contains 682,008 triangles. On Assize the moving hardware clears the full launch corridors by over 78 m at this tier and over 60 m at full detail. The [protected-channel test](../../engineering/corridors.cpp) found zero intrusions in 168 checks with 133,519 candidate faces. All 264 [drive openings](../../engineering/drive/mounts.csv) reproduced the original measurements.

## Build a separate cache

Use the [build prerequisites](../../../BUILD.md) and NumPy. From the project root, point `TARE_MESH_DIR` to the original mesh directory. A fresh checkout can build the original with `make workshop/meshes/complete` and use the default `workshop/meshes`. With an archived cache the following commands keep every input read-only.

```sh
source environment.sh
export TARE_MESH_DIR="$PWD/workshop/m34/workshop/meshes"
python3 -B design/review/flight/mesh.py --check
make wheels
make wheels-check
```

`make wheels` reads the original, writes the three replacements in a temporary directory, copies the other 81 files and checks the resulting geometry before publishing `workshop/wheels/meshes`. Set `WHEEL_DIR` on both make commands to choose a different destination. A repeat build accepts an identical cache. A different existing cache is left untouched. To use the repair, set `TARE_MESH_DIR` to the new directory for that render only. The original [replay](replay.sh) and `mesh.py --check` use the original cache.

`make wheels-check` verifies the published M34 input hash, the three [replacement hashes and measurements](WheelProxies.csv), and byte identity for the remaining 81 files. Compiler and processor differences can affect the exact hashes. To inspect geometry and print a fresh comparison from a different build, keep the original as `TARE_MESH_DIR` and run the following command.

```sh
python3 -B design/review/flight/wheels.py --measure --output workshop/wheels/meshes
```

## Cache identity

Keeping the [original generator](../../../src/model.cpp) in its own compilation preserves the 28 fine meshes byte for byte. A trial that changed only the middle tier inside the original generator perturbed five fine files under optimized floating-point code generation. The separate tool avoids that dependency.

The following SHA-256 digests cover the output of `export LC_ALL=C && sha256sum *.dat` in each mesh directory. Use `*2.dat` for the fine tier.

| Files | Digest |
|---|---|
| Original M34 | `0f021185ed62ef3d9130dbc4887bd91425135b762cc376211f67ffb211cc5327` |
| M34 with wheel repair | `1f8a2b83dc0d9fafbc96d1ee6da0ffdd00aa637e838cfc679e4332f48084aec1` |
| Fine tier in both caches | `d281466b83358b748c412081b3a67954d06c2500b20a54cf0abe9a2ccbcd09d3` |
