"""Year-by-year translation from compartment weights to ship allotments.
These are scenario envelopes, not design forecasts or flight performance.
"""
from pathlib import Path
import csv,json,math
import numpy as np
D=Path('design')
def load(path): return list(csv.DictReader((D/path).open(),delimiter='|'))
def save(path,table):
    with (D/path).open('w') as f:
        w=csv.DictWriter(f,fieldnames=list(table[0]))
        w.writeheader()
        w.writerows(table)
def parsed(row,cols):
    for k in cols.split():
        v=float(row[k])
        row[k]=int(v) if v==int(v) else v
    return row
ships=load('ships.psv')
for ship in ships:parsed(ship,'length beam height tonnes units crew')
epoch=load('log/epochs.psv')
for e in epoch:parsed(e,'year metres tonnes electricMW idleWasteMW hotK drafts span capacity')
systems=load('log/compartments.psv')
def budget(weights,mass):
    base=np.asarray(weights,dtype='float64')
    budget=base/base.sum()*mass
    # Largest remainder apportionment in kilograms, to avoid accumulating mass.
    floor=np.floor(budget*1000).astype(np.int64)
    left=round(mass*1000)-floor.sum()
    for i in np.argsort(floor-budget*1000)[:left]:floor[i]+=1
    assert floor.sum()==round(mass*1000)
    return floor/1000.
def current(s,year):
    dates=[2026,2060,2120,2170,2240,2300]
    weights=list(map(float,s['weights'].split(',')))
    if s['id'] in ('19','20','22'): dates[1]=2090
    if s['id'] in ('21','23'): dates[2]=2150
    if s['id']=='35': dates[0]=2030
    value=np.interp(year,dates,weights)
    i=min(4,max(0,int(np.searchsorted(dates,year,'right'))-1))
    lo,hi=dates[i:i+2]
    f=max(0,min(1,(year-lo)/(hi-lo)))
    a,b=s[str([2026,2060,2120,2170,2240,2300][i])],s[str([2026,2060,2120,2170,2240,2300][i+1])]
    return float(value), (b if f==1 else a if f==0 or a==b else f'{a} → {b}  ({round(f*100)}%)')
def timeline():
    rows=[]
    for e in epoch:
        y=e['year']
        w,s=zip(*(current(t,y) for t in systems))
        mass=budget(w,e['tonnes']-(640000 if y==2300 else 0))
        if y==2300:mass[12]+=384000;mass[24]+=256000
        e['radiating_km2']=round(e['idleWasteMW']/(0.88*5.670374419e-8*(e['hotK']**4-3**4)),7)
        e['activeBays']=int((mass>0).sum())
        for i,t in enumerate(systems):
            rows.append(dict(year=y,id=t['id'],system=t['room'],family=t['family'],phase=s[i],tonnes=mass[i],percent=round(mass[i]*100/e['tonnes'],4)))
    return rows
# Override the relative weight of a family for each purpose-built hull.
roles=['Motion','Frame','Power','Heat','Field','Flight','Life','Mind','Sense']
profile={
'sound':[1,1,1,1,1,1,1,1,1],
'tender':[.9,1,1,1.8,1.25,.6,1,.7,1],
'picket':[1.5,.9,.7,.75,.55,.1,.2,.8,2.6],
'needle':[2,.7,.6,.65,.35,0,0,.5,1.3],
'pod':[.65,.9,.55,.5,.03,0,10,3,.7],
'ark':[.55,1.4,.6,.7,.1,0,17,.45,.4],
'judge':[1,1,1.5,1.4,2.2,.45,.2,1.6,1.4],
'writ':[1.25,.9,1,1,1.75,.15,.2,1.1,.9],
'thorn':[1.5,1,1,1,1.2,0,0,1,1.5],
'razor':[1.7,.8,.7,.8,.6,0,0,.25,.75],
'gate':[.1,1.6,2.2,1.5,4,.15,.6,2.5,2]}
skip={'needle':[10,13,14,15,16,17,18,20,21,23,25,26,27,28,35],
      'razor':[10,13,14,15,16,17,18,20,21,23,25,26,27,28,35],
      'picket':[17,20,21,26,27,28], 'tender':[20,21],
      'ark':[13,14,15,19,20,21,22], 'pod':[13,14,15,17,19,20,21,22],
      'writ':[20,21,26,27,28],'thorn':[13,14,15,17,20,21],
      'judge':[26,27,28],'gate':[1,2,19]}
