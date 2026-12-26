#!/usr/bin/env python3
"""Inspect published TARE press logs and paired 4×4 proofs without decoding the film."""
import argparse
import csv
from dataclasses import dataclass
import hashlib
import io
import json
from math import ceil, isfinite
from pathlib import Path
from statistics import median
import sys

import numpy as np
from PIL import Image, ImageDraw, ImageFont

sys.path.insert(0, str(Path(__file__).resolve().parents[3] / "src"))
from process import N, RATE, SHOTS, sequences, ROOT
from titles import records

W, H = 480, 201
TITLE = 48
COLS = ["mean", "sd", "white", "black", "delta"]
FONT = Path("design/type")
PAPER, COOL, AMBER, BACK = "#efede8", "#93c9dc", "#efb58a", "#11191e"


@dataclass(frozen=True)
class Frame:
    n: int
    mean: float
    sd: float
    white: float
    black: float
    delta: float


def need(condition, detail):
    if not condition:
        raise ValueError(detail)


def read(path, stem, shot, first, count):
    """A published manifest and a matching CSV are required. Ignore partial outputs."""
    manifest = path / (stem + ".json")
    if not manifest.is_file():
        return []
    data = json.loads(manifest.read_text())
    info = data["recipe"]
    need((info["shot"], info["first"], info["count"]) == (shot, first, count),
         f"Wrong frame range in {manifest}")
    record = data["output"]["readback"]
    name = stem + ".csv"
    raw = (path / name).read_bytes()
    need(record["file"] == name and record["bytes"] == len(raw) and
         record["sha256"] == hashlib.sha256(raw).hexdigest(), f"CSV changed under {manifest}")
    rows = []
    for r in csv.DictReader(io.StringIO(raw.decode())):
        a = [float(r[key]) for key in COLS]
        f = Frame(int(r["frame"]), *a)
        ok = f.n == first + len(rows) and all(map(isfinite, a))
        ok &= 0 <= f.mean <= 219 and 0 <= f.sd <= 109.5
        ok &= min(f.black, f.white) >= 0 and f.black + f.white <= 1.000001
        ok &= (f.delta == -1 if not rows else 0 <= f.delta <= 219)
        need(ok, f"Bad readback {name} row {len(rows)+2}")
        rows.append(f)
    need(len(rows) == count, f"Wrong row count in {name}")
    return rows


def settings(path, source, stem):
    recipe = json.loads((path/(stem+".json")).read_text())["recipe"]
    info = {k: recipe.get(k) for k in ("press", "ev", "crf", "monitor_crf", "preset")}
    if source is not None:
        take = json.loads((source/(stem+".json")).read_text())
        need(take["sha256"] == recipe["negative"], f"Superseded print {stem}")
        info["renderer"] = take["build"]
        for key in ("angle", "gate", "spp", "quality", "tol"):
            info[key] = take["settings"].get(key)
    return info


def proof(name, f):
    with Image.open(name) as im:
        need(im.mode == "RGB" and im.size == (W, H), f"Bad proof {name}")
        rgb = np.asarray(im)
    y = (rgb[..., 0]*np.float32(.2126) + rgb[..., 1]*np.float32(.7152) +
         rgb[..., 2]*np.float32(.0722)) * np.float32(219/255)
    err = abs(float(y.mean()) - f.mean)
    # Press rounds each RGB block to the nearest byte before the proof is saved.
    # Per-pixel Y' uses a dithered threshold from 0.16 to 0.84.
    need(err <= 1.28, f"Proof mean differs by {err:.3f} codes at {name}")
    return rgb, y, err


def vicinity(values, i):
    # Do not compare through a gap in the partial cut.
    neighbours = []
    for step in (-1, 1):
        for j in range(1, 7):
            k = i + step*j
            if k not in values:
                break
            if values[k] is not None:
                neighbours.append(values[k])
    return median(neighbours) if len(neighbours) >= 4 else None


