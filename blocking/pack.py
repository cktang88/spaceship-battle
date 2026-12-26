"""Pack the frame-centre readout, reduced hull meshes and offline UI.

Run from the TARE repository root. The capture executable writes its temporary
files to blocking/.work, preserving the film plates and all production assets.
"""
from pathlib import Path
import sys, os, hashlib, io, base64, csv, json, zlib, struct, math, subprocess
HERE=Path(__file__).resolve().parent
ROOT=HERE.parent
TMP=HERE/'.work'
NPM=ROOT/'studio/node_modules'
TMP.mkdir(exist_ok=True)
os.environ['TMPDIR']=str(TMP)
os.environ['NODE_COMPILE_CACHE']=str(TMP/'node')
os.environ['OPENBLAS_NUM_THREADS']='1'
os.environ['OMP_NUM_THREADS']='1'
def b64(x):return base64.b64encode(x).decode('ascii')
def encode(x):return json.dumps(x,separators=(',',':'),ensure_ascii=False)
def compress(x):return b64(zlib.compress(x,7))
def blob(x):return compress(encode(x).encode())
def read_csv(filename):
    with (ROOT/'design'/filename).open(encoding='utf-8') as f:return list(csv.DictReader(f,delimiter='|'))
def build_capture():
    out=TMP/'capture'
    subprocess.run(['g++','-std=c++20','-O1','-march=native','-ffast-math','-fopenmp','-Wno-volatile',
        '-Iworkshop/tools/usr/include','blocking/capture.cpp','-o',str(out),'-l:libembree4.so.4'],cwd=ROOT,check=True)
    subprocess.run([str(out)],cwd=ROOT,check=True)
def tile(shot,mid):
    from PIL import Image
    shots=['selects','t9','t8','plate7','plate6','deck','studies']
    for d in shots:
        sub=ROOT/'workshop'/d
        paths=[p for p in sub.glob('%02d-*.*'%shot) if p.suffix in ('.ppm','.png','.jpg','.jpeg')]
        if paths:
            frame=lambda p:int(p.stem.split('-')[-1])
            p=min(paths,key=lambda x:abs(mid-frame(x)))
            with Image.open(p) as im:
                img=im.convert('RGB').resize((312,130),Image.Resampling.LANCZOS)
                stream=io.BytesIO()
                img.save(stream,format='JPEG',quality=86)
            return dict(img=b64(stream.getvalue()),at=frame(p),study=d!='selects')
    if shot==48:return dict(img='',at=mid,study=False)
    raise FileNotFoundError(f'No preview for {shot}')