def layouts():
    outfits=load('log/outfits.psv')
    details={(r['hull'],r['id']):r for r in outfits}
    assert len(details)==len(outfits)
    rows=[]
    for ship in ships:
        k=ship['key']; L=ship['length']; B=ship['beam']; H=ship['height']
        w=np.array([current(s,2300)[0]*profile[k][roles.index(s['family'])] if int(s['id']) not in skip.get(k,[]) else 0 for s in systems])
        # Cradle is an inhabited district moving between shore circuits.
        # Keep the Life total while moving support from robot berths to cells.
        if k=='ark':w[[15,24,25,26,27]]=17*np.array([.24,.56,4.1,2.3,1.1])
        cargo=np.zeros(36)
        if k=='sound':cargo[12]=6400*60;cargo[24]=16000*16
        if k=="judge":cargo[12]=2048*52
        mass=budget(w,ship['tonnes']-cargo.sum())
        ship['bays']=int((mass>0).sum())
        for i,t in enumerate(systems):
            if mass[i]==0:continue
            # The general arrangement describes routed, insulated volume, not solid packing.
            # Each of the six keel stations has two decks of three isolatable zones.
            a,b,c=i//6,(i%6)//3,i%3
            x=[-.351,-.219,-.087,.045,.177,.309][a]
            z=[-.184,0,.184][c]
            y=[.118,-.118][b]
            dx=.121; dy=.19; dz=.155
            if k=='sound' and a>3:
                # Aperture between the two prows. Replace three bays by six staggered
                # protected boxes along the two sides, leaving the middle clear.
                z= -.204 if i%2==0 else .204
                y= (.0,.0,.169,.169,-.169,-.169)[i%6]
                dy=.147;dz=.107
            roll=0
            if k in ('judge','writ','thorn','razor'):
                x,y,z=(.8*y-.05,.975*x,z*.82);dx,dy,dz=(.79*dy,.975*dx,.82*dz)
            if k=='gate':
                # Sections around the fixed torus are numbered by service azimuth.
                angle=2*math.pi*i/36
                y=.435*math.cos(angle);z=.435*math.sin(angle);x=0
                dx=.48;dy=.071;dz=.045;roll=round(math.degrees(angle),3)
            # Clearance from the measured convex envelope of each rest hull.
            # These are routed department volumes. Some equipment is outboard.
            sx,sy,sz={
                'tender':(.718,1,1),'picket':(.813,.660,1),'needle':(.675,1,.625),
                'judge':(1,.977,1),'writ':(1,.942,1),'thorn':(1,.795,1),
                'razor':(1,.787,1),'gate':(1,.988,.988)
            }.get(k,(1,1,1))
            x*=sx;dx*=sx;y*=sy;dy*=sy;z*=sz;dz*=sz
            def d(v):return round(v,4)
            fit=details.pop((k,t['id']))
            assert fit['fit'] and fit['response']
            rows.append(dict(hull=k,id=t['id'],room=t['room'],family=t['family'],tonnes=mass[i],
                    payload_t=cargo[i],x_m=d(x*L),y_m=d(y*H),z_m=d(z*B),
                    dx_m=d(L*dx),dy_m=d(H*dy),dz_m=d(B*dz),roll=roll,fit=fit['fit'],response=fit['response']))
        assert abs(mass.sum()+cargo.sum()-ship['tonnes'])<.001
    assert not details,details
    return rows
def main():
    log=timeline()
    ship=layouts()
    save('log/changes.csv',log)
    save('plans/bays.csv',ship)
    save('log/designs.csv',epoch)
    save('plans/fleet.csv',ships)
    a=ships[0]; bykey={q['key']:q for q in ships}
    assert a['tonnes']-sum(bykey[k]['tonnes']*bykey[k]['units'] for k in ['needle','pod'])==3*bykey['ark']['tonnes']
    # Each fleet count includes all embarked assets. Carrier mass already includes its loads.
    print(len(log),'observations,',len(ship),'bays')
    print([(e['year'],e['activeBays'],e['radiating_km2']) for e in epoch[::4]])
    print('Maximum line strength:',sum(x['units'] for x in ships))
    print('Non-drone hulls:',sum(x['units'] for x in ships if x['key'] not in ('needle','razor','gate')))
    print('Total distinct mass in t:',sum(x['units']*x['tonnes'] for x in ships if x['key'] not in ('needle','pod','razor')))
    print('Tier:',[(x['key'],x['bays']) for x in ships])
if __name__=='__main__':main()
