"""Deterministic alternate history with optional control experiments.
Real HYG 4.2 geometry. Fictional ports, politics, years, growth and costs.
"""
import csv,gzip,math,hashlib
from pathlib import Path
import numpy as np
from scipy.spatial import distance
from lineage import save,epoch,D
def n01(name):
    return int.from_bytes(hashlib.blake2b(name.encode(),digest_size=4).digest(),'big')/2**32
LY=3.26156378
def gather():
    stars=[]
    with gzip.open('research/data/stars.csv.gz','rt') as f:
        for r in csv.DictReader(f):
            if float(r['dist'])>16.0: continue
            p=np.array([float(r[t])+(2300-2000)*float(r['v'+t] or 0) for t in 'xyz'])*LY
            if np.linalg.norm(p)>52: continue
            name=r['proper'] or r['bf'] or r['gl'] or (('HIP '+r['hip']) if r['hip'] else 'HYG '+r['id'])
            name={'Ran':'Rán','52Tau Cet':'Tau Ceti','Rigil Kentaurus':'Alpha Centauri','Toliman':'Alpha Centauri'}.get(name,name)
            lum=float(r['lum'] or 0)
            if r['proper']=='Sol':p*=0; lum=1.
            stars.append((name,p,r['id'],lum,r['spect'] or '–'))
    # Greedy neighbors under 0.45 ly share one receiving station. Brighter component first.
    cols=[];ids=set()
    for name,p,c,l,s in sorted(stars,key=lambda x:-x[3]):
        if l<=0 or l>85:continue
        if name in ids or any(np.dot(p-q[1],p-q[1])<.45**2 for q in cols):continue
        ids.add(name)
        # Grade is a fictional mix of usable energy, ice and political interest, not habitability.
        resources=.22+.48*n01(c)+.30*math.exp(-abs(math.log10(l))*.72)
        cols.append((name,p,c,l,s,resources))
    return sorted(cols,key=lambda x: np.linalg.norm(x[1]))
