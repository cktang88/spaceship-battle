# Camera blocking for TARE

Open **[Blocking.html](Blocking.html)** in a desktop or mobile browser with JavaScript enabled. The file carries the shot cameras, spacecraft, flight paths, contacts, light data, thumbnails, fonts and Three.js. A software depth buffer lets it run offline without WebGL or a server.

[![Shot 22 in Orbit, with the two branches, camera frustum and passenger gate](Field.jpg)](Blocking.html#22)

## Start on the flank

Shot **[22 · Hundreds of little wars](Blocking.html#22)** opens on the high decoy and the low attack. In **All drone paths**, choose **Low strike**. Press D to follow a machine and I to loop the shot. Compare Orbit and Top to see why the interceptors miss that approach. Choose **High decoy** or **Interceptors** for the other side. Press B to remove fire and impacts and L to see the same instant through the shot camera. Shift and Right cuts to the socket at the receiving end.

The counter covers active paths in the staged shot, including contacts outside the picture. The two release streams and the closer passes have their own numbering. A shot can show a launch stream, a crossing and an insert for the same force. Adding these together would overstate fleet strength.

[Cues.csv](Cues.csv) gives the zero-based screen frame, local frame and station clock for the cue in every picture shot. It breaks down the path count by formation and lists active contacts at the same instant. It includes the weaker flashes and the off-camera events in the blocking data. Each count describes one frame. The **Gas** and **Flashes** columns count preview samples. In the film, a single impact can throw a fan of separate jets.

At screen frame **4,405** the clock reads **T+159.5625 s**. The two release streams still account for 4,672 Gannets and 6,310 Vanes. Another 702 paths on each side cross in the foreground. The low strike and high decoy each have 395 paths, while 149 interceptors take the high route. These seven groups give the 13,325 paths shown in the opening view. There are ten beams and 31 pulses in flight at that instant.

| Shot | What to inspect |
| --- | --- |
| [16 · Eject](Blocking.html#16) | Follow Gannet 1837 away from the lip. The station clock advances at 64 frames per physical second. |
| [18 · Outrider](Blocking.html#18) | Choose Lens to watch the 38 m wedge roll through 76°. The aft lip shades its two transverse drive slots. |
| [19 · Descending clocks](Blocking.html#19) | Isolate the 366-machine Vane column to follow the turn down the ranks. |
| [21 · A river diverted](Blocking.html#21) | Compare the two crossings at the wave. Select an individual contact to see where its path ends. |
| [23 · Blind side](Blocking.html#23) | Compare the 93 incoming paths with the eight close strike craft. |
| [41 · One remaining field](Blocking.html#41) | Follow one of the 516 machines lifting the injury clear of Sounding’s bow. |
| [46 · Sirius](Blocking.html#46:132) | All three districts clear the gate. The cue is the first frame centre after T+337.5 s. |
| [47 · The witness](Blocking.html#47) | Follow Pharos 16 through the last pan. Its two amber repeaters keep the clock they had at launch. |

[![Shot 18 in Lens, with both drive slots beneath the wing and the ring plane behind](Outrider.jpg)](Blocking.html#18)

### Reading the wider action

* **[18 · Outrider, frame 138](Blocking.html#18:138)** places two escorts behind the 38 m wedge. The large hull entering from the left is Weir 12. Its three drives are outside the picture. Look under the trailing edge for a smaller silver ship, Shoal 123. It carries the three visible aft points. The viewer uses a straight projection here. The orange wave bends the line of sight in the film.
* **34 · The blocked lane** places the default intake below the passenger gate. Compare the axes of both openings and the paths of the three districts. Shot 29 shows the earlier move away from Assize.
* **39 · The dry tag** looks directly into Sounding’s engine bank. Select Lens and Lit. Step back from C to see four separate main ignitions before the centre bell comes on. Use the preview to inspect their order and position. The film grades the drive brightness separately. K toggles the same shot in fleet colours.
* **40 · Downward** holds the carrier and the passenger route in one view. Follow the keel into shot 42. C goes to registration. Shot 43 follows the five fracture groups after the scale accepts the connected frame.

Choose Shots to find a ship, event, chapter or slate. Selecting a thumbnail seeks to that shot’s study frame. The upper slider scrubs one shot. The lower strip covers the complete 384 seconds. Press Home to start with the withdrawal. A local bookmark such as `Blocking.html#40`, `Blocking.html#P3:72` or `Blocking.html#16:0` starts on a named cue or a zero-based frame within a shot.

| Action | Controls |
| --- | --- |
| Watch or pause | Space |
| Move one frame | Left or Right |
| Previous or next shot | Shift and Left or Right |
| Orbit, top or lens | O, T or L |
| Toggle staged light and fleet colours in the lens | K |
| Show or hide fire and impacts | B |
| Orbit and pan | Drag to rotate, Shift-drag to pan, two fingers to move |
| Zoom | Wheel, pinch, + or − |
| Follow or release a contact | Select its label or centre mark. D follows the subject or a member of the isolated formation. |
| Show the field or reset | F or R |
| Jump to the cue or loop one shot | C or I |
| Shot index or guide | G or ? |

## Reading the model

The picture has 9,216 frames at 24 fps. P1, P2 and P3 occupy 24 seconds before the reserve inspection. The main action lasts six minutes. Shot 16 uses a 64 fps physical clock. The final eight seconds of title and black have no scene move. The two clocks measure presentation time and the time passed to the director. Dates replace the second clock in the prologue. The viewer keeps real time during playback and can skip displayed frames on slower devices. Step or scrub to examine a particular frame.

All physical coordinates are in kilometres. The approach runs in +X, with +Y normal to the port’s local reference plane. The grid moves to a local reference height for close hardware shots. Top looks down from +Y with −Z at the top. P2 uses a frame centred on the shepherd. Shot 46 changes to the receiver at Sirius. The stationary crosses mark landmarks even if the current shot omits their geometry. Field fits the camera track and landmarks. The close view restricts the depth around the subject.

The camera records position, orientation, horizontal field of view, bank relative to the shot’s up vector, exposure and staging time at every frame centre. The accompanying 2.39∶1 viewfinder projects the reduced 3D geometry through that camera. The drawn frustum stops at an illustrative distance listed in `cues.psv`. The lens number is a 36 mm wide gate equivalent. The move length adds successive frame-centre distances. A mint trace marks the full shot path, with ticks every 24 frames.

Select **Follow subject** from Layers or press D. Within an isolated formation, D picks the machine nearest the centre of the frame. The panel shows lens range, speed in local time and drift per second of screen time. Left and right use a percentage of the frame width. Up and down use a percentage of its height. The diamond follows the projected centre through occlusion. Its arrow indicates direction. Measurements compare nearby frames, so a rotating camera can make a stationary target drift. Press D again to release. A cut clears both the selection and the formation filter.

## Reconstructing a shot

The packer calls the production director at every frame centre. Its temporary copy of the stage code records calls to `smallcraft`, `seam` and `flash` and forwards their arguments once. This catches craft before the shot camera’s visibility test. The packer also records the cast, fields, shield repairs and gas. It never calls the film’s final scene assembly or traces an image.

The ships retain their production hull pivots. Close drone and fracture poses use the native frame rate. Most other bodies use 8 Hz, with distant screens at 1 or 4 Hz. A track always includes its first and last frame. Gaps start separate tracks. Positions interpolate linearly and rotations use spherical quaternion interpolation. The reduced hulls include 22 moving projectors, rings and rotor assemblies. The Gannet keeps all 5,024 triangles of its medium mesh in the closest view. All 144 interlock plates follow the gate’s opening law from T+318.26 to T+323.09. Each cassette sits 2.70 km ahead of the rim along −X.

Use the reduced geometry for framing and movement. The middle-distance models of Assize, Writ and Harrow have intersecting wheel surfaces in m34. The [geometry review](../design/review/Qualification.md#where-the-model-stops) gives the clearances for the full-detail assemblies and documents the simplified wheels.

Each massed flight uses short arcs through one to four measured frame centres. The packer checks every intervening centre against the original position. It splits an arc if its error exceeds 1.8 m anywhere. For points inside the lens the limit tightens to 0.14 picture pixels at the subject’s depth, with a 2.8 cm floor. This check measures three-dimensional centre displacement. The marks can be larger than their hulls on screen to keep the motion legible.

The map shows a short velocity trace for each moving point. Selecting one draws its path for the continuous interval in which the director stages it. A hit or withdrawal can terminate that interval. The two longer curves in Crossfire show the planned centres of the decoy and strike branches across cuts. The carrier and district guides use the cubic turn and convoy timing of the closing manoeuvre.

**Paths & links** shows the tow connections, arrival seam, steering line, paired projectors, donor transfer, return splice and final shield. **Fire & impacts** shows the moving fronts of weapon pulses, sustained beams, contact flashes and repair loops. The viewer clips each line in three dimensions and tests its depth against the hulls. These lines use the director’s endpoints and event times. The film adds multiple strands and fine particles.

**Lit** uses the shot’s star direction, light colour, exposure and planetary direction at every frame. The star angle below the expanded lens measures its separation from the optical axis. Zero means looking into the light. Five patches model the glow from Edda and its rings. The July encounter uses its own set of five. The far receiver has no Edda fill. Cloud bands and rings come from reduced samples of the original procedural maps. Background stars are illustrative.

The preview shades each triangle once with the film’s base coatings, heat table, drive states and up to six nearby sources sampled at 8 Hz. It measures 88 nozzle mouths on ten hull classes, including the wedge’s two rectangular slots. Shadow lift preserves dark silhouettes. **Fleet** colours the same geometry by affiliation. The film adds traced shadows, surface textures, reflected light, fine debris and optical distortion. Shields, gravity wells and flight centres remain diagrams in both modes. The amber repeater marks show both positions of a pair even when the lighter’s hull obscures one.

## Regenerating the file

Run these commands from the TARE project root with the production environment and the existing dependencies in `studio/node_modules`.

```sh
source environment.sh
nice -n 14 python3 -B blocking/pack.py --ui --plates
```

This refreshes the 50 picture thumbnails from the existing `workshop/survey30/NN-FFFF.ppm` studies. It falls back to matching frames in `workshop/selects` or `workshop/studies`. The index opens the same local frame used for the thumbnail. These are earlier survey images. The live model uses the current production meshes. The final hold has a black tile. For code or cue edits alone use `--ui`. This takes its stage data from `.work/data.json` or the existing HTML.

A fresh capture requires the film’s C++ build dependencies, generated hull files, production source and Python packages. The command below calls the director without tracing rays and keeps the existing index stills. Its temporary files stay inside `blocking/.work`. If the production sky maps are missing, a fresh capture omits Edda’s disk and rings. The shipped HTML contains both and needs no external files.

```sh
source environment.sh
export TARE_MESH_DIR=workshop/m34/workshop/meshes
nice -n 14 python3 -B blocking/pack.py
```

The path above selects the m34 mesh cache used for this edition. If the generated hulls already occupy `workshop/meshes`, omit that line. The capture writes every local shot frame in edit order, including the three opening slates 49 to 51. Use `--capture` to stop after evaluation, `--cache` to compress an existing capture or `--data` to stop before packaging. The build-time source hashes stay with the cache.

For a compression change affecting only known shots, `--cache --shots 13,26` repacks those takes from the same frozen stage. It checks the edit, capture code, hull hashes and the chosen shots’ camera bytes against the existing HTML. The original source hashes stay with the archive. Include every affected take. Use a full capture for changes to the production, global lighting or mesh extraction.

## Checks

The [verification record](Checks.txt) includes the standalone file’s SHA-256 digest, motion and geometry checks, camera comparisons and the offline browser smoke test. The browser here blocks direct file navigation. Playwright copied the complete HTML into a blank offline page for that test.

The embedded camera records match the 9,216 frame-centre records in the m34 capture byte for byte. The clip archive contains 9,021 object tracks and 10,459,202 smallcraft positions on 230,531 arcs. The verifier compared 1,511 detailed hull paths with their flight intervals and identified 6,782 additional poses before release. The largest recorded centre displacement from compression is 1.79998 m across the full field. The event record includes 70,960 samples, of which 17,336 are travelling impulses and 5,984 are beams. Repeated samples of a sustained beam describe the same shot.

```sh
source environment.sh
export TARE_MESH_DIR=workshop/m34/workshop/meshes
nice -n 14 python3 -B blocking/verify.py
nice -n 14 python3 -B blocking/test_ui.py --verify --battle desk 390x844
```

The first check reads the standalone HTML. It verifies the edit, clocks, optical axes, light states, mesh indices, moving parts, close subjects, flight intervals, event types and formation sizes. It compares the cameras with the earlier 8 Hz layout, reports revised shots separately and checks the hashes of any matching production source and hull caches on disk. Add `--strict` to require all source and hull checks and `--capture` to compare the embedded cameras byte for byte against `.work`.

Use `--report` to regenerate the cue table. Where the four-pass survey is available, the verifier estimates the pose of the logged shutter sample from adjacent frame centres. The survey CSV uses the nominal centre for its time label. Its pose comes from the third of four exposures, 0.06 frames later. The geometry check evaluates that instant directly.

This edition preserves the m34 staging capture. A local source check against the later print files reports changed hashes. Three visible differences are worth knowing about.

* The print’s drive lighting changes touched `production.inl`, `blocking.inl`, `direction.inl` and `shading.inl`. The viewer applies the five load and startup envelopes from `ignition.inl` at display time and reduces the older stern flash, fill and plume levels.
* The impact pass in `effects.inl` and `blocking.inl` changed the duration and distribution of the secondary gas clouds. The viewer retains the earlier circular impact marks.
* Changes to `trace.hpp` added a ray tracing option and a separate fracture surface for the fragment in P3. The viewer uses a scaled copy of the parent rock at the fragment’s pose.

The clocks, lens tracks and source hashes in the archive retain the m34 values.

The JavaScript check compares the viewer’s interpolation with an independent Lagrange calculation at every recorded smallcraft frame. With the production mesh directory available, it also projects all three detail levels of the close subjects through the archived poses. It checks the ignition cues and the shutdown after registration.

Across the full capture the two interpolation methods agreed to within 0.001 mm. At shot 22’s cue the low group’s mean height is −0.647 km and the decoy’s is +16.909 km. The outermost vertices of the four close subjects stayed in frame at every sampled pose. The following dimensions are in pixels on a 1920 × 804 gate, with widths rounded to the nearest pixel and margins rounded down. These widths span the three models measured separately at each archived pose. The margin measures the nearest frame edge. Another ship can still pass in front.

| Subject | Frames | Width range | Smallest margin |
| --- | ---: | ---: | ---: |
| 16 · Gannet 1837 | 120 | 875–1,140 | 52 |
| 18 · Outrider | 144 | 1,098–1,134 | 56 |
| 20 · Leading Gannet | 120 | 258–378 | 21 |
| 47 · Pharos 16 | 216 | 639–833 | 112 |

```sh
source environment.sh
export TARE_MESH_DIR=workshop/m34/workshop/meshes
export GOMAXPROCS=1 UV_THREADPOOL_SIZE=1 NODE_PATH="$PWD/studio/node_modules"
mkdir -p blocking/.work
nice -n 14 studio/node_modules/.bin/esbuild blocking/check_flights.js --target=es2020 --platform=node --bundle --format=cjs --outfile=blocking/.work/check.cjs
nice -n 14 node --single-threaded --no-concurrent-recompilation blocking/.work/check.cjs
```

The Playwright check supplies the exact HTML contents to an offline Chromium page with WebGL disabled. It fails on external requests and script errors. It checks the cut, transport, contact readings, formation selector, shot search, shortcuts and responsive sizes. It compares image changes after switching the light, fire and flight controls at a fixed camera pose. Add `--sheet` for map and lens grids of all 51 cues. Use `--moves` for nine samples apiece of 03, 05 and 46, or `--battle` for the close flight, crossing, shield and witness frames. Review images stay in `.work`. Three.js, fflate, Inter and IBM Plex Mono licence texts are embedded under Guide.

### Production geometry check

For the rack, carrier and Sirius shots, `clearance.cpp` checks the director’s original casts against oriented bounds enclosing all three production mesh levels. It compares the moving camera with the part bounds and tests the non-debris ship pairs at every frame centre. The open gate uses a separate bore calculation. It projects the three complete district hulls at T+337.5 seconds and both adjacent frame centres. The check measures conservative lower bounds at these sampled times. It does not render.

The same program tests each close subject in 16, 18, 20 and 47. It projects every vertex from all three detail levels and checks the subject centre throughout the take. Add `--poses` to re-evaluate all 9,216 camera positions, orientations, fields of view, rolls, exposures and station times directly against the local capture. A separate pass at all 50 logged study instants found differences below 5.8 cm in camera position, 0.0000066 in unit direction and 0.000050° in field of view.

In this production check, the width at each frame encloses all three detail levels together. The camera stays at least 53.3 m from the envelope of Gannet 1837, 26.5 m from Outrider, 82.5 m from the leader at the merge and 192.9 m from Pharos 16. Nearby traffic can pass closer. At ejection, for example, Gannet 1813 approaches the lens to a conservative bound of 47.6 m.

The first comparison raised a 3 mm position warning on shot 47, frame 76. Nine frames of this take have differences between 3.30 and 4.27 mm when the C++ director is compiled separately. That range fits two floating-point steps in the recorded three-dimensional position. The verifier records the warnings and measures their effect by projecting the same full-detail vertices through the two cameras. The largest shift on Pharos 16 is under 0.027 pixels. Across all 9,216 frames, the maximum difference in unit direction was 0.000001164. The clock, field of view, roll and exposure agreed at every frame.

For shot 18, frame 138, the program projects the three drive lips of each passing escort at the 896 × 374 review size. Before optical deflection, Weir 12’s rightmost lip is 143.9 pixels off the left edge. Shoal 123’s lips project near x = 348 and y = 294. The phase front places the three returns at (366, 310), (368, 306) and (366, 315). This identifies the hull associated with those points. The test leaves brightness and occlusion to the film renderer.

| Shot | Frame centres checked | Minimum camera clearance | Minimum non-debris pair clearance |
| --- | ---: | ---: | ---: |
| 03 · Rack | 192 | 636 m | 372 m |
| 05 · Carrier | 216 | 849 m | 104 m |
| 46 · Sirius | 264 | 8,836 m | 1,819 m |

The figures are rounded down to whole metres. The receiver’s clear bore has a radius of at least 10,059 m. The closest cylinder retains at least 4,510 m of radial clearance. At T+337.5 and the two adjacent exposures, the outermost district vertex is at least 116.8 pixels from the edge of the 1920 × 804 picture. In the viewer, shot 46’s cue shows the first frame centre after that instant.

```sh
source environment.sh
mkdir -p blocking/.work
export TARE_MESH_DIR=workshop/m34/workshop/meshes
TMPDIR="$PWD/blocking/.work" nice -n 14 g++ -std=c++20 -O1 -march=native -ffast-math -fopenmp -Wno-volatile -Iworkshop/tools/usr/include blocking/clearance.cpp -o blocking/.work/clearance -l:libembree4.so.4
if test -f blocking/.work/48.bin
then
    nice -n 14 blocking/.work/clearance --poses
else
    nice -n 14 blocking/.work/clearance
fi
```

