#!/usr/bin/env python3
"""Rebuild or verify the cross-linked review and two transparent scale tests."""
import argparse
import csv
import re
from pathlib import Path
from urllib.parse import urlparse

HERE = Path(__file__).resolve().parent
ROOT = HERE.parents[1]


def read(file):
    with file.open(encoding="utf-8", newline="") as stream:
        return list(csv.DictReader(stream, delimiter="|" if file.suffix == ".psv" else ","))


def require(check, msg):
    if not check:
        raise ValueError(msg)


def documents():
    rooms = read(HERE / "rooms.psv")
    sources = read(HERE / "sources.psv")
    dept = read(ROOT / "design/log/compartments.psv")
    ships = read(ROOT / "design/ships.psv")
    bays = read(ROOT / "design/plans/bays.csv")
    epochs = read(ROOT / "design/log/epochs.psv")
    require(len(rooms) == len(dept) == 36, "Review department count")
    require(len(sources) == 95, "Review source count")
    require(len(ships) == 11, "Review registry")
    keys = {s["id"] for s in sources}
    require(len(keys) == len(sources) and len(set(s["url"] for s in sources)) == len(sources),
            "Duplicate source ID or URL")
    for i,s in enumerate(sources, 1):
        require(s["id"] == f"C{i:02d}" and all(s.values()) and None not in s, s["id"])
        require(s["retrieved"] == "2026-12-26" and urlparse(s["url"]).scheme == "https", s["id"])
        if s["publisher"] == "NASA NTRS":
            require(s["url"].endswith(s["locator"].split(",")[0]), s["id"])
    years = [str(2026)] + [str(x) for x in range(2030, 2301, 10)]
    require([e["year"] for e in epochs] == years, "Time axis changed")
    text = (HERE / "README.md").read_text(encoding="utf-8")
    require(re.findall(r"^\| (2\d{3}) \|", text, re.M) == years, "One question per epoch")
    ids = [(x["id"], x["room"]) for x in rooms]
    require(ids == [(x["id"],x["room"]) for x in dept], "Department names or order")
    require({b["id"] for b in bays} == set(x["id"] for x in rooms), "Unmatched bays")
    require({b["hull"] for b in bays} == set(s["key"] for s in ships), "Unmatched ships")
    mapped = {k:[] for k in sorted(keys)}
    report = ["# Department rulings and evidence", "",
              "Each department lists the current physical pressure, a proposed exterior, a protected interior, "
              "a fictional turning point, an alternative and the failure it introduces. The numbered links go "
              "to the evidence notes below. Those notes document the scope of each source.", "",
              "[Review](README.md) · [Launch study](Feed.md) · [Department data](rooms.psv) · [Source data](sources.psv)", ""]
    for r in rooms:
        code = r["id"]
        require(None not in r and all(r.values()) and r["turn"][:4] in years, code)
        refs = r["evidence"].split()
        require(len(refs) == len(set(refs)) and len(refs) >= 3 and set(refs) <= keys, code)
        for key in refs:
            mapped[key].append(code)
        report.extend([f'## {code} · {r["room"]}', "", r["pressure"], "",
                       "**On the hull** "+r["visible"], "", "**Protected** "+r["protected"], "",
                       "**Turning point** "+r["turn"], "", "**Alternative** "+r["fork"], "",
                       "**Consequence** "+r["cost"], "", "**Ruling** "+r["verdict"], "",
                       " ".join(f"[{k}](#{k.lower()})" for k in refs), ""])
    report.extend(["# Evidence register", "",
                   "Checked 26 December 2026. The year denotes the cited work, report, meeting, agency page update, "
                   "or dated event named in its locator. The undated product sheet is marked n.d. "
                   "For NTRS entries the archive is the host. Where the locator says abstract, only that record and its "
                   "metadata are used. A classification such as flight identifies the specific result summarized here. "
                   "It grants no flight status to the speculative application.", ""])
    for s in sources:
        k = s["id"]
        require(mapped[k], "Unreferenced source "+k)
        report.extend([f"### {k}", "",
                       f'[{s["title"]}]({s["url"]}) · {s["publisher"]} · {s["year"]} · {s["type"]}', "",
                       s["locator"], "", s["finding"], "", "**Limit** "+s["limit"], "",
                       "Departments "+", ".join(mapped[k]), ""])
    scales = ["# Scale checks", "",
              "These are original counterfactual calculations from the [class register](../../design/ships.psv), "
              "[department allocations](../../design/plans/bays.csv) and [epoch inputs](../../design/log/epochs.psv). "
              "All dimensions and masses in the designs are fictional.", "",
              "## Replace each hull by a closed rectangular box", "",
              "Use span L, beam B, height H, mass M and assigned skin mass M₂₄. Compute M/(LBH), "
              "A = 2(LB + LH + BH), then M₂₄/A. The last column assigns **all** department 24 mass to "
              "a uniform 3,000 kg/m³ solid on that box. It omits backing, supports, joints and protection elsewhere. "
              "An open fork, a sparse ring or many separate spars has a different surface area. The box result is "
              "a comparable reference, neither a thickness recommendation nor a rigorous bound on the modeled hull.", "",
              "| Class | L × B × H in m | t per hull | Box kg/m³ | Box m² | Skin kg/box m² | Equivalent mm |",
              "|---|---:|---:|---:|---:|---:|---:|"]
    for s in ships:
        a,b,c = [float(s[k]) for k in ("length", "beam", "height")]
        m = float(s["tonnes"])
        area = 2*(a*b+a*c+b*c)
        bear = [r for r in bays if r["hull"] == s["key"]]
        dermis = next(r for r in bear if r["id"] == "24")
        per_area = 1000*float(dermis["tonnes"])/area
        scales.append(f'| {s["name"]} | {a:g} × {b:g} × {c:g} | {m:,.0f} | {m*1000/(a*b*c):.3f} '
                      f'| {area:,.0f} | {per_area:.3f} | {per_area/3:.3f} |')
    scales.extend(["", "## Let the design radiator see only cold sky", "",
                   "Take the standing dissipation in the epoch table as a single hot load. At constant assumed "
                   "gray emissivity 0.88, q = εσ(T⁴ − 3⁴) and A = P/q. σ = 5.670374419 × 10⁻⁸ W m⁻² K⁻⁴. "
                   "Sum unobstructed emitting sides. This optimistic calculation ignores colder electronics, stellar "
                   "and planetary input, mutual occlusion, nonuniform temperature and path losses. The first row is a "
                   "hypothetical comparison using the production inputs, not a measurement of ISS panels.", "",
                   "| Epoch | Standing MW | Surface K | Net kW/m² | Direct emitting m² |",
                   "|---:|---:|---:|---:|---:|"])
    for r in epochs:
        waste = float(r["idleWasteMW"])
        hot = float(r["hotK"])
        q = .88*5.670374419e-8*(hot**4-3**4)
        scales.append(f'| {r["year"]} | {waste:,g} | {hot:,.0f} | {q/1000:.3f} | {waste*1e6/q:,.1f} |')
    return {"Index.md":"\n".join(report), "Scale.md":"\n".join(scales)+"\n"}


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--check", action="store_true", help="verify without writing")
    check = parser.parse_args().check
    for name, body in documents().items():
        file = HERE / name
        if check:
            require(file.read_text(encoding="utf-8") == body, "Regenerate "+name)
        else:
            file.write_text(body, encoding="utf-8")
    print("Verified 95 linked sources, 36 departments, 29 epochs and 11 hull classes.")


if __name__ == "__main__":
    main()
