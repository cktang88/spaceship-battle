# Camera blocking for TARE

Open **Blocking.html** in a desktop or mobile browser. The standalone file includes the film’s camera positions, selected spacecraft, shot thumbnails, fonts and Three.js. It works offline with JavaScript enabled. It uses a software depth buffer so WebGL is optional. No player installation or server is needed.

## Four useful moments

* **22 · Hundreds of little wars** opens on the false pilot and the lower flight. Switch between Orbit and Top to see their separation. Press C for the blind approach. Press Shift and Right to cut to the socket.
* **34 · The blocked lane** places the default intake below the passenger gate. Compare the axes of both openings and the paths of the three districts. Shot 29 shows the earlier move away from Assize.
* **39 · The dry tag** looks directly into Sounding’s engine bank. Select Lens and Lit. Step back from C to see four separate main ignitions before the centre bell comes on. K toggles the same shot in fleet colours.
* **40 · Downward** holds the carrier and the passenger route in one view. Follow the keel into shot 42. C goes to registration. Shot 43 follows the five fracture groups after the scale accepts the connected frame.

Choose Shots to find a ship, event, chapter or slate. Selecting a thumbnail seeks to that shot’s study frame. The upper slider scrubs one shot. The lower strip covers the complete 384 seconds. Press Home to start with the withdrawal. A local bookmark such as `Blocking.html#40`, `Blocking.html#P3:72` or `Blocking.html#16:0` starts on a named cue or a zero-based frame within a shot.

| Action | Controls |
| --- | --- |
| Watch or pause | Space |
| Move one frame | Left or Right |
| Previous or next shot | Shift and Left or Right |
| Orbit, top or lens | O, T or L |
| Toggle staged light and fleet colours in the lens | K |
| Orbit and pan | Drag to rotate, Shift-drag to pan, two fingers to move |
| Zoom | Wheel, pinch, + or − |
| Follow or release a contact | Select its label or centre mark, or D for the shot’s subject |
| Show the field or reset | F or R |
| Jump to the cue or loop one shot | C or I |
| Shot index or guide | G or ? |

## Reading the model

The picture has 9,216 frames at 24 fps. P1, P2 and P3 occupy 24 seconds before the reserve inspection. The main action lasts six minutes. Shot 16 uses a 64 fps physical clock. The final eight seconds of title and black have no scene move. The two clocks measure presentation time and the time passed to the director. Dates replace the second clock in the prologue. The viewer keeps real time during playback and can skip displayed frames on slower devices. Step or scrub to examine a particular frame.

All physical coordinates are in kilometres. The approach runs in +X, with +Y normal to the port’s local reference plane. The grid moves to a local reference height for close hardware shots. Top looks down from +Y with −Z at the top. P2 uses a frame centred on the shepherd. Shot 46 changes to the receiver at Sirius. The stationary crosses mark landmarks even if the current shot omits their geometry. Field fits the camera track and landmarks. The close view restricts the depth around the subject.

The camera records position, orientation, horizontal field of view, bank relative to the shot’s up vector, exposure and staging time at every frame centre. The accompanying 2.39∶1 viewfinder projects the reduced 3D geometry through that camera. The drawn frustum stops at an illustrative distance listed in `cues.psv`. The lens number is a 36 mm wide gate equivalent. The move length adds successive frame-centre distances. A mint trace marks the full shot path, with ticks every 24 frames.

Select **Follow subject** from Layers or press D. The contact panel shows lens range, speed in local time, and the projected centre’s drift per second of screen time. Left and right use a percentage of the frame width. Up and down use a percentage of its height. The diamond in the viewfinder follows the projected centre through occlusion. Its arrow indicates direction. Measurements compare nearby frames, so a rotating camera can make a stationary target drift. Press D again to release. Each cut clears the selection.

The ships use the production hull pivots and sampled movement. Close bodies and fracture poses are stored at 8 Hz. Distant screens are stored at 1 Hz and selected drone launches at 4 or 8 Hz, with the first and last observations preserved. Positions interpolate linearly and rotations follow quaternion interpolation. Appearance and disappearance can differ from the film by up to two frames. The reduced meshes include 22 moving projectors, rings and rotor assemblies. Their axes, pivot positions, speeds and body clocks come from the film. All 144 radial baffles follow the Weighhouse’s opening law from T+318.26 to T+323.09.

**Lit** uses the shot’s star direction, light colour, exposure and planetary direction at every frame. The star angle below the expanded lens measures its separation from the optical axis. Zero means looking into the light. Five patches of planetary and ring light model the glow from Edda on a hull. The early impact uses a single moving fill direction and the far receiver has no Edda fill. The cloud bands and rings come from reduced samples of the original procedural maps. The background stars are illustrative.

