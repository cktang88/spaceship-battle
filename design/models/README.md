# TARE · Full-detail 3D models

The twelve GLBs are independent glTF 2.0 scenes exported directly from the film renderer’s highest-detail meshes. They contain 3,943,371 triangles in 34 parts, including 22 animated pivots. See [Manifest.csv](Manifest.csv) for per-file counts. The [field atlas](../../studio/Atlas.html) opens eight large objects at reduced detail. Selecting **Fine detail** restores the corresponding GLB byte for byte. The other four classes start at full detail.

| File | Subject | Motion |
|---|---|---|
| [sound.glb](sound.glb) | Sounding · escort carrier | Six traversing projectors |
| [tender.glb](tender.glb) | Weir · screen cruiser | One traversing projector |
| [picket.glb](picket.glb) | Shoal · picket | Two rotating scanners |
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

[The Gannet](needle.glb) has 115,164 triangles at full resolution in both the atlas and the standalone file. Of these, 48,130 have smoothly varying normals. Four optical panes make up eight triangles. In Fleet choose **Gannet → Stern** to inspect the two recessed drive slots. Each slot is 6.25 m wide and 1.74 m high. **Slot** takes the camera in close to the thin refractory returns. **Ventral** exposes the optical keel and the contact surfaces of the paired thermal vanes. **Hinge** looks down at the top attachment. The vanes are held in one position in this export. See the [source fittings](../../src/gannet.inl) and [opening measurements](../engineering/drive/mounts.csv) for details.

## Aft equipment

**Sounding** has six moving heads. The two aft [directors](../../src/director.inl) have split protective shells with separate long and short lips, buried optics and a fixed azimuth scale. Select **Sounding → Director** in the atlas to load the detailed model and centre the view on the upper head. Play turns the housing above the fixed bearing.

On **Weir** and **Shoal**, the drive area measures the effective aperture of a fictional field. Only a narrow line across the central throat emits visible light. [The renderer](../../src/shading.inl) leaves the other two apertures dark. Both GLBs reproduce the line at 0.12 throttle with one embedded 512 × 512 emissive texture per file and clamped texture coordinates. The texture covers the drive disk and neighbouring alignment strips, including the dark outer apertures. The atlas evaluates the same profile with a filter matched to the projected pixel width.

## Import

Use a glTF 2.0 importer with vertex color support. Units are metres, +X points toward the bow, +Y is up and Z spans the beam. A viewer may need a larger camera far plane. The exchange anchor is 33.5 km across. Add lights and a dark environment when importing into an empty scene.

The root holds the registered class and rig. Fixed and moving parts are separate nodes. Moving nodes have local pivots. The optional 360-second clip samples the nominal mechanism clock. Wheels rotate continuously and projector bearings traverse sinusoidally. The starting pose can be partway through a traverse. Mechanism travel can extend beyond the reference envelope. Ship movement, cinematic time offsets, camera paths, particle effects, temporary fields, slat shutters, tow eye and damaged versions belong to the film.

The production [normal map](../../src/normals.hpp) weights adjacent face normals by corner angle across bends of up to 35°. The exporter samples that map before grouping by tint and material. It supplies corner normals for 1,983,572 triangles, preserving discontinuities by splitting vertices where needed. Importers should leave these normals intact and generate flat face normals for the other primitives.

Surfaces use two-sided metallic-roughness materials and normalized vertex tint. A total of 52,060 faces on ten models carry the dark reflective optical glass finish. The source shades it as a coated surface with roughness 0.11 and metallic factor 0. There is no modeled light transmission through these panels. The export takes a fixed inspection state and uses `KHR_materials_emissive_strength` above unit radiance. The original source coefficients and active state are recorded separately in material extras. The [exporter](../../studio/models.py) documents the assumed thermal states. There are no external texture dependencies. WebGL adds surface variations anchored to the object and the ship’s registration where applicable. Only the fixed station structures receive the plate texture. The replaceable liner around Sounding’s master drive uses a separate radial pattern in WebGL. The standalone GLB carries the geometry, its base materials and the inspection emission. On Sounding the export uses a 0.12 working load and the atlas shows a 0.004 coasting load. To approximate the port sequence in a separate viewer, light the hull from the normalized vector (−0.38, 0.90, −0.18) and use a restrained blue fill.

The departures view of the atlas adds lighters and projected drone markers separately. Their masses are already present in the parent carrier’s loaded mass. The permanent anchor omits moving closure panels and the projected intake. Service diagrams and the control records are in the atlas.

To regenerate and compare the models against the film geometry, follow the [studio build notes](../../studio/README.md).