def warnings(frames, bridges, slate):
    """Return leads for inspection. A flag is not a verdict."""
    if slate == TITLE:
        # The shutter is completely closed here. Any light outside the title
        # or movement while the letters are still warrants a second look.
        cues = labels(records())
        result = {}
        for i, f in frames.items():
            if i not in cues and (f.black != 1 or f.mean != 0):
                result[i] = {"lit blank": f.mean}
            elif i in cues and cues.get(i-1) == cues[i] and "fade" not in cues[i]:
                if f.delta > 0:
                    result[i] = {"title motion": f.delta}
                elif f.mean <= 0:
                    result[i] = {"absent title": f.mean}
        return result
    delta = {i: (f.delta if f.delta >= 0 else None) for i, f in frames.items()}
    steps = {i: abs(f.mean - frames[i-1].mean) for i, f in frames.items() if i-1 in frames}
    hints = {}
    for i, f in frames.items():
        flags = {}
        proxy = i in bridges
        change = bridges.get(i, f.delta)
        ref = vicinity(delta, i)
        if change == 0:
            flags["unchanged proof" if proxy else "unchanged luma"] = change
        elif change > 0 and ref is not None:
            if change > 2.2*ref + .25:
                flags["motion spike"] = change
            if not proxy and change < .32*ref and ref-change > .08:
                flags["motion dip"] = change
            if proxy and ref > .75 and change < .1*ref:
                flags["quiet join"] = change
        if i in steps:
            if steps[i] > min(3, max(.9, 4*(vicinity(steps, i) or 0))):
                flags["brightness step"] = steps[i]
            if abs(f.black - frames[i-1].black) > .06:
                flags["black step"] = abs(f.black - frames[i-1].black)
        if f.white >= .002:
            flags["high white area"] = f.white
        if f.black >= .998:
            flags["high black area"] = f.black
        if flags:
            hints[i] = flags
    return hints


def labels(items):
    cues = {}
    for q in items:
        for i in range(q["start"], q["end"]):
            fade = i < q["start"] + q["up"] or i >= q["end"] - q["down"]
            cues[i] = q["key"] + (" fade" if fade else "")
    return cues


def group(hints, cues, slate, first):
    for kind in sorted({k for h in hints.values() for k in h}):
        runs = []
        for i, h in sorted(hints.items()):
            if kind in h:
                if not runs or runs[-1][-1]+1 != i:
                    runs.append([])
                runs[-1].append(i)
        for run in runs:
            peak = (min if kind in ("motion dip", "quiet join") else max)(
                run, key=lambda i: hints[i][kind])
            context = " / ".join(dict.fromkeys(cues[i] for i in run if i in cues))
            yield [slate, run[0], run[-1], kind, peak, peak-first, f"{hints[peak][kind]:.6g}", context]


def pair(a, b):
    return float(np.mean(np.abs(a - b)))


def write(dest, name, headings, rows):
    with (dest / (name + ".csv")).open("w", newline="") as file:
        csv.writer(file).writerows([headings.split(), *rows])