The preview shades each triangle once with the film’s base coatings, heat table, drive states and up to six nearby light sources sampled at 8 Hz. The 89 individual nozzle positions and radii are measured across ten ship classes. Shadow lift preserves dark silhouettes. The film adds traced shadows, surface textures, reflected light, finer weapon effects, debris and optical distortion. Shields, gravity wells and flight centres remain diagrams in both modes. **Fleet** colours the same geometry by affiliation, which helps separate ships during overlaps.

The massed launches use every 53rd Gannet and every 73rd Vane where available. Shot 21 adds selected deflected traces through the standing wave. These show full guide trajectories, including the portions past an individual impact. The flight curves across cuts follow the director’s Bézier guides for the decoy and strike branches. The carrier and civil guides use the same cubic and timed convoy law as the closing manoeuvre. Screen symbols aid visibility when small hulls approach pixel size. The number of symbols is never a fleet count.

Paths & links shows the tow connections, arrival seam, steering line, paired projectors, donor transfer, return splice, loaded Weir and last shield using their staged attachment points and timing. The lens also displays the connectors with depth tests. Each lighter’s paired lights repeat with the original offset and pulse envelope. Close orthographic views omit the distant station to keep nearby ships visible. Switch to Field to see the wider geography.

## Regenerating the file

Run these commands from the TARE project root with the production environment and the existing dependencies in `studio/node_modules`.

```sh
source environment.sh
nice -n 10 python3 -B blocking/pack.py --ui --plates
```

This refreshes shot thumbnails from `workshop/selects/NN-FFFF.jpg` and repackages the UI using the baked data in `.work/data.json` or the existing HTML. No stage evaluation or image rendering is needed. For code or cue edits alone use `--ui`. Missing stills fall back to the available study plates. The shot index marks the set as studies when any fallback is used.

A fresh capture requires the film’s C++ build dependencies, generated hull files, production source and Python packages. The command below calls the director without tracing rays and keeps the existing index stills. Its temporary files stay inside `blocking/.work`. If the production sky maps are missing, a fresh capture omits Edda’s disk and rings. The shipped HTML contains both and needs no external files.

```sh
source environment.sh
nice -n 10 python3 -B blocking/pack.py
```

To reuse the existing per-shot binary captures and redo only compression, add `--cache`. The optional `--data` flag stops before packaging. The capture writes every local shot frame in the source edit’s order, including the three earlier slates 49 to 51.

## Checks

```sh
source environment.sh
nice -n 10 python3 -B blocking/verify.py
nice -n 10 python3 -B blocking/test_ui.py --verify desk 390x844
```

The first check reads the standalone HTML, verifies camera timings, lighting and orientations, validates all mesh indices, moving parts and tracks, and compares the camera samples with the earlier 8 Hz layout. It reports later camera revisions separately and checks the hashes of any matching production source and hull caches on disk. The packer also enforces the removal of Shoal 40 in 02 and Weir 19 in 05 if an earlier capture is reused.

The browser check opens the file contents in one offline Chromium page through Playwright with WebGL disabled. It checks the cut, transport, contact readings, shot search, keyboard shortcuts and responsive sizes. It also compares images before and after switching lighting modes at a fixed camera pose. Add `--sheet` for separate map and lens grids of all 51 cues. Add `--moves` for nine lens samples each of shots 03, 05 and 46. Review images stay in `.work`. Three.js, fflate, Inter and IBM Plex Mono licence texts are embedded under Guide.

### Production geometry check

For the rack, carrier and Sirius shots, `clearance.cpp` checks the director’s original casts against oriented bounds enclosing all three production mesh levels. It compares the moving camera with the part bounds and tests the non-debris ship pairs at every frame centre. The open gate uses a separate bore calculation. It projects the three complete district hulls at T+337.5 seconds and both adjacent frame centres. The check measures conservative lower bounds at these sampled times. It does not render.

| Shot | Frame centres checked | Minimum camera clearance | Minimum non-debris pair clearance |
| --- | ---: | ---: | ---: |
| 03 · Rack | 192 | 636 m | 372 m |
| 05 · Carrier | 216 | 849 m | 104 m |
| 46 · Sirius | 264 | 8,836 m | 1,826 m |

The figures are rounded down to whole metres. The receiver’s clear bore has a radius of at least 10,059 m. The closest cylinder retains at least 4,514 m of radial clearance. At T+337.5 and the two adjacent exposures, the outermost district vertex is at least 117 pixels from the edge of the 1920 × 804 picture. In the viewer, shot 46’s cue shows the first frame centre after that instant.

```sh
source environment.sh
mkdir -p blocking/.work
TMPDIR="$PWD/blocking/.work" nice -n 10 g++ -std=c++20 -O1 -march=native -ffast-math -fopenmp -Wno-volatile -Iworkshop/tools/usr/include blocking/clearance.cpp -o blocking/.work/clearance -l:libembree4.so.4
nice -n 10 blocking/.work/clearance
```

