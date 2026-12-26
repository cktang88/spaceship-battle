"""Pack the frame-centre readout, reduced hull meshes and offline UI.

Run from the TARE repository root. The capture executable writes its temporary
files to blocking/.work, preserving the film plates and all production assets.
"""
from pathlib import Path
import sys, os, re, hashlib, io, base64, csv, json, zlib, struct, math, subprocess
HERE=Path(__file__).resolve().parent
ROOT=HERE.parent
TMP=HERE/'.work'
NPM=ROOT/'studio/node_modules'
MESH=ROOT/os.environ.get('TARE_MESH_DIR','workshop/meshes')
TMP.mkdir(exist_ok=True)
os.environ['TMPDIR']=str(TMP)
os.environ['NODE_COMPILE_CACHE']=str(TMP/'node')
os.environ['OPENBLAS_NUM_THREADS']='1'
os.environ['OMP_NUM_THREADS']='1'
def b64(x):return base64.b64encode(x).decode('ascii')
def encode(x):return json.dumps(x,separators=(',',':'),ensure_ascii=False)
def compress(x):return b64(zlib.compress(x,6))
def blob(x):return compress(encode(x).encode())
def read_csv(filename):
    with (ROOT/'design'/filename).open(encoding='utf-8') as f:return list(csv.DictReader(f,delimiter='|'))
def sources():
    source=[HERE/'capture.cpp',HERE/'observations.hpp',ROOT/'design/Edit.psv',ROOT/'design/Opening.psv']+[ROOT/'src'/f for f in [
        'production.inl','blocking.inl','direction.inl','effects.inl','core.hpp','trace.hpp','radiometry.inl',
        'nozzles.inl','heavens.inl','clouds.cpp','shading.inl','sortie.hpp','fracture.hpp','noise.hpp']]
    return {str(f.relative_to(ROOT)):hashlib.sha256(f.read_bytes()).hexdigest() for f in source}
def build_capture():
    out=TMP/'capture'
    manifest=sources()
    # A call-site observer sees the director's actual parameters before
    # culling and projection. The observed functions still run as written.
    # The scratch translation unit is local to the blocking build.
    source='\n'.join((ROOT/'src'/name).read_text() for name in ['effects.inl','blocking.inl','direction.inl'])
    observed=re.sub(r'(?<!::)\b(smallcraft|seam|flash)\(',r'logbook::\1(*this,__func__,',source)
    for name in ('smallcraft','seam','flash'):
        assert f'logbook::{name}(*this' in observed
    (TMP/'observed.inl').write_text(observed)
    subprocess.run(['g++','-std=c++20','-O1','-march=native','-ffast-math','-fopenmp','-Wno-volatile',
        '-Iworkshop/tools/usr/include','blocking/capture.cpp','-o',str(out),'-l:libembree4.so.4'],cwd=ROOT,check=True)
    subprocess.run([str(out)],cwd=ROOT,check=True)
    # Preserve the build-time record across later --cache runs.
    (TMP/'source.json').write_text(encode(manifest))
def tile(shot,mid):
    from PIL import Image
    shots=['survey30','selects','studies']
    if shot==48:return dict(img='',at=mid,study=False)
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
        # Keep all Gannet surfaces at the inspection tier. The offsets of
        # the lip, guide strips and serial would be lost in a coarse cell.
        if grid is None:
            gain=float(np.abs(points).max())/32760.
            assert len(points)<65536
            ends=np.cumsum(np.bincount(part_ids,minlength=num_parts)).astype('<u2')
            return (struct.pack('<fII',gain,len(points),len(faces))+
                    np.rint(points/gain).astype('<i2').tobytes()+faces.astype('<u2').tobytes()+
                    material.tobytes()+tint.tobytes()+ends.tobytes())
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
    assert read('<I')[0]==0x54415233,'Refresh the blocking capture'
    for h in range(read('<I')[0]):
        dims=read('<3f')
        for split in range(read('<I')[0]):
            detail,parts=read('<II')
            joints=[read('<II7f') for _ in range(parts)]
            points=buf('<f4',3)
            faces=buf('<u4',3)
            material=buf('u1',1)
            tint=buf('u1',1)
            if h in (12,13,14):continue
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
                if h==3 and not chunks:
                    chunks.append(compress(simplify(points,faces,material,tint,part_ids,parts,None)))
                    continue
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
        july=[rounded('<7f') for _ in range(5)]
        materials=[rounded('<10f') for _ in range(28)]
        hot=[rounded('<3f') for _ in range(172)]
        jets=[[rounded('<4fI2f') for _ in range(read('<I')[0])] for _ in range(10)]
        planet={}
        if read('<I')[0]:
            planet['cloud']=compress(f.read(512*256*3))
            planet['rings']=compress(f.read(4096))
        assert not f.read(1)
        print('Measured nozzle groups',[len(j) for j in jets],flush=True)
        return dict(yard=yard,july=july,materials=materials,hot=hot,jets=jets,**planet)
