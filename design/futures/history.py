#!/usr/bin/env python3
"""A closed, deterministic set of alternate qualification calendars for TARE.

Run with --check to verify public files without rewriting them. For tests of
the equations and independent data comparisons see verify.py. No third party
packages are needed. Only population.py uses the restored star catalogue.
"""
from __future__ import annotations
import argparse, csv, io, json, math
from collections import Counter
from pathlib import Path

HERE=Path(__file__).resolve().parent
DESIGN=HERE.parent
ROOT=DESIGN.parent
LOG=DESIGN/'log'
ENG=DESIGN/'engineering'
RESEARCH=ROOT/'research'/'constraints'
YEARS=(2026,*range(2030,2301,10))
REPORT=2300
INF=math.inf
SIGMA=5.670374419e-8
K=9.80665
EPS=.88

def read(path):
    with path.open(encoding='utf-8',newline='') as stream:
        rows=list(csv.DictReader(stream,delimiter='|' if path.suffix=='.psv' else ','))
    if not rows or any(None in row or None in row.values() for row in rows):
        raise ValueError(f'Missing or shifted columns in {path}')
    return rows

def keyed(path,key='key'):
    rows=read(path)
    tab={r[key]:r for r in rows}
    if len(tab)!=len(rows):
        raise ValueError(f'Duplicate {key} in {path}')
    return tab

def table(rows):
    data=io.StringIO()
    w=csv.DictWriter(data,list(rows[0]),lineterminator='\n')
    w.writeheader()
    w.writerows(rows)
    return data.getvalue()

def pr(x):
    if isinstance(x,float):
        return '' if not math.isfinite(x) else float(f'{x:.11g}')
    return x

def row(**items):
    return {k:pr(v) for k,v in items.items()}

nodes=keyed(HERE/'gates.psv')
tests=keyed(HERE/'trials.psv')
rules=keyed(HERE/'requirements.psv','id')
rooms=keyed(RESEARCH/'rooms.psv','id')
sources=keyed(RESEARCH/'sources.psv','id')
changes={(int(r['year']),r['id']):r for r in read(LOG/'changes.csv')}
era={int(r['year']):r for r in read(LOG/'designs.csv')}
transport={(r['delay'],int(r['year'])):r for r in read(HERE/'transport.csv')}
bench={r['key']:float(r['value']) for r in read(ENG/'results.csv')}
jet={r['key']:float(r['value']) for r in read(ENG/'propulsion/numbers.csv')}
ship=keyed(DESIGN/'plans/fleet.csv')
full={r['id']:r for r in read(DESIGN/'plans/bays.csv') if r['hull']=='sound'}

# Optional changes affect the listed installations, even where the comparison
# hardware is already unavailable. Phase and mass never move between rows.
options={
    'fast':'16 17 29','dual':'29 35', 'parallel':'06 09 23 30', 'dense':'01 03 11',
    'rapid':'01 03 04 05', 'vault':'04 08 10 11', 'charger':'04 07 08 11',
    'plasma':'01 02 03 05 06 09', 'spread':'01 02 03 24 36',
    'volume':'01 02 03 34 36', 'loss':'01 04 06 07 08 09', 'thin':'17 24',
}
# The two routes have identical acceptance tests for a laboratory or factory.
# They do not imply identical flight hardware or mobile reactor ratings.
def parents(key):
    return [x.split('/') for x in nodes[key]['needs'].split()]

def delay_for(dates):
    # Only the calendar for occupied projected transport changes. Keep the
    # reference rollout, route selection, return-light times, growth and skills.
    # The no-service row means no *passenger* settlement under these rules.
    lag=max(dates['pressure']-2140, dates['seed']-2130,0)
    if not math.isfinite(lag) or lag>170:
        return 'off'
    return str(10*math.ceil(lag/10))

