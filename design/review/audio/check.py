"""Inspect a TARE PCM print, optionally with its two pre-master stems."""
from pathlib import Path
import argparse
import csv

import numpy as np
import soundfile as sf


DESIGN = Path(__file__).resolve().parents[2]
RATE = 48000


def db(power):
    return 10 * np.log10(np.maximum(power, 1e-20))


def read_table(name, separator="|"):
    with (DESIGN / name).open(encoding="utf-8", newline="") as src:
        return list(csv.DictReader(src, delimiter=separator))


def clock():
    edit = read_table("Opening.psv") + read_table("Edit.psv")
    start = [int(row["start"]) for row in edit]
    assert all(a < b for a, b in zip(start, start[1:]))
    duration = start[-1] - start[0]
    cards = read_table("Print.psv")
    intervals = [(float(row["in"]), float(row["out"])) for row in cards]
    assert all(0 <= a < b <= duration for a, b in intervals)
    assert all(a[1] <= b[0] for a, b in zip(intervals, intervals[1:]))
    cuts = [t - start[0] for t in start]
    for a, b in intervals:
        assert any(lo <= a < b <= hi for lo, hi in zip(cuts, cuts[1:]))
    cues = read_table("Mix.csv", ",")
    for row in cues:
        t = float(row["at_s"])
        assert 0 <= t < float(row["out_s"]) <= duration
        assert round(t * 24) == int(row["frame"])
    score = [row["source"] for row in cues if row["bus"] == "score"]
    print(len(edit) - 1, "shots,", len(cards), "cards,", len(cues), "cues")
    print("Score sources in order", *score)
    return duration, cues


def fold(path, duration):
    # Stereo power is the average per channel. Fold = (L + R) / 2.
    moments = []
    peak = 0
    with sf.SoundFile(path) as stream:
        assert stream.samplerate == RATE and stream.channels == 2
        assert len(stream) == duration * RATE
        for x in stream.blocks(blocksize=RATE * 2):
            peak = max(peak, np.abs(x).max())
            l, r = x.reshape(-1, RATE * 2 // 5, 2).transpose(2, 0, 1)
            moments.append(np.stack([(l*l).mean(1), (r*r).mean(1), (l*r).mean(1)]))
        print(len(stream), stream.subtype, "frames, peak %.2f dBFS" % db(peak**2))
    ll, rr, lr = np.concatenate(moments, axis=1)
    stereo = (ll + rr) / 2
    mono = (stereo + lr) / 2
    print("L/R similarity %.4f" % (lr.sum() / np.sqrt(ll.sum() * rr.sum())))
    print("R minus L %+.2f dB" % db(rr.sum() / ll.sum()))
    print("Mono change %+.2f dB" % db(mono.sum() / stereo.sum()))
    active = db(stereo) > -50
    loss = (db(mono) - db(stereo))[active]
    worst = np.flatnonzero(active)[loss.argmin()] * .4
    print("%d active 400 ms windows, worst %+.2f dB at %.1f s" %
          (active.sum(), loss.min(), worst))
    print("Windows losing over 3 dB", np.count_nonzero(loss < -3))


def rms(stream, a, b):
    stream.seek(round(a * RATE))
    x = stream.read(round(b * RATE) - round(a * RATE))
    return db(np.mean(x*x))


def stems(folder):
    with sf.SoundFile(folder / "score.wav") as score, sf.SoundFile(folder / "signal.wav") as signal:
        print("Pre-master comparison in dB, signal minus score")
        for a, b in [(113.52, 113.72), (189.28, 189.48), (195.34, 195.54),
                     (249.56, 249.76), (331.15, 331.35), (332.47, 332.67)]:
            print("%.2f to %.2f s  %+.2f" % (a, b, rms(signal, a, b) - rms(score, a, b)))
        # Highlight abrupt changes amid rumble. A cue file can begin with a rest.
        print("First 10 ms signal block with first-difference RMS above -45 dBFS")
        for t in (11.147, 113.51, 189.291, 195.338, 209.12, 249.56, 331.0):
            start = round(t - 0.4, 2)
            signal.seek(round(start * RATE))
            x = signal.read(2 * RATE + 1)
            dx = np.diff(x, axis=0).reshape(-1, RATE // 100, 2)
            hits = np.flatnonzero(db(np.mean(dx*dx, axis=(1, 2))) > -45)
            result = "%.2f" % (start + hits[0] * 0.01) if hits.size else "none"
            print("Reference %.3f s, first block %s" % (t, result))


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("print_path", type=Path)
    args = parser.parse_args()
    folder = args.print_path.parent
    duration, cues = clock()
    if (folder / "cues.csv").exists():
        # A local score adjustment can change the printed peak without moving a cue.
        local = read_table((folder / "cues.csv").resolve(), ",")
        assert len(local) == len(cues)
        for a, b in zip(local, cues):
            assert all(a[key] == b[key] for key in b if key != "peak_dbfs")
    fold(args.print_path, duration)
    if all((folder / name).exists() for name in ("score.wav", "signal.wav")):
        stems(folder)
    for row in cues:
        if row["cue"].startswith("Witness"):
            phase = (.31 * (float(row["at_s"]) - 24) + 15 * .083) % 1
            print(row["cue"], "phase at clip start %.4f" % phase)


if __name__ == "__main__":
    main()
