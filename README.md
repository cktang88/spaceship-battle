# TARE

**Rán · High orbit over Edda · 3 August 2300**

Three districts are leaving a ringed planet. A port can put them through to Sirius if it consumes an equal mass. The reserve was signed out three weeks ago.

[**Play the full film · 6:24 · 87 MiB**](https://raw.githubusercontent.com/cktang88/spaceship-battle/main/movie/TARE-Review.mp4)

[Full resolution · 6:24](https://media.githubusercontent.com/media/cktang88/spaceship-battle/main/movie/TARE.mp4)  ·  [Neutral cut · 6:24](https://media.githubusercontent.com/media/cktang88/spaceship-battle/main/movie/TARE-Neutral.mp4)  ·  [All videos](movie/)

[**Play the launch · 19 s**](https://raw.githubusercontent.com/cktang88/spaceship-battle/main/movie/TARE-Launch.mp4)  ·  [**Watch from the beginning · 70 s**](https://raw.githubusercontent.com/cktang88/spaceship-battle/main/movie/TARE-Opening.mp4)  ·  [**Camera layout · 6:24**](https://raw.githubusercontent.com/cktang88/spaceship-battle/main/movie/TARE-Layout.mp4)

![An unmanned carrier opens fire across the approach to the transfer rings](design/screen/Volley.jpg)

## Watch

**6 min 24 s · 51 shots · 24 fps · 1,920 × 804 · stereo**

The [six published videos](movie/) preserve the first complete cut. The later camera, collision and carrier revisions in the source and [review frames](design/screen/) are still in progress and do not appear in these videos.

The [compact download](https://raw.githubusercontent.com/cktang88/spaceship-battle/main/movie/TARE-Review.mp4) includes all 9,216 frames of the first edit, the stereo mix and 12 chapters. It plays on its own. For a quick look, play **TARE-Launch.mp4**. In nineteen seconds a carrier opens its bays, the first rank clears the hull and the camera moves into the formation. **TARE-Opening.mp4** starts at the beginning of the film and runs for seventy seconds. Both have the score and sound effects.

After downloading the project, open [Screening.html](movie/Screening.html) locally and press **Play film**. The [player](screening/) uses the compact copy if the full print is missing. It lets you switch views at the same point in the film, step a frame at a time and jump to any of 51 camera setups.

| Edition | File | What to look for |
|---|---|---|
| Compact | [TARE-Review.mp4](https://raw.githubusercontent.com/cktang88/spaceship-battle/main/movie/TARE-Review.mp4) | 1,280 × 536 · H.264 · 24 fps · stereo · 87 MiB |
| Film | [TARE.mp4](https://media.githubusercontent.com/media/cktang88/spaceship-battle/main/movie/TARE.mp4) | The finished print treatment, with port records in the picture |
| Neutral | [TARE-Neutral.mp4](https://media.githubusercontent.com/media/cktang88/spaceship-battle/main/movie/TARE-Neutral.mp4) | Hull detail, shadows and reflected light before creative grading. Port records are optional in the player. |
| Layout | `TARE-Layout.mp4` | A silent 8 fps study of the formations, camera moves and cuts |

If your browser downloads an MP4, open the saved file to play it. For a local copy with the full-resolution film, install [Git LFS](https://git-lfs.com/) and run `git lfs pull` in the checkout. The [compact film, two excerpts and camera layout](movie/) use regular Git.

Browse the [full-size frames](design/screen/) or [ship plans](design/plans/). Sound source recordings, downloaded reference materials and render caches stay outside the repository.

| 00:00 | 00:24 | 01:28 | 02:27 | 03:40 | 04:49 | 05:56 |
|---|---|---|---|---|---|---|
| Withdrawal | Reserve | Inspection | Crossfire | Intake | Tare | Receipt |

[Use the player](screening/) · [Build from source](BUILD.md) · [Inspect the fleet](studio/README.md) · [Replay the camera moves](blocking/README.md)

The build guide covers a single neutral frame, the offline viewers and both movie editions. A source checkout generates the large viewers and restores the reference plates from the original publishers.

## The production

[Story](design/Story.md) · [Emergency order](design/Dispatch.md) · [Reference notebook](research/Notebook.md) · [Shot list](design/Timeline.csv)

The story follows the machinery. Every command in the battle runs locally. We see no human crew. Two fleets contest the same tow, one carrier opens twenty-four doors and the people in the three pressure hulls sleep through the crossing.

![A Gannet passes the camera over Edda](design/screen/Outrider.jpg)

The film uses original 3D geometry. The engineering studies distinguish present-day measurements from the invented physics on which the crossing depends.

## Project map

| Area | Contents |
|---|---|
| [Research](research/) | Choreography, spaceflight, astronomy and source credits |
| [Design](design/) | History, fleet register, rules, drawings and independent reviews |
| [Development history](design/futures/) | Change a discovery or qualification date and follow its effects on the port |
| [Engineering](design/engineering/) | 36 departments, ship masses, thermal and mechanical limits |
| [Propulsion](design/engineering/propulsion/) | Test thrust vectoring, grid density, exhaust and energy assumptions |
| [Exterior](design/engineering/Exterior.md) | First-hit exposure, material budgets and a neutral inspection of 45 details |
| [Independent challenges](design/review/) | Counterexamples, revisions and unresolved questions |
| [Renderer](src/) | CPU ray tracing, animation, cameras, light transport and editorial tools |
| [Atlas](studio/) | Offline Three.js fleet inspection and settlement history |
| [Blocking](blocking/) | Camera paths and formations in three dimensions |