def activity(src,events,clip):
    import numpy as np
    # Keep high bytes from neighbouring paths side by side before deflation.
    # Each control point is three signed centimetre coordinates and one
    # unsigned display intensity. Event endpoints remain in stage space.
    def array(width):
        count=struct.unpack('<I',src.read(4))[0]
        return np.frombuffer(src.read(count*width),dtype='u1').reshape(count,width)
    segments=array(6)
    knots=array(16)
    samples,worst=struct.unpack('<If',src.read(8))
    assert len(knots)==np.sum(segments[:,5],dtype=np.int64)
    assert samples==sum((segments[:,4].astype('i4')-segments[:,3]+1).tolist())
    assert worst<.001801
    total=sum(len(v)//40 for v in events)
    offsets=np.cumsum([0]+[len(v)//40 for v in events],dtype='<u4')
    fx=np.frombuffer(b''.join(events),dtype='<f4').reshape(total,10)
    # Storing integer millimetres keeps the through-lens attachment points
    # accurate even on the nearest hardware. Preserve RGB and kind as bytes.
    fxdata=np.empty_like(fx,dtype='<i4')
    fxdata[:,:7]=np.rint(fx[:,:7].astype('f8')*1e6)
    fxdata[:,7]=np.rint(fx[:,7]*4096)
    fxdata[:,8:]=fx[:,8:].view('<i4')
    # Inspection and the socket raid each combine weapons with physical
    # links. Separate their control layers using the recorded gauge in mm
    # and the shot. A beam and a link retain the same timed endpoints.
    layers={13:(12800,1,0),23:(2700,0,1),26:(12000,0,1),31:(6700,0,1)}
    if clip['id'] in layers:
        gauge,source,target=layers[clip['id']]
        hit=(fxdata[:,6]==gauge)&(fxdata[:,8]==source)
        assert np.any(hit),clip['slug']
        fxdata[hit,8]=target
    block=struct.pack('<III',len(segments),len(knots),total)+offsets.tobytes()
    block+=segments.T.tobytes()+knots.T.tobytes()+fxdata.view('u1').T.tobytes()
    clip['flightSamples']=samples
    clip['flightError']=float(worst)
    clip['events']=total
    return compress(block)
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
        assert u32.unpack(src.read(4))[0]==0x54415233,'Refresh shot capture before packing'
        sid,first,count=struct.unpack('<iii',src.read(12))
        assert sid==n and first+576==clip['start'] and count==clip['count']
        camera=[]; sky=[]; lamps=[]; events=[]
        for k in range(count):
            c=frame.unpack(src.read(44))
            camera.append(c)
            sky.append(frame.unpack(src.read(44)))
            if k%3==0 or k==count-1:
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
            size,=u32.unpack(src.read(4))
            events.append(src.read(size*40))
        action=activity(src,events,clip)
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
        screen=((h==2 and tag>=20 and n not in (4,40)) or (h in (7,8) and tag>=345) or (h==1 and 10<=tag<27)) and not split
        fast=split or h in (102,18,27,3,9) or h==4 and n in (37,38,47)
        stride=(6 if n==7 else 24) if screen else 1 if fast else 3
        # Gaps in the visibility sequence start new tracks.
        chunks=[[]]
        for row in rows:
            if chunks[-1] and row[0]-chunks[-1][-1][0]>1:chunks.append([])
            chunks[-1].append(row)
        for part in chunks:
            samples=[a for i,a in enumerate(part) if i==0 or i==len(part)-1 or a[0]%stride==0]
            # Quantise the moving sample relative to its own track position.
            # Coordinates are 1 mm on close props, 10 cm on distant fleets.
            delta=1e4 if screen else 1e6
            firstpos=[round(a,6) for a in samples[0][1:4]]
            lastpos=firstpos[:]
            d=[]
            for r in samples:
                ff,x,y,z,qx,qy,qz,qw,sx,sy,sz,v,clock,thrust,heat,activation=r
                p=[round((a-b)*delta) for a,b in zip((x,y,z),lastpos)]
                lastpos=[a+b/delta for a,b in zip(lastpos,p)]
                d+=[ff,*p]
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
    return [compress(cams.tobytes()),blob(tracks),compress(np.asarray(sky,dtype='<f4').tobytes()),blob(lamps),action]
def from_html():
    src=(HERE/'Blocking.html').read_text(encoding='utf-8')
    return json.loads(src.split('<script type="application/json" id="archive">',1)[1].split('</script>',1)[0])
def previous_stage():
    # Recompress a few shots from a frozen stage. The capture source and
    # all camera bytes are checked before their original hashes are reused.
    old=from_html()
    assert old['version']==3
    current=sources()
    assert old['hashes'].keys()==current.keys()
    for path,digest in old['hashes'].items():
        if path.startswith('blocking/') or path.startswith('design/'):assert current[path]==digest,path
    for path,digest in old['hulls'].items():
        assert hashlib.sha256((MESH/path).read_bytes()).hexdigest()==digest,path
    return old
def bake(selected=None,old=None):
    # A geometry or lighting pass should not replace the illustrated index.
    # --ui --plates swaps in the verified production stills separately.
    keep=(HERE/'Blocking.html').exists() and '--plates' not in sys.argv
    clips=roster(not keep)
    if keep:
        for prior,c in zip((old or from_html())['clips'],clips):
            assert prior['id']==c['id'] and prior['count']==c['count']
            c.update({k:prior[k] for k in ('img','at','study')})
    if old:
        shapes,rigs,lighting=(old[k] for k in ('shapes','rigs','lighting'))
    else:
        with (TMP/'shapes.bin').open('rb') as f:shapes,rigs=geometry(f)
        lighting=photometry()
    frames=[]
    for index,q in enumerate(clips):
        if old and q['id'] not in selected:
            assert old['clips'][index]['id']==q['id']
            for k in ('flightSamples','flightError','events','km','lens','n'):q[k]=old['clips'][index][k]
            frames.append(old['frames'][index])
        else:
            frames.append(read_movie(q))
            if old:assert zlib.decompress(base64.b64decode(frames[-1][0]))==zlib.decompress(base64.b64decode(old['frames'][index][0]))
        print(f"{q['slug']}   {q['n']:,} bodies   {q['flightSamples']:,} drone positions   {q['events']:,} contact samples   {sum(map(len,frames[-1])):,} bytes",flush=True)
    print(f"{len(clips)} shots   {sum(q['n'] for q in clips)} trajectories   {len(encode(frames)):,} bytes of motion",flush=True)
    keys='sound tender picket needle pod ark judge writ thorn razor gate dock rock hail sliver buoy shutter lip eye shut-0 shut-1 shut-2 shut-3 shut-4 shut-5 cage shepherd visitor'.split()
    meshes=sorted(set(MESH/(keys[int(k)//10]+str(r['detail'])+'.dat') for k,r in rigs.items()))
    fingerprints=old['hashes'] if old else json.loads((TMP/'source.json').read_text())
    hulls={p.name:hashlib.sha256(p.read_bytes()).hexdigest() for p in meshes}
    data=dict(version=3,clips=clips,frames=frames,shapes=shapes,rigs=rigs,lighting=lighting,hashes=fingerprints,hulls=hulls)
    if old and not (TMP/'source.json').exists():(TMP/'source.json').write_text(encode(fingerprints))
    (TMP/'data.json').write_text(encode(data),encoding='utf-8')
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
    assert data['version']==3,'Rebuild the director capture before updating the UI'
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
    selected=old=None
    if '--shots' in sys.argv:
        assert '--cache' in sys.argv and not any(k in sys.argv for k in ('--ui','--capture'))
        selected=set(map(int,sys.argv[sys.argv.index('--shots')+1].split(',')))
        assert selected and selected<=set(range(1,52))
        old=previous_stage()
    if not any(x in sys.argv for x in ('--cache','--ui')):build_capture()
    if '--capture' in sys.argv:sys.exit()
    if '--ui' not in sys.argv:bake(selected,old)
    if '--data' not in sys.argv:package()

