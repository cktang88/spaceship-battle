"""Pack a portable fleet atlas. Build from the repository root."""
from pathlib import Path
import base64, csv, html, io, json, math, re, subprocess, sys, zlib
from embed import fine_parts, ALREADY_FULL, packet, surface_arrays
HERE=Path(__file__).resolve().parent
ROOT=HERE.parent
NPM=HERE/'node_modules'
if '--ui' not in sys.argv or not (NPM/'atlas.local.json').exists() or '--full' in sys.argv:
    import numpy as np
    from PIL import Image, ImageDraw
    from scipy.spatial import ConvexHull
    from models import MESHES, SHIPS, FLEET, export, parts, Writer
LOG=ROOT/'design/log'
enc=lambda b:base64.b64encode(b).decode('ascii')

def records(path,strings=('id',)):
    with path.open(encoding='utf-8-sig',newline='') as f:
        def cast(k,v):
            if k not in strings:
                try:return int(v)
                except ValueError:pass
                try:return float(v)
                except ValueError:pass
            return v
        return [{k:cast(k,v) for k,v in row.items()} for row in csv.DictReader(f,delimiter='|' if path.suffix=='.psv' else ',')]

# The current Rán hulls have hardpoints machined after the sketch fit.
# Record them in metres. Other class coordinates use the authoring frame.
METRIC={'sound','tender','picket','needle','pod'}
# First field is the associated service allocation in Cutaway.
LABELS={
 'sound': [(1,'Outboard drive',[-4155.58,100.316,814.76]),(22,'Aft bearing',[-1710,472,0]),
           (15,'Launch gates',[-1186.584,-74.872,1251]),(7,'Heat vanes',[-2350,569,176])],
 'tender':[(7,'Heat wing',[-481,172,409]),(22,'Bearing',[-599.095,171.22,0]),
           (23,'Field return',[-520.01,6.75,529.04]),(6,'Vent',[-256,79,493.9]),
           (23,'Transfer shoe',[-161,-245.86,301.6])],
 'picket':[(31,'Scan pupil',[434.044,3.973,58.773]),(1,'Outer drive',[-440.269,-22.868,97.28]),
           (7,'Thermal trench',[-225,62,104])],
 'needle':[(1,'Drive slot',[-16.66,-.36,3.625]),(31,'Upper optic',[3.4567,2.6327,1.598]),
           (2,'Septum',[-18.942,-.36,0]),(31,'Keel optic',[-8.34,-4.396,.4401]),
           (7,'Heat vane',[-2.6167,-.8561,8.2267]),(24,'Aft datum',[-16.3433,.06385,11.1885]),
           (24,'Leading edge',[18.83,-.051,.217])],
 'pod':[(33,'Amber repeater',[8.237,-3.55,31.46]),(1,'Return drive',[-85.424,13.168,21.989])],
 'ark':[(26,'Pressure cells',[226,140,0]),(7,'Cooling banks',[-410,84,86])],
 'judge':[(21,'Horizon socket',[242,0,0]),(7,'Thermal comb',[-76,304,79]),(22,'Projector',[-36,-196,152])],
 'writ':[(22,'Field socket',[239,0,0]),(1,'Drive bank',[-318,154,23])],
 'thorn':[(22,'Field collar',[231,0,0]),(1,'Drive bank',[-185,-155,23])],
 'razor':[(1,'Pursuit drive',[-416,54,0]),(34,'Clock vane',[255,293,0])],
 'gate':[(20,'Inner flywheel',[-13,391,0]),(21,'Measuring arm',[41,-325,0])],
 'dock':[(None,'Reserve grip',[-337,-321,0]),(None,'Outer yoke',[337,93,403])]
}

