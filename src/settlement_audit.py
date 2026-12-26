#!/usr/bin/env python3
"""Pressure-test TARE's founding tree as a transport network.

Usage from the project root
    python3 -B src/settlement_audit.py --check
    python3 -B src/settlement_audit.py --catalogue --check

The first command uses only the Python standard library and the small committed
selection. The second also projects HYG 4.2 and verifies that selection. All
movement budgets, alignment costs and industrial examples are fictional.
"""
import argparse
from collections import Counter, defaultdict
import csv
import datetime as dt
import gzip
import hashlib
import io
import math
from pathlib import Path
import struct


ROOT = Path(__file__).resolve().parents[1]
DESIGN = ROOT / "design"
OUT = DESIGN / "review" / "colonies"
SOL, RAN, COURT, FAR = "Sol", "Rán", "Tau Ceti", "Sirius"
HUBS = [SOL, RAN, COURT]
BLOCS = ["Solar Compact", "Rán Assembly", "Neutral yards"]
YEARS = range(2026, 2301)


def read(path):
    with path.open(encoding="utf-8", newline="") as f:
        return list(csv.DictReader(f, delimiter="|" if path.suffix == ".psv" else ","))


def require(test, label):
    if not test:
        raise ValueError(str(label))


def emit(name, rows, check):
    out = io.StringIO()
    writer = csv.DictWriter(out, fieldnames=list(rows[0]), lineterminator="\n")
    writer.writeheader()
    writer.writerows(rows)
    path = OUT / name
    if check:
        require(path.read_text(encoding="utf-8") == out.getvalue(), f"{name} differs")
    else:
        path.parent.mkdir(exist_ok=True)
        path.write_text(out.getvalue(), encoding="utf-8")


def jitter(key):
    return int.from_bytes(hashlib.blake2b(key.encode(), digest_size=4).digest(), "big") / 2**32


def selection(ports):
    """Independent scalar HYG selection. Rank fixes the original polity tie-break."""
    archive = ROOT / "research/data/stars.csv.gz"
    candidates = []
    velocity = {}
    wanted = {r["id"] for r in ports.values()}
    with gzip.open(archive, "rt", encoding="utf-8") as fh:
        for r in csv.DictReader(fh):
            if float(r["dist"]) > 16:
                continue
            xyz = tuple((float(r[c])+300*float(r["v"+c] or 0))*3.26156378 for c in "xyz")
            label = r["proper"] or r["bf"] or r["gl"] or ("HIP "+r["hip"] if r["hip"] else "HYG "+r["id"])
            label = {"Rigil Kentaurus":"Alpha Centauri", "Toliman":"Alpha Centauri",
                     "Ran":RAN, "52Tau Cet":COURT}.get(label, label)
            light = float(r["lum"] or 0)
            if label == SOL:
                xyz, light = (0, 0, 0), 1
            if r["id"] in wanted:
                velocity[r["id"]] = tuple(float(r["v"+c] or 0)*3.26156378 for c in "xyz")
            if math.hypot(*xyz) <= 52 and 0 < light <= 85:
                candidates.append((label, xyz, light, r["id"]))
    chosen = []
    labels = set()
    for name, point, lumi, i in sorted(candidates, key=lambda a:-a[2]):
        if name in labels or any(math.dist(point, q[1]) < .45 for q in chosen):
            continue
        labels.add(name)
        chosen.append((name, point, lumi, i))
    require(len(chosen) == 987, "HYG sample")
    rows = []
    coords = {name:point for name, point, _, _ in chosen}
    def at_seed(star, year):
        if star == SOL:
            return (0., 0., 0.)
        v = velocity[ports[star]["id"]]
        return tuple(q+(year-2300)*t for q, t in zip(coords[star], v))

    for index, (name, point, lumi, i) in enumerate(sorted(chosen, key=lambda a:math.hypot(*a[1]))):
        if name not in ports:
            continue
        require(i == ports[name]["id"], f"HYG id {name}")
        require(max(abs(point[j]-float(ports[name][k])) for j, k in enumerate("xyz")) < .000051,
                f"HYG position {name}")
        grade = .22+.48*jitter(i)+.30*math.exp(-abs(math.log10(lumi))*.72)
        y, parent = int(ports[name]["seed"]), ports[name]["via"]
        dist = math.dist(at_seed(name, y), at_seed(parent, y)) if parent else 0.
        rows.append(dict(id=i, rank=index, grade=f"{grade:.14f}", at_seed_ly=f"{dist:.8f}"))
    require(len(rows) == len(ports), "selection completeness")
    return rows