def resolve(spec):
    omit=set(spec['remove'].split())
    grant=set(spec['grant'].split())
    delays={k:int(d) for k,d in (p.split(':') for p in spec['postpone'].split())}
    if (omit | grant | delays.keys())-nodes.keys():
        raise ValueError('Unrecognized intervention')
    if any(n not in options for n in grant) or omit&grant or any(d<0 for d in delays.values()):
        raise ValueError('Contradictory intervention')
    dates={}
    route={}
    for key,n in nodes.items():
        ready=[]
        selected=[]
        for group in parents(key):
            if not set(group)<=dates.keys():
                raise ValueError(f'Undeclared, cyclic or unordered input at {key}')
            best=min(group,key=dates.__getitem__)
            ready.append(dates[best])
            selected.append(best if dates[best]<INF else '/'.join(group))
        start=max(ready,default=0)
        completion=start+int(n['years'])
        date=max(int(n['earliest']),completion)+delays.get(key,0)
        if key=='ran':
            survey=transport[delay_for(dates),REPORT]
            date=max(date,int(survey['ran_open']) if survey['ran_open'] else INF,
                     int(survey['sirius_open']) if survey['sirius_open'] else INF)
        if key in omit or (n['kind']=='variant' and key not in grant):
            date=INF
        dates[key]=date
        route[key]=selected
    return dates,route

reference,_ref_paths=resolve(tests['screen'])

def area(mw,T):
    """Minimum direct area, km², given a uniform grey radiator and 3 K sky."""
    return mw/(EPS*SIGMA*(T**4-3**4))

def film_stress(delta_ppm):
    # MPa. Restrained equal biaxial response on a thick support. No length term.
    return 180000*delta_ppm*1e-6*200/(1-.25)

def demonstration(yr,d):
    ref=era[yr]
    have=lambda k:d[k]<=yr
    # Freeze mass and plant so the effect of a transport change stays visible.
    # Full power applied to a reference ion grid. No other ship loads.
    power=float(ref['electricMW'])*1e6
    mass=float(ref['tonnes'])*1000
    speed=20 if have('rapid') else 1
    current=20 if have('dense') else 1
    thrust=power*40e-6/speed
    beam=thrust/(jet['beam_density_N_m2']*speed*current)
    temp=float(ref['hotK'])
    if yr>=reference['highT'] and not have('highT'):
        temp=min(temp,1000.)
    # Illustrative pair of coupons, independent of ship inventory.
    mismatch=.1 if have('film') else 3.
    return row(ion_accel=thrust/mass,ion_area_m2=beam,ion_speed_km_s=3401*K*speed/1000,
               ion_density_x=(speed**2)*current,face_K=temp,
               direct_km2=area(float(ref['idleWasteMW']),temp),
               coupon_stress_MPa=film_stress(mismatch))

def assessment(yr,d):
    # A = no production allotment. X = outstanding test in the production
    # design. V = alternate installation. B = production assumptions still held.
    # Only difference tests apply. A future milestone is not a present failure.
    codes=''
    at_risk=0
    for i,r in rules.items():
        base=changes[yr,i]
        missing=any(reference[g]<=yr<d[g] for g in r['gates'].split())
        option=any(d[g]<=yr and i in ids.split() for g,ids in options.items())
        if float(base['tonnes'])==0:
            code='A'
        elif missing:
            code='X'
            at_risk+=round(1000*float(base['tonnes']))
        else:
            code='V' if option else 'B'
        codes+=code
    return codes,at_risk/1000

def thermal_replay(d):
    # An unchanged 307-second duty profile through latch even in branches that
    # could never build it. Bench comparisons have no implied admission to flight.
    have=lambda g:d[g]<=REPORT
    s=bench
    trial=demonstration(REPORT,d)
    temp=trial['face_K']
    cooling=s['fitted_low']/area(1000,temp)  # GW
    daily=float(era[REPORT]['idleWasteMW'])/1000
    load=daily+6
    deficit=max(0,load-cooling)*307/1000
    loss=.0045 if have('loss') else .0035
    debit=s['installed_gross']/(1-loss)-(1-loss)*s['installed_brake']
    heat=(s['installed_gross']*loss/(1-loss)+loss*s['installed_brake'])*1000
    heat+=s['cover']+deficit
    # Scale the same mechanical bound. Full recovery and the same components.
    bound=s['analytic']*(1-.0035)/(1-loss)
    heat_rate=bound*loss*1000
    usable=s['sound_bank']
    power=2000 if have('charger') else 100 # GW at the dock
    eta=.999 if have('charger') else .93
    store=480 if have('vault') else 24 # PJ
    circuit=60 if have('vault') else 3 # PW
    hours=store*1e6/(3600*power*eta)
    dock=load+power*(1-eta)
    # No rating increase is credited without its own external supply.
    # A first fill from zero is not a required full charge in every scenario.
    charged=min(store,72*3600*power*eta/1e6)
    excess=s['hot']+s['left']-(25*1.8 if have('parallel') else 0)-s['limit']
    # Test the same deposited-energy profile only if present. A deliberately
    # unavailable circuit must never be called proof that the ship survived.
    return row(loss_pct=100*loss,capacity_PJ=store,rate_PW=circuit,
               charged_PJ=charged,full_h=hours,dock_load_GW=dock,cool_GW=cooling,
               deficit_TJ=deficit,carrier_debit_PJ=debit,no_return_credit_PJ=s['installed_gross']/(1-loss),
               carrier_heat_TJ=heat,carrier_peak_PW=bound,peak_heat_TW=heat_rate,
               bank_margin_TJ=usable-heat,pulse_margin_TW=9-heat_rate,
               donor_over_GJ=excess)

