#!/usr/bin/env python3
"""Independent checks on schedules, shadow prices, population and thresholds."""
from __future__ import annotations
import math, argparse, re
import history as h

def need(ok,why):
    if not ok:
        raise AssertionError(why)

def close(a,b,why,rtol=2e-8,atol=1e-9):
    need(math.isclose(float(a),float(b),rel_tol=rtol,abs_tol=atol),f'{why}: {a} vs {b}')

def schedules():
    need(len(h.questions())==29 and set(h.questions())==set(h.YEARS),'coverage of acceptance questions')
    need(set(h.era)==set(h.YEARS),'all production dates')
    need(len(h.transport)==19*29,'transport coverage')
    need(len(h.sources)==95 and len(h.rooms)==len(h.rules)==36,'evidence coverage')
    need(set(h.options)=={k for k,m in h.nodes.items() if m['kind']=='variant'},'all alternative gates used')
    used=set()
    for e in list(h.nodes.values())+list(h.rooms.values()):
        for k in e['evidence'].split():
            need(k in h.sources and h.sources[k]['url'].startswith('https://'),f'publisher link for {k}')
            used.add(k)
    need(used==set(h.sources),'unused references')
    for key,s in h.tests.items():
        d,r=h.resolve(s)
        survey=h.transport[h.delay_for(d),2300]
        for i,n in h.nodes.items():
            if i in s['remove'].split() or (n['kind']=='variant' and i not in s['grant'].split()):
                need(d[i]==h.INF,'unexpected qualification')
                continue
            # Find the first integer candidate date using precedence directly.
            lag=dict((k,int(v)) for k,v in (p.split(':') for p in s['postpone'].split())).get(i,0)
            groups=[part.split('/') for part in n['needs'].split()]
            def adm(y):
                floor=int(n['earliest'])+lag
                if i=='ran':
                    if not survey['ran_open'] or not survey['sirius_open']:
                        return False
                    floor=max(floor,int(survey['ran_open']),int(survey['sirius_open']))
                if y<floor:
                    return False
                return all(any(d[p]+int(n['years'])+lag<=y for p in g) for g in groups)
            if d[i]==h.INF:
                need(not adm(10000),f'{key}/{i} unavailable')
            else:
                need(adm(d[i]) and not adm(d[i]-1),f'{key}/{i} date')
            for links,p in zip(groups,r[i]):
                need(min(d[v] for v in links)==d.get(p,h.INF),f'{key}/{i} branch')
        need(s['room'] in h.rooms and s['focus'] in h.nodes,'trial selector')
    need(h.reference['seal']==2280,'facing floor must not pre-empt coupon')
    need(h.reference['fare']==2300,'closing milestone')
    need(h.resolve(h.tests['early'])[0]['seal']==2220,'early route')
    need(h.resolve(h.tests['narrow'])[1]['autonomy']==['narrow'],'specialists survive')
    need(h.resolve(h.tests['fission'])[1]['laboratory']==['fission'],'second source')
    d,_=h.resolve(h.tests['takeoff'])
    need(d['fast']==2050 and d['yards']==2080 and d['project']==2120,'intelligence vs fabrication limits')
    d,_=h.resolve(dict(h.tests['screen'],remove='fusion fission'))
    need(d['laboratory']==d['seed']==h.INF,'remove both sources')
    for i in h.rooms:
        need(h.rooms[i]['room']==h.full[i]['room'],'department name')
        need(all(g in h.nodes for g in h.rules[i]['gates'].split()),'department key')
        close(float(h.full[i]['tonnes'])+float(h.full[i]['payload_t']),h.changes[2300,i]['tonnes'],'manifest and hull mass',rtol=0,atol=.0001)

def census():
    annual={int(r['year']):r for r in h.read(h.LOG/'census.csv')}
    for year in h.YEARS:
        for k in ('sol','offworld','ran','ports','underway'):
            need(annual[year][k]==h.transport['0',year][k],'reference census drift')
    for r in h.read(h.LOG/'sensitivity.csv'):
        if r['run'] in ('reference','no fold','one decade later'):
            method={'reference':'0','no fold':'off','one decade later':'10'}[r['run']]
            for k in ('sol','offworld','ran','ports','underway'):
                need(h.transport[method,2300][k]==r[k],'independent settlement rerun')
    for (lag,y),r in h.transport.items():
        need(0<=int(r['ran'])+int(r['sirius'])<=int(r['offworld']),'population sites')
        if r['ran_open']:
            need(int(r['ran_open'])<=y and r['ran_via']=='Sirius','Rán founding route')
    need(h.transport['30',2300]['ran_open']=='2254','late treaty')
    need(int(h.transport['80',2300]['ran'])==0,'absent endpoint')

