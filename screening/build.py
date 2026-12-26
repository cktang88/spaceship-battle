"""Assemble the standalone screening page. The MP4s stay on disk beside it."""
import argparse
from base64 import b64encode
import html
import json
from pathlib import Path
import re
import sys

ROOT = Path(__file__).resolve().parents[1]
HERE = ROOT / "screening"
sys.path.insert(0, str(ROOT / "src"))
if Path.cwd().resolve() != ROOT:
    raise SystemExit("Run from the project root with python3 -B screening/build.py")

from process import CHAPTERS, N, OUTPUT_NAMES, RATE, SHOTS
from release import SIDECAR
from titles import records as print_records


def records():
    """Cross-check the sidecar against the exposure clock, then embed text only."""
    blocks = SIDECAR.read_text(encoding="utf-8").strip().split("\n\n")
    rows = print_records()
    if len(blocks) != len(rows):
        raise ValueError("Port record count differs from the print.")
    cues = []
    for number, (raw, row) in enumerate(zip(blocks, rows), 1):
        idx, span, *words = raw.splitlines()
        start, end = row["start"], row["end"]
        stamps = []
        for frame in (start, end):
            ms = round(frame * 1000 / RATE)
            stamps.append(f"{ms//3600000:02}:{ms//60000%60:02}:{ms//1000%60:02},{ms%1000:03}")
        expected = [re.sub(" +", " ", row[k]).replace(" / ", " • ")
                    for k in ("heading", "line1", "line2") if row[k]]
        if idx != str(number) or span != " --> ".join(stamps) or words != expected:
            raise ValueError(f"Port record {number} differs from the print.")
        cues.append(dict(start=start, end=end, legible=start + row["up"], lines=words))
    return cues


def clock(seconds):
    return f"{seconds//60:02}:{seconds%60:02}"


def manifest(flat=False):
    chapters, shots = [], []
    for key, shot in SHOTS.items():
        start = shot["in"] * RATE
        if key in CHAPTERS:
            chapters.append(dict(start=start, name=CHAPTERS[key]))
        shots.append(dict(start=start, name=shot["shot"], slug=shot["slug"],
                          move=shot["move"]))
    if not chapters or chapters[0]["start"] != 0 or len(chapters) != len(CHAPTERS):
        raise ValueError("Chapters no longer line up with the opening.")
    links = {
        "blocking": "../blocking/Blocking.html",
        "atlas": "../studio/Atlas.html",
        "bench": "../design/engineering/Bench.html",
        "drives": "../design/engineering/propulsion/Propulsion.html",
        "history": "../design/futures/Futures.html",
        "skin": "../delivery/Exterior.html",
    }
    if flat:
        links = {k: Path(v).name for k, v in links.items()}
    # Excerpts use the same port records as the print, in local clip time.
    # Their endpoints are cuts in the edit, never extra full-length editions.
    clips = []
    for name, first, last in (("Opening", 49, 5), ("Launch", 15, 17)):
        start = SHOTS[first]["in"]
        length = SHOTS[last]["out"] - start
        clips.append(dict(name=name, file=f"TARE-{name}.mp4", start=start * RATE,
                          frames=length * RATE, duration=clock(length)))
    return dict(
        fps=RATE, count=N, duration=clock(N // RATE), chapters=chapters,
        shots=shots, records=records(), links=links, clips=clips,
        files={"review": "TARE-Review.mp4", "layout": "TARE-Layout.mp4",
               **{k: v + ".mp4" for k, v in OUTPUT_NAMES.items()}},
    )


def read(path):
    return path.read_text(encoding="utf-8")


def data(path):
    return b64encode(path.read_bytes()).decode("ascii")


def render(pack):
    family = Path("design/type")
    licenses = "\n".join(read(family / f"{name}-OFL.txt") for name in ("barlow", "ibmplexmono"))
    js = read(HERE / "screen.js")
    if "</script" in js.lower():
        raise ValueError("Inline script ends prematurely")
    fields = dict(
        DATA=json.dumps(pack, ensure_ascii=False, separators=(",", ":")).replace("<", r"\u003c"),
        COVER=data(Path("design/screen/Volley.jpg")),
        TYPE=data(family / "Barlow-Medium.ttf"),
        MONO=data(family / "IBMPlexMono-Medium.ttf"),
        LICENSES=html.escape(licenses),
        CSS=read(HERE / "screen.css"),
        JS=js,
    )
    source = read(HERE / "player.html")
    return re.sub(r"@@([A-Z]+)@@", lambda match: fields[match[1]], source)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--flat", action="store_true",
                        help="Link the six companion pages as sibling files")
    parser.add_argument("-o", "--out", type=Path, help="HTML output path")
    args = parser.parse_args()
    out = args.out or Path("delivery" if args.flat else "movie") / "Screening.html"
    if out.suffix.lower() != ".html":
        parser.error("The output should end in .html")
    pack = manifest(args.flat)
    page = render(pack)
    out.parent.mkdir(parents=True, exist_ok=True)
    tmp = out.with_suffix(".html.part")
    tmp.write_text(page, encoding="utf-8")
    tmp.replace(out)
    print(out, pack["duration"], len(pack["chapters"]), "chapters,", len(pack["shots"]),
          "shots,", len(pack["records"]), "records")
    required = [pack["files"]["layout"]]
    if not (out.parent / pack["files"]["print"]).is_file():
        required.append(pack["files"]["review"])
    missing = [f for f in [*required, *pack["links"].values(),
                           *(clip["file"] for clip in pack["clips"])]
               if not (out.parent / f).is_file()]
    if missing:
        print("Still to place beside the page or at the linked paths", *missing, sep="\n  ")


if __name__ == "__main__":
    main()