def sheet(dest, name, title, subtitle, panels, columns=3):
    if not panels:
        return
    stride, pitch = W+6, H+30
    size = columns*stride+22, ceil(len(panels)/columns)*pitch+86
    output = Image.new("RGB", size, BACK)
    draw = ImageDraw.Draw(output)
    headline = ImageFont.truetype(str(FONT/"Barlow-Medium.ttf"), 27)
    label = ImageFont.truetype(str(FONT/"IBMPlexMono-Medium.ttf"), 14)
    draw.text((14, 6), title, font=headline, fill=PAPER)
    draw.text((14, 44), subtitle, font=label, fill=COOL)
    for n, (image, caption, emphasis) in enumerate(panels):
        pos = (14 + (n % columns)*stride, 74 + (n // columns)*pitch)
        output.paste(Image.fromarray(image), pos)
        draw.text((pos[0], pos[1]+H+3), caption, font=label, fill=AMBER if emphasis else PAPER)
    output.save(dest / (name + ".jpg"), quality=93, subsampling=0)


def audit(path, out, sheets=True, source=None):
    out.mkdir(parents=True, exist_ok=True)
    cues = labels(records())
    incidents, joins, coverage, overview = [], [], [], []
    plan = sequences()
    total, expected, samples, largest = 0, 0, 0, 0
    for shot, meta in SHOTS.items():
        slug, start = meta["slug"], RATE*meta["in"]
        frames, bridges, pics, pairs, recipe = {}, {}, {}, [], {}
        for stem, n, first, count in plan:
            if n != shot:
                continue
            rows = read(path, stem, shot, first, count)
            if not rows:
                continue
            recipe[first] = recipe[first + count - 1] = settings(path, source, stem)
            total += count
            for f in rows:
                i = f.n
                frames[i] = f
                if i not in (first, first+count-1) and i % 36 != 18:
                    continue
                expected += 1
                file = path / "proof" / f"{stem}-{i:04}.ppm"
                if file.is_file():
                    rgb, y, err = proof(file, f)
                    largest = max(err, largest)
                    pics[i] = rgb, y
                    samples += 1
            if first-1 not in frames:
                continue
            a, b = first-1, first
            if a in pics and b in pics:
                prev, curr = pics[a][1], pics[b][1]
                bridges[b] = pair(prev, curr)
                if not sheets:
                    continue
                dif = np.abs(prev-curr)
                # 48 × 12 tiles of 40 × 64 display pixels, plus bottom strip.
                tiles = dif[:192].reshape(12,16,48,10).mean(axis=(1,3))
                tiles = np.vstack((tiles, dif[192:].reshape(9,48,10).mean(axis=(0,2))))
                row, col = np.unravel_index(tiles.argmax(), tiles.shape)
                pairs.extend([
                    (pics[a][0], f"{slug}   F{a:04}   local {a-start}", False),
                    (pics[b][0], f"{slug}   F{b:04}   local {b-start}", False),
                    (np.clip(dif*8, 0, 255).astype('uint8'),
                     f"Mean {bridges[b]:.3f} codes   Peak tile at {col*40}, {row*64}", True)
                ])
        if not frames:
            coverage.append([slug, 0, meta["frames"], 0, "", "", "", "", ""])
            continue
        hints = warnings(frames, bridges, shot)
        incidents.extend(group(hints, cues, slug, start))
        vals = {i: f.delta if f.delta >= 0 else None for i, f in frames.items()}
        for i, d in vals.items():
            if d is None and i-1 in frames:
                ref, lower = vicinity(vals, i), bridges.get(i)
                changed = [k for k, v in recipe[i].items() if recipe[i-1][k] != v]
                joins.append([slug, i, i-start, "yes" if i in bridges else "no",
                              "" if lower is None else round(lower, 5),
                              "" if ref is None else round(ref, 5),
                              round(frames[i].mean-frames[i-1].mean, 5),
                              cues.get(i, ""), " / ".join(changed), " / ".join(hints.get(i, {}))])
        coverage.append([slug, len(frames), meta["frames"], len(pics),
                         min(f.mean for f in frames.values()), max(f.mean for f in frames.values()),
                         max(f.white for f in frames.values()), max(f.black for f in frames.values()),
                         len(hints)])
        if not sheets:
            continue
        # Fixed exposure. Save unmodified 4×4 proof pixels before JPEG compression.
        title = f"TARE     /     {slug}     {meta['shot']}"
        detail = (f"{len(frames)} of {meta['frames']} frames    |    {len(pics)} proofs"
                  f"    |    F = film frame    |    local = frame within the shot")
        panels = []
        for i, (rgb, _) in pics.items():
            key = f"  record {cues[i]}" if i in cues else ""
            warn = "   inspect" if i in hints else ""
            panels.append((rgb, f"F{i:04}   local {i-start:3}   Y' {frames[i].mean:5.1f}{key}{warn}", i in hints))
        if pics:
            closest = min(pics, key=lambda i: abs(i - (start+meta["frames"]/2)))
            status = "  partial" if len(frames) != meta["frames"] else ""
            caption = f"{slug}   F{closest:04}   {meta['shot']}{status}"
            overview.append((pics[closest][0], caption, bool(status)))
        sheet(out, "shot-"+slug, title, detail, panels)
        sheet(out, "joins-"+slug, title,
              "Earlier and later frame    |    Right panel shows 8x absolute luma change"
              "    |    Peak tile origin in 1920 x 804 pixels", pairs)

    for index in range(0, len(overview), 12):
        sheet(out, f"overview-{index//12+1:02}", "TARE     /     Print survey",
              f"{total} of {N} frames    |    Nearest proof to the midpoint of each available shot"
              "    |    Amber labels indicate partial coverage", overview[index:index+12])

    write(out, "joins", "shot frame local paired proof_step near_full_step mean_step record changed inspect", joins)
    write(out, "inspect", "shot first last reason extreme_frame local value record", incidents)
    write(out, "coverage", "shot measured expected proofs min_mean max_mean max_white max_black flagged_frames", coverage)
    missing = sum(q[3] == "no" for q in joins)
    seen = sum(bool(q[1]) for q in coverage)
    print(f"{total}/{N} frames in {seen}/{len(SHOTS)} shots. "
          f"{samples}/{expected} proofs. Largest mean discrepancy {largest:.3f} codes.")
    lead_word = "lead" if len(incidents) == 1 else "leads"
    print(f"{len(joins)-missing}/{len(joins)} available joins paired of {len(plan)-len(SHOTS)} planned. "
          f"{len(incidents)} {lead_word} for review in {out/'inspect.csv'}.")
    return total == N and samples == expected and missing == 0


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--processed", type=Path, default=Path("workshop/processed"))
    parser.add_argument("--reels", type=Path, default=ROOT,
                        help="Compare source manifests under this camera reel directory")
    parser.add_argument("--print-only", action="store_true", help="Review an isolated print archive")
    parser.add_argument("--out", type=Path, default=Path("workshop/rushes"))
    parser.add_argument("--no-sheets", action="store_true")
    parser.add_argument("--complete", action="store_true", help="Require all frames and proofs")
    args = parser.parse_args()
    ready = audit(args.processed, args.out, not args.no_sheets, None if args.print_only else args.reels)
    if args.complete and not ready:
        sys.exit("Incomplete readbacks or proofs")
