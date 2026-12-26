"""Optional exact transport reruns. Run from repo root after source environment.sh.
Requires the restored HYG catalogue. No source table is rewritten outside this folder.
"""
import sys, csv, io
from pathlib import Path
HERE = Path(__file__).resolve().parent
ROOT = HERE.parents[1]
if Path.cwd()!=ROOT:
    raise SystemExit("Run from the repository root")
sys.path.insert(0,str(ROOT/'src'))
import diaspora

def series():
    stars=diaspora.gather()
    assert len(stars)==987
    for delay in list(range(0,180,10))+[None]:
        rows,_,annual,samples=diaspora.run(stars, reach=int(delay is not None), delay=delay or 0)
        routes={r['system']:r for r in rows}
        samples={(r['year'],r['id']):r['people'] for r in samples}
        for r in annual:
            y=r['year']
            if y%10 and y!=2026:
                continue
            row=dict(delay='off' if delay is None else delay,**r)
            for name,id in (('Sirius','sirius'),('Rán','ran')):
                port=routes.get(name)
                row[id+'_open']=port['opens'] if port and port['opens']<=y else ''
                row[id+'_via']=port['via'] if row[id+'_open'] else ''
                count=samples.get((y,int(port['id'])),0) if port else 0
                if id=='ran':
                    assert count==r['ran']
                else:
                    row[id]=count
            yield row

def main():
    rows=list(series())
    assert len(rows)==19*29
    assert rows[28]['ran']==8793472
    out=io.StringIO()
    w=csv.DictWriter(out,list(rows[0]),lineterminator='\n')
    w.writeheader()
    w.writerows(rows)
    target=HERE/'transport.csv'
    if '--check' in sys.argv:
        if out.getvalue()!=target.read_text(encoding='utf-8'):
            raise SystemExit("transport.csv differs")
    else:
        target.write_text(out.getvalue(),encoding='utf-8')
    print("Compared",len(rows),"dated settlements across 19 transport calendars.")
if __name__=='__main__':
    main()