def geometry(key,lod):
    items=list(parts(key,lod))
    cloud=np.concatenate([v[4] for v in items],axis=0)
    size=np.ptp(cloud,axis=0)
    target=np.array([int(FLEET[key][m]) for m in ('length','height','beam')])
    assert np.allclose(size,target,rtol=1.e-5),(key,size,target)
    # Convex vertices let the orthographic lens fit each body at any attitude.
    hull=ConvexHull(cloud)
    hp=np.round(cloud[hull.vertices].astype(float),4).tolist()
    sc=np.fromfile(MESHES/f'{key}{lod}.dat',count=6,dtype='<f4')
    def fit(p):return np.round(((np.array(p)-sc[3:])*sc[:3])*1000,4).tolist()
    labs=[[None if b is None else f'{b:02}',label,p if key in METRIC else fit(p)] for b,label,p in LABELS[key]]
    # Unlit single-colour dorsal or side silhouette. Build directly from coarse
    # mesh triangles and keep an alpha channel for accessible interface colours.
    icons=list(parts(key,0))
    a=np.array([0,1]) if key not in ('gate','dock','needle','razor','tender','picket','sound') else (np.array([0,2]) if key not in ('gate','dock') else np.array([2,1]))
    w,h=404,208
    scale=min(.94*w/size[a[0]],.94*h/size[a[1]])
    img=Image.new('L',(w,h),0)
    paint=ImageDraw.Draw(img)
    for d,axis,piv,sp,v,tri,col in icons:
        p=v[:,a]*np.array([scale,-scale])+np.array([w*.5,h*.5])
        for t in np.rint(p[tri]).astype('int32').reshape(-1,6).tolist():
            paint.polygon(t,fill=255)
    alpha=img.resize((202,104),Image.Resampling.LANCZOS)
    png=Image.new('RGBA',alpha.size,'white')
    png.putalpha(alpha);data=io.BytesIO();png.save(data,format='PNG',optimize=True)
    return dict(hull=hp,labels=labs,mark=enc(data.getvalue()),lod=lod)

def departures():
    exe=NPM/'sample'
    # Rebuild only when a header or this extractor changes. A UI or data-only
    # pass does not need to recompile the production stage a second time.
    includes=[*(ROOT/'src').glob('*.hpp'),*(ROOT/'src').glob('*.inl'),HERE/'samples.cpp']
    if not exe.exists() or max(p.stat().st_mtime for p in includes)>exe.stat().st_mtime:
        subprocess.run(['g++','-std=c++20','-fopenmp','-Wno-volatile','-Iworkshop/tools/usr/include',
            'studio/samples.cpp','-o',str(exe),'-l:libembree4.so.4'],cwd=ROOT,check=True)
    samples=json.loads(subprocess.check_output([str(exe)],cwd=ROOT))
    for hull in ('needle','razor'):
        rows=samples[hull]
        assert len({(r['slot'],r['hull']) for r in rows})==len(rows)
        n=int(FLEET[hull]['units'])
        assert len({t for r in rows for t in r['departures']})==n
        assert all(r['departures'][0]>r['open'] for r in rows)
    assert len(samples['pod'])==int(FLEET['pod']['units'])
    return samples