def roster(plates=True):
    table=read_csv('Opening.psv')+read_csv('Edit.psv')
    with (HERE/'cues.psv').open() as f:notes={int(row['slate']):row for row in csv.DictReader(f,delimiter='|')}
    clips=[]
    for r,b in zip(table,table[1:]):
        n=int(r['slate'])
        start=(int(r['start'])+24)*24
        count=(int(b['start'])-int(r['start']))*24
        detail=notes[n]
        clips.append(dict(id=n,slug='P'+str(n-48) if n>=49 else f'{n:02}',chapter=r['pass'],name=r['shot'],
            start=start,count=count,move=r['move'],action=r['action'],note=detail['note'],subject=detail['subject'],
            control=detail['control'],view=[float(x) for x in detail['view'].split(',')],
            cue=float(detail['sec']),point=detail['point'],**(tile(n,count//2) if plates else {})))
    assert len(clips)==51 and len(notes)==51 and sum(c['count'] for c in clips)==9216
    return clips
def geometry(src):
    import numpy as np
    # Isotropic vertex clustering preserves the 3D silhouettes and local pivot.
    # Quantise only geometry, in each asset's individual coordinates.
    def read(fmt):return struct.unpack(fmt,src.read(struct.calcsize(fmt)))
    def buf(code,n):return np.frombuffer(src.read(read('<I')[0]*np.dtype(code).itemsize*n),dtype=code).reshape(-1,n)
    def simplify(points,faces,material,tint,part_ids,num_parts,grid):
        # The coarsest mesh still contains both walls of long thin panels.
        snap=grid/np.ptp(points,axis=0).max()
        cells=np.rint(points*snap).astype('int32')
        # Keep joints independent where neighboring teeth touch. The part
        # prefix sorts the output vertices into contiguous drive ranges.
        key=cells[:,0]+cells[:,1]*np.int64(4096)+cells[:,2]*np.int64(4096**2)+part_ids*np.int64(4096**3)
        slot,ix,assign=np.unique(key,return_index=True,return_inverse=True)
        xyz=points[ix]
        drives=part_ids[ix]
        tri=assign[faces]
        sel=(tri[:,0]!=tri[:,1])&(tri[:,0]!=tri[:,2])&(tri[:,1]!=tri[:,2])
        tri=tri[sel]
        # Doubled pairs can arise when sides collapse into a single face.
        m=len(xyz)
        numbers=np.sort(tri,axis=1)@np.array([1,m,m*m],dtype='int64')
        ix=np.unique(numbers,return_index=True)[1]
        tri=tri[ix]
        paint=material.reshape(-1)[sel][ix]
        value=tint.reshape(-1)[sel][ix]
        keys,ids=np.unique(tri.reshape(-1),return_inverse=True)
        xyz=xyz[keys]
        if not len(ids):return None
        if len(keys)>=65536:return None
        ends=np.cumsum(np.bincount(drives[keys],minlength=num_parts)).astype('<u2')
        extent=max(1.e-6,float(np.abs(xyz).max()))
        gain=extent/32760.
        block=struct.pack('<fII',gain,len(keys),len(tri))
        pos=np.rint(xyz/gain).astype('<i2')
        return block+pos.tobytes()+ids.astype('<u2').tobytes()+paint.astype('u1').tobytes()+value.tobytes()+ends.tobytes()
    counts=[]
    data={};rigs={}
    assert read('<I')[0]==0x54415232,'Refresh the blocking capture to use the articulated meshes'
    for h in range(read('<I')[0]):
        dims=read('<3f')
        for split in range(read('<I')[0]):
            detail,parts=read('<II')
            joints=[read('<II7f') for _ in range(parts)]
            points=buf('<f4',3)
            faces=buf('<u4',3)
            material=buf('u1',1)
            tint=buf('u1',1)
            if h in (12,13,14,17):continue
            assert len(faces)==len(material)==len(tint)
            starts=[j[0] for j in joints]+[len(points)]
            part_ids=np.repeat(np.arange(parts),np.diff(starts))
            assert part_ids.size==len(points)
            rigs[str(h*10+split)]=dict(detail=detail,drives=[j[1:] for j in joints])
            chunks=[]
            # At 1x the largest hull covers 600 display pixels. Distant
            # vessels use the second and third mesh at the same physical size.
            tiers=((680,19300),(166,4450),(70,1200)) if h==10 else (
                ((530,17800),(110,3290),(41,640)) if not split and h<=11 else ((460,9300),(74,1650),(24,420)))
            for grid,limit in tiers:
                packed=None
                while grid>=12:
                    q=simplify(points,faces,material,tint,part_ids,parts,grid)
                    if q:
                        packed=q
                        if struct.unpack_from('<I',packed,8)[0]<=limit:break
                    grid=int(grid*.79)
                if not packed:break
                chunks.append(compress(packed))
                if struct.unpack_from('<I',packed,8)[0]<320:break
            if not chunks:raise ValueError((h,split))
            data[str(h*10+split)]=[dims,*chunks]
            counts.append(struct.unpack_from('<I',packed,8)[0])
    assert not src.read(1)
    print(f'{len(data)} distinct shapes   {len(encode(data)):,} encoded bytes',flush=True)
    print('Moving parts',sum(j[0]!=0 for r in rigs.values() for j in r['drives']),flush=True)
    return data,rigs
def photometry():
    with (TMP/'photometry.bin').open('rb') as f:
        def read(fmt):return struct.unpack(fmt,f.read(struct.calcsize(fmt)))
        def rounded(fmt):return [float('%.7g'%v) for v in read(fmt)]
        yard=[rounded('<7f') for _ in range(5)]
        materials=[rounded('<10f') for _ in range(28)]
        hot=[rounded('<3f') for _ in range(172)]
        jets=[[rounded('<4fI') for _ in range(read('<I')[0])] for _ in range(10)]
        planet={}
        if read('<I')[0]:
            planet['cloud']=compress(f.read(512*256*3))
            planet['rings']=compress(f.read(4096))
        assert not f.read(1)
        print('Measured nozzle groups',[len(j) for j in jets],flush=True)
        return dict(yard=yard,materials=materials,hot=hot,jets=jets,**planet)
def read_movie(clip):
    import numpy as np
    n=clip['id']
    filename=TMP/f'{n}.bin'
    keys={}
    frame=struct.Struct('<11f')
    actor=struct.Struct('<4i15f')
    source=struct.Struct('<7f')
    u32=struct.Struct('<I')
    with filename.open('rb') as src:
        assert u32.unpack(src.read(4))[0]==0x54415232,'Refresh shot capture before packing'
        sid,first,count=struct.unpack('<iii',src.read(12))
        assert sid==n and first+576==clip['start'] and count==clip['count']
        camera=[]; sky=[]; lamps=[]
        for k in range(count):
            c=frame.unpack(src.read(44))
            camera.append(c)
            sky.append(frame.unpack(src.read(44)))
            if k%3 and k<count-1:continue
            size,=u32.unpack(src.read(4))
            lamps.append([k,[[round(v,6) for v in row] for row in source.iter_unpack(src.read(size*source.size))]])
            size,=u32.unpack(src.read(4))
            for row in actor.iter_unpack(src.read(size*actor.size)):
                h,tag,split,occ,*state=row
                # In 11 the foreground craft becomes five separate sections.
                # The other two pickets share its numeric label in the script.
                if n==11 and h==2 and tag==0 and split==0 and c[10]>=89.51:occ+=1
                key=(h,tag,split,occ)
                keys.setdefault(key,[]).append([k,*state])
        assert src.tell()==filename.stat().st_size
    cams=np.ascontiguousarray(camera,dtype='<f4')
    assert np.isfinite(cams).all()
    assert np.max(np.abs(np.linalg.norm(cams[:,3:7],axis=1)-1))<.00001
    assert cams[:,7].min()>5 and cams[:,7].max()<150
    if n==16:assert abs(np.mean(np.diff(cams[:,10]))*24-.375)<.0001
    else:assert np.max(np.abs(cams[:,10]-(np.arange(count)+first+.5)/24))<.00005
    tracks=[]
    for key,rows in keys.items():
        h,tag,split,occ=key
        # Keep closely staged ships and all personal craft at the native
        # sampling rate. Far screens have smooth, long, near-linear paths.
        screen=((h==2 and tag>=20) or (h in (7,8) and tag>=345) or (h==1 and 10<=tag<27)) and not split
        sparse=h in (104,105)
        stride=24 if screen else 6 if sparse and n not in (20,21) else 3
        # Gaps in the visibility sequence start new tracks.
        chunks=[[]]
        for row in rows:
            if chunks[-1] and row[0]-chunks[-1][-1][0]>3:chunks.append([])
            chunks[-1].append(row)
        for part in chunks:
            samples=[a for i,a in enumerate(part) if i==0 or i==len(part)-1 or a[0]%stride==0]
            # Quantise the moving sample relative to its own track position.
            # Coordinates are 1 mm on close props, 10 cm on distant fleets.
            delta=1e4 if screen or sparse else 1e6
            firstpos=[round(a,6) for a in samples[0][1:4]]
            lastpos=firstpos[:]
            d=[]
            for r in samples:
                ff,x,y,z,qx,qy,qz,qw,sx,sy,sz,v,clock,thrust,heat,activation=r
                p=[round((a-b)*delta) for a,b in zip((x,y,z),lastpos)]
                lastpos=[a+b/delta for a,b in zip(lastpos,p)]
                d+=[ff,*p]
                if not sparse:
                    # Normalised signed quaternions, retained in Three.js order.
                    if qw<0:qx,qy,qz,qw=-qx,-qy,-qz,-qw
                    d.extend(round(a*32760) for a in (qx,qy,qz,qw))
                    if h in (101,106):d.extend(round(a*1.e5) for a in (sx,sy,sz))
                    elif h>=100 or split or h in (15,18,27):d.append(round(sx*1.e5))
                    if h in (100,101,106):d.append(round(v*100))
                    if h<100:
                        # Store the offset from the shot clock. This keeps
                        # the exact stops on projectors and launch rails.
                        d.extend(round(a*1000) for a in (v,clock-camera[ff][10],thrust,heat,activation))
            tracks.append([*key,delta,*firstpos,d])
    clip['km']=round(float(np.linalg.norm(np.diff(cams[:,:3],axis=0),axis=1).sum()),5)
    clip['lens']=[round(float(cams[i,7]),3) for i in [0,-1]]
    clip['n']=len(tracks)
    return [compress(cams.tobytes()),blob(tracks),compress(np.asarray(sky,dtype='<f4').tobytes()),blob(lamps)]
def from_html():
    src=(HERE/'Blocking.html').read_text(encoding='utf-8')
    return json.loads(src.split('<script type="application/json" id="archive">',1)[1].split('</script>',1)[0])
def bake():
    # A geometry or lighting pass should not replace the illustrated index.
    # --ui --plates swaps in the verified production stills separately.
    keep=(HERE/'Blocking.html').exists() and '--plates' not in sys.argv
    clips=roster(not keep)
    if keep:
        for old,c in zip(from_html()['clips'],clips):
            assert old['id']==c['id'] and old['count']==c['count']
            c.update({k:old[k] for k in ('img','at','study')})
    with (TMP/'shapes.bin').open('rb') as f:shapes,rigs=geometry(f)
    lighting=photometry()
    frames=[]
    for q in clips:
        frames.append(read_movie(q))
    print(f"{len(clips)} shots   {sum(q['n'] for q in clips)} trajectories   {len(encode(frames)):,} bytes of motion",flush=True)
    source=[HERE/'capture.cpp']+[ROOT/'src'/f for f in ['production.inl','blocking.inl','direction.inl','effects.inl','core.hpp','trace.hpp','radiometry.inl','nozzles.inl','heavens.inl','clouds.cpp','shading.inl']]
    keys='sound tender picket needle pod ark judge writ thorn razor gate dock rock hail sliver buoy shutter lip eye shut-0 shut-1 shut-2 shut-3 shut-4 shut-5 cage shepherd visitor'.split()
    source+=sorted(set(ROOT/'workshop/meshes'/(keys[int(k)//10]+str(r['detail'])+'.dat') for k,r in rigs.items()))
    fingerprints={str(f.relative_to(ROOT)):hashlib.sha256(f.read_bytes()).hexdigest() for f in source}
    (TMP/'data.json').write_text(encode(dict(version=2,clips=clips,frames=frames,shapes=shapes,rigs=rigs,lighting=lighting,hashes=fingerprints)),encoding='utf-8')
def continuity(data):
    # Two corrections made after the first pose capture. Do not let an
    # older standalone archive restore those background craft on a UI build.
    omissions={2:(2,40),5:(1,19)}
    for c,pair in zip(data['clips'],data['frames']):
        if c['id'] not in omissions:continue
        exclude=omissions[c['id']]
        old=json.loads(zlib.decompress(base64.b64decode(pair[1])))
        kept=[row for row in old if tuple(row[:2])!=exclude]
        if len(kept)!=len(old):
            pair[1]=blob(kept)
            c['n']=len(kept)
def package():
    if (TMP/'data.json').exists():
        data=json.loads((TMP/'data.json').read_text(encoding='utf-8'))
    else:
        # The distributed HTML contains the complete baked stage. A plate
        # update can therefore be done without .work or the film toolchain.
        data=from_html()
    # Refresh copy and study plates independently of the expensive stage pass.
    for c,new in zip(data['clips'],roster('--plates' in sys.argv)):
        assert c['id']==new['id'] and c['count']==new['count']
        c.update(new)
    continuity(data)
    if '--plates' in sys.argv:
        (TMP/'data.json').write_text(encode(data),encoding='utf-8')
    env={**os.environ,'NODE_PATH':str(NPM),'GOMAXPROCS':'1'}
    subprocess.run([str(NPM/'.bin/esbuild'),'blocking/main.js','--target=es2020',
          '--bundle','--format=iife','--minify','--legal-comments=none',f'--outfile={TMP}/ui.js'],cwd=ROOT,env=env,check=True)
    js=(TMP/'ui.js').read_text().replace('</script','<\\/script')
    styles=(HERE/'style.css').read_text()
    for tag,path in {'$INTER':'@fontsource-variable/inter/files/inter-latin-wght-normal.woff2',
                     '$PLEX':'@fontsource/ibm-plex-mono/files/ibm-plex-mono-latin-400-normal.woff2'}.items():
        styles=styles.replace(tag,b64((NPM/path).read_bytes()))
    licenses=[]
    for dep in ['three','fflate','@fontsource-variable/inter','@fontsource/ibm-plex-mono']:
        path=NPM/dep
        version=json.loads((path/'package.json').read_text())['version']
        licenses.append(f"{dep} {version}\n\n{(path/'LICENSE').read_text().strip()}")
    data['licenses']='\n\n'.join(licenses)
    content=(HERE/'page.html').read_text().replace('$STYLE',styles).replace('$CODE',js).replace('$DATA',encode(data).replace('<','\\u003c'))
    out=HERE/'Blocking.html'
    (TMP/'send.html').write_text(content,encoding='utf-8')
    (TMP/'send.html').replace(out)
    print('Wrote',out.relative_to(ROOT),f"{out.stat().st_size:,} bytes",flush=True)
if __name__=='__main__':
    if not any(x in sys.argv for x in ('--cache','--ui')):build_capture()
    if '--ui' not in sys.argv:bake()
    if '--data' not in sys.argv:package()