def run(stars,reach=1.,delay=0,rate=.018):
    N=len(stars)
    name,loc,cat,lum,types,grade=zip(*stars)
    loc=np.array(loc); grade=np.array(grade); cat=np.array(cat)
    d=distance.cdist(loc,loc)
    origin=name.index('Sol'); ran=name.index('Rán')
    born=np.full(N,10000,dtype=int);born[origin]=2026
    first=np.full(N,10000,dtype=int);first[origin]=2026
    parent=np.full(N,-1,dtype=int)
    pop=np.zeros(N,dtype=np.int64);pop[origin]=8200000000
    # Orbital industrial capacity is finite even with abundant design intelligence.
    annual=[];events=[];samples=[]; routes=[]
    initial=pop.sum();births=deaths=0
    for y in range(2026,2301):
        e=[e for e in epoch if e['year']<=y-delay][-1] if y-delay>=2026 else epoch[0]
        # Scalar natural change in this experiment is net of ordinary mortality.
        if y>2026:
            delta=np.rint(pop*rate*(1-.45*np.minimum(pop/(2e6+grade*10e6),1))).astype('int64')
            delta[0]=int(round(pop[0]*np.interp(y,[2026,2080,2160,2230,2300],[.007,0,-.001,.001,.001])))
            pop+=delta;births+=int(delta.sum())
        # Seed arrivals are shipyards, not instant population. Migrants physically leave parent.
        for j in np.where(born==y)[0]:
            if j==0:continue
            i=parent[j]
            count=min(int(pop[i]*.12),round(18000+grade[j]*45000))
            pop[j]+=count;pop[i]-=count
            events.append(dict(year=y,kind="port",source=name[i],target=name[j],persons=count))
        # Annual migration is a Sol debit. Intermediate port calls are collapsed
        # into one accounting year because registered passages have negligible transit time.
        recipients=np.where((born<=y)&(np.arange(N)>0))[0]
        if len(recipients):
            through=int(min(pop[0]*.00052, 72000*max(1,e['drafts'])*e['capacity']**2))
            dest=grade[recipients]**2/(1+.0000011*pop[recipients])
            flow=np.floor(through*dest/dest.sum()).astype('int64')
            pop[0]-=flow.sum();pop[recipients]+=flow
        # Once per decade rank physically reachable candidates. The score is
        # deterministic, and no two investors can acquire the same site.
        if y%10==0 and e['drafts'] and reach>0:
            pairs=[]
            mature=np.where((born+8<=y)&(pop>=30000))[0]
            unclaimed=np.where(first==10000)[0]
            for i in mature:
                for j in unclaimed[d[i,unclaimed]<=reach*e['span']]:
                    score=grade[j]-.026*d[i,j]+.08*n01(f'{i}-{j}')+.035*(i==0)
                    pairs.append((score,int(i),int(j)))
            slots={i:min(e['capacity'],1+int(pop[i]/1800000)) for i in mature}
            global_slots=2*e['drafts']**2
            for _,i,j in sorted(pairs,reverse=True):
                if global_slots<=0:break
                if not slots[i] or first[j]!=10000:continue
                slots[i]-=1;global_slots-=1;first[j]=y
                # New sites must return a confirmation over ordinary light. Setup overlaps.
                born[j]=y+int(math.ceil(d[i,j]))+max(3,9-e['drafts'])
                parent[j]=i
                events.append(dict(year=y,kind="seed",source=name[i],target=name[j],persons=0))
        assert pop.min()>=0 and int(pop.sum())==initial+births-deaths
        annual.append(dict(year=y,ports=int((born<=y).sum()),underway=int(((first<=y)&(born>y)).sum()),sol=int(pop[0]),offworld=int(pop[1:].sum()),ran=int(pop[ran])))
        if y==2026 or y%10==0:
            for i in np.where(born<=y)[0]:samples.append(dict(year=y,id=int(cat[i]),people=int(pop[i])))
    # Political alignment is modeled as a choice, with ties to Sol and the two major hubs.
    hubs=[name.index(s) for s in ('Sol','Rán','Tau Ceti')]
    sectors=['Solar Compact','Rán Assembly','Neutral yards']
    records=[]
    for i in np.where(first<=2300)[0]:
        costs=d[i,hubs]*np.array([.87,.93,1.14])+[n01(f'c{x}{i}')*3 for x in range(3)]
        k=int(np.argmin(costs))
        if i in hubs:k=hubs.index(i)
        group=sectors[k]
        records.append(dict(id=int(cat[i]),system=name[i],spectrum=types[i],x=round(loc[i,0],4),y=round(loc[i,1],4),z=round(loc[i,2],4),r_ly=round(d[0,i],3),
                            polity=group,seed=int(first[i]),opens=int(born[i]),via=name[parent[i]] if i else '',parent=int(cat[parent[i]]) if i else -1,
                            hop_ly=round(d[parent[i],i],3) if i else 0,people=int(pop[i]),grade=round(grade[i],4)))
    return records,events,annual,samples
def execute():
    cat=gather()
    print('Working candidates',len(cat))
    tab=[]
    for scenario,reach,delay,rate in [('reference',1,0,.018),('low growth',1,0,.009),('shorter reach',.8,0,.018),('one decade later',1,10,.018),('no fold',0,0,.018)]:
        stars,ev,annual,samples=run(cat,reach,delay,rate)
        if scenario=='reference':
            save('log/ports.csv',stars);save('log/ledger.csv',ev)
            save('log/census.csv',annual);save('log/decades.csv',samples)
            print([s for s in stars if s['system'] in ('Sol','Rán','Tau Ceti','Alpha Centauri')])
            print('Neighbors',[(s['system'],s['opens']) for s in stars if s['via']=='Rán'])
        r=dict(run=scenario,reach_factor=reach,delay_y=delay,growth=rate,**annual[-1]);print(r);tab.append(r)
    save('log/sensitivity.csv',tab)
if __name__=='__main__':execute()
