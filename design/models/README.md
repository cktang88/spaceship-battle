# TARE · Full-detail 3D models

The twelve GLBs are independent glTF 2.0 scenes exported directly from the film renderer’s highest-detail meshes. They contain 3,624,258 triangles in 32 parts, including 20 animated pivots. See [Manifest.csv](Manifest.csv) for per-file counts. The [field atlas](../../studio/Atlas.html) opens eight large objects at reduced detail. Selecting **Fine detail** restores the corresponding GLB byte for byte. The other four classes start at full detail.

| File | Subject | Motion |
|---|---|---|
| [sound.glb](sound.glb) | Sounding · escort carrier | Six traversing projectors |
| [tender.glb](tender.glb) | Weir · screen cruiser | One traversing projector |
| [picket.glb](picket.glb) | Shoal · picket | Fixed |
| [needle.glb](needle.glb) | Gannet · interceptor | Fixed |
| [pod.glb](pod.glb) | Pharos · return lighter | Fixed |
| [ark.glb](ark.glb) | Cradle · evacuation spindle | Three rotating sections |
| [judge.glb](judge.glb) | Assize · custody ship | Two rotating sections and two projectors |
| [writ.glb](writ.glb) | Writ · line frigate | Two rotating sections |
| [thorn.glb](thorn.glb) | Harrow · interdictor | Two rotating sections |
| [razor.glb](razor.glb) | Vane · pursuit drone | Fixed |
| [gate.glb](gate.glb) | The Weighhouse · exchange anchor | Two rotating sections |
| [dock.glb](dock.glb) | Ice cradle · reserve berth | Fixed |

## Inspecting the Gannet

[The Gannet](needle.glb) uses its full 36,642 triangles in both the atlas and the standalone file. In Fleet choose **Gannet → Stern** to inspect the rolled lips on the central and two outboard bells. **Ventral** exposes the underslung guide rails. The selected mesh has 13,247 smoothly shaded triangles and 128 faces with optical glass. See the [source fittings](../../src/gannet.inl) and [geometry review](../review/Geometry.md) for construction details.

## Import

Use a glTF 2.0 importer with vertex color support. Units are metres, +X points toward the bow, +Y is up and Z spans the beam. A viewer may need a larger camera far plane. The exchange anchor is 33.5 km across. Add lights and a dark environment when importing into an empty scene.

The root holds the registered class and rig. Fixed and moving parts are separate nodes. Moving nodes have local pivots. The optional 360-second clip samples the nominal mechanism clock. Wheels rotate continuously and projector bearings traverse sinusoidally. The starting pose can be partway through a traverse. Mechanism travel can extend beyond the reference envelope. Ship movement, cinematic time offsets, camera paths, particle effects, temporary fields, slat shutters, tow eye and damaged versions belong to the film.

The production [normal map](../../src/normals.hpp) weights adjacent face normals by corner angle across bends of up to 35°. The exporter samples that map before grouping by tint and material. It supplies corner normals for 549,964 triangles, preserving discontinuities by splitting vertices where needed. Importers should leave these normals intact and generate flat face normals for the other primitives.

Surfaces use two-sided metallic-roughness materials and normalized vertex tint. A total of 1,584 faces on seven models carry the dark reflective optical glass finish. The source shades it as a coated surface with roughness 0.11 and metallic factor 0.55. There is no modeled light transmission through these panels. The export compresses radiance for ordinary displays with `KHR_materials_emissive_strength` and retains the original three-channel emission in material extras. There are no external texture dependencies. The atlas projects the film’s plating and registration masks in WebGL. A standalone GLB carries the base material, geometry and lighting-independent emission. To approximate the port sequence in a separate viewer, light the hull from the normalized vector (−0.38, 0.90, −0.18) and use a restrained blue fill.

The departures view of the atlas adds lighters and projected drone markers separately. Their masses are already present in the parent carrier’s loaded mass. The permanent anchor omits moving closure panels and the projected intake. Service diagrams and the control records are in the atlas.

To regenerate and compare the models against the film geometry, follow the [studio build notes](../../studio/README.md).