def alternative(d):
    # An optimistic translation-only rival. Reactant is *additional* mass.
    demand=jet['integral_dv']
    mm=jet['dry_kg']
    extra=jet['added_kg']
    ion=demonstration(REPORT,d)
    u=ion['ion_speed_km_s']*1000
    eta=jet['ideal_ion_efficiency']
    prop=mm*math.expm1(demand/u)
    full=float(era[REPORT]['electricMW'])*1e6
    ideal=demand**2/(2*(1/mm-1/(mm+extra)))
    jet_energy=.5*u*u*prop
    width=int(d['spread']<=REPORT)
    shoulder=320*180*.90*(1+1.5*width)
    # Point-jet alternative from design/review/propulsion.py. Rounded up for
    # a conservative face check. Real apertures and feed still need redesign.
    return row(ion_added_Mt=prop/1e9,ion_power_PW=jet['peak_N']*u/(2*eta*1e15),
               ion_work_PJ=jet_energy/eta/1e15,
               ion_days=jet_energy/eta/full/86400,ideal_work_PJ=ideal/1e15,
               saddle_GN=jet['peak_N']/1e9*(.01 if d['volume']<=REPORT else 1),
               plasma_input_PJ=468.825010/.99,plasma_peak_PW=28.20390/.99,
               plasma_load_MPa=598.111e9/shoulder/1e6,plasma_area_m2=shoulder,
               plasma_retained_TJ=468.825010*(1/.99-1)*.01*1000)

def outcome(d,transport_row,q):
    def missing(*ks):
        return any(d[g]>REPORT for g in ks)
    # Screen the critical branches in story order. Passing the tests is no
    # proof that the same government forms or that a battle must take place.
    if missing('stress','pair'):
        return 'No paired exchange','The shortcut is absent. Keep a local industrial fleet and solve the emergency without an interstellar route.'
    if missing('project'):
        return 'No projected port','Paired rings may still exchange, but the first distant receiver needs delivery, braking and a return signal. The seeded route is absent.'
    if missing('pressure'):
        return 'Cargo only','The port can project equipment. No inhabited endpoint is admitted by this passenger model.'
    if not int(transport_row['ran']) or not int(transport_row['sirius']):
        return 'No inhabited Rán route','The inhabited endpoints do not coexist in time. The July withdrawal and this specific rescue have no stage.'
    if d['dual']<=REPORT:
        return 'Ice still in reserve','With the second custodian refusing the July withdrawal the reserve remains intact. The debris emergency survives. The need to sacrifice a carrier does not.'
    if missing('sight'):
        return 'No shared alignment','The shared reference, moving launch schedule and independent witness no longer qualify. The political dates also fail. Local controllers retain their own limited authority.'
    if missing('district','accord','districts') or d['district']>2250 or d['accord']>2260:
        return 'Rewrite the treaty','The inhabited network can exist without the stated political dates. Do not import a 2250 district or 2260 accord from another history.'
    if missing('reaction'):
        if d['plasma']<=REPORT:
            if q['plasma_load_MPa']>5:
                return 'Jet faces too small','The generous point-jet design passes stored work and peak power. Its most loaded shoulder exceeds the 5 MPa installation rule. The station also needs a separate reaction partner.'
            return 'New hull, unresolved station','Jet work, bus and shoulder loading fit these generous separate checks. Rebuild the hull, tanks, inertia and exhaust clearances. The original gate still lacks a reaction partner.'
        return 'No planetary traction','Keep the paired port calendar as a controlled comparison. Both the carrier and the gate need another way to exchange momentum. Earlier settlement would require a separately powered alternative terminal.'
    if missing('sight','shear','swarm'):
        return 'No shared alignment','The simultaneous reference and moving launch schedule no longer qualify. Local controllers can still act within their own limits.'
    if missing('loan','migrate'):
        return 'No covering transfer','The local hull can still carry protection. The districts cannot inherit the filmed cover while Sounding empties its launch galleries.'
    if missing('horizon'):
        return 'Different disposal route','Remove the disk, tidal handoff and disposal deadline unless another physical sink and constraint replace them.'
    if missing('fare'):
        return 'No certified fare','A port alone cannot accept the proposed dry body. The local support, dispatch and launch conditions must also be satisfied.'
    if q['bank_margin_TJ']<0 or q['pulse_margin_TW']<0 or q['dock_load_GW']>q['cool_GW']:
        return 'Thermal redesign','At the assumed duty the unchanged surface, buffer or transport circuit fails a check. Changing the exposure of the camera cannot change this limit.'
    if q['donor_over_GJ']<=0:
        return 'Weir can survive','The independent outlet prevents this overload in the local calculation. Re-stage the separation and all later actions that relied on the damaged return.'
    if d['seal']>REPORT:
        return 'Surface qualification open','Qualify a different support and film combination before claiming the original finish. No result here requires small visible scales.'
    if d['volume']<=REPORT:
        return 'Re-size the saddles','Most translational load bypasses the attachments. Rotation, local gradients, docking and the emergency load still demand their own designs.'
    if d['thin']<=REPORT:
        return 'Earlier quiet surface','The distinct finish is available earlier. It buys neither field cover nor a free acceleration.'
    if d['fast']<=REPORT:
        return 'Factory still sets the date','Faster machine design produces an industrial candidate in 2050. With the assumed independent 2080 factory floor the first mass orders and 2130 projected seed retain their dates.'
    if missing('fusion'):
        return 'Mobile plant unresolved','The fission yards can support a laboratory in this branch. They provide no qualification for the nominal 1.28 TW moving plant.'
    return 'Chronology can fit','The selected tests still permit the filmed timing. The chronology does not compel the institutions, the withdrawal or the decision to fight.'

