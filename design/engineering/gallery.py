#!/usr/bin/env python3
"""Bind the neutral 3D inspections and their measurements together for offline use."""
import argparse,base64,csv,io,json
from pathlib import Path
from PIL import Image

here=Path(__file__).resolve().parent
def read(p,sep=','):
    with p.open() as f:return list(csv.DictReader(f,delimiter=sep))
def gallery(dir,out,table=False,existing=False):
    out.parent.mkdir(parents=True,exist_ok=True)
    sources=read(here/'inspection.psv','|')
    fleet={r['key']:r for r in read(here/'../plans/fleet.csv')}
    descriptions={a:(b,c) for a,b,c in (r.split('|') for r in (here/'subjects.psv').read_text().splitlines())}
    measures={r['view']:r for r in read(dir/'measure.csv')}
    assert len(sources)==len(measures)==len(descriptions)==45
    records=[]
    export=io.StringIO()
    col=[k for k in next(iter(measures.values())) if k!='elapsed_s']
    summary=csv.DictWriter(export,col,extrasaction='ignore',lineterminator='\n')
    summary.writeheader()
    for row in sources:
        v=row['view']
        id=v.split('-')[0]
        r=measures[v]
        entry=fleet[row['id']]
        title,caption=descriptions[id]
        a=dir/(v+'.ppm')
        if existing and (dir/'individual'/(v+'.jpg')).exists():
            a=dir/'individual'/(v+'.jpg')
        with Image.open(a) as pic:
            w,h=pic.size
            trials=int(r['rays'])
            assert trials%(w*h)==0 and int(r['hit_rays'])>0
            assert row['id']==r['hull'] and abs(w*float(r['nominal_metres_per_pixel'])-float(row['width_m']))<.1
            if existing and a.suffix=='.jpg':raw=a.read_bytes()
            else:
                stream=io.BytesIO()
                pic.save(stream,'JPEG',quality=95,optimize=True,subsampling=0)
                raw=stream.getvalue()
        records.append(dict(view=v,plate=id,title=title,label=entry['name'],body=caption,
                    role=entry['role'],flag=entry['flag'],mpp=float(r['nominal_metres_per_pixel']),
                    width=float(row['width_m']),lens=float(row['hfov_deg']),ev=float(row['ev']),
                    area=float(r['hit_rays'])/trials,lux=float(r['mean_luminance_cd_m2']),
                    height=h,pixels=w,passes=trials//(w*h),sun=row['illumination'],
                    heat=float(row['heat']),clock=float(row['clock_s']),throttle=float(row['throttle']),
                    image=base64.b64encode(raw).decode()))
        summary.writerow(r)
    if table:(here/'inspection.csv').write_text(export.getvalue())
    text=(here/'instrument.in').read_text().replace('<!--DATA-->',json.dumps(records,separators=(',',':')))
    out.write_text(text)
    print(f'{out}   {len(records)} views   {out.stat().st_size:,} bytes')
if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument('directory',type=Path)
    p.add_argument('--output','-o',type=Path,default=Path('delivery/Exterior.html'))
    p.add_argument('--table',action='store_true')
    p.add_argument('--existing',action='store_true')
    a=p.parse_args()
    gallery(a.directory,a.output,a.table,a.existing)