def comparisons():
    annual,calendar,outcomes,edits=(h.read(h.HERE/(name+'.csv')) for name in
        ('periods','calendar','consequences','omissions'))
    need(len(annual)==len(h.tests)*29,'dated tests')
    need(len(edits)==51,'individual removals')
    need(len(set((r['trial'],r['gate']) for r in calendar))==len(calendar),'unique qualification dates')
    need(set(r['trial'] for r in outcomes)==set(h.tests),'consequence coverage')
    growth={int(r['year']):r for r in h.read(h.ENG/'propulsion/growth.csv') if r['curve']=='static'}
    schedule={k:h.resolve(s)[0] for k,s in h.tests.items()}
    for x in annual:
        y,t=int(x['year']),x['trial']
        kg=0
        risk=0
        need(len(x['rooms'])==36,'all departments')
        for i in h.rules:
            n=round(1000*float(h.changes[y,i]['tonnes']))
            kg+=n
            state=x['rooms'][int(i)-1]
            need(state in 'XABV','state')
            need((n==0)==(state=='A'),'reference allocation')
            if state=='X':
                risk+=n
                need(any(h.reference[g]<=y<schedule[t][g] for g in h.rules[i]['gates'].split()),'missing prerequisite')
            if state=='V':
                need(any(schedule[t][g]<=y and i in ids.split() for g,ids in h.options.items()),'variant route')
        need(kg==1000*int(x['reference_t']),'closed mass')
        need(round(1000*float(x['unqualified_t']))==risk,'unqualified total')
        if t=='screen':
            need('X' not in x['rooms'] and 'V' not in x['rooms'],'reference')
            close(x['ion_area_m2'],growth[y]['active_m2'],'growth grid')
            close(x['ion_accel'],growth[y]['acceleration_m_s2'],'growth acceleration')
            close(x['direct_km2'],h.era[y]['radiating_km2'],'radiating area',0,5.01e-8)
    q={e['trial']:e for e in outcomes}
    loss={float(r['one_way_loss_pct']):r for r in h.read(h.ENG/'loss.csv')}
    for k in ('screen','loss'):
        point=loss[float(q[k]['loss_pct'])]
        for i,j in [('energy_PJ','carrier_debit_PJ'),('total_TJ','carrier_heat_TJ'),
                    ('upper_loss_TW','peak_heat_TW'),('upper_throughput_PW','carrier_peak_PW')]:
            close(point[i],q[k][j],'installed thermal sweep')
    need(float(q['loss']['bank_margin_TJ'])<0 and float(q['loss']['pulse_margin_TW'])<0,'both thermal tests')
    close(q['screen']['cool_GW'],h.bench['cool'],'measured sky view')
    need(float(q['cool']['cool_GW'])<200,'low temperature penalty')
    close(q['sensor']['donor_over_GJ'],-7,'Weir independent relief')
    close(q['screen']['donor_over_GJ'],38,'Weir disconnect')
    close(q['free']['ideal_work_PJ'],h.jet['jet_VAULT_minimum_J']/1e15,'ideal rocket bound')
    jets=h.read(h.ENG/'propulsion/jets.csv')
    for k,j in [('free',2),('ion',3),('speed',4),('double',5)]:
        for a,b in [('ion_work_PJ','input_PJ'),('ion_power_PW','input_PW'),('ion_added_Mt','prop_Mt')]:
            close(q[k][a],jets[j][b],'ion test '+k)
    need(float(q['jet']['plasma_load_MPa'])>5>float(q['wide']['plasma_load_MPa']),'separate rated area')
    need(float(q['jet']['charged_PJ'])>=float(q['jet']['plasma_input_PJ'])>float(q['store']['charged_PJ']),'charger independence')
    close(float(q['field']['saddle_GN'])*100,q['screen']['saddle_GN'],'residual load')
    close(h.film_stress(.1),4.8,'matched support')
    close(h.film_stress(3),144,'unmatched support')
    need(h.jet['added_kg']==float(h.full['05']['tonnes'])*1000,'one vault additional mass')
    for k in ('free','ion','speed','double','jet','wide'):
        need(q[k]['ran_open']=='2224' and q[k]['fare']=='','FTL vs planet traction')
    need(q['narrow']['assembly']=='2264' and q['narrow']['fare']=='2304','propagated delays')

