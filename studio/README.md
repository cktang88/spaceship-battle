# TARE · Field atlas

Open [Atlas.html](Atlas.html) in a current desktop or mobile browser. Save the HTML file itself if a mail or archive preview strips scripting. The 32.81 MB file includes geometry, code, fonts, route data and credits. Large exterior meshes inflate only when requested. Selecting a different hull or switching back to the light mesh releases the previous high-resolution geometry. It makes no network requests. WebGL 2 gives the shaded view. If WebGL is unavailable, an embedded software rasterizer still supports orbit, picking and playback.

If an administered browser disallows local files, serve this folder on the same machine with `python3 -m http.server 8765 --bind 127.0.0.1 --directory studio` from the project root. Open `http://127.0.0.1:8765/Atlas.html` and stop the server with Ctrl+C when done.

## Exploring the atlas

- **Fleet** opens on Sounding. Choose a hull, then drag to rotate. Shift-drag or right-drag pans. A wheel zooms at its pointer. On touchscreens, two fingers pan and zoom. Double-click resets the camera. The rotating icon turns the hull. Play animates moving mechanisms at a nominal 2× on the seven articulated models. Use Fine detail to switch a large hull to the full film mesh. The four smaller classes already show their highest detail. On **Gannet**, choose **Stern** to inspect all three drive bells and **Ventral** to see the guide rails. The callouts follow the viewing angle. From the default oblique angle the nose optic label opens the passive optics bay. The download arrow saves the selected exterior at the active detail level. The [full GLBs](../design/models) are also available separately.
- **Cutaway** opens from a hull leader or the mode bar. Choose one of 321 service allocations on eleven bodies. Separate exaggerates offsets. Isolate brings one mechanism into view with its mounting and service fittings. The 36 system types include class-specific variants. Similar equipment can share a normalized drawing at different sizes. The boxes and fittings are schematic, and the general arrangement tracks equipment by function. Neither the convex envelope nor the machinery drawing certifies cavity clearance, access or packing. Sounding’s bay 25 manages two external banks of eight Pharos.
- **Launch** appears on Sounding and Assize. Select a stream by its line or dropdown and scrub the battle clock. Sounding switches between Gannets and lighters. Assize can inspect each of four parent ships. The 6,400 Gannet and 8,192 Vane markers follow the constrained paths in the instantaneous parent frame. A lane ends when the craft clears that path. The sixteen Pharos use sampled moving poses relative to Sounding. Sliding doors and field effects belong to the film. The controls use battle time, excluding the prologue.
- **Compare** places both exteriors at one orthographic scale. Largest span compares each class’s largest axis. Length always follows the ship’s X axis. A small drone beside the Weighhouse can be below a pixel at a normal zoom.
- **Engineering** covers 2026 and every decade from 2030 through 2300. Select a system to chart its allocation. Select Log to make the early years readable. The reference line ends with Sounding. The 2300 trend includes the two embarked loads. Fleet lists service mass and payload separately. Use Model notes to vary heat load and temperature or export the records.
- **Settlement** places 357 systems using 2300 positions. Drag to rotate the volume. Search by name or HYG identifier. Hollow points are projects awaiting commissioning. Select a port to trace its founding route. The port record links to parent and child ports. Political colors always reflect the modeled 2300 alignment. The final census is before the battle. Choose Compare runs to see five deterministic controls. The indicator at upper right names the incident date, independent of the scenario slider.

Select the information icon for the incident, attribution and shortcuts. Sounding’s technical record includes the ballast test. It shows 36 exact mass combinations and the extra continuity and occupancy constraints that exclude them.

## What the lighting shows

The twelve principal meshes total 3,624,258 triangles at full resolution. The interactive selection totals 601,754. The same angle-weighted corner normals used in the film preserve smooth pipe bends and sharp plate boundaries. The Gannet starts at full detail with 36,642 triangles, including its rolled drive lips, cooling tiles and pipe saddles. Both display paths interpolate these normals and use the port’s sun direction in the ship frame. A cool fill helps reveal equipment on the shadowed side. As the camera moves below the keel this inspection light reaches farther under the ship. The sun direction stays fixed.

WebGL projects the original hull markings and a 1,024-pixel copy of the film’s plate pattern, including surface slopes, roughness and service lamps. The software path and standalone GLBs use the base materials and omit those projected details. The optical glass uses the same dark reflective finish as the film. The lighting approximates the shot environment without the ray-traced reflections, lens phenomena or color grade.

## Keyboard

Use 1, 2 or 3 to select a section. Left and right step through entries. Up and down step through dates. Focus a view to use arrow keys for camera rotation. Plus and minus zoom. R resets. A toggles callouts where available. Space starts or stops rotation, departures or the calendar. Escape closes a panel or mobile index. Standard input and button keys take precedence.

## Rebuild and audit

Use the project root, the film toolchain and Node.js with npm. Regenerate film meshes, ledgers and the surface maps before updating the atlas. The map inputs are `workshop/maps/plating1.f` and `workshop/maps/marks.b`, produced by `python3 src/plates.py details`. The extractor uses the same C++ headers, GLM and Embree 4 as the film. Python needs NumPy, SciPy and Pillow. Browser tests also use Playwright with Chromium.

```sh
source environment.sh
npm ci --prefix studio
python3 studio/build.py --full
python3 studio/check.py
node studio/validate.mjs
node studio/verify-rooms.mjs
python3 studio/test.py --both
```

A plain `python3 studio/build.py` refreshes the interactive meshes and data without writing the full GLBs. `--ui` reuses the local data cache for style or script edits. The cache lives under `studio/node_modules`. After a geometry or material change, run `--full` to update both levels. Rebuild without `--ui` after a ledger, trajectory or surface map change. The preview script can save local contact images without a running server.

`check.py` compares geometry, per-corner normals, material and tint assignment, pivots and sampled rotation errors against the film binaries. It also checks the packaged ledgers and launch data. `validate.mjs` runs the Khronos glTF validator and checks that the browser unpacker reproduces all twelve full-detail GLBs byte for byte. Reversible integer differences and byte reordering improve compression without changing floating-point data. `verify-rooms.mjs` checks that the assembled and isolated drawings are finite, fit inside their local allocation boxes and gain detail under isolation. The browser suite opens the exact packaged HTML in an offline document, checks both render paths, downloads, navigation, state changes and responsive layouts. Add `--file` on computers that permit file navigation. Use `--quick` to sample the controls. For a short inspection of three hulls, the label placement and a full-resolution download, run `python3 studio/test.py --both --lighting`. For the Gannet’s stern, underside, phone layout and full-detail download, use `python3 studio/test.py --gannet`. To inspect selected states, try `python3 studio/preview.py --output /tmp/atlas-preview home do=fine mode=cut do=isolate mode=compare,other=gate page=lineage page=stars`.

## Data and rights

Technology, migration, grades, political alignment and the battle are speculative. [HYG 4.2](https://www.astronexus.com/hyg) is by David Nash, Astronexus, under [CC BY-SA 4.0](https://creativecommons.org/licenses/by-sa/4.0/). The selected and regrouped star tables, unit conversions and epoch adjustments share that license. The route export includes attribution. The background pinpoints are drawn procedurally. See [research credits](../research/Credits.md) and the [bundled dependency notices](Third-party.txt).
