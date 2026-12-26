# Opening print review

## Scope

I reviewed [camera reels](../../src/reels.py), [development](../../src/press.cpp), [type](../../src/titles.py) and [assembly](../../src/process.py). I checked the first 16 seconds of both MP4s, print proofs and selected title previews while the films were in production.

## Picture and sound

Both openings present 384 frames at 24 fps, with even intervals across joins at frames 96, 192 and 288. The pictures use square pixels at 1920 × 804. Both files put the index before the media and present 768,000 samples per channel in 48 kHz stereo after the AAC priming delay.

At frames 96 and 288 I compared decoded print luma against the proofs across 6,120 blocks of 4 × 4 pixels per frame. Mean absolute errors were 0.21 and 0.27 video code values respectively. The 99th percentile stayed below one. Averaging can hide losses in stars, grain and moving edges.

The [print](../../src/print.inl) and [neutral monitor](../../src/develop.inl) use different highlight curves followed by sRGB display encoding. Both MP4s carry limited-range BT.709 video tags. Color-managed players can render shadows differently. For scene-linear measurements use the pre-exposure PFM or its floating-point EXR conversion. Inverting the exposed 10-bit camera log recovers an approximation.

## Type and remaining checks

All 31 overlays fit the frame. The [subtitles](../../movie/subtitles/Port-records.en.srt) match the [record schedule](../Print.psv) after frame rounding and spacing changes. Their separate directory helps prevent players from doubling the printed text.

In a test mux, FFmpeg enabled the lone subtitle track by default. The [release check](../../src/release.py) now clears that track's enable bit and checks the extracted text and timing.

The crossing rule stayed legible as the engine rose in shot 02 at local frames 178, 184 and 191. The two remaining samples at 196 and 200 retain clear space around the punctuation. One distant ship comes close to the full stop. At normal size its blue return is distinct from the type.

A separate clock rehearsal used the six opening sections followed by timed black leader. Dropping all metadata also erased the chapter names, leaving twelve correctly timed but empty entries. Selecting the chapter file as the metadata source preserved the names. Both rehearsal files passed the checks for 9,216 frame timestamps, 109 required sync positions, twelve titled chapters, identical AAC streams and the optional caption round trip. These tests cover assembly. The leader carries no evidence about the remaining picture.

After assembly, decode both films through frame 9,215, compare audio, verify all 12 chapters and confirm the neutral cut offers all 31 records with subtitles off by default.
