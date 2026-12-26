# TARE · Screening room

Open **[Screening.html](../movie/Screening.html)** in a browser with JavaScript and H.264 playback. Put the MP4s you want to watch next to that file. The page works offline. If a browser blocks local media or a file has moved, use **Choose file** to open the matching MP4 or play the video directly.

**Play film** starts the complete 6 min 24 s edit in a checkout. The Film button changes to **Review** when the player opens `TARE-Review.mp4`. If the full-resolution `TARE.mp4` sits beside the player, it opens first and the button reads **Print**. Both carry the port records in the picture. The status line shows the picture dimensions.

For a short screening, open **Clips** and choose **Opening** (1 min 10 s) or **Launch** (19 s). Both are excerpts from the print with the stereo mix. Each plays independently. Closing the dialog returns to the film where you left it.

## Watch

Choose **Neutral** to open the optional `TARE-Neutral.mp4` master with the same edit and mix under a neutral display curve. If it is missing, press 1 to return to the film at the same point. The subtitle icon or V switches the port records on and off in Neutral. **Layout** is a silent 8 fps camera study with its own shot labels. All editions share the same 24 fps screening clock.

**Chapters** also opens the shot index and readable port records. Selecting a chapter or shot jumps to its first picture. Paused playback stays paused. When you select a port record while Print or Review is paused, the player skips its brief fade-in so you can read it. Click the clock to see the zero-based frame within each second. Comma and period step one picture back and forward. Press ? for the full keyboard guide. On small portrait screens, the letters in the film can be hard to read. Look below the controls for the current record or turn the phone sideways to enlarge the picture.

## Inspect

Try **Chapters → Shots → 18 · Outrider**. Pause with K and step to a detail on the hull. Press 3 for the corresponding layout picture, 1 for the film, or 2 to see the same exposure in Neutral if you have that master. Each layout picture covers three film frames. While paused, returning to the film or Neutral restores the selected film frame. During playback the browser can drop frames or briefly interrupt the sound when it opens another file.

**View camera** opens the [blocking study](../blocking/README.md) at the displayed shot and frame. Full screen hides this link, which remains available under **Studies**. The study files include the [fleet](../studio/README.md), [exterior](../design/engineering/Exterior.md), [engineering hearing](../design/engineering/Bench.html), [propulsion](../design/engineering/propulsion/README.md) and [future history](../design/futures/README.md). The files section links each MP4 and supplies the [English port records](../movie/subtitles/Port-records.en.srt) in SRT format.

## Build

From the [project root](../BUILD.md), use Python 3 with the film source, tracked design files, NumPy and Pillow.

~~~sh
python3 -B screening/build.py
~~~

The default writes `movie/Screening.html` and links to the other pages in the working tree. The player can be built before the movies. The builder lists missing companions and leaves the links ready. It embeds the unmodified shot 17 still, both typefaces and licenses, chapter and shot tables and a transcript. It validates the timed text against the print instructions. It neither copies nor decodes the movies.

For a portable collection use the flat build.

~~~sh
python3 -B screening/build.py --flat
~~~

Place these sibling files in a single folder. The player always looks for media beside itself. The six studies are optional.

| Purpose | Files |
|---|---|
| Player | Screening.html |
| Film and camera study | TARE-Review.mp4, TARE-Layout.mp4 |
| Optional masters | TARE.mp4, TARE-Neutral.mp4 |
| Optional clips | TARE-Opening.mp4, TARE-Launch.mp4 |
| Camera and fleet | Blocking.html, Atlas.html, Exterior.html |
| Design | Bench.html, Propulsion.html, Futures.html |

The flat build writes to `delivery/Screening.html`. Use `-o path/to/Screening.html` to write either build elsewhere.

## Playback check

Use Python Playwright and an installed H.264-capable Chromium to exercise the finished page. The test automatically checks the four public MP4s on a fresh checkout. When both optional masters are present it checks the full-resolution path instead. Use `--checkout` to exercise Review with both masters hidden.

~~~sh
python3 -B screening/check.py
~~~

Use `--chromium /path/to/chromium` for a particular browser, `--player delivery/Screening.html` for the portable folder, or `--snapshots workshop/screening/frames` to save review stills. The check runs offline, serving small byte ranges from the local MP4s through Playwright. It covers first and last frames, paused comparisons, picture steps, the chapter and shot indexes, both clips, subtitle export, short and tall screens, and recovery from missing media. File permissions and native controls vary by browser, so also open the local player on the device intended for screening.
