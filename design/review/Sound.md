# TARE · The sound of a receipt

**Spoilers through the last shot.** This is one independent AI review. I heard the entire M3 mix in sequence, in roughly 16-second excerpts folded to mono at 16 kHz. I measured the original stereo PCM at 48 kHz. I used the [opening](../Opening.psv), [edit](../Edit.psv), [cards](../Print.psv) and staging code for picture timing. The finished picture and its delivery encode were still in production. Stereo placement, final sync and playback in a theatre remain open.

**One change made it into the M4 mix instructions.** At 331 seconds, when the scale takes the carrier, the brass covered the double knock from the opening. I compared the M3 balance with a louder latch, a short dip in the score and a combination of both. I used the two stems and the original master filter and limiter. The dip alone let me hear the mechanism close and kept the brass arrival on the flash. The [revised score fader](../../src/mix.py) takes off an extra 7 dB from 330.98 to 331.42 seconds and returns to its previous curve by 331.88. The readings below belong to M3.

The complete M4 24-bit stereo master measures −17.97 LUFS integrated, −2.51 dBTP peak and 12.7 LU loudness range in FFmpeg loudnorm. The [cue sheet](../Mix.csv) follows that mix. The press uses the same stereo file in both cuts.

## What carried in mono

The little pressure release followed by hard taps gave me a way to recognize the same machine at work across different days. In the opening it signs off on the ice. Under the audit at 362 seconds it does the same thing again. I heard no intelligible voice. The trill travels in opposite directions as fields open and close. The two short falling whistles at about 108 and 185 seconds came closest to a game sound. Each ends quickly against a much heavier mechanical rhythm.

I heard four distinct stretches of score. The repeated sounds I recognized most easily were the register, field motors and pairs of tones. The [cue sheet](../Mix.csv) and [mixer](../../src/mix.py) use each music source once. I heard no distracting join or recurring musical passage. That judgment covers the assembled track, including the overlaps between movements.

At 278 seconds the quick civil reply gives way to a low rumble. It falls away while Ebb’s offer is still on screen. The release at 286 seconds comes before the first lighter moves. That pause does more for the choice than a musical accent would. At the end I could count three slower pairs. The last pair crosses the cut to black at 376 seconds and ends before the title appears at 376.56.

## Measurements

The print runs for 384 seconds. Each frame at 24 frames per second spans 2,000 samples per channel. Add 24 seconds to a shot time in the edit. The cue sheet and cards already use screen time.

| FFmpeg EBU R128 pass | Integrated loudness | Loudness range | True peak |
|---|---|---|---|
| Stereo | −17.9 LUFS | 12.7 LU | −2.5 dBTP |
| Average of left and right copied to both channels | −20.2 LUFS | 12.6 LU | −3.6 dBTP |

The 24-bit print has 18,432,000 samples per channel. Sample peak was −3.40 dBFS. The right channel carried 0.69 dB more energy overall. Averaging the two channels cost 2.09 dB of unweighted power against their mean power. Of 948 nonoverlapping 400 ms windows above −50 dBFS RMS, 141 lost more than 3 dB.

**The intake loses weight on one speaker.** During much of 223 to 249 seconds, low frequencies in the two channels of the score oppose each other. The worst window starts at 240.4 seconds. The mix loses 11.44 dB there and the score alone loses 11.5 dB. I could still hear the upper chord and the hull break clearly in mono. I would preserve the stereo balance. A dedicated mono release would need another listen to this passage.

All 123 cue starts map to the stated nearest frame. All 31 cards fit their shots. I checked six witness cues against the [lighter clock](../../src/blocking.inl). The clips begin at phases 0.103 and 0.323, during the two lamp rises. That checks the schedule. The first audible sample and the first visible flash can differ.

## Where the hits fall

I used the [staged events](../../src/direction.inl) as references and looked for sharp edges in the isolated signal stem. The detector takes the first 10 ms block whose sample differences exceed −45 dBFS RMS, starting about 400 ms before each reference. This favors metal and switches. It can miss low thumps or catch an earlier sound.

| Event | Screen reference in seconds | First sharp block in seconds |
|---|---|---|
| Shepherd hit | 11.147 | 11.22 |
| Shoal cut | 113.510 | 113.51 |
| Tow eye | 189.291 | 188.91, shutter already active |
| Return splice | 195.338 | 195.35 |
| Overheated Weir | 209.120 | 209.17 |
| Hull parting | 249.560 | 249.57 |
| Registration | 331.000 | 332.46, later fracture |

The low latch is already present under the music. In the 200 ms beginning at 331.15, the signal stem measures 3.13 dB below the score. The later crisp fracture stands out even though the signal also measures below the music there. The different attacks explain why a level comparison alone is a poor test of audibility.

## Repeat the checks

The [measurement script](audio/check.py) reads a separately supplied stereo print. The timing probes also need the pre-master files `score.wav` and `signal.wav` beside it. Use NumPy, SoundFile and FFmpeg from the project root.

```sh
source environment.sh
mix=workshop/m3/stereo.wav
nice -n 12 python3 -B design/review/audio/check.py "$mix"
for effect in anull 'pan=stereo|c0=.5*c0+.5*c1|c1=.5*c0+.5*c1'
do
    nice -n 12 ffmpeg -hide_banner -nostdin -threads 1 -filter_threads 1 -i "$mix" \
        -af "$effect,ebur128=peak=true:framelog=verbose" -threads 1 -f null -
done
```

