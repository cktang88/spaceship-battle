#!/usr/bin/env python3
"""Read-only audit of the research package, ship tables and settlement model.

From the project root run python3 -B design/review/reconcile.py.
Use --replay for a second test, regenerating the tables in memory.
Use --sky to compare published positions against HYG directly.
--replay needs NumPy and SciPy. All other checks use the standard library.
"""
import argparse
import contextlib
import csv
from collections import Counter, defaultdict
from decimal import Decimal
import gzip
from hashlib import blake2b
import io
from itertools import combinations
import math
from pathlib import Path
import sys

BASE = Path(__file__).resolve().parents[2]
LY = 3.26156378


def read(path, sep=","):
    with (BASE / path).open(encoding="utf-8", newline="") as f:
        return list(csv.DictReader(f, delimiter=sep))


def text_rows(name, sep):
    with (BASE / "research" / name).open(encoding="utf-8", newline="") as f:
        return list(csv.reader(f, delimiter=sep))


def require(test, message):
    if not test:
        raise ValueError(message)


def references():
    links = dict(text_rows("links.tsv", "\t"))
    reads = text_rows("reading.psv", "|")
    assets = text_rows("sources.tsv", "\t")
    downloads = dict(text_rows("downloads.tsv", "\t"))
    require(len(reads) == len(links) == len({r[1] for r in reads}), "Unmatched source keys")
    for group, key, citation, evidence, application in reads:
        require(links[key].startswith("https://") and evidence and application, key)
    require(len(assets) == len(downloads), "Source and download counts differ")
    size = 0
    for filename, key, target in assets:
        paths = list((BASE / "research").glob("*/" + filename))
        require(len(paths) == 1 and paths[0].stat().st_size > 0, filename)
        require(key in links and downloads[filename].endswith(target), filename)
        size += paths[0].stat().st_size
    notebook = (BASE / "research" / "Notebook.md").read_text()
    missing = [k for k, url in links.items() if url not in notebook]
    print("Sources", len(links), "assets", len(assets), "bytes", size, "missing notebook URLs", missing)


def kg(row, key="tonnes"):
    exact = Decimal(row[key]) * 1000
    require(exact == int(exact), f"Sub-kilogram allocation {row}")
    return int(exact)


def box(row):
    a = math.radians(float(row["roll"]))
    c, s = math.cos(a), math.sin(a)
    axes = [(1, 0, 0), (0, c, s), (0, -s, c)]
    half = [float(row[f"d{k}_m"])/2 for k in "xyz"]
    center = [float(row[k+"_m"]) for k in "xyz"]
    return center, axes, half


def dot(a, b):
    return sum(x*y for x, y in zip(a, b))


def rad(obj, axis):
    return sum(abs(dot(axis, v))*d for v, d in zip(obj[1], obj[2]))


def separated(a, b):
    # Every room can roll about X. The only nontrivial candidate axes
    # for separation are therefore X and each box's Y and Z axes.
    delta = [x-y for x, y in zip(a[0], b[0])]
    return any(abs(dot(delta, axis)) >= rad(a, axis)+rad(b, axis)-1.e-6
               for axis in a[1]+b[1])