def chronology():
    progress=[]
    calendars=[]
    outcomes=[]
    for key,spec in tests.items():
        d,paths=resolve(spec)
        method=delay_for(d)
        for g,n in nodes.items():
            if n['kind']=='variant' and d[g]==INF and g not in spec['grant'].split():
                continue
            dates=[d.get(a,INF) for a in paths[g]]
            before=reference[g]
            shift=d[g]-before if max(d[g],before)<INF else ''
            calendars.append(row(trial=key,gate=g,year=d[g],baseline=before,
                shift=shift,inputs=' '.join(paths[g]),last_input=max(dates,default='')))
        for y in YEARS:
            budget=era[y]
            sizes=demonstration(y,d)
            codes,at_risk=assessment(y,d)
            p=transport[method,y]
            progress.append(row(trial=key,year=y,delay=method,
                qualified=sum(y>=d[g] for g in nodes if nodes[g]['kind']!='variant'),
                waiting=sum(1 for g in nodes if reference[g]<=y<d[g]),
                rooms=codes,unqualified_t=at_risk,reference_t=int(budget['tonnes']),
                **sizes, **{k:int(p[k]) for k in ('ports','underway','offworld','ran','sirius')}))
        q=thermal_replay(d)|alternative(d)
        title,desc=outcome(d,p,q)
        outcomes.append(row(trial=key,title=title,detail=desc,
            ran_open=p['ran_open'],sirius_open=p['sirius_open'],
            assembly=d['district'],accord=d['accord'],fare=d['fare'],
            **q))
    return progress,calendars,outcomes

def omissions():
    # Remove each ordinary dependency alone. These are structural sensitivities
    # of the written model, not probabilities and not a security analysis.
    for gate,n in nodes.items():
        if n['kind'] in ('variant','reference','settlement'):
            continue
        d,_=resolve(dict(tests['screen'],remove=gate))
        lag=delay_for(d)
        p=transport[lag,REPORT]
        affected=[g for g in nodes if g!=gate and reference[g]<=REPORT<d[g]]
        reopened=[g for g in nodes if reference[g]<d[g]<=REPORT]
        code,m=assessment(REPORT,d)
        yield row(gate=gate,name=n['name'],downstream_missing=len(affected),
                  delayed=len(reopened),missing_rooms=code.count('X'),unqualified_t=m,
                  ports=p['ports'],ran=p['ran'],assembly=d['district'],fare=d['fare'],
                  missing=' '.join(affected),late=' '.join(reopened))