def turn_check():
    # Rebuild the energy ledger using the two independently published
    # masses and a different form of the mass integral. This standard-
    # library check does not rerun or assume optimality of the solver.
    m,r=h.jet['dry_kg'],h.jet['added_kg']
    reduced=m*(m+r)/r
    samples={float(x['first_s']):{k:float(v) for k,v in x.items()} for x in h.read(h.HERE/'shoulder.csv')}
    need(len(samples)==10 and min(samples)==267 and max(samples)==279,'turn samples')
    last_lift=round(267.29+.748*7+.254+1.2,2)
    prior=math.inf
    for start,q in sorted(samples.items()):
        use=q['dive_metric_m_s']+q['pre_dive_metric_m_s']-q['error_allowance_m_s']
        bound=.5*reduced*use**2/1e15
        available=480.+(307-start)*float(h.era[2300]['electricMW'])*1e-9
        fixed=.5*r*(q['fixed_speed_km_s']*1000)**2/.99/1e15
        close(bound,q['minimum_directed_PJ'],'jet energy floor')
        close(available,q['store_plus_plant_PJ'],'uncommitted plant credit')
        close(100*bound/available,q['floor_efficiency_pct'],'threshold efficiency')
        close(bound/.99,q['minimum_99pct_PJ'],'conversion allowance')
        close(bound/.99-available,q['short_by_PJ'],'net deficit',atol=3e-6)
        close(fixed,q['fixed_input_PJ'],'candidate energy',rtol=6e-8)
        need(bound/.99<fixed<prior,'turn handover monotonicity')
        need(q['fixed_total_peak_PW']*(307-start)>=fixed*.99,'peak energy')
        need(q['fixed_peak_GW_m2']*4*129600+1>=q['fixed_total_peak_PW']*1e6,'maximum face density')
        prior=fixed
    close(samples[279.]['fixed_input_PJ'],h.alternative(h.reference)['plasma_input_PJ'],'independent turn')
    flux=samples[279.]['fixed_peak_GW_m2']*1e9
    loss=flux*(1/.99-1)*.01
    close((loss/(h.EPS*h.SIGMA))**.25,3240,'hypothetical face equilibrium',atol=1)
    close(loss/(h.EPS*h.SIGMA*1320**4),36.28,'direct exposure ratio',atol=.01)
    close(35682/(100*flux)*1e9,6.56,'diffuse white match in ppb',atol=.01)
    disk=129600/math.pi
    close(flux*1e-6*100*disk/(10000**2+disk),2244,'diffuse disk lux',atol=1)
    edge=samples[last_lift]
    generation=20*float(h.era[2300]['electricMW'])*1e-6
    burn=307-last_lift
    close((edge['fixed_input_PJ']-480)*1000/burn,255.4,'charge rate to close candidate',atol=.01)
    supply=480+generation*burn/1000
    need(edge['minimum_99pct_PJ']<supply<edge['fixed_input_PJ'],'larger reactor remains unresolved')
    close(480e3/generation/3600,5.21,'ideal precharge time',atol=.01)
    close(samples[279.]['fixed_input_PJ']*1e3/(28*generation),661,'mean generation factor',atol=1)
    close(samples[279.]['fixed_total_peak_PW']*1e3/(.99*generation),1113,'peak generation factor',atol=1)
    need(0<edge['short_by_PJ']<edge['initial_spin_PJ'],'narrow gap can change with spin credit')
    need(samples[276.]['fixed_input_PJ']<480,'late handover fits')
    need(samples[274.]['short_by_PJ']<0<samples[274.]['fixed_input_PJ']-samples[274.]['store_plus_plant_PJ'],'open question')

def local_links():
    for name in ('README.md','Hearing.md','viewer.in'):
        content=(h.HERE/name).read_text(encoding='utf-8')
        for target in re.findall(r'(?:\]\(|href=")([^#?")]+)',content):
            if '://' not in target and '$' not in target:
                need((h.HERE/target).is_file(),'missing link '+name+' to '+target)

def main():
    arg=argparse.ArgumentParser()
    arg.add_argument('--tables',action='store_true')
    opt=arg.parse_args()
    schedules()
    census()
    comparisons()
    turn_check()
    local_links()
    for name,body in h.outputs(not opt.tables).items():
        need((h.HERE/name).read_text(encoding='utf-8')==body,'derived output differs '+name)
    print(f'PASS {len(h.tests)} trials, {len(h.nodes)} qualifications, {len(h.YEARS)} dates, '
          f'{len(h.tests)*len(h.YEARS)*36:,} department states, 10 jet handovers, local links and all reference controls')
if __name__=='__main__':
    main()