def data(models):
    ships=[]
    drive=records(ROOT/'design/engineering/drive/fleet.csv')
    cameras=records(ROOT/'design/engineering/inspection.psv')
    for s in SHIPS:
        out=dict(s)
        for k in ('length','beam','height','tonnes','bays','units','crew'):
            if out[k] is not None:out[k]=int(out[k])
        key=s['key']
        entry,model=models[key]
        lod=2 if key in ALREADY_FULL else 1
        out.update(geometry(key,lod))
        # Keep the same physical spans and sight lines as the inspection
        # negatives. Atlas uses an orthographic projection for measurement.
        out['studies']=[]
        for r in cameras:
            if r['id']!=key:continue
            if r['width_m']>.90*max(out['length'],out['beam'],out['height']):continue
            triples=lambda v:list(map(float,v.split(',')))
            name=re.sub(r'^[0-9]+-','',r['view']).removeprefix(s['name'].removeprefix('The '))
            if not name:name='Detail'
            if name=='port':name='Port'
            aim=triples(r['aim_m'])
            eye=triples(r['eye_direction'])
            assert len(aim)==len(eye)==3 and all(math.isfinite(x) for x in [*aim,*eye])
            out['studies'].append(dict(name=name,aim=aim,eye=eye,width=r['width_m']))
        d=next((d for d in drive if d['hull']==key),None)
        if d and d['mouths']:
            assert d['length_m']==out['length'] and d['tonnes']==out['tonnes']
            out['drive']={k:d[k] for k in ('mouths','area_m2','test_axial_m_s2')}
        out.update(entry)
        ships.append(out)
    bays=records(ROOT/'design/plans/bays.csv')
    assert all(b['fit'] and b['response'] for b in bays)
    for ship in ships:
        active=[b for b in bays if b['hull']==ship['key']]
        assert len(active)==ship['bays']
        if active:
            assert abs(sum(b['tonnes']+b['payload_t'] for b in active)-ship['tonnes'])<.01,ship
            ids={b['id'] for b in active}
            assert all(n in ids for n,_,_ in ship['labels']),(ship['key'],[n for n,_,_ in ship['labels'] if n not in ids])
    systems=records(LOG/'compartments.psv')
    for s in systems:
        for k in list(s):
            if k not in ('id','family','room','breach'):s.pop(k)
    design=records(LOG/'designs.csv')
    changes=records(LOG/'changes.csv')
    ages=records(LOG/'decades.csv',strings=())
    census=records(LOG/'census.csv')
    ports=records(LOG/'ports.csv',strings=())
    starters={row['target']:row['persons'] for row in records(LOG/'ledger.csv') if row['kind']=='port'}
    byid={p['id']:p for p in ports}
    for p in ports:
        if p['id']==0:continue
        if p['opens']<=2300:p['founders']=starters[p['system']]
        parent=byid[p['parent']]
        assert parent['opens']<=p['seed']-8 and p['via']==parent['system']
        assert abs(math.dist([p[k] for k in 'xyz'],[parent[k] for k in 'xyz'])-p['hop_ly'])<.0008
        assert p['opens']>=p['seed']+math.ceil(p['hop_ly'])
    for d in design:
        year=d['year']
        xs=[c for c in changes if c['year']==year]
        assert len(xs)==len(systems)
        assert abs(sum(c['tonnes'] for c in xs)-d['tonnes'])<.005
        assert sum(c['tonnes']>0 for c in xs)==d['activeBays']
        pop=next(c for c in census if c['year']==year)
        samples=[a for a in ages if a['year']==year]
        assert len(samples)==pop['ports']
        assert sum(a['people'] for a in samples)==pop['offworld']+pop['sol']
        assert len([s for s in ports if s['seed']<=year<s['opens']])==pop['underway']
        assert all(p['id'] in {a['id'] for a in samples} for p in ports if p['opens']<=year)
    return dict(ships=ships, systems=systems, bays=bays, years=design, changes=changes, census=census,
                populations=ages, ports=ports, sensitivity=records(LOG/'sensitivity.csv'), launches=departures())

def stern_drives():
    """Pick measured points on the active tier, in metres. Contact labels
    on axial views should not point through the stern to bow fittings."""
    mounts=records(ROOT/'design/engineering/drive/mounts.csv')
    stations={}
    for lod in (1,2):
        for key in ('sound','tender','picket','pod','ark','judge','writ','thorn','razor'):
            rows=[r for r in mounts if r['hull']==key and r['detail']==lod]
            assert rows and all(r['shape']=='ellipse' for r in rows)
            # Equal-radius apertures can differ in the last decimal after
            # mesh fitting. Identify the centre by its transverse offset.
            central=min(rows,key=lambda r:(abs(r['z_m']),-r['r_y_m']*r['r_z_m']))
            candidates=[r for r in rows if r['z_m']<-.001]
            other=min(candidates,key=lambda r:(r['z_m'],-r['y_m'])) if candidates else None
            def mark(name,r,offset=0.):
                p=[r['x_m'],r['y_m'],r['z_m']+offset*r['r_z_m']]
                return ['01',name,[round(v,4) for v in p]]
            if key in ('tender','picket'):
                assert abs(central['z_m'])<.001 and other
                # Aim beside the occluding hub, on the narrow active strip.
                points=[mark('Alignment',central,.354),mark('Outer drive',other)]
            elif key in ('sound','ark'):
                points=[mark('Main drive',central),mark('Outer drive',other)]
            elif key=='pod':
                points=[mark('Return drive',other)]
            else:
                points=[mark('Drive bank',central)]
            stations[f'{key}-{lod}']=points
    return stations

