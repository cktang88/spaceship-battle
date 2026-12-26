# Build TARE from source

For an immediate look at the design, save the [engineering bench](design/engineering/Bench.html), [propulsion comparison](design/engineering/propulsion/Propulsion.html) or [development history](design/futures/Futures.html) and open the HTML locally. The [drawings](design/plans/), [shot list](design/Timeline.csv) and [review exhibits](design/review/) are also tracked.

To watch the film, run `git lfs pull` and open [the screening room](movie/Screening.html) locally. The [player guide](screening/) covers the launch, opening, camera study, chapters and comparison modes. To work on the source without downloading the masters, use `GIT_LFS_SKIP_SMUDGE=1 git clone https://github.com/cktang88/spaceship-battle.git`. Both picture versions can be rendered from source.

The [fleet and camera viewers](#offline-viewers-and-models), GLBs, [research files](#research-archive) and individual sound recordings are separate build products. Links to generated files work after their build or restore step. For a film build, [prepare the assets](#one-neutral-frame), [capture the camera originals](#render-one-section) and [develop both pictures](#develop-both-pictures). Finish with a [silent review](#silent-review) or [conform with sound](#sound-and-final-conform).

The source reflects the latest revisions. Production used several generations of meshes and lighting. The [capture settings](src/picture.json) describe the current build. Frame values, render times and file hashes can vary with hardware, compilers and libraries.

## One neutral frame

Run these commands in Bash from the project root. The reference machine used Debian 13 on x86-64 with GCC 14, GNU Make 4.4, Embree 4.3.3, Python 3.12 and FFmpeg 7.1. The CPU renderer needs no GPU. Use Python 3.11 or newer, keep assertions enabled and use GNU Make 4.3 or newer for grouped outputs. Rebuild binaries if you change processors.

Install the tools once. The FFmpeg development packages support the final print. Use an FFmpeg build with libx264 and 10-bit 4:4:4 input support for the motion stages.

```sh
sudo apt-get install build-essential curl ca-certificates python3-venv \
  libembree4-4 libembree-dev libglm-dev nlohmann-json3-dev \
  fonts-dejavu-core fonts-dejavu-extra fonts-noto-core fonts-noto-mono \
  ffmpeg imagemagick libavcodec-dev libavformat-dev libavutil-dev
python3 -m venv ../tare-venv
source ../tare-venv/bin/activate
python -m pip install numpy scipy Pillow opencv-python-headless 'OpenEXR>=3.3'
source environment.sh
make ready
```

Activate the environment and source `environment.sh` in each new shell. Reference picture dependencies were NumPy 2.3.5, SciPy 1.17.0, Pillow 13.0.0, OpenCV headless 5.1.0.95 and OpenEXR 3.5.5. The ship registrations use DejaVu Sans Condensed Bold from `fonts-dejavu-extra`.

`make ready` checks or retrieves four publisher files, about 230 MiB together. It compiles the renderer and model generator, writes the geometry and bakes about 1.1 GiB of maps. Allow several GiB of working space and memory. Finish this step before launching workers. Keep meshes, maps and binaries unchanged while jobs read them.

The [bootstrap](src/bootstrap.sh) can unpack pinned Debian development headers under `workshop/tools` when system headers are missing. It checks SHA-256 before extraction. The Embree runtime must already be on the system. If a pinned archive moves, install matching development packages through the package manager.

Render the middle frame of the carrier deck. The filename gives the shot ID and **zero-based frame within that shot**.

```sh
mkdir -p workshop/proof
workshop/bin/tare --shot 6 --w 960 --cpu 2 --spp 4 --quality 2 --angle 165 \
  --neutral --dir workshop/proof --linear workshop/proof --csv workshop/proof/poses.csv
convert workshop/proof/06-0096.ppm workshop/proof/deck.png
python3 -B src/linear.py workshop/proof/06-0096.pfm \
  --output workshop/proof --csv workshop/proof/poses.csv
```

Open `workshop/proof/deck.png` for the camera exposure through a neutral display curve. The PFM and OpenEXR store floating-point scene light before exposure. The converter checks the EXR against its source values. [Photometry](design/physics/Photometry.md) explains the units and approximations.

## Individual stages

| Command | Result |
| --- | --- |
| `make prep` | Prepare directories and find or unpack C++ headers |
| `make restore` | Check or retrieve the NASA star map, two Moon products and HYG catalogue |
| `make all` | Build binaries, mesh cache and procedural maps. Also bake sky and Moon maps if the three image inputs exist |
| `make render-assets` | Prepare the full image set offline from local inputs |
| `make workshop/meshes/complete` | Create 28 mesh families at three detail levels and the material palette |
| `make plates` | Recreate ship drawings under `design/plans/` |
| `make studies` | Render one small neutral study per shot in `workshop/studies/` |

For an offline build, install dependencies first, copy the four inputs to their [manifest paths](research/media.sha256), run `python3 -B src/restore.py --render --check` and use `make render-assets`. If an incomplete mesh directory contains an old completion stamp, rerun `workshop/bin/model` after building that binary.

## Offline viewers and models

Install Node.js with npm. The reference build used Node 24. After `make ready`, use the same [locked packages](studio/package-lock.json) for both viewers. Keep the default mesh directory in a new checkout. The Atlas build also writes the model manifest and dependency notices.

```sh
npm ci --prefix studio
python3 -B studio/build.py --full
python3 -B studio/check.py
node studio/validate.mjs
node studio/verify-rooms.mjs
make studies
python3 -B src/contact.py workshop/studies -s 1-51 -n 4 -w 320 -o workshop/studies.jpg
python3 -B blocking/pack.py
python3 -B blocking/verify.py --strict --capture
```

Open `studio/Atlas.html` or `blocking/Blocking.html` locally. The twelve GLBs are under `design/models/`. The blocking packer uses the studies to illustrate a new capture. It reuses existing index images on subsequent runs unless you pass `--plates`. Shot 48 is black before titles. The contact sheet follows shot IDs. Screening order starts with 49, 50 and 51.

See the [Atlas guide](studio/README.md), [model units and pivots](design/models/README.md) and [camera guide](blocking/README.md). The distributed blocking capture preserves an earlier stage in production. Use `--strict` to compare the recorded source and mesh hashes. `--capture` compares camera samples with the local capture in `blocking/.work/`. Both checks assume a fresh build. Optional browser checks need the Python `playwright` package and system Chromium.

The [45-view exterior inspection](design/engineering/Exterior.md#reproduce-the-measurements) has a separate build. After `make ready`, these commands generate just the offline gallery and preserve the tracked measurements.

```sh
g++ -O2 -march=native -Iworkshop/tools/usr/include -std=c++20 -fopenmp \
  design/engineering/inspect.cpp -l:libembree4.so.4 -o workshop/bin/inspect
mkdir -p workshop/inspection
TARE_QUICK_BVH=1 workshop/bin/inspect design/engineering/inspection.psv \
  workshop/inspection 1024 668 4 1 > workshop/inspection/measure.csv
python3 -B design/engineering/gallery.py workshop/inspection
```

Open `delivery/Exterior.html`. The inspection uses direct views of the detailed meshes at measured widths and lighting settings.

## Motion and camera originals

The [opening](design/Opening.psv) starts 24 seconds before [the main action](design/Edit.psv). For a silent camera study, use FFmpeg with its ASS subtitle filter and libx264. This optional command updates the tracked shot list and camera samples.

```sh
python3 -B src/layout.py workshop/bin/tare 2
ffprobe -v error -show_entries stream=width,height,r_frame_rate,nb_frames movie/TARE-Layout.mp4
```

Expect 3,072 frames at 8 fps. Each layout frame represents three exposures on the final clock. The picture is 960 × 402, padded to 960 × 472 for the labels.

### Render one section

Production uses full-range 10-bit 4:4:4 libx264. Test your codec on the neutral PFM above. The [lab](src/lab.py) checks log values, channel order and display error. Then capture the first section of shot 4 in a fresh checkout.

```sh
python3 -B src/lab.py --test workshop/proof/06-0096.pfm
python3 -B src/reels.py --worker 0 --only 4 --limit 1
python3 -B src/reels.py --status
python3 -B src/lab.py --frame 4 0 -o workshop/proof/districts.png
```

The camera files in `workshop/reels/` store [log RGB](src/negative.hpp) with an identity matrix. A normal player will display misleading contrast. Use the lab for a PNG or an approximate scene-linear EXR. PFM preserves the original floating-point samples.

### Capture the whole film

```sh
python3 -B src/reels.py --worker 0
```

For concurrent capture, start additional copies in separate shells with different worker numbers and the same local filesystem. Each worker defaults to one renderer thread. File locks distribute sections. Each worker validates a section before publishing its completion record. Rerun the command to resume. The estimate in `--status` assumes four workers and depends on which shots have finished.

There are 109 sections covering 9,216 frames. [The per-shot settings](src/picture.json) vary the render width from 1,440 to 1,920. The renderer [resamples in linear light](src/capture.inl) to 1,920 × 804 before camera encoding. The three raw 16-bit storage planes would occupy about 80 GiB uncompressed. Actual disk demand depends on compression. Allow space for the camera files, two developed copies, proofs and two final movies. The camera and print workers stop admitting new sections below 3 GiB free.

Use a separate checkout for major revisions. A completed camera JSON record makes the worker skip that section even if the renderer has since changed. A local `workshop/reels/override.json`, if present, takes precedence over the tracked defaults. Neither overrides nor a custom `TARE_MESH_DIR` are required on a fresh checkout.

## Develop both pictures

The [post-production make rules](post.mk) are included by the main Makefile. The press links against Debian 13's libavcodec 61, libavformat 61 and libavutil 59. Use the development packages above. With the matching runtime installed, `bash src/post-headers.sh` can alternatively unpack pinned headers into `workshop/codecs`. The optional `make workshop/bin/develop` builds a raw stream processor. The two-picture workflow uses `press`.

```sh
make workshop/bin/press
python3 -B src/titles.py
python3 -B src/process.py --available
python3 -B src/process.py --status
```

The [31 records](design/Print.psv) use the included [Barlow and IBM Plex Mono fonts](design/type/). The title step writes `workshop/type/index.txt`, cropped RGBA files and the tracked [English subtitles](movie/subtitles/Port-records.en.srt). Use the same Python and font environment at assembly. The conform step rasterizes the titles again to detect stale artwork.

`--available` develops complete camera sections. After the sample capture, try `workshop/processed/04-0000.print.mp4` and `04-0000.neutral.mp4`. To develop as workers publish more sections, use `python3 -B src/process.py --follow` in its own shell. It waits while missing camera records remain. If capture stops early, fix or resume it before waiting for the press to finish.

| Version | Treatment |
| --- | --- |
| Print | Camera exposure, [optical diffusion and tone curve](src/print.inl), grain, burned-in port records and main title |
| Neutral | [Monitor curve](src/develop.inl), no burned-in text, optional subtitles after conform |

Both outputs are H.264 at 24 fps with square pixels, limited-range 4:2:0 and BT.709 metadata. The renderer uses an sRGB-style display curve after highlight compression. Use the floating-point plate for physical measurement.

When all cameras and both prints are complete, check the [section records](src/process.py) and [visual proofs](design/review/rushes/README.md).

```sh
python3 -B src/process.py --verify
python3 -B design/review/rushes/check.py --complete --out workshop/final-rushes
```

The first command checks recorded hashes and stream formats. The second reads the press metrics and proof images, including both sides of joins. Keep proof generation enabled for that inspection. Verification and conform use the same press binary, type files, exposure adjustments and codec settings as development. Rebuild changed sections with `--available` before verifying again.

## Silent review

If the private soundtrack is unavailable, the following optional step copies both developed picture streams into separate silent reviews with chapter marks. It assumes the default directories, completed prints, a successful `--verify` and an active `environment.sh`. FFmpeg refuses to replace existing review movies.

```sh
python3 -B - <<'PY'
from pathlib import Path
import subprocess
import process as p

root = Path("workshop/processed")
marks = root / "silent-chapters.txt"
p.chapters(marks)
sections = p.sequences()
for kind, name in p.OUTPUT_NAMES.items():
    listing = root / (kind + "-silent.ffconcat")
    with listing.open("w") as out:
        print("ffconcat version 1.0", file=out)
        for stem, shot, first, count in sections:
            film = root / p.load(root / (stem + ".json"))["output"][kind]["file"]
            print("file " + p.escape(film), file=out)
            print(f"duration {count / 24:.9f}", file=out)
    target = p.MOVIE / (name + "-silent.mp4")
    subprocess.run([
        "ffmpeg", "-n", "-nostdin", "-v", "error", "-f", "concat", "-safe", "0",
        "-i", listing, "-f", "ffmetadata", "-i", marks, "-map", "0:v:0",
        "-map_chapters", "1", "-an", "-c:v", "copy", "-movflags", "+faststart", target
    ], check=True)
    info = p.validate(target, p.N)
    video = next(s for s in info["streams"] if s["codec_type"] == "video")
    p.release.picture_clock(target, video, p.N, [s[2] for s in sections])
    print(target, video["nb_frames"], "frames")
PY
```

These files carry picture and chapters alone. The neutral review can use the external SRT. The audio conform below adds the optional in-file subtitle track to the neutral version.

## Sound and final conform

The [cue sheet](design/Mix.csv) reports the 123 edits defined in `src/mix.py`. The audio files are private. If you already have the final mix, skip the mixing step. Otherwise the [mixer](src/mix.py) requires 15 original stereo WAVs at 48 kHz in `workshop/originals/`. Each file must reach at least the largest `end_s` for its `source` in the sheet.

| Bus | Basenames, each followed by `.wav` |
| --- | --- |
| Score | `berth`, `flights`, `tide`, `receipt` |
| Signals | `beacon`, `buckling`, `fields`, `hull`, `impact`, `induction`, `latch`, `propulsion`, `strain`, `stream`, `transit` |

```sh
python -m pip install soundfile
python3 -B src/mix.py --stems
```

This writes the pre-master score and signal stems, `cues.csv` and `stereo.wav` under `workshop/mix/`. SoundFile uses libsndfile. Install Debian's `libsndfile1` if your Python package lacks the library. The mixer uses SciPy for filtering and resampling and FFmpeg for loudness measurement.

For conform, supply a **384-second stereo PCM WAV** with 24-bit little-endian samples at 48 kHz, exactly 18,432,000 samples per channel. Adjust `--audio` to the file location if necessary. This step replaces the two named movies after validation. Preserve earlier exports separately.

```sh
python3 -B src/process.py --conform --audio workshop/mix/stereo.wav
python3 -B src/release.py movie/TARE.mp4 movie/TARE-Neutral.mp4
```

The first command checks the section hashes, type, clocks, 12 chapters, optional subtitle text and timing, and equality of the two 320 kb/s AAC streams. It copies the pictures without another video encode and writes `workshop/processed/release.json` with hashes. The second command runs a complete audio and video decode of each file. The two movies run 6 min 24 s each.

## Smaller movies for a regular checkout

The [screening encoder](src/screening.py) takes a scored full-resolution print. It saves the first 70 seconds and the 19-second launch at original resolution and encodes the complete 24 fps film at 1280 × 536 with 12 chapters and stereo sound. Each file must fit the 100 MiB GitHub limit. The encoder checks the actual file size, presentation times, frame count and audio length before replacing a playable copy. On a slow connection, download a single MP4 from the [README](README.md).

```sh
source environment.sh
python3 -B src/screening.py --threads 2
python3 -B screening/build.py
python3 -B src/screening.py --check
```

For a single movie, pass `--only review`, `--only opening` or `--only launch`. To run the structural checks without decoding, use `--check --headers`. The [screening room tests](screening/README.md) also check switching and playback on an offline browser.

## Research archive

The four inputs fetched by `make ready` cover rendering and the nearby-star catalogue. These commands restore the entire 38-file archive and verify it locally.

```sh
python3 -B src/restore.py
python3 -B src/restore.py --check
```

The [credits](research/Credits.md), [publisher URLs](research/downloads.tsv) and [checksums](research/media.sha256) identify each file. An altered upstream object fails verification. Existing files are preserved. The film and game examples in the [notebook](research/Notebook.md) remain links. HYG 4.2 and the derived star tables carry David Nash’s CC BY-SA 4.0 terms. The [browser dependency notices](studio/Third-party.txt) also travel inside the HTML viewers.

## Reproduce the design records

These checks use committed measurements and leave the tables intact. The final command also uses the restored HYG file and local ice mesh. See the [engineering study](design/engineering/README.md), [settlement audit](design/review/Colonies.md) and [independent tests](design/review/README.md) for assumptions.

```sh
python3 -B research/constraints/audit.py --check
python3 -B research/constraints/feed.py --check
python3 -B src/constraints.py --check
python3 -B src/opportunity.py --check
python3 -B src/settlement_audit.py --catalogue --mesh --check
```

The public engineering bench preserves the M30 reference survey. After building the meshes and installing Node.js, run `bash design/review/flight/replay.sh` for a [fresh flight study](design/review/Qualification.md) in a separate workshop directory. The replay expects matching mesh counts and compares its results with the [M34 qualification](design/review/flight/Qualification.csv). A changed detail level can fail this comparison. The separate spectral check runs only when the [optical measurements](design/physics/Photometry.md#reproduce-the-measurements) are installed.

If you change the technology or settlement rules, run the following in a separate checkout to compare results. These commands rewrite tracked tables. Geometry or motion changes can also require new measurements.

```sh
python3 -B src/lineage.py
python3 -B src/diaspora.py
python3 -B src/opportunity.py
```

Follow the [development history](design/futures/README.md#repeat-the-tests) and [propulsion guide](design/engineering/propulsion/README.md#reproduce) for the model-specific tests. When updating the shape projections, regenerate the development history with `python3 -B design/futures/history.py` and verify with `python3 -B design/futures/history.py --check`. The offline history embeds the carrier outline.