def solar(y):
    curve = [(2026,.007), (2080,0), (2160,-.001), (2230,.001), (2300,.001)]
    for (a, p), (b, q) in zip(curve, curve[1:]):
        if a <= y <= b:
            return p+(q-p)/(b-a)*(y-a)
    raise ValueError(y)


def apportion(requests, cap):
    """Reduce a set of competing requests, with whole passengers on each leg."""
    total = sum(requests.values())
    if total <= cap:
        return requests
    grant = {s:n*cap//total for s, n in requests.items()}
    remainder = sorted(requests, key=lambda s:(-(requests[s]*cap % total), s))
    for s in remainder[:cap-sum(grant.values())]:
        grant[s] += 1
    require(sum(grant.values()) == cap, "ticket allocation")
    return grant


def runs(d, slots=0, tonnes=500):
    """Replay on fixed destinations, omitting projects that miss their launch tests.

    Each accepted route has a yearly capacity in the outward direction. 0 means
    unlimited. Founder transfers are local and use only the new route. Other
    travellers go from Sol and spend one allowance on every intervening leg.
    """
    cap = slots*(d.civil//tonnes) if slots else 10**15
    opened = {SOL}
    accepted = {SOL}
    pop = {SOL:8_200_000_000}
    net = 0
    legs, local, from_sol, downstream = {}, {}, {}, {}
    unmet = 0
    for y in YEARS:
        e = d.era(y)
        prev = pop.copy()
        for s, people in pop.items():
            if y == 2026:
                continue
            rate = solar(y) if s == SOL else .018*(1-.45*min(1, people/(2e6+1e7*d.grade[s])))
            delta = round(people*rate)
            pop[s] += delta
            net += delta
        initial = pop.copy()
        startup = Counter()
        for s in d.arrive[y]:
            if s not in accepted:
                continue
            origin = d.parent[s]
            n = min(int(pop[origin]*.12), round(18000+45000*d.grade[s]))
            require(n <= cap, f"No room for founders {s}")
            if not slots:
                require(n == d.founders[s], f"Founders {s}")
            pop[origin] -= n
            pop[s] = startup[s] = n
            opened.add(s)
        if len(pop) > 1:
            # Descendants are considered before parents to avoid wasting a
            # trunk reservation on a trip that an onward branch already refused.
            budget = int(min(pop[SOL]*.00052, 72000*int(e["drafts"])*int(e["capacity"])**2))
            active = [s for s in d.order if s in opened and s != SOL]
            score = {s:d.grade[s]**2/(1+.0000011*pop[s]) for s in active}
            norm = math.fsum(score.values())
            direct = {s:int(budget*score[s]/norm) for s in active}
            children = defaultdict(list)
            offer = {}
            for s in reversed(active):
                children[d.parent[s]].append(s)
                demand = direct[s]+sum(offer[k] for k in children[s])
                offer[s] = min(cap-startup[s], demand)
            boarded = {s:offer[s] for s in children[SOL]}
            residents = Counter()
            for s in active:
                ask = {s:direct[s], **{k:offer[k] for k in children[s]}}
                allot = apportion(ask, boarded[s])
                residents[s] = allot.pop(s)
                pop[s] += residents[s]
                boarded.update(allot)
                require(startup[s]+boarded[s] <= cap, ("Route limit", y, s))
            pop[SOL] -= sum(residents.values())
            unmet += sum(direct.values()) - sum(residents.values())
            flows = {s:boarded[s]+startup[s] for s in active}
            # Validate both mass continuity and passenger-hop multiplicity.
            require(sum(flows.values()) == sum(residents[s]*d.depth[s]+startup[s] for s in active),
                    ("Leg balance", y))
            for s in pop:
                require(pop[s]-initial.get(s, 0) == flows.get(s, 0)-sum(flows[k] for k in children[s]),
                        ("Local conservation", y, s))
            require(min(pop.values()) >= 0 and sum(pop.values()) == 8_200_000_000+net,
                    ("Population balance", y))
            legs[y] = flows
            local[y] = startup
            from_sol[y] = residents
            # Ordinary imports for people already there, on every hop from Sol.
            catchment = Counter(prev)
            for s in reversed(active):
                catchment[d.parent[s]] += catchment[s]
            downstream[y] = catchment
        # Keep seed priorities fixed as published. A rejected launch removes
        # its future subtree. There is no reassignment to a different star.
        starts = Counter()
        for s in d.seed[y]:
            origin = d.parent[s]
            if origin not in opened or pop[origin] < 30000 or d.opens[origin]+8 > y:
                continue
            if starts[origin] >= min(int(e["capacity"]), 1+pop[origin]//1_800_000):
                continue
            starts[origin] += 1
            accepted.add(s)
        if not slots:
            q = d.census[y]
            require((len(pop), pop[SOL], sum(pop.values())-pop[SOL], pop.get(RAN, 0)) ==
                    tuple(int(q[k]) for k in ("ports", "sol", "offworld", "ran")),
                    ("Annual census", y))
            if y in d.samples:
                require(pop == d.samples[y], ("Decennial census", y))
    if not slots:
        require(accepted == d.ports.keys() and opened == d.active.keys(), "Seed calendar")
    pulse = max((n, y, s) for y, row in legs.items() for s, n in row.items())
    summary = dict(slots_per_year=slots or "open", tonnes_per_person=tonnes,
                   annual_seats=cap if slots else "", open_ports=len(pop), pending=len(accepted-opened),
                   offworld=sum(pop.values())-pop[SOL], ran=pop.get(RAN, 0), sirius=pop.get(FAR, 0),
                   requests_missed=unmet, passenger_legs=sum(sum(row.values()) for row in legs.values()),
                   peak_seats=pulse[0], peak_year=pulse[1], peak_route_to=pulse[2])
    return summary, legs, local, from_sol, downstream


class Inputs:
    def __init__(self, check, catalogue):
        def log(file):
            return read(DESIGN / "log" / file)

        self.ports = {s["system"]:s for s in log("ports.csv")}
        self.mech = {r["key"]:float(r["value"]) for r in read(DESIGN / "engineering" / "results.csv")}
        self.opens = {k:int(v["opens"]) for k, v in self.ports.items()}
        self.active = {k:r for k, r in self.ports.items() if self.opens[k] <= 2300}
        self.parent = {k:r["via"] for k, r in self.ports.items()}
        self.xyz = {s:tuple(float(r[k]) for k in "xyz") for s, r in self.ports.items()}
        self.path = {}
        for s in self.ports:
            path = [s]
            while path[-1] != SOL:
                origin = self.parent[path[-1]]
                require(origin in self.ports and origin not in path, "Founder cycle")
                path.append(origin)
            self.path[s] = path
        self.depth = {s:len(p)-1 for s, p in self.path.items()}
        self.order = sorted(self.active, key=self.depth.get)
        self.census = {int(r["year"]):r for r in log("census.csv")}
        self.epochs = {int(r["year"]):r for r in log("epochs.psv")}
        self.seed, self.arrive, self.samples = defaultdict(list), defaultdict(list), defaultdict(dict)
        self.founders = {}
        index = {row["id"]:s for s, row in self.ports.items()}
        require(len(index) == len(self.ports), "Unique HYG rows")
        self.ports_by_id = index
        for e in log("ledger.csv"):
            s = e["target"]
            if e["kind"] == "seed":
                self.seed[int(e["year"])].append(s)
            else:
                self.arrive[int(e["year"])].append(s)
                self.founders[s] = int(e["persons"])
        for row in log("decades.csv"):
            self.samples[int(row["year"])][index[row["id"]]] = int(row["people"])
        selected = selection(self.ports) if catalogue else read(OUT / "sites.csv")
        if catalogue:
            emit("sites.csv", selected, check)
        require({row["id"] for row in selected} == index.keys(), "Selection table")
        self.grade = {index[r["id"]]:float(r["grade"]) for r in selected}
        self.rank = {index[r["id"]]:int(r["rank"]) for r in selected}
        require(all(abs(self.grade[k]-float(r["grade"])) <= .00005
                    for k, r in self.ports.items()), "Inconsistent site grade")
        self.fleet = {r["key"]:r for r in read(DESIGN / "ships.psv")}
        self.civil = int(self.fleet["ark"]["tonnes"])*int(self.fleet["ark"]["units"])
        self.seats = int(self.fleet["ark"]["crew"])*int(self.fleet["ark"]["units"])
        require(self.civil == 48_000_000 and self.seats == 96_000, "Civil allowance")

    def era(self, year):
        return self.epochs[max(k for k in self.epochs if k <= year)]

    def direct(self, a, b):
        return math.dist(self.xyz[a], self.xyz[b])

    def route(self, a, b):
        x, y = self.path[a], self.path[b]
        hub = next(s for s in x if s in y)
        return x[:x.index(hub)+1]+list(reversed(y[:y.index(hub)]))

    def routed(self, a, b):
        p = self.route(a, b)
        return sum(self.direct(i, j) for i, j in zip(p, p[1:]))


def new_price(d, key, routed=0, ran_fee=0):
    cost = []
    for j, (hub, scale) in enumerate(zip(HUBS, [.87, .93, 1.14])):
        length = (1-routed)*d.direct(key, hub)+routed*d.routed(key, hub)
        cost.append(length*scale+3*jitter(f"c{j}{d.rank[key]}")+(ran_fee if j == 1 else 0))
    return cost


def policy(d, check):
    """Change either the cost basis or the signing fee, keeping every census."""
    rows = []
    for routed, fee in [(0, 0), (0, .13), (0, .14), (0, .25), (.1, 0), (.5, 0), (1, 0)]:
        alignment = {}
        for s, p in d.active.items():
            values = new_price(d, s, routed, fee)
            alignment[s] = HUBS.index(s) if s in HUBS else values.index(min(values))
            if routed == fee == 0:
                require(BLOCS[alignment[s]] == p["polity"], f"Affiliation {s}")
        counts = Counter(alignment.values())
        population = Counter()
        for s in d.order[1:]:
            population[alignment[s]] += int(d.active[s]["people"])
        rows.append(dict(routed_weight=routed, assembly_fee=fee,
                         compact_systems=counts[0], assembly_systems=counts[1],
                         neutral_systems=counts[2], compact_ex_sol=population[0],
                         assembly_people=population[1], neutral_people=population[2],
                         switched=sum(BLOCS[j] != d.active[s]["polity"] for s, j in alignment.items()),
                         border_legs=sum(alignment[s] != alignment[d.parent[s]] for s in d.order[1:]),
                         sirius=BLOCS[alignment[FAR]]))
    emit("affiliation.csv", rows, check)
    near = []
    for s in sorted(d.order, key=lambda k:d.direct(k, RAN)):
        dist = d.direct(s, RAN)
        if s == RAN or dist > float(d.era(2300)["span"]):
            continue
        values = new_price(d, s)
        route = d.route(RAN, s)
        near.append(dict(system=s, polity=d.active[s]["polity"], direct_ly=round(dist, 5),
                         via_founders_ly=round(d.routed(s, RAN), 5), path=" → ".join(route),
                         route_hops=len(route)-1,
                         sol_cost=round(values[0], 5), assembly_cost=round(values[1], 5),
                         neutral_cost=round(values[2], 5),
                         earliest_new_link=2300+math.ceil(dist)+max(3, 9-int(d.era(2300)["drafts"]))))
    emit("neighbours.csv", near, check)
    drift = []
    for sample in read(OUT / "sites.csv"):
        s = d.ports_by_id[sample["id"]]
        if s == SOL:
            continue
        year = int(d.ports[s]["seed"])
        original = d.direct(s, d.parent[s])
        projected = float(sample["at_seed_ly"])
        span = float(d.era(year)["span"])
        shift = year+math.ceil(projected)+max(3, 9-int(d.era(year)["drafts"]))-d.opens[s]
        drift.append(dict(destination=s, seed=year, hop_2300_ly=round(original, 6),
                          hop_at_seed_ly=projected, spare_ly=round(span-projected, 7),
                          shift_y=shift))
    rows = sorted(drift, key=lambda r:r["spare_ly"])
    require(rows[0]["spare_ly"] >= 0, "At least one historical launch outside range")
    emit("drift.csv", [r for i, r in enumerate(rows) if i < 5 or r["shift_y"] or
                       abs(r["hop_at_seed_ly"]-r["hop_2300_ly"]) > .05], check)


def distribution(d, flows, residents, tonnes, imports, remote_pct):
    """For a common year, mass is in kg. Every kg paid for at the departure node
    needs another kg of reserve. A fixed share of that reserve comes from Sol.
    The rest is local. Round *up* to the kg when importing fractional charges.
    """
    send = {}
    upstream, reserve = Counter(), Counter()
    for s in reversed(d.order[1:]):
        if s not in flows:
            continue
        kg = tonnes*1000*flows[s]+imports*residents[s]
        send[s] = kg+upstream[s]
        item = (remote_pct*send[s]+99)//100
        # Upstream imports already include all deeper descendants' reserves.
        # At Sol itself there is no prior leg on which to import ballast.
        origin = d.parent[s]
        upstream[origin] += upstream[s]+(item if origin != SOL else 0)
        reserve[origin] += send[s]
    require(sum(send.values()) == sum(reserve.values()), "Equal ballast")
    # Verify the root debit against independent per-depth accounting at endpoints.
    if remote_pct in (0, 100):
        check = 0
        for s in flows:
            factor = 1 if d.depth[s] == 1 else (2**(d.depth[s]-2) if remote_pct else 0)
            check += factor*(1000*tonnes*flows[s]+imports*residents[s])
        require(reserve[SOL] == check, f"Root debit test {remote_pct}")
    return send, reserve


def calendar(d, mass, year):
    """One serial dock at each node, many partner links, all transfers outward.

    Let a branch receive its full order before making any further deliveries.
    Sister branches can then work in parallel. The parent serves its branches
    in order of decreasing tail duration. Each batch takes one fixed interval.
    """
    limit = 1000*min(int(d.era(year)["tonnes"]), d.civil)
    jobs = {s:(v+limit-1)//limit for s, v in mass.items()}
    graph = defaultdict(list)
    for s in mass:
        graph[d.parent[s]].append(s)
    tail = {}
    for s in reversed(d.order):
        tail[s] = elapsed = 0
        graph[s].sort(key=tail.get, reverse=True)
        for k in graph[s]:
            elapsed += jobs[k]
            tail[s] = max(tail[s], elapsed+tail[k])
    # Construct all intervals, then test independently for end-point conflicts.
    start, end = {}, {SOL:0}
    used = defaultdict(list)
    for s in d.order:
        if not graph[s]:
            continue
        ready = end[s]
        for k in graph[s]:
            start[k] = ready
            ready += jobs[k]
            end[k] = ready
            for i in (s, k):
                used[i].append((start[k], end[k]))
    for u in used.values():
        seq = sorted(u)
        require(all(a[1] <= b[0] for a, b in zip(seq, seq[1:])), "Dock collision")
    require(tail[SOL] == max(end.values()), "Branch timetable")
    return jobs, start, end


def reserve_appointments(d, year, counts, starts, ends):
    """Allow four arbitrary reserved quarters from the treaty on. In 2300
    reserve another block for the advanced departure. Track both terminals."""
    blocks = [2, 7, 11, 16]+([18] if year == 2300 else [])
    occupied = {s:{} for s in d.active}
    for s in [RAN, FAR]:
        for i in blocks:
            occupied[s][i] = "Reserved"
    ready = {SOL:0}
    for target in sorted(counts, key=lambda z:(starts[z], ends[z], d.rank[z])):
        origin = d.parent[target]
        i = ready[origin]+1
        while True:
            interval = range(i, i+counts[target])
            if all(j not in occupied[x] for x in (origin, target) for j in interval):
                break
            i += 1
        for j in interval:
            occupied[origin][j] = "To "+target
            occupied[target][j] = "From "+origin
        ready[target] = i+counts[target]-1
    require(max(ready.values()) <= 18, f"Quarterly conflicts in {year}")
    return dict(year=year, final_batch=max(ready.values()), sirius_receives=ready[FAR],
                ran_receives=ready[RAN], **{f"slot_{i:02}":occupied[FAR].get(i, "") for i in range(1, 19)})


def shipping(d, result, check):
    summary, legs, local, immigrants, previous = result
    annual, reserved = [], []
    peak = {}
    child_sets = defaultdict(set)
    for k, path in d.path.items():
        if k in d.active:
            for s in path:
                child_sets[s].add(k)
    for y, flow in legs.items():
        for s, n in flow.items():
            peak[s] = max(peak.get(s, (0, 0)), (n, y))
        ordinary, ballast = distribution(d, flow, previous[y], 50, 100, 0)
        jobs, start, end = calendar(d, ordinary, y)
        if y >= 2260:
            reserved.append(reserve_appointments(d, y, jobs, start, end))
        allowance = min(int(d.era(y)["tonnes"]), d.civil)
        charge = d.mech["gate_cost"]*1e6*allowance/d.civil/(20*86400*.93)
        annual.append(dict(year=y, direct_migrants=sum(immigrants[y].values()),
                           local_founders=sum(local[y].values()), sol_departures=sum(
                               n for s, n in flow.items() if d.parent[s] == SOL),
                           passenger_legs=sum(flow.values()), peak_people=max(flow.values()),
                           peak_to=max(flow, key=flow.get), sirius_to_ran=flow.get(RAN, 0),
                           cargo_t=round(sum(ordinary.values())/1000, 3),
                           annual_sol_ballast_t=round(ballast[SOL]/1000, 3),
                           slot_mass_t=allowance, max_cycle_GW=round(charge, 5),
                           equivalent_generators=round(1000*charge/float(d.era(y)["electricMW"]), 6),
                           loads=sum(jobs.values()), peak_slots_on_one_route=max(jobs.values()),
                           schedule_intervals=max(end.values())))
    emit("years.csv", annual, check)
    emit("appointments.csv", reserved, check)
    require(sum(r["passenger_legs"] for r in annual) == summary["passenger_legs"], "Leg sum")
    require(sum(r["sol_departures"] for r in annual) == 330_942_027, "Origin total")

    today = []
    for s in d.order[1:]:
        subtree = child_sets[s]
        pop = sum(int(d.active[k]["people"]) for k in subtree)
        aligned = sum(int(d.active[k]["people"]) for k in subtree if d.active[k]["polity"] == BLOCS[1])
        today.append(dict(origin=d.parent[s], destination=s, depth=d.depth[s],
                          polity=d.active[s]["polity"], open=d.opens[s], subtree=len(subtree),
                          people_downstream=pop, assembly_downstream=aligned,
                          previous_downstream=previous[2300][s],
                          total_people_crossed=sum(flow.get(s, 0) for flow in legs.values()),
                          peak_people=peak[s][0], peak_year=peak[s][1],
                          incoming=legs[2300][s], settle_here=immigrants[2300][s]+local[2300][s],
                          forward=legs[2300][s]-immigrants[2300][s]-local[2300][s],
                          gross_t=ordinary[s]/1000,
                          slots=jobs[s], first_slot=end[s]-jobs[s]+1, last_slot=end[s]))
    emit("routes.csv", today, check)

    prices = []
    for t, imp, pct in [(50, 0, 0), (50, 100, 0), (50, 500, 0), (50, 1000, 0),
                        (50, 100, 10), (50, 100, 11), (50, 100, 12), (50, 100, 25),
                        (50, 100, 50), (50, 100, 100), (500, 100, 0), (500, 100, 100)]:
        times = []
        for y, flow in legs.items():
            sent, owed = distribution(d, flow, previous[y], t, imp, pct)
            count, _, end = calendar(d, sent, y)
            times.append((max(end.values()), y))
        m, at = max(times)
        prices.append(dict(tonnes_per_passenger=t, import_kg_per_resident=imp,
                           imported_ballast_pct=pct, ballast_Mt=round(sum(sent.values())/1e9, 6),
                           sol_ballast_Mt=round(owed[SOL]/1e9, 6),
                           peak_to=max(sent, key=sent.get), peak_Mt=round(max(sent.values())/1e9, 6),
                           legs_over_four=sum(k > 4 for k in count.values()),
                           loads=sum(count.values()), schedule_intervals=max(end.values()),
                           longest_schedule=m, limiting_year=at, max_days_per_interval=round(365/m, 5)))
    emit("trade.csv", prices, check)


def hold(d, check, mesh):
    """Crossing, nominal fallback, and a possible expedited flight in one orbital plane."""
    mech = d.mech
    arc = {r["quantity"]:float(r["value"]) for r in read(DESIGN / "review" / "ReturnArc.csv")}
    mu = arc["Planet gravitational parameter"]
    radius = round(arc["Return radius"])
    require(abs(mech["mu"]*1e-9-mu) < .01, "Planet mass parameter")
    r1, r2 = radius, radius+100
    v = math.sqrt(mu/r1)
    omega = v/r1
    op = math.sqrt(mu/r2**3)
    a = .5*(r1+r2)
    period, coast = math.tau/omega, math.tau*math.sqrt(a**3/mu)
    n = 12
    phi = n*math.tau*((a/r1)**1.5-1)
    dv_low = math.sqrt(mu*(2/r1-1/a))-v
    dv_high = math.sqrt(mu/r2)-math.sqrt(mu*(2/r2-1/a))
    day = 86400
    proof = 18*day
    draw, storm = dt.datetime(2300, 7, 11), dt.datetime(2300, 8, 3)
    plan = []
    for laps in [n]+list(range(n-1)):
        # Transfer up to a circular drift orbit and back by two half-ellipses.
        # The two burns on the high circle vanish on the free-coast itinerary.
        at_high = 0 if laps == n else (phi-(laps+1)*(coast*omega-math.tau))/(omega-op)
        if abs(at_high) < 1e-5:
            at_high = 0
        require(at_high >= 0, f"Coast duration {laps}")
        flight = (laps+(1 if laps < n else 0))*coast+at_high
        error = math.remainder(phi+op*at_high-omega*flight, math.tau)*radius*1000
        require(abs(error) < .01, f"Phase closure {laps}")
        dv = 2*(dv_low+(dv_high if at_high else 0))
        eta = draw+dt.timedelta(seconds=proof+flight)
        plan.append(dict(complete_low_laps=laps, high_drift_h=round(at_high/3600, 6),
                         dv_ms=round(1000*dv, 5), after_proof_d=round(flight/day, 6),
                         after_draw_d=round((proof+flight)/day, 6),
                         example_utc=eta.isoformat(timespec="seconds"),
                         hours_before_deadline=round((storm-eta).total_seconds()/3600, 4)))
    emit("delivery.csv", plan, check)

    def where(elapsed):
        e = (r2-r1)/(r1+r2)
        mean = math.tau*elapsed/coast
        angle = mean
        for _ in range(6):
            angle += (mean-(angle-e*math.sin(angle)))/(1-e*math.cos(angle))
        true = math.atan2(math.sqrt(1-e*e)*math.sin(angle), math.cos(angle)-e)
        r = a*(1-e*math.cos(angle))
        delta = phi+true-omega*elapsed
        return math.hypot(r*math.cos(delta)-radius, r*math.sin(delta))

    # The actual port is at high latitude on 3 August. The two nodes, unlike
    # its release site, intersect the band of ice. Check the gap in the source.
    code = (ROOT / "src" / "heavens.inl").read_text(encoding="utf-8")
    require("ramp(.002f,.003f,std::abs(x-2.49f))" in code, "Ring-lane assumptions changed")
    i = math.radians(mech["inclination"])
    pole = (.182, .976, -.12)
    dot = lambda x, y: sum(u*v for u, v in zip(x, y))
    rv = [tuple(arc[f"Port {name} at forecast {k}"] for k in "XYZ")
          for name in ("position", "velocity")]
    until = math.atan2(dot(rv[0], pole)*omega, -dot(rv[1], pole))/omega
    dv = 2*v*math.sin(.5*i)
    require(abs(omega-mech["orbit"]) < 1.e-10 and abs(v-mech["speed"]) < 1.e-6, "Circular orbit")

    envelope = lambda k: .5*math.hypot(*(int(d.fleet[k][dim]) for dim in ("length", "beam", "height")))/1000
    data = []

    def report(what, number, unit):
        data.append(dict(measurement=what, value=f"{number:.7f}", unit=unit))

    report("Orbit period", period, "s")
    report("Hours between node crossings", period/7200, "h")
    report("Next node after T+0", (arc["Forecast after opening"]+until)/3600, "h")
    report("Relative circular encounter speed", dv, "km/s")
    report("Impact per tonne", .5*dv**2, "GJ/t")
    report("Gap half width", 60000*.002, "km")
    report("Gate circumsphere", envelope("gate"), "km")
    report("Nominal yard lead", phi*r1, "km")
    report("Low impulse", dv_low*1000, "m/s")
    report("High impulse", dv_high*1000, "m/s")
    report("High circular drift", r1*(omega-op)*1000, "m/s")
    report("Nominal range at test without hold", where(5*day), "km")
    report("Range at end of sixth lap", where(6*coast), "km")
    report("Range at end of seventh lap", where(7*coast), "km")
    incoming = [arc[f"Incoming relative velocity {k}"] for k in "XYZ"]
    for laps in [6, 7, 8]:
        phase = phi-laps*(omega*coast-math.tau)
        delta = tuple((math.cos(phase)-1)*x+math.sin(phase)*y/omega for x, y in zip(*rv))
        projection = math.sqrt(dot(delta, delta)-dot(delta, incoming)**2/dot(incoming, incoming))
        report(f"Transverse offset at forecast if parked after {laps} laps", projection, "km")
    report("Hours between lap seven and scheduled scale", (5*day-7*coast)/3600, "h")
    report("Mean annual capacity at 18 days per frame", 365/18, "frames")
    report("Minimum processing rate for one frame over proof", d.civil/(18*day), "t/s")
    report("Nominal work to raise orbital energy", mu*1.e6*d.civil*1000*(1/r1-1/a)/2e15, "PJ")
    report("Priority work to raise orbital energy", mu*1.e6*d.civil*1000*(1/r1-1/r2)/2e15, "PJ")
    report("Tonnes per second for four heavy frames per year", 4*d.civil/(365*day), "t/s")
    for n in (1, 4):
        report(f"Average electrical precharge over year for {n} heavy stroke(s)",
               n*mech["gate_cost"]*1e6/(365*day*.93), "GW")
    # Fitted length and transverse factors relative to the unscaled metre sketch.
    # Estimate gross capacity of the frosted volume. It is a bounded exterior.
    sx, sy, sz = 1.000343007, .994750648, .994750648
    vol = 144/2*math.sin(math.tau/144)*(82.673**2)*sy*sz*2400*sx
    report("Frosted envelope", vol, "m³")
    if mesh:
        verify_volume(vol)
    for rho in (917, 918.288, 930):
        report(f"Remaining cage budget at {rho} kg per cubic metre", d.civil-vol*rho/1000, "t")
    for flag in BLOCS[:2]:
        mass = sum(int(r["units"])*int(r["tonnes"]) for k, r in d.fleet.items()
                   if r["flag"] == flag and k not in ("pod", "needle", "razor"))
        report(flag+" first-line ships", mass, "t")
    emit("yard.csv", data, check)


def verify_volume(volume):
    """Measure high-detail FROST faces directly, independent of sketch dimensions."""
    with (ROOT / "workshop" / "meshes" / "cage2.dat").open("rb") as f:
        count = lambda: struct.unpack("<I", f.read(4))[0]
        f.read(24)
        require(count() == 1, "Ice assembly changed")
        f.read(32)
        vertices = list(struct.iter_unpack("<3f", f.read(count()*12)))
        faces = list(struct.iter_unpack("<3I", f.read(count()*12)))
        finishes = list(struct.iter_unpack("<2H", f.read(count()*4)))
    included = [tri for tri, (paint, _) in zip(faces, finishes) if paint == 14]
    require(len(included) == 572, "Frosted faces")
    edges = Counter()
    def six_volume(tri):
        a, b, c = [vertices[k] for k in tri]
        for i, j in zip(tri, tri[1:]+tri[:1]):
            edges[i, j] += 1
        return sum(a[i]*(b[i-2]*c[i-1]-b[i-1]*c[i-2]) for i in range(3))

    actual = math.fsum(six_volume(t) for t in included)*1.e9/6
    require(all(n == edges[b, a] == 1 for (a, b), n in edges.items()), "Frosted volume is open")
    require(abs(actual-volume) < 15, "Frosted volume differs")
    print(f"Closed frost surface. {actual:,.1f} cubic metres.")


def foundries(d, check):
    """Compare machine stock with a local population and scenario yard bill."""
    output = []
    for first in [2260, 2280]:
        duration = 2300-first
        years = sum(int(d.census[y]["ran"]) for y in range(first, 2300))
        base = sum(int(v["tonnes"])*int(v["units"]) for k, v in d.fleet.items()
                   if (v["flag"] == BLOCS[1] or k in ("gate", "ark")) and k not in ("pod", "needle"))
        for cycles in [0, 1, 4]:
            fuel = d.civil*cycles*duration
            # Compare all stock at the same illustrative industrial intensity.
            # Ice is priced separately. No claim of industrial equivalence.
            for gigajoules in [20.89, 100]:
                for ice_gj in [1, 10] if cycles else [0]:
                    seconds = duration*365*86400
                    fab = (base*gigajoules+fuel*ice_gj)/seconds
                    power = cycles*d.mech["gate_cost"]*1e6/(365*86400*.93)
                    output.append(dict(start=first, resident_years=years, cycles_per_year=cycles,
                                       stock_t=base, ballast_t=fuel,
                                       annual_t_per_capita=round((base+fuel)/years, 4),
                                       stock_GJ_per_t=gigajoules, ballast_GJ_per_t=ice_gj,
                                       factory_GW=round(fab, 4), precharge_GW=round(power, 4),
                                       total_GW=round(fab+power, 4),
                                       average_kW_per_capita=round((fab+power)*1e6*duration/years, 3)))
    emit("industry.csv", output, check)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--check", action="store_true", help="compare without writing")
    parser.add_argument("--catalogue", action="store_true", help="verify reduced HYG file against full archive")
    parser.add_argument("--mesh", action="store_true", help="compare ice capacity with the fitted 3D asset")
    args = parser.parse_args()
    d = Inputs(args.check, args.catalogue)
    result = runs(d)
    rows = [result[0]]
    for t, options in [(500, [4, 8, 12, 16, 23, 24]), (100, [4]), (86, [4]), (85, [4]), (50, [1, 4])]:
        for slots in options:
            rows.append(runs(d, slots, t)[0])
    require(all(r["offworld"] == rows[0]["offworld"] and r["requests_missed"] == 0
                for r in rows if r["annual_seats"] and r["annual_seats"] >= rows[0]["peak_seats"]),
            "Recovered capacity")
    emit("migration.csv", rows, args.check)
    policy(d, args.check)
    shipping(d, result, args.check)
    hold(d, args.check, args.mesh)
    foundries(d, args.check)
    print(f"{len(d.active)-1} active routes. {result[0]['passenger_legs']:,} passenger-legs.")
    print(f"{len(rows)} migration runs. {rows[1]['offworld']:,} beyond Sol with four heavy slots per route.")


if __name__ == "__main__":
    main()