def port_lights():
    """Use the sun and broad Rán sky sources of the current film build."""
    sky=(ROOT/'src/heavens.inl').read_text()
    light=(ROOT/'src/radiometry.inl').read_text().split('yard[5]={')[1].split('};')[0]
    quantity=lambda values:list(map(float,values.replace('f','').split(',')))
    sun=quantity(re.search(r'V sun=unit\(V\((.*?)\)\)',sky)[1])
    sun=[x/math.hypot(*sun) for x in sun]
    flux=quantity(re.search(r'V solar=V\((.*?)\)',sky)[1])
    radius=float(re.search(r'starRadius\(\)const\{return arrival\?.*?:(.*?)f;',sky)[1])
    sources=[[sun,flux,(.5*radius)**2]]
    for d,f,s in re.findall(r'\{V\((.*?)\), V\((.*?)\),sq\((.*?)f\)\}',light):
        sources.append([quantity(d),quantity(f),float(s)**2])
    assert len(sources)==6
    assert all(len(d)==len(f)==3 and abs(math.hypot(*d)-1)<.00001 and 0<s<1 for d,f,s in sources)
    return sources

def build():
    if '--full' in sys.argv:export(True)
    cache=HERE/'node_modules'/'atlas.local.json'
    if '--ui' in sys.argv and '--full' not in sys.argv and cache.exists():
        block=json.loads(cache.read_text())
    else:
        models=export(False)
        db=data(models)
        def compact(b):return enc(zlib.compress(b,7))
        block={'atlas':compact(json.dumps(db,separators=(',',':'),ensure_ascii=False).encode())}
        for k,(_,model) in models.items():block[k]=compact(packet(model))
        block['rackpod']=compact(packet(Writer(FLEET['pod'],0).write()))
        for k,surface in surface_arrays().items():block[k]=compact(surface)
        tmp=cache.with_suffix('.tmp')
        tmp.write_text(json.dumps(block))
        tmp.replace(cache)
        print('Atlas columns',[(k,len(v)) for k,v in db.items()])
    if '--data' in sys.argv:return
    markup=(HERE/'index.html').read_text()
    css=(HERE/'atlas.css').read_text()
    inter=NPM/'@fontsource-variable/inter/files/inter-latin-wght-normal.woff2'
    plex=NPM/'@fontsource/ibm-plex-mono/files/ibm-plex-mono-latin-400-normal.woff2'
    css=css.replace('__INTER__',enc(inter.read_bytes())).replace('__PLEX__',enc(plex.read_bytes()))
    deps=['three','fflate','@fontsource-variable/inter','@fontsource/ibm-plex-mono']
    legal=''
    for dep in deps:
        version=json.loads((NPM/dep/'package.json').read_text())['version']
        legal+=f'\n{dep} {version}\n{"-"*43}\n\n'+(NPM/dep/'LICENSE').read_text().strip()+'\n\n'
    (HERE/'Third-party.txt').write_text(legal,encoding='utf-8')
    js=subprocess.run([str(NPM/'.bin/esbuild'),str(HERE/'main.js'),'--bundle','--minify',
                       '--define:__RAN_LIGHT__='+json.dumps(port_lights(),separators=(',',':')),
                       '--define:__STERN_DRIVES__='+json.dumps(stern_drives(),separators=(',',':')),
                       '--target=es2020','--legal-comments=none','--format=iife'],cwd=ROOT,capture_output=True)
    if js.returncode:raise RuntimeError(js.stderr.decode())
    bundle=js.stdout.decode()
    assert '</script' not in bundle.lower()
    out=markup.replace('__FLEET__',json.dumps(block)).replace('__STYLE__',css).replace('__LICENSES__',html.escape(legal)).replace('__BUNDLE__',bundle)
    out=out.replace('__FINE__',fine_parts())
    dest=HERE/'Atlas.html'
    if len(out.encode('utf-8'))>48_000_000:raise ValueError('Atlas exceeds 48 MB')
    tmp=dest.with_suffix('.html.tmp')
    tmp.write_text(out,encoding='utf-8')
    tmp.replace(dest)
    print(f'{dest.name}  {dest.stat().st_size/1e6:.2f} MB')

if __name__=='__main__':build()
