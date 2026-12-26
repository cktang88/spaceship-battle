"""Pack the three orthographic contours and sampled dive in a single offline exhibit.

Call with the folder containing silhouettes.cpp's .grid files after a mesh bake.
Without arguments we reuse the committed vector source. Run compare.py first.
Pixel centre quantization is at most one sample before path simplification. A
single projection may occlude different arrangements. No depth is retained.
"""
from pathlib import Path
import csv,json,sys
directory=Path(__file__).resolve().parent
def rows(name):
    with open(directory/(name+'.csv')) as f:return list(csv.DictReader(f))
def num(values,keys):
    return [[float(v[key]) for key in keys.split()] for v in values]
def paths(folder,fleet):
    import cv2,numpy as np
    result={}
    for ship in fleet:
        key=ship['key']
        result[key]=[]
        for i in range(3):
            with open(folder/(key+'-'+str(i)+'.grid'),'rb') as f:
                x,y,step=map(float,f.readline().split())
                a=np.frombuffer(f.read(),np.uint8).reshape(int(y),int(x))
            assert a.any() and not any([a[0].any(),a[-1].any(),a[:,0].any(),a[:,-1].any()])
            # Each edge lies close to the centre of an occupied sample. Holes
            # survive thanks to even-odd fill. Suppress <4 sample islands only.
            curves,_=cv2.findContours(a,cv2.RETR_LIST,cv2.CHAIN_APPROX_SIMPLE)
            items=[]
            for path in curves:
                if cv2.contourArea(path)<4:continue
                pts=cv2.approxPolyDP(path,.68,True).reshape(-1,2)
                if len(pts)<3:continue
                items.append('M'+' '.join('%d,%d'%(2*p-x+1,2*q-y+1) for p,q in pts)+'Z')
            assert items
            result[key].append([round(step/2,8),''.join(items)])
    return json.dumps(result,separators=(',',':'))+'\n'
fleet=rows('../../plans/fleet')
vectors=directory/'projections.json'
if len(sys.argv)>1:vectors.write_text(paths(Path(sys.argv[1]),fleet))
data=dict(fleet=[{**{k:r[k] for k in ['key','name','role','flag']},**{k:int(r[k]) for k in ['length','beam','height','tonnes','units']}} for r in fleet],
    contours=json.loads(vectors.read_text()),
    test={r['key']:float(r['value']) for r in rows('numbers')},
    course=num(rows('samples'),'second acceleration_m_s2 angle_deg axial_GN orthogonal_GN'),
    history=num(rows('growth'),'year beam_density_multiple peak_reference_MW thrust_N active_m2 days_to_payload_impulse W_per_kg'),
    steering=num(rows('steering'),'half_cone_deg outside_s max_outside_GN'),
    jets=rows('jets'),frames=num(rows('../drive/frames'),'x_m y_m z_m size_x_m size_y_m size_z_m'),
    mounts=num([r for r in rows('../drive/mounts') if r['hull']=='sound' and r['detail']=='2'],'x_m y_m z_m r_y_m r_z_m'))
assert len(data['mounts'])==11 and len(data['course'])==257 and len(fleet)==11
assert len(data['history'])==116 and len(data['frames'])==5
def emit(name):
    file=directory/(name+'.in')
    output=file.read_text().replace('/* DATA */',json.dumps(data,ensure_ascii=False,separators=(',',':')))
    assert '/* DATA */' in file.read_text()
    (directory/(name+'.html')).write_text(output)
emit('Propulsion')
