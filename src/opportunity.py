"""Bound alternate escape routes and settle the 3 August passenger register.
All times are seconds on the Weighhouse clock unless explicitly labelled.
The branch choices are declared episode rules. They are not probability estimates.
"""
import math,csv,io,argparse
from pathlib import Path
BASE=Path(__file__).resolve().parent.parent/'design'
def table(name):
    with (BASE/name).open() as f:return list(csv.DictReader(f,delimiter='|' if name.endswith('.psv') else ','))
def export(name,rows,verify):
    out=io.StringIO()
    w=csv.DictWriter(out,fieldnames=rows[0],lineterminator='\n')
    w.writeheader()
    w.writerows(rows)
    path=BASE/'log'/name
    if verify:
        assert path.read_text()==out.getvalue(),name+' differs'
    else:
        path.write_text(out.getvalue())
def calc(verify=False):
    ships={r['key']:r for r in table('ships.psv')}
    def fleet(k,field='units'):return int(ships[k][field])
    people_per=fleet('ark','crew')
    count=fleet('ark')
    passengers=count*people_per
    available=sum(fleet(k)*beds for k,beds in [('sound',384),('tender',48),('pod',8)])
    total=fleet('ark','tonnes')*count
    dry=fleet('sound','tonnes')-sum(fleet(k)*fleet(k,'tonnes') for k in ('pod','needle'))
    assert total==dry and passengers==96000
    margin=total*1e-6
    through=max(float(r['tail_clear_of_far_face_s']) for r in table('engineering/berths.csv'))
    cases=[]
    def note(opt,quantity,value,unit,condition):
        cases.append(dict(option=opt,measure=quantity,value=round(value,6),unit=unit,assumption=condition))
    note('Departure','Persons',passengers,'people','Three fixed district manifests')
    note('Departure','Earliest district release',-12,'s','Last pressure header disconnected after previous shore service')
    note('Departure','Certified independent service end',-12+540,'s','Patient pumps, pressure and cold return qualified together')
    note('Departure','Last stern off the far side',through,'s','Departure-side geometry in the engineering record')
    note('Departure','Service headroom at last crossing',528-through,'s','Assumes fast reconnection to the receiving utility')
    note('Departure','Minimum remaining time before dense front',349-through,'s','Latest hull clearance against early arrival estimate')
    note('Spare bunks','Crew-rated accommodation',available,'people','All intact escort and lighter rescue wards, before losses')
    note('Spare bunks','Maximum share',100*available/passengers,'%','Assumes even the lighters can save all eight patients each')
    note('Spare bunks','People left behind',passengers-available,'people','No second trip')
    # Each of 12 independent transfer collars receives a nearly equal queue.
    assert people_per%16==0
    cells=people_per//16
    groups=[cells//12+int(j<cells%12) for j in range(12)]
    assert sum(groups)==cells
    note('Transfer','Cells per ship',cells,'cells','16 people per pressure unit')
    note('Transfer','Time to empty all ships',max(groups)*40,'s','Simultaneous work on all 36 collars, receiving wards already attached')
    note('Transfer','Minimum simultaneous collars per ship',math.ceil(cells/(349//40)),'collars','Whole 40 s cycles and already docked empty receiving wards')
    note('Transfer','Time per cycle needed',349/max(groups),'s','Twelve collars on each ship')
    note('Transfer','Transferred by first impact',min(cells,(349//40)*12)*16*count,'people','Unlimited receiving wards, 349 s, no walk time')
    note('Transfer','Deadlines to fill a day',max(groups)*40/86400,'days','How much time an earlier evacuation would need with available receiving ships')
    note('Ballast','Average fabrication rate',total/349,'t/s','Ignoring casting and the 18-day proof cycle')
    note('Ballast','Proof time / warning time',18/6,'ratio','Start proof immediately at impact')
    note('Ballast','Minimum one extra craft excess',fleet('needle','tonnes')-margin,'t','An attached or unreleased Gannet is also an occupied deck')
    note('Ballast','Office cutoff',198.02+120,'s','Uninterrupted controlled discharge')
    note('Ballast','Margin before cutoff',198.02+120-307,'s','Registration at 307.000')
    for t in [349,349+12,540,6*86400]:
        name=f'Coast {t} s'
        note(name,'Ark reach',.21*t+.00035*t*t,'km','210 m/s immediately then 0.7 m/s² without braking. Six-day result extrapolates indefinitely')
        note(name,'Fast tow reach',.84*t,'km','Instant 840 m/s trajectory toward the nearest certified safe boundary')
        note(name,'Required mean speed',2100/t,'km/s','Straight 3D line to the survey edge. Ignore exit braking')
    q=(math.sqrt(.21**2+4*.00035*2100)-.21)/.0007
    note('Lateral escape','Time to edge at 0.7 m/s²',q,'s','Ignore braking and continue thrusting from 210 m/s')
    note('Lateral escape','Time to edge in fast tow',2100/.84,'s','Give the entire group a 0.84 km/s velocity')
    note('Lateral escape','Impulsive energy for 349 s dash',.5*(total*1000)*((2100000/349)**2-210**2)/1e15,'PJ','Lower bound for constant-speed escape from initial 210 m/s. No braking')
    note('Lateral escape','Time to edge coasting',2100/.21,'s','This would work with hours of independent support and an earlier release')
    export('options.csv',cases,verify)
    # Civil use of the fixed eye prevents the remote discharge from hiding it.
    # Interfering with either the live mooring or its parent lifts restraint.
    # Assume a reachable empty carrier will choose to register at 307.
    branches=[]
    for rule,interfere,eye,splice,lag,gannets,lighters,loss in [
        ('Screen story',1,1,1,0,0,0,0),
        ('Compact waits and loses near stop',0,0,0,0,0,0,0),
        ('Attack the live mooring instead of the picket',1,1,1,0,0,0,0),
        ('Diversion fails and tow remains usable',1,0,0,0,0,0,0),
        ('Only travelling eye severed',1,1,0,0,0,0,0),
        ('Only return splice severed',1,0,1,0,0,0,0),
        ('Last Gannet jammed',1,1,1,0,1,0,0),
        ('Witness lighter trapped',1,1,1,0,0,1,0),
        ('49 t of armor lost before latch',1,1,1,0,0,0,49),
        ('47 t of armor lost before latch, intact force loop',1,1,1,0,0,0,47),
        ('Surrender 11 s late',1,1,1,11,0,0,0),
        ('Surrender 11.1 s late',1,1,1,11.1,0,0,0),
        ('Never deploy custody',1,0,0,0,0,0,0),
        ('Break off before discharge completes',1,1,1,0,1,0,0)]:
        refusal=rule.startswith('Never')
        aborted=rule.startswith('Break off')
        near=(not interfere or eye or splice) and not refusal
        diff=gannets*fleet('needle','tonnes')+lighters*fleet('pod','tonnes')-loss
        can_empty=interfere or not (eye or splice)
        # A nonviolent emergency release is separately authorized at the start of the dump.
        # It lacks a hostile pass, so the screen machines can clear without engaging.
        in_time=(307+lag)<318.02
        okay=bool(near and can_empty and in_time and not gannets and not lighters and abs(diff)<=margin)
        receipt=okay or aborted or refusal
        reason='Booked passage' if okay else 'No relief pocket' if refusal else 'Remote disposal' if not near else 'Occupied deck' if gannets or lighters else 'Missed registration' if not in_time else 'Outside trim'
        branches.append(dict(test=rule,near_stop=int(bool(near)),tow_cuts=eye+splice,
            frame_variance_t=diff,attempt_s=307+lag if near else '',decision=reason,
            arrival_persons=passengers if okay else 0,
            receipt_at_sirius='Carried on crossing' if okay else 'Scheduled no-load audit' if receipt else 'Withheld by quarantine'))
    export('decisions.csv',branches,verify)
    ports={r['system']:int(r['people']) for r in table('log/ports.csv')}
    ledger=[]
    for k,d in [('Rán',-passengers),('Sirius',passengers)]:
        ledger.append(dict(system=k,before=ports[k],transfer=d,after=ports[k]+d))
    assert sum(a['before'] for a in ledger)==sum(a['after'] for a in ledger)
    assert ledger[0]['after']>=0
    export('august.csv',ledger,verify)
    print('Registration',total,'t.  Maximum independent beds',available,'of',passengers)
    print('District release to clearance',round(through+12,3),'s.   Early-front margin',round(349-through,3),'s')
    print(len(cases),'measurements,',len(branches),'decision branches,',len(ledger),'settlements adjusted')
if __name__=='__main__':
    p=argparse.ArgumentParser()
    p.add_argument('--check',action='store_true')
    calc(p.parse_args().check)