def structures():
    specs = {int(t["year"]):t for t in read("design/log/designs.csv")}
    changes = read("design/log/changes.csv")
    families = {r["id"]:r for r in read("design/log/compartments.psv", "|")}
    require(sorted(specs) == [2026] + list(range(2030, 2301, 10)), "Epoch list")
    require(len(changes) == len(specs)*len(families), "Missing years")
    for year, spec in specs.items():
        hits = [r for r in changes if int(r["year"]) == year]
        require({t["id"] for t in hits} == set(families), f"Missing types in {year}")
        require(sum(map(kg, hits)) == kg(spec), f"Bad epoch total in {year}")
        require(sum(kg(t)>0 for t in hits) == int(spec["activeBays"]), f"Bay count {year}")
        for t in hits:
            require(t["family"] == families[t["id"]]["family"] and t["system"] == families[t["id"]]["room"], t)
            require(abs(100*kg(t)/kg(spec)-float(t["percent"])) <= .000051, t)
        # This lower bound concerns ideal radiating area and idle waste only.
        q = float(spec["idleWasteMW"]) * 1e6
        area = q/(.88 * 5.670374419e-8 * (float(spec["hotK"])**4 - 3.**4))
        require(abs(area - 1e6 * float(spec["radiating_km2"])) <= .051, f"Area {year}")
    fleet = {r["key"]:r for r in read("design/plans/fleet.csv")}
    for rec in read("design/ships.psv", "|"):
        require(all(fleet[rec["key"]][k] == v for k, v in rec.items()), "Fleet export " + rec["key"])
    rows = read("design/plans/bays.csv")
    details = read("design/log/outfits.psv", "|")
    records = {(r["hull"],r["id"]):(r["fit"],r["response"]) for r in details}
    require(len(rows)==len(details)==len(records), "Outfit list")
    boxes = defaultdict(dict)
    for r in rows:
        k, i = r["hull"], r["id"]
        require(i not in boxes[k] and kg(r) > 0 and kg(r, "payload_t") >= 0, (k, i))
        require((r["fit"], r["response"])==records[k,i] and r["fit"] and r["response"], f"Outfit mismatch {k} {i}")
        obj = box(r)
        boxes[k][i] = obj
        for j, axis in enumerate(((1,0,0), (0,1,0), (0,0,1))):
            scale = float(fleet[k][("length", "height", "beam")[j]])
            require(abs(obj[0][j])+rad(obj, axis)<=.5*scale+.001, f"{k} {i} extends past axis {j}")
    present = {r["id"]:kg(r) for r in changes if r["year"]=="2300"}
    checks = 0
    for k, data in fleet.items():
        group = [r for r in rows if r["hull"] == k]
        require(len(group) == int(data["bays"]), f"Bad fitted count for {k}")
        require(sum(kg(r)+kg(r,"payload_t") for r in group) == kg(data), f"Bad mass for {k}")
        if k == "sound":
            require(present == {r["id"]:kg(r)+kg(r,"payload_t") for r in group}, "Historical endpoint")
        for (i, a), (j, b) in combinations(boxes[k].items(), 2):
            checks += 1
            require(separated(a,b), f"Overlapping allocation envelopes {k} {i}/{j}")
    payload = {(r["hull"],r["id"]):kg(r,"payload_t") for r in rows if kg(r,"payload_t")}
    expected = {("sound","13"):"needle", ("sound","25"):"pod", ("judge","13"):"razor"}
    require(payload.keys()==expected.keys(), "Nested cargo")
    weight = lambda k: kg(fleet[k])*int(fleet[k]["units"])
    for (ship, bay), cargo in expected.items():
        require(payload[ship,bay]*int(fleet[ship]["units"]) == weight(cargo), cargo)
    total = sum(weight(k) for k in fleet if k not in expected.values())
    require(total == sum(kg(r)*int(fleet[r["hull"]]["units"]) for r in rows), "Fleet mass double counted")
    bare = sum(kg(r) for r in rows if r["hull"]=="sound")
    require(bare == weight("ark"), "Tare")
    require(int(fleet["ark"]["crew"])*int(fleet["ark"]["units"]) == 96000, "Occupants")
    # A cell remains sealed through transfer. The final eight outbound units
    # still cost a full cycle when four of the twelve collars go idle.
    patients = int(fleet["ark"]["crew"])
    module = 16
    rows_per_axis = (20,10,10)
    allocated = boxes["ark"]["26"]
    cell_pitch = [2*q/count for q,count in zip(allocated[2], rows_per_axis)]
    require(math.prod(rows_per_axis)*module == patients, "Cell count")
    counts = Counter(i%12 for i in range(patients//module))
    require(sum(counts.values())==2000 and max(counts.values())*40 == 6680, "Collar schedule")
    print("Cradle cells", sum(counts.values()), "gross pitch in m", [round(u,3) for u in cell_pitch],
          "cells per collar", sorted(counts.values()), "optimistic transfer s", max(counts.values())*40)
    print("Compartment observations", len(changes), "hull types", len(fleet), "boxes", len(rows),
          "box pairs", checks, "idle area in 2300, km²", specs[2300]["radiating_km2"])
    print("Registered units", sum(int(r["units"]) for r in fleet.values()),
          "distinct mass, t", total//1000, "mobile only, t", (total-weight("gate"))//1000)
    return specs


def n01(code):
    return int.from_bytes(blake2b(code.encode(),digest_size=4).digest(), "big")/4294967296


def position(row):
    return tuple(float(row[t]) for t in "xyz")


def sol_rate(y):
    years = [2026,2080,2160,2230,2300]
    rates = [.007,0,-.001,.001,.001]
    i = next(i for i in range(4) if y<=years[i+1])
    return rates[i]+(rates[i+1]-rates[i])/(years[i+1]-years[i])*(y-years[i])


def galaxy(specs, check_sky):
    ports = {r["system"]:r for r in read("design/log/ports.csv")}
    catalogue = {p["id"]:k for k, p in ports.items()}
    require(len(ports)==len(catalogue), "Duplicate catalogue ids")
    events = read("design/log/ledger.csv")
    founders = {r["target"]:int(r["persons"]) for r in events if r["kind"]=="port"}
    actual = {(r["kind"], int(r["year"]), r["source"], r["target"]) for r in events}
    predicted = set()
    yports = defaultdict(list)
    for k, p in ports.items():
        seed, opens = int(p["seed"]), int(p["opens"])
        here = position(p)
        require(abs(math.dist(here, (0,0,0))-float(p["r_ly"]))<.0006, k)
        if k=="Sol":
            continue
        q = ports[p["via"]]
        require(q["id"]==p["parent"] and int(q["opens"])+8<=seed, f"Invalid parent {k}")
        dist = math.dist(here, position(q))
        require(abs(dist-float(p["hop_ly"])) < .0007 and dist <= float(specs[seed]["span"])+.0002, k)
        if abs(dist-round(dist)) > .0002:
            require(opens == seed+math.ceil(dist)+max(3,9-int(specs[seed]["drafts"])), f"Bad lag {k}")
        predicted.add(("seed", seed, p["via"], k))
        if opens<=2300:
            predicted.add(("port", opens, p["via"], k))
            yports[opens].append(k)
        else:
            require(int(p["people"])==0 and k not in founders, k)
    require(len(events)==len(actual) and actual==predicted, "Commissioning ledger")
    samples = defaultdict(dict)
    for s in read("design/log/decades.csv"):
        samples[int(s["year"])][catalogue[s["id"]]]=int(s["people"])
    reported = {int(r["year"]):r for r in read("design/log/census.csv")}
    require(set(reported)==set(range(2026,2301)), "Annual census")
    counts = Counter((int(p["seed"]),p["via"]) for p in ports.values() if p["via"])
    for (y, source), n in counts.items():
        require(n<=int(specs[y]["capacity"]), f"Local launch count {source} {y}")
    for y in specs:
        require(sum(n for (t,k),n in counts.items() if t==y)<=2*int(specs[y]["drafts"])**2,y)
    for y, row in reported.items():
        require(sum(int(p["opens"])<=y for p in ports.values())==int(row["ports"]),y)
        require(sum(int(p["seed"])<=y<int(p["opens"]) for p in ports.values())==int(row["underway"]),y)
        if y in samples:
            require(len(samples[y])==int(row["ports"]) and sum(samples[y].values())==int(row["sol"])+int(row["offworld"]),y)
    require(samples[2300]=={k:int(p["people"]) for k,p in ports.items() if int(p["opens"])<=2300}, "Final census")
    children=[k for k,p in ports.items() if p["via"]=="Rán"]
    active = [p for p in ports.values() if int(p["opens"])<=2300]
    crossed = sum(p["polity"]!=ports[p["via"]]["polity"] for p in active if p["via"])
    print("Founding links across 2300 political boundaries", crossed, "of", len(active)-1)
    for affiliation in sorted({p["polity"] for p in active}):
        members = [p for p in active if p["polity"]==affiliation]
        print(affiliation, "systems", len(members), "people beyond Sol",
              sum(int(p["people"]) for p in members if p["system"]!="Sol"))
    print("Annual census", len(reported), "events", len(actual), "Rán children", children)
    for hub in ("Sol","Sirius","Tau Ceti"):
        print("Rán to", hub, "ly", round(math.dist(position(ports["Rán"]),position(ports[hub])),4))
    if not check_sky:
        return
    # Independent calculation uses native catalogue records for the selected
    # ports. Rounding the exported grades before reuse changes the result.
    grades = {}
    with gzip.open(BASE/"research/data/stars.csv.gz","rt",encoding="utf-8") as f:
        for r in csv.DictReader(f):
            if r["id"] not in catalogue:
                continue
            k = catalogue[r["id"]]
            point = [(float(r[u])+300*float(r["v"+u] or 0))*LY for u in "xyz"]
            lum = float(r["lum"])
            if k=="Sol":
                point,lum = [0.,0.,0.], 1.
            require(max(abs(v-w) for v,w in zip(point,position(ports[k]))) < .000051, k)
            require(0<lum<=85 and math.hypot(*point)<=52, k)
            grades[k] = .22+.48*n01(r["id"])+.3*math.exp(-.72*abs(math.log10(lum)))
            require(abs(grades[k]-float(ports[k]["grade"])) <= .000051, k)
    require(grades.keys()==ports.keys(), "Missing HYG record")
    # Replay population flows from the port register with scalar arithmetic.
    initial = 8200000000
    people = {"Sol": initial}
    natural = 0
    solar_founders = solar_migrants = 0
    ran_gains = Counter()
    ran_peak = (0,0)
    first_home = None
    for y, row in sorted(reported.items()):
        e = specs[max(t for t in specs if t<=y)]
        for k,count in people.items():
            if y==2026:
                continue
            delta = round(count*sol_rate(y)) if k=="Sol" else round(count*.018*(1-.45*min(count/(2e6+grades[k]*1e7),1)))
            people[k] += delta
            natural += delta
            if k=="Rán":
                ran_gains["natural"] += delta
        for k in yports[y]:
            i = ports[k]["via"]
            moved = min(int(people[i]*.12),round(18000+45000*grades[k]))
            require(founders[k]==moved, f"Founder movement {k}")
            people[i] -= moved
            people[k] = moved
            if i=="Sol":
                solar_founders += moved
            if k=="Rán":
                ran_gains["founders"] = moved
                first_home = y
            if i=="Rán":
                ran_gains["local_departures"] -= moved
        if len(people)>1:
            budget = int(min(people["Sol"]*.00052,72000*int(e["drafts"])*int(e["capacity"])**2))
            weights = {k:grades[k]**2/(1+.0000011*n) for k,n in people.items() if k!="Sol"}
            base = math.fsum(weights.values())
            for k,w in weights.items():
                moved = int(budget*w/base)
                people["Sol"] -= moved
                people[k] += moved
                solar_migrants += moved
                if k=="Rán":
                    ran_gains["later"] += moved
                    ran_peak = max(ran_peak,(moved,y))
        require(sum(people.values())==initial+natural and min(people.values())>=0, "Ledger conservation")
        require(people["Sol"]==int(row["sol"]) and sum(people.values())-people["Sol"]==int(row["offworld"]), f"Population totals {y}")
        require(people.get("Rán",0)==int(row["ran"]), f"Rán census {y}")
        if y in samples:
            require(samples[y]==people, f"Population by settlement {y}")
            for source in people:
                slots = min(int(e["capacity"]),1+people[source]//1800000)
                if people[source]<30000:
                    slots = 0
                require(counts[y,source]<=slots, f"Population-dependent slots {y} {source}")
    print("New Sol emigrants", solar_founders+solar_migrants, "founders", solar_founders,
          "subsequent", solar_migrants, "net natural increase outside Sol",
          int(reported[2300]["offworld"])-solar_founders-solar_migrants)
    print("Rán", first_home, dict(ran_gains), "peak annual later arrivals", ran_peak)


def replay():
    # Start the two generators with an in-memory output sink. Existing files
    # remain untouched. Importing these modules performs no file writes.
    sys.path.insert(0, str(BASE / "src"))
    import lineage
    import diaspora
    output = {}
    def save(name, rows):
        out = io.StringIO()
        writer = csv.DictWriter(out,fieldnames=list(rows[0]))
        writer.writeheader()
        writer.writerows(rows)
        output[name] = out.getvalue().splitlines()
    lineage.save = diaspora.save = save
    with contextlib.redirect_stdout(io.StringIO()):
        lineage.main()
        diaspora.execute()
    for name, lines in output.items():
        reference = (BASE/"design"/name).read_text(encoding="utf-8").splitlines()
        require(lines==reference, f"Replay mismatch {name}")
    print("Regenerated table matches", len(output), "rows", sum(len(x)-1 for x in output.values()))


if __name__=="__main__":
    ap = argparse.ArgumentParser(description=__doc__)
    ap.add_argument("--replay",action="store_true")
    ap.add_argument("--sky",action="store_true")
    args = ap.parse_args()
    require(Path.cwd().resolve()==BASE, "Run from the project root")
    references()
    galaxy(structures(),args.sky)
    if args.replay:
        replay()
