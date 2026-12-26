"""Check the browser's live graph against Python, including all trial pairs.
Requires Node 18+ for the independent JavaScript model.
"""
import itertools,json,subprocess
import history as h

def compose(left,right,drop,lag,yard,second=''):
    cases=[h.tests[left],h.tests[right]]
    remove=set().union(*(s['remove'].split() for s in cases))
    if drop:remove.add(drop)
    if second:remove.add(second)
    grant=set().union(*(s['grant'].split() for s in cases))
    delays={'project':lag,'yards':yard}
    for spec in cases:
        for text in spec['postpone'].split():
            k,d=text.split(':')
            delays[k]=max(int(d),delays.get(k,0))
    return dict(remove=' '.join(sorted(remove)),grant=' '.join(sorted(grant)),
                postpone=' '.join(k+':'+str(v) for k,v in delays.items() if v))

def run():
    # Compare the production browser payload. This file contains only values,
    # including independently measured inputs from the engineering tables.
    page=(h.HERE/'Futures.html').read_text(encoding='utf-8')
    data=json.loads(page.split('const DB=',1)[1].split(';\n',1)[0])
    assert (h.HERE/'combine.js').read_text(encoding='utf-8') in page
    commands=[]
    for i,j in itertools.product(h.tests,h.tests):
        commands.append([i,j,'',0,0])
    for i in data['sensitivity']:
        commands.append(['screen','screen',i,0,0])
    for lag in range(0,181,10):
        for yard in [0,30,80]:
            commands.append(['fission','sensor','',lag,yard])
    extras={(row['first'],row['second']):row['additional'].split() for row in h.read(h.HERE/'interactions.csv')}
    for a,b in [*extras,('stress','film'),('pressure','film'),('sight','reaction')]:
        commands.append(['screen','screen',a,0,0,b])
    # Keep only the checked projection of the alternate run in memory.
    script=r"""
    const combine=require('./combine.js');
    const q=JSON.parse(require('fs').readFileSync(0,'utf8'));
    process.stdout.write(JSON.stringify(q.commands.map(c=>{
        const v=combine(q.data,...c);
        return [v.dates,v.path,
            v.rows.map(r=>[r.rooms,r.unqualified_t,r.qualified,r.waiting,r.ports,r.ran,
                        r.sirius,r.delay,r.face_K,r.ion_accel,r.ion_area_m2,r.coupon_stress_MPa]),
            v.end,v.interaction];
    })))
    """
    proc=subprocess.run(['node','-e',script],cwd=h.HERE,
        input=json.dumps({'data':data,'commands':commands}),text=True,check=True,capture_output=True)
    results=json.loads(proc.stdout)
    assert len(commands)==len(results)
    for call,result in zip(commands,results):
        combo=compose(*call)
        day,source=h.resolve(combo)
        dates,paths,rows,outcome,interaction=result
        assert interaction==(extras.get((call[2],call[-1]),[]) if len(call)==6 else None),call
        delay=h.delay_for(day)
        for g,v in day.items():
            assert dates.get(g,'')==h.pr(v),(call,g,v,dates.get(g))
            if g in dates:
                assert paths[g]==' '.join(source[g]),(call,g,source[g],paths[g])
        for i,y in enumerate(h.YEARS):
            z=rows[i]
            status,k=h.assessment(y,day)
            p=h.transport[delay,y]
            q=h.demonstration(y,day)
            assert z[0]==status and abs(z[1]-k)<1e-5,(call,y,z,status,k)
            assert z[2]==sum(y>=day[g] for g in day if h.nodes[g]['kind']!='variant')
            assert z[3]==sum(h.reference[g]<=y<day[g] for g in day)
            assert z[4:8]==[int(p['ports']),int(p['ran']),int(p['sirius']),delay],(call,y,z)
            for got,name in zip(z[8:],['face_K','ion_accel','ion_area_m2','coupon_stress_MPa']):
                assert abs(got-q[name])<max(1e-9,1e-8*abs(got)),(call,y,name,got,q[name])
        for name,value in (h.thermal_replay(day)|h.alternative(day)).items():
            assert abs(outcome[name]-value)<max(1e-8,abs(value)*1e-8),(call,name,outcome[name],value)
    print('PASS',len(commands),'interactive cases against the Python model, including every ordered pair of trials, paired and single omissions and delay floors.')
if __name__=='__main__':
    run()
