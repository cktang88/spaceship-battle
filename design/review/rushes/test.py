#!/usr/bin/env python3
"""Run with python3 -B design/review/rushes/test.py in the project root."""
import contextlib
import csv
import io
from dataclasses import replace
import hashlib
import json
from pathlib import Path
import tempfile
import unittest
from unittest.mock import patch

import numpy as np

from check import Frame, read, warnings, labels, records, TITLE, sequences, SHOTS, N, audit, settings
from PIL import Image


class TestRushes(unittest.TestCase):
    def setUp(self):
        self.frames = {i: Frame(i, 20, 30, 0, .2, -1 if i == 0 else 1) for i in range(30)}

    def test_reference(self):
        self.assertEqual(warnings(self.frames, {}, 1), {})
        self.assertEqual(sum(x[-1] for x in sequences()), N)

    def test_motion(self):
        for key, value, message in [
                ("delta", 0, "unchanged luma"), ("delta", .19, "motion dip"),
                ("delta", 8, "motion spike"), ("white", .005, "high white area"),
                ("black", .999, "high black area"), ("mean", 30, "brightness step")]:
            with self.subTest(message=message):
                trial = dict(self.frames)
                trial[17] = replace(trial[17], **{key: value})
                self.assertIn(message, warnings(trial, {}, 1)[17])

    def test_missing_clip(self):
        trial = dict(self.frames)
        del trial[10]
        for i in range(11, 30):
            trial[i] = replace(trial[i], mean=70, delta=-1 if i == 11 else 2)
        self.assertEqual(warnings(trial, {}, 1), {})

    def test_join(self):
        self.frames[15] = replace(self.frames[15], delta=-1)
        for d, key in [(0, "unchanged proof"), (.03, "quiet join"), (6, "motion spike")]:
            self.assertIn(key, warnings(self.frames, {15: d}, 1)[15])
        self.assertEqual(warnings(self.frames, {15: .5}, 1), {})

    def test_title(self):
        title = records()[-1]
        a, b = title["start"], title["end"]
        mid = (a+b)//2
        self.assertIn("fade", labels([title])[a])
        blank = Frame(a-1, 0, 0, 0, 1, -1)
        active = Frame(mid, .5, 2, .0001, .99, 0)
        self.assertEqual(warnings({a-1: blank, mid: active}, {}, TITLE), {})
        self.assertIn("lit blank", warnings({a-1: replace(blank, mean=.04)}, {}, TITLE)[a-1])
        self.assertIn("title motion", warnings({mid: replace(active, delta=.5)}, {}, TITLE)[mid])
        self.assertIn("absent title", warnings({mid: replace(active, mean=0)}, {}, TITLE)[mid])

    def test_whole_plan(self):
        # Exercise every boundary using synthetic readbacks and a one-pixel
        # proof proxy. No camera or print files are generated.
        def rows(path, stem, shot, first, count):
            if shot == TITLE:
                cues = labels(records())
                return [Frame(i, float(i in cues), 0, 0, 1, -1 if i == first else 0)
                        for i in range(first, first+count)]
            return [Frame(i, 20, 30, 0, .2, -1 if i == first else 1)
                    for i in range(first, first+count)]

        def proxy(name, f):
            return None, np.array([float(f.n%2)]), 0

        with (tempfile.TemporaryDirectory() as tmp,
              patch("check.read", rows), patch("check.proof", proxy),
              patch("check.settings", return_value={}),
              patch.object(Path, "is_file", return_value=True),
              contextlib.redirect_stdout(io.StringIO())):
            out = Path(tmp)/"result"
            self.assertTrue(audit(Path(tmp), out, False))
            with (out/"joins.csv").open() as f:
                joins = list(csv.DictReader(f))
            self.assertEqual(len(joins), 58)
            self.assertTrue(all(r["paired"] == "yes" and r["inspect"] == "" for r in joins))
            with (out/"inspect.csv").open() as f:
                self.assertEqual(list(csv.DictReader(f)), [])
            with (out/"coverage.csv").open() as f:
                coverage = list(csv.DictReader(f))
            self.assertEqual(sum(int(r["measured"]) for r in coverage), N)
            self.assertEqual(sum(int(r["proofs"]) for r in coverage), 474)

    def test_superseded(self):
        with tempfile.TemporaryDirectory() as tmp:
            src = Path(tmp)
            (src/"press").mkdir()
            (src/"P1.json").write_text(json.dumps({"sha256": "current"}))
            (src/"press/P1.json").write_text(json.dumps({"recipe": {"negative": "old"}}))
            with self.assertRaisesRegex(ValueError, "Superseded"):
                settings(src/"press", src, "P1")

    def test_manifests(self):
        with tempfile.TemporaryDirectory() as tmp:
            src = Path(tmp)
            (src/"proof").mkdir()
            out = src/"result"
            for stem, shot, first, count in sequences()[:3]:
                path = src/(stem+".csv")
                with path.open("w") as f:
                    print("frame,mean,sd,white,black,delta", file=f)
                    for i in range(first, first+count):
                        print(f"{i},20,1,0,0,{-1 if i == first else 1}", file=f)
                raw = path.read_bytes()
                data = {"recipe": dict(shot=shot, first=first, count=count),
                        "output": {"readback": dict(file=path.name, bytes=len(raw),
                                                    sha256=hashlib.sha256(raw).hexdigest())}}
                (src/(stem+".json")).write_text(json.dumps(data))
                for i in (first, first+count-1):
                    image = Image.new("RGB", (480, 201), (23, 23, 23))
                    image.save(src/"proof"/f"{stem}-{i:04}.ppm")
            with contextlib.redirect_stdout(io.StringIO()):
                self.assertFalse(audit(src, out, False))
            with (out/"joins.csv").open() as f:
                joins = list(csv.DictReader(f))
            self.assertEqual(len(joins), 1)
            self.assertEqual(joins[0]["inspect"], "unchanged proof")
            with (out/"coverage.csv").open() as f:
                self.assertEqual(len(list(csv.DictReader(f))), len(SHOTS))
            path.write_bytes(raw+b"\n")
            with self.assertRaisesRegex(ValueError, "CSV changed"):
                read(src, stem, shot, first, count)


if __name__ == "__main__":
    unittest.main()
