#!/usr/bin/env python3
"""Build a self-contained movie for regular Git and two scored excerpts."""
import argparse
import os
import subprocess
import tempfile
from pathlib import Path
from process import CHAPTERS, N, OUTPUT_NAMES, SHOTS, probe, validate as full_format
from release import decode, need, picture_clock, validate

FILM = Path("movie") / (OUTPUT_NAMES["print"] + ".mp4")
# Both masters and the 8 fps study share the same integer-second timeline.
FILES = {
    "review": ("Review", 49, 48),
    "opening": ("Opening", 49, 5),
    "launch": ("Launch", 15, 17),
}
CHAPTER_MARKS = [(s["in"], CHAPTERS[n]) for n, s in SHOTS.items() if n in CHAPTERS]
LIMIT = 100 * 1024 ** 2


def file_info(edition, root):
    label, first, last = FILES[edition]
    return root / f"TARE-{label}.mp4", SHOTS[first]["in"], SHOTS[last]["out"] - SHOTS[first]["in"]


def check(path, edition, duration, read_all=True):
    size = path.stat().st_size
    need(0 < size < LIMIT, f"{path} is too large for regular Git")
    info = probe(path)
    v, = (s for s in info["streams"] if s["codec_type"] == "video")
    a, = (s for s in info["streams"] if s["codec_type"] == "audio")
    need(v["codec_name"] == "h264" and v["pix_fmt"] == "yuv420p", "Expected AVC 4:2:0")
    need(v["r_frame_rate"] == v["avg_frame_rate"] == "24/1", "Incorrect sampling interval")
    need(v["sample_aspect_ratio"] == "1:1" and int(v["start_pts"]) == 0, "Image alignment")
    need(all(v[k] == "bt709" for k in ("color_space", "color_transfer", "color_primaries")), "Colour tags")
    need(a["codec_name"] == "aac" and a["sample_rate"] == "48000" and a["channels"] == 2, "Sound format")
    need(int(a["start_pts"]) == 0 and abs(float(a["duration"]) - duration) < .001, "Sound alignment")
    count = duration * 24
    need(abs(float(v["duration"]) - duration) < .00001 and int(v["nb_frames"]) == count, "Run time")
    if edition == "review":
        need(count == N and (v["width"], v["height"]) == (1280, 536), "Review dimensions")
        validate(path, info, False, count, [0], CHAPTER_MARKS)
    else:
        need((v["width"], v["height"]) == (1920, 804), "Excerpt dimensions")
        picture_clock(path, v, count, [0])
    if read_all:
        decode(path)
    print(f"{edition}    {count:,} frames    {duration} s    {size / 2**20:.2f} MiB", flush=True)


def encode(source, target, edition, start, duration, threads):
    # One-pass average-rate encoding leaves room for AAC and the MP4 tables.
    # A complex revision can overshoot the budget. Refuse to publish it and
    # try the next lower rate. Never truncate the file at the storage limit.
    rates = (1800, 1670, 1536) if edition == "review" else (None, 10000, 8850)
    with tempfile.TemporaryDirectory(dir=target.parent, prefix=".review-") as temp:
        path = Path(temp) / target.name
        for rate in rates:
            args = ["ffmpeg", "-v", "error", "-nostdin", "-y", "-threads", "1",
                    "-ss", str(start), "-i", str(source), "-t", str(duration),
                    "-map", "0:v:0", "-map", "0:a:0", "-map_chapters", "0" if edition == "review" else "-1"]
            if rate is None:
                args += ["-c:v", "copy"]
            else:
                if edition == "review":
                    args += ["-vf", "scale=1280:536:flags=lanczos"]
                args += ["-c:v", "libx264", "-preset", "medium", "-threads", str(threads),
                         "-x264-params", "aq-mode=3:aq-strength=0.84:rc-lookahead=50",
                         "-pix_fmt", "yuv420p", "-b:v", f"{rate}k", "-g", "96"]
                if edition == "review":
                    args += ["-maxrate", "3100k", "-bufsize", "5500k"]
            if edition != "review":
                args += ["-af", f"afade=in:st=0:d=0.15,afade=out:st={duration-.51}:d=0.5"]
            args += ["-c:a", "aac", "-b:a", "144k" if edition == "review" else "256k",
                     "-metadata", "title=TARE · " + FILES[edition][0], "-movflags", "+faststart", str(path)]
            subprocess.run(args, check=True)
            if path.stat().st_size >= LIMIT:
                continue
            check(path, edition, duration)
            os.replace(path, target)
            return
    raise ValueError(f"{edition} exceeded the file budget at all tested rates")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--source", type=Path, default=FILM)
    parser.add_argument("--out", type=Path, default=FILM.parent)
    parser.add_argument("--threads", type=int, default=1)
    parser.add_argument("--only", choices=FILES)
    parser.add_argument("--check", action="store_true")
    parser.add_argument("--headers", action="store_true", help="Check metadata and all PTS without decoding pictures")
    args = parser.parse_args()
    if args.threads < 1 or args.headers and not args.check:
        parser.error("Use a positive thread count. --headers requires --check.")
    if not args.check:
        args.out.mkdir(exist_ok=True, parents=True)
        # The untouched print contains a sync frame at every cut.
        info = full_format(args.source, N)
        validate(args.source, info, False, N, [s["in"]*24 for s in SHOTS.values()], CHAPTER_MARKS)
    for edition in ([args.only] if args.only else FILES):
        target, start, duration = file_info(edition, args.out)
        if args.check:
            check(target, edition, duration, not args.headers)
        else:
            need(target.resolve() != args.source.resolve(), "Input and output are identical")
            encode(args.source, target, edition, start, duration, args.threads)


if __name__ == "__main__":
    main()
