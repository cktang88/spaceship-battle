# Build TARE from source

Use these steps to recreate a frame, a model or a camera move on a clean checkout. The [interactive engineering bench](design/engineering/Bench.html), [orthographic drawings](design/plans/), [flight records](design/Timeline.csv) and [review exhibits](design/review/) ship with the source. Download the bench file and open it in a browser to use the controls.

The local distribution also includes generated HTML viewers and GLBs. In a Git checkout, links to those files start working after the [viewer build](#offline-viewers-and-models). Links into `research/data`, `research/plates` and `research/media` require the [research archive](#research-archive). The final film and original sound recordings are distributed separately.

## One neutral frame

Run commands in Bash from the repository root. The reference machine runs Debian 13 on x86-64 with GCC 14, GNU Make 4.4, Embree 4.3.3 and Python 3.12. Python 3.11 or newer supports the archive verifier. Grouped map outputs need GNU Make 4.3 or newer. The CPU renderer needs no GPU. Compiled executables use the current processor’s instruction set. Rebuild them on a different machine.

On Debian 13, install the build tools, runtime, headers, fonts and image utilities once. Use a virtual environment outside the checkout.

```sh
sudo apt-get install build-essential curl ca-certificates python3-venv \
  libembree4-4 libembree-dev libglm-dev nlohmann-json3-dev \
  fonts-dejavu-core fonts-dejavu-extra fonts-noto-core fonts-noto-mono \
  ffmpeg imagemagick
python3 -m venv ../tare-venv
source ../tare-venv/bin/activate
python -m pip install numpy scipy Pillow opencv-python-headless 'OpenEXR>=3.3'
source environment.sh
make ready
```

On subsequent shells, activate the environment and source `environment.sh` again. The reference Python packages for picture generation were NumPy 2.3.5, SciPy 1.17.0, Pillow 13.0.0, OpenCV headless 5.1.0.95 and OpenEXR 3.5.5. The font mask for ship names uses DejaVu Sans Condensed Bold from `fonts-dejavu-extra`.

`make ready` checks or retrieves four publisher files, about 231 MiB together. It compiles the renderer and model generator, writes the geometry and bakes approximately 1.1 GiB of maps. Allow several GiB of working space and memory. This step prepares assets without rendering a shot. Finish it before launching workers. Keep the mesh and map files unchanged while any worker reads them.

If the system has the Embree runtime and lacks development headers, `make prep` inside `make ready` can unpack three pinned Debian packages under `workshop/tools`. It checks SHA-256 before extraction. The [bootstrap](src/bootstrap.sh) does not install host packages. If Debian moves a package, use the matching development packages through the system package manager. The Embree runtime must be available to the dynamic linker either way.

Now render the middle frame of the carrier deck. The output stem uses the numeric shot ID and **zero-based frame within that shot**.

```sh
mkdir -p workshop/proof
workshop/bin/tare --shot 6 --w 960 --cpu 2 --spp 4 --quality 2 --angle 165 \
  --neutral --dir workshop/proof --linear workshop/proof --csv workshop/proof/poses.csv
convert workshop/proof/06-0096.ppm workshop/proof/deck.png
python3 -B src/linear.py workshop/proof/06-0096.pfm \
  --output workshop/proof --csv workshop/proof/poses.csv
```

Open `workshop/proof/deck.png` for the camera exposure and neutral monitor conversion. The PFM and OpenEXR store floating-point scene light before camera exposure. The conversion script checks the EXR against its source values. [Photometry](design/physics/Photometry.md) explains the light units and approximations.

## Individual stages

| Command | Result |
| --- | --- |
| `make prep` | Prepare local directories and find or unpack C++ headers |
| `make restore` | Verify or retrieve the NASA star map, two Moon products and HYG catalogue |
| `make all` | Build the binaries, mesh cache and procedural maps locally. Also bake sky and Moon maps when the three image inputs exist |
| `make render-assets` | Prepare the full image set offline. Missing inputs stop the build |
| `make workshop/meshes/complete` | Create 28 mesh families at three detail levels and the material palette |
| `make plates` | Recreate the registered ship drawings in `design/plans/` |
| `make studies` | Render a small ungraded study for each of the 51 slates under `workshop/studies/` |

For an offline machine, install headers and dependencies locally and copy the four verified inputs to their manifest paths. Then use `make render-assets`. A missing generated asset can be rebuilt from source. If a partially copied geometry directory still has a completion stamp, rerun `workshop/bin/model` after the binary has been built.

To inspect all study frames together, use the contact sheet. The image labels use render order. The [shot list](design/Timeline.csv) gives the screening order, starting with IDs 49, 50 and 51.

```sh
make studies
python3 -B src/contact.py workshop/studies -s 1-51 -n 4 -w 320 -o workshop/studies.jpg
```

## Offline viewers and models

Use Node.js with npm. The reference build used Node 24. Run this after `make ready`. The tracked design tables suffice for a first build. The same pinned browser packages support both viewers.

```sh
npm ci --prefix studio
python3 -B studio/build.py --full
python3 -B studio/check.py
node studio/validate.mjs
make studies
python3 -B blocking/pack.py
python3 -B blocking/verify.py
```

Open `studio/Atlas.html` and `blocking/Blocking.html` in a current browser. The twelve independent GLBs are under `design/models/`. Use `--full` on the first Atlas build because a UI-only update requires cached geometry. For the camera viewer, the packer prefers production selects and falls back to the small studies. The title shot intentionally has a black plate.

See the [Atlas guide](studio/README.md), [model units and pivots](design/models/README.md) and [camera guide](blocking/README.md). Optional browser checks use the Python `playwright` package and system Chromium at `/usr/bin/chromium`.

## Motion and camera originals

The [opening](design/Opening.psv) starts 24 seconds before [the main action](design/Edit.psv). In the layout, one frame represents three frames of the 24 fps picture. This command also updates the tracked shot list and camera samples. FFmpeg needs its ASS subtitle filter and libx264.

```sh
python3 -B src/layout.py workshop/bin/tare 2
ffprobe -v error -show_entries stream=width,height,r_frame_rate,nb_frames movie/TARE-Layout.mp4
```

Expect 3,072 frames at 8 fps. To render a short **production** section, allow considerably more time and disk space. FFmpeg must support 10-bit 4:4:4 libx264. A worker records its build, limits and checksum under `workshop/reels/`. The first command below renders a single section of shot 4 in a fresh checkout. The last one extracts a neutral frame.

```sh
python3 -B src/reels.py --worker 0 --only 4 --limit 1
python3 -B src/reels.py --status
python3 -B src/lab.py --frame 4 0 -o workshop/proof/districts.png
```

To process the full 9,216 frames, omit `--only` and `--limit`. Several workers can share a local filesystem using distinct worker numbers. File locks assign sections and completed JSON records let a worker resume. Check available space before scaling up. Uncompressed 16-bit containers for three 10-bit channels would take about 80 GiB for the full negative. Actual compressed size depends on scene detail.

The section MP4s carry private log RGB with a full-range identity matrix. Opening them directly in an ordinary player gives a false impression of exposure and contrast. [The lab](src/lab.py) decodes these plates, and [the curve](src/negative.hpp) defines the conversion. The 10-bit sampling has a finite range. Exact floating-point analysis requires the PFM option above.

## Research archive

The four inputs used in `make ready` are sufficient for the picture and stellar catalogue. To restore all twenty-two original reference files, run the full archive job and verify it offline.

```sh
python3 -B src/restore.py
python3 -B src/restore.py --check
```

The [credits](research/Credits.md), [publisher URLs](research/downloads.tsv) and [checksums](research/media.sha256) identify each file. An altered upstream object fails verification. Existing files are preserved. The film and game examples in the [notebook](research/Notebook.md) remain links. HYG 4.2 and the derived star tables carry David Nash’s CC BY-SA 4.0 terms. The [browser dependency notices](studio/Third-party.txt) also travel inside the HTML viewers.

## Reproduce the design records

These checks use committed measurements and leave the tables intact. The final step also compares the restored HYG and the local ice mesh. Consult [the engineering study](design/engineering/README.md), [settlement audit](design/review/Colonies.md) and [independent tests](design/review/README.md) for their assumptions.

```sh
python3 -B src/constraints.py --check
python3 -B src/opportunity.py --check
python3 -B src/settlement_audit.py --catalogue --mesh --check
```

After changing the technology or settlement rules, the following scripts rewrite tracked tables. Run them in sequence in a separate checkout to compare your results. A change to geometry or motion can also require new engineering measurements.

```sh
python3 -B src/lineage.py
python3 -B src/diaspora.py
python3 -B src/opportunity.py
```