def questions():
    import re
    lines=(RESEARCH/'README.md').read_text(encoding='utf-8').splitlines()
    out={}
    for line in lines:
        if re.match(r'^\| 2[0-9]{3} \|',line):
            year,problem,answer=[x.strip() for x in line[1:-1].split('|')]
            # The indexed evidence remains linked from the department and gate.
            clean=lambda s:re.sub(r'\[([^]]+)\]\([^)]+\)',r'\1',s)
            out[int(year)]=[clean(problem),clean(answer)]
    return out

def data(a,b,c,h):
    gains={}
    for scenario in tests:
        gains[scenario]={
            'dates':{r['gate']:r['year'] for r in b if r['trial']==scenario},
            'path':{r['gate']:r['inputs'] for r in b if r['trial']==scenario},
            'rows':[r for r in a if r['trial']==scenario],
            'end':next(r for r in c if r['trial']==scenario)}
    gate={g:{**n,'extra':options.get(g,'')} for g,n in nodes.items()}
    conditions={i:{**rooms[i],**rules[i],
        'fit':full[i]['fit'],'response':full[i]['response'],
        'box':[float(full[i][k]) for k in ('x_m','y_m','z_m','dx_m','dy_m','dz_m')],
        'family':changes[REPORT,i]['family'],
        'steps':[[changes[y,i]['phase'],float(changes[y,i]['tonnes'])] for y in YEARS]}
        for i in rooms}
    use='installed_gross installed_brake fitted_low missing sound_bank cover analytic limit left hot fake_g hole free_gate gate_cost trim remain debit rate_threshold threshold'.split()
    values={k:bench[k] for k in use}
    contour=json.loads((ENG/'propulsion/projections.json').read_text(encoding='utf-8'))['sound'][:2]
    transport_rows={lag:[[int(v[k]) for k in ('ports','underway','offworld','ran','sirius')]+
                         [int(v[k]) if v[k] else 0 for k in ('ran_open','sirius_open')]
                         for v in (transport[lag,y] for y in YEARS)]
                    for lag in ('off',*(str(x) for x in range(0,180,10)))}
    coatings={x['hull']:[ship[x['hull']]['name'],*[float(x[k]) for k in
               ('skin_kg','stock_m2','exposure_m2','combined_se_m2','thermal_slots_pct','visible_lights_pct')]]
               for x in read(ENG/'skin_budget.csv')}
    turns=[{k:float(v) for k,v in r.items()} for r in read(HERE/'shoulder.csv')]
    return dict(turns=turns,transport=transport_rows,coatings=coatings,years=YEARS,gates=gate,tests=tests,runs=gains,rooms=conditions,sources=sources,
                epochs=era,guide=questions(),sensitivity={r['gate']:r for r in h},
                bench=values,shape=contour)

def outputs(with_page=True):
    a,b,c=chronology()
    h=list(omissions())
    result={'periods.csv':table(a),'calendar.csv':table(b),
            'consequences.csv':table(c),'omissions.csv':table(h)}
    if with_page:
        js=json.dumps(data(a,b,c,h),ensure_ascii=False,allow_nan=False,
                      separators=(',',':')).replace('<',r'\u003c')
        source=(HERE/'viewer.in').read_text(encoding='utf-8')
        if source.count('/*FUTURES_DATA*/')!=1:
            raise ValueError('Viewer template missing data binding')
        if source.count('/*COMBINE*/')!=1:
            raise ValueError('Missing interactive model')
        result['Futures.html']=source.replace('/*FUTURES_DATA*/',js).replace(
            '/*COMBINE*/',(HERE/'combine.js').read_text(encoding='utf-8'))
    return result

def main():
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--check',action='store_true',help='compare public files without writing')
    parser.add_argument('--tables',action='store_true',help='only the four derived CSV files')
    args=parser.parse_args()
    files=outputs(not args.tables)
    for name,body in files.items():
        path=HERE/name
        if args.check:
            if body!=path.read_text(encoding='utf-8'):
                raise SystemExit(f'{name} differs. Run python3 -B design/futures/history.py')
        else:
            path.write_text(body,encoding='utf-8')
    print(len(tests),'trials,',len(nodes),'qualifications,',len(tests)*len(rules)*len(YEARS),
          'department comparisons. Files',', '.join(files))

if __name__=='__main__':
    main()
