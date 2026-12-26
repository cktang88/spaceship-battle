"""Export the TARE renderer's C++ geometry as stand-alone, animated glTF 2.0.

The source position is kilometre space after the authoring fit. glTF uses
metres. The film exposes a two-sided material and a tint for each triangle.
Reuse the production NormalMap before splitting materials. Hard surfaces stay
indexed and flat. Curved triangles also split at normal discontinuities, so a
beveled edge shares shading with its neighbours but a corner stays sharp.
"""
import csv, io, json, math, os, struct, subprocess
import numpy as np
from pathlib import Path
from collections import Counter

ROOT = Path(__file__).resolve().parents[1]
MESHES = Path(os.environ.get('TARE_MESH_DIR',ROOT/'workshop/meshes')).resolve()
FILES = MESHES.parent
MODELS = ROOT/'design/models'
NAMES = ['Dark refractory', 'Grey ceramic', 'Pale ceramic', 'White enamel', 'Ceramic', 'Carbon', 'Graphite', 'Copper', 'Gold',
         'Safety stripe', 'Oxide', 'Grille', 'Radiator', 'Optical glass', 'Frost', 'Stone', 'Char', 'Seam',
         'Cold strip', 'Blue return', 'Amber return', 'Custody signal', 'Amber signal', 'Service lamp',
         'Heat exchanger', 'Threshold', 'Standby', 'Halo']
DRIVES = ['Fixed', 'Coil', 'Counter', 'Traverse', 'Tilt', 'Flap', 'Reel']
TYPES = {'f': 5126, 'H': 5123, 'I': 5125, 'B': 5121}
SHIPS = list(csv.DictReader((ROOT / 'design/plans/fleet.csv').open(encoding='utf-8')))
SHIPS.append(dict(key='dock', name='Ice cradle', role='Reserve berth', flag='Joint trust',
                  length=5100, height=3500, beam=6300, tonnes=None, units=None, crew=None, bays=0,
                  special='Three open clamps once carried the emergency reserve. Separate grips let each end breathe as the cargo cools.',
                  weakness='A full inventory entry cannot replace the ice missing from the cradle.'))
FLEET = {s['key']:s for s in SHIPS}

def parts(key, lod=2):
    path = MESHES/f'{key}{lod}.dat'
    with path.open('rb') as f:
        def read(fmt): return struct.unpack(fmt, f.read(struct.calcsize(fmt)))
        def array(n, dtype):
            count,=read('<I')
            assert count < 10_000_000
            return np.frombuffer(f.read(count*n*np.dtype(dtype).itemsize), dtype=dtype).reshape(count,n)
        fit = read('<6f')
        n,=read('<I')
        assert 1 <= n <= 32
        for j in range(n):
            drive, *w = read('<I7f')
            axis,pivot,speed = w[:3],np.array(w[3:6], np.float32)*1000,w[-1]
            vert, tri, paint = array(3,'<f4')*1000, array(3,'<u4'), array(2,'<u2')
            assert len(paint)==len(tri) and tri.max() < len(vert)
            yield drive,axis,pivot,speed,vert,tri,paint
        assert not f.read(1)

def corners(key,lod):
    """Run the same native normal code as the renderer on unscaled positions."""
    helper=ROOT/'studio/normals.cpp'
    exe=ROOT/'studio/node_modules/corners'
    deps=[helper,*[ROOT/'src'/f for f in ['core.hpp','trace.hpp','fracture.hpp','normals.hpp']]]
    if not exe.exists() or max(p.stat().st_mtime_ns for p in deps)>exe.stat().st_mtime_ns:
        exe.parent.mkdir(parents=True,exist_ok=True)
        subprocess.run(['g++','-std=c++20','-march=native','-O3','-ffast-math','-fopenmp',
                        '-fno-math-errno','-fno-trapping-math','-Wno-volatile',
                        '-Iworkshop/tools/usr/include',str(helper),'-o',str(exe),'-l:libembree4.so.4'],
                       cwd=ROOT,check=True)
    data=subprocess.check_output([str(exe),key,str(lod)],cwd=ROOT)
    offset=0
    while offset<len(data):
        count,=struct.unpack_from('<I',data,offset);offset+=4
        ids=np.frombuffer(data,dtype='<u4',count=count,offset=offset);offset+=4*count
        ns=np.frombuffer(data,dtype='<f4',count=count*9,offset=offset).reshape(count,3,3);offset+=36*count
        assert not count or (np.isfinite(ns).all() and np.all(ids[1:]>ids[:-1]))
        yield ids,ns
    assert offset==len(data)

def incandescence(K):
    """Same logarithmic CIE sample interpolation as src/radiometry.inl."""
    if K<=850:return [0.,0.,0.]
    rows=[(850,.000019,.00000014),(1000,.0013,.00001),(1200,.056,.003),
          (1320,.32,.028),(1400,.863,.093),(1570,5.106,.769)]
    for (lo,r,g),(hi,s,t) in zip(rows,rows[1:]):
        if K<=hi:
            u=(K-lo)/(hi-lo)
            return [r*(s/r)**u,g*(t/g)**u,0.]
    raise ValueError(K)

def inspection_light(key,j,emission):
    """Fixed, low load inspection state. No strobe, overload or atmospheric glow.
    Working temperatures are illustrative. The film animates them and the clock
    and charge phases. The whole drive opening is never an area light on Gannet.
    """
    active={'sound':1320,'tender':1250,'judge':1180,'writ':1160,
            'thorn':1160,'ark':1080,'razor':980}.get(key,810)
    if j in (11,12,24):return incandescence(active-(260 if j==11 else 0))
    if j<18:return [0.,0.,0.]
    custody=key in ('judge','writ','thorn','razor')
    gain={18:.0682,19:.064,20:.076,21:.0682,22:.046,23:.0682,25:.021}.get(j,1.)
    if j==19 and key=='needle':
        # The 72 thin refractory returns and the outer sheaths share a slot.
        # Use the brighter centre of the height profile in plain glTF. WebGL
        # attenuates the sheaths according to distance from the slot centre.
        throttle=.10
        u=(throttle-.033)/(.47-.033)
        gain=.014*throttle*.96*(.08+.92*u*u*(3.-2.*u))
        emission=[71.,94.,117.]
    elif j==19:
        gain=(.028 if key=='sound' else .064)*.12*.96
    elif j==20:gain*=.11*.96*(.126 if custody else 1.)
    elif j==21 and custody:gain*=.4
    elif j==22 and key=='pod':gain=.154*.15*.65
    elif j==22 and key=='ark':gain*=.63*.56*.65
    elif key=='gate':gain*=.20 if j==25 else .22
    return [e*gain for e in emission]

# Project the weak return of src/shading.inl::escortReturn in YZ, in metres.
# Keep the textures embedded so the downloaded GLBs work in ordinary viewers.
ALIGNMENT={'tender':(-52.,120.42,113.44),'picket':(-22.87,55.02,41.55)}
RETURN_LEVEL=.12
RETURN_EMISSION=[v*.62*RETURN_LEVEL for v in (.197,.293,.362)]

def alignment_mask(key,xyz,tri,paint):
    aft=np.zeros(len(tri),dtype=bool)
    if key in ALIGNMENT:
        selected=(paint[:,0]==18)|(paint[:,0]==19)
        x=xyz[tri[selected],0]
        edge=-.409*int(FLEET[key]['length'])
        aft[selected]=(x<edge).all(axis=1)
        assert np.array_equal(aft[selected],(x<edge).any(axis=1)), 'Triangle straddles the drive cutoff'
    return aft

def alignment_uv(key,points):
    yc,ry,rz=ALIGNMENT[key]
    return np.column_stack((.5+points[:,2]/(4*rz),.5+(points[:,1]-yc)/(4*ry)))

def alignment_texture(key,res=512):
    from PIL import Image
    # Sample the small-footprint branch of the renderer at texel centres.
    def fade(a,b,x):
        u=np.clip((x-a)/(b-a),0.,1.)
        return u*u*(3.-2.*u)
    p=np.abs(((np.arange(res)+.5)/res-.5)*4.)
    w=.019
    sy=fade(.057+w,.057-w,p)
    sz=fade(.555+w,.403-w,p)*(p*ALIGNMENT[key][2]<=62.)
    gain=sy[:,None]*sz[None,:]
    srgb=np.where(gain<.0031308,12.92*gain,1.055*gain**(1/2.4)-.055)
    raw=io.BytesIO()
    Image.fromarray(np.rint(srgb*255).astype(np.uint8)).convert('RGB').save(raw,format='PNG')
    return raw.getvalue()

def material(j,key,aft=False):
    packed=(FILES/'finishes.bin').read_bytes()
    assert len(packed)==24*len(NAMES)
    code,metal,rough,*emission=struct.unpack_from('<I5f',packed,24*j)
    # Match the scene-linear 2.2 transfer in Textures::load. Preserve the source
    # coefficients and the inspection state separately in material extras.
    rgb=[(((code>>b)&255)/255.)**2.2 for b in [16,8,0]]
    optical=dict(rgb=rgb,roughness=rough,metallic=metal)
    if key=='needle':
        if j==19:rgb=[.034,.046,.058];rough=.351;metal=0.
        if j in (0,1,5,6):
            rgb=[a*b for a,b in zip(rgb,[1.19,1.043,.886])]
            rough-=.046
    if j==22 and key in ('ark','pod'):rgb=[v*.37 for v in rgb]
    if aft:
        assert key in ALIGNMENT and j in (18,19)
        rgb=[.0104,.0136,.0173];rough=.461;metal=0.
    boost=min(1.52,1/max(rgb))
    base=[min(1,v*boost) for v in rgb]
    working=inspection_light(key,j,emission)
    mat=dict(name=NAMES[j],doubleSided=True,pbrMetallicRoughness=dict(
        baseColorFactor=base+[1.0],metallicFactor=metal,roughnessFactor=rough),
        extras=dict(filmMaterial=j,source=optical,linearEmission=emission,
                    inspectionEmission=working))
    if aft:
        working=RETURN_EMISSION
        mat['name']='Recessed alignment return · '+NAMES[j]
        mat['extras'].update(inspectionEmission=working,alignmentReturn=True,
                             throttle=RETURN_LEVEL,aperture_m=list(ALIGNMENT[key]))
        mat['emissiveTexture']={'index':0}
    peak=max(working)
    if peak>0:
        mat['emissiveFactor']=[e/max(1.,peak) for e in working]
        if peak>1:
            mat['extensions']={'KHR_materials_emissive_strength':dict(emissiveStrength=peak)}
    return mat,boost

class Writer:
    def __init__(self,ship,lod):
        self.ship,self.lod=ship,lod
        k=ship['key']
        self.data=bytearray()
        self.g={
            'asset':dict(version='2.0',generator='TARE • studio/models.py',extras={
                'classKey':k,'sourceLOD':lod,'units':'metres','frame':'X forward, Y up, Z transverse',
                'normals':'Angle-weighted normals at bends up to 35 degrees. Flat normals elsewhere.',
                'referenceEnvelope_m':[int(ship[a]) for a in ('length','height','beam')],
                'registeredMass_t':int(ship['tonnes']) if ship.get('tonnes') else None}),
            'scene':0, 'scenes':[{'name':ship['name'],'nodes':[0]}],
            'nodes':[dict(name=ship['name'], children=[],extras={'affiliation':ship['flag'],'function':ship['role']})],
            'materials':[], 'bufferViews':[], 'accessors':[], 'meshes':[]
        }
        self.mat={}
        self.anim={'name':'Actuator travel • 360 s', 'samplers':[], 'channels':[]}
        self.stats=Counter()
        self.clocks={}
        self.rotations={}

    def add(self,typ,dimension,data,usage=None,bounds=False,norm=False):
        data=np.ascontiguousarray(data,dtype='<'+typ).reshape(-1,dimension)
        self.data.extend(b'\0'*(-len(self.data)%4))
        view=dict(buffer=0,byteOffset=len(self.data),byteLength=data.nbytes)
        self.data.extend(data.tobytes())
        if usage:view['target']=usage
        accessor=dict(bufferView=len(self.g['bufferViews']),byteOffset=0,componentType=TYPES[typ],
                      type=['','SCALAR','VEC2','VEC3','VEC4'][dimension],count=len(data))
        if bounds:
            accessor.update(min=data.min(axis=0).tolist(),max=data.max(axis=0).tolist())
        if norm:accessor['normalized']=True
        i=len(self.g['accessors'])
        self.g['bufferViews'].append(view)
        self.g['accessors'].append(accessor)
        return i

    def texture(self):
        if 'images' in self.g:return
        raw=alignment_texture(self.ship['key'])
        self.data.extend(b'\0'*(-len(self.data)%4))
        view=dict(buffer=0,byteOffset=len(self.data),byteLength=len(raw))
        self.g['images']=[dict(mimeType='image/png',bufferView=len(self.g['bufferViews']))]
        self.g['bufferViews'].append(view)
        self.g['samplers']=[dict(magFilter=9729,minFilter=9987,wrapS=33071,wrapT=33071)]
        self.g['textures']=[dict(sampler=0,source=0)]
        self.data.extend(raw)

    def primitive(self, points, triangles, palette, slot, mask, aft, pivot, normals=None):
        if (slot,aft) not in self.mat:
            if aft:self.texture()
            m,boost=material(slot,self.ship['key'],aft)
            self.mat[slot,aft]=len(self.g['materials']),boost
            self.g['materials'].append(m)
            if m.get('extensions'):self.g['extensionsUsed']=['KHR_materials_emissive_strength']
        m,boost=self.mat[slot,aft]
        raw=(triangles[mask].astype('int64')<<16) + palette[mask,1:2]
        if normals is None:
            tags,ids=np.unique(raw.reshape(-1),return_inverse=True)
        else:
            # First group original vertex and tint, then retain as many unique
            # corner normals as the renderer produced at that same point.
            n=normals.reshape(-1,3)
            raw=raw.reshape(-1)
            assert len(raw)==len(n)
            order=np.lexsort((n[:,2],n[:,1],n[:,0],raw))
            tags=raw[order];n=n[order]
            first=np.empty(len(tags),dtype=bool)
            first[0]=True
            first[1:]=(tags[1:]!=tags[:-1])|np.any(n[1:]!=n[:-1],axis=1)
            ids=np.empty(len(raw),dtype=np.uint32)
            ids[order]=np.cumsum(first,dtype=np.uint32)-1
            tags=tags[first];normals=n[first]
            self.stats.update(smooth_triangles=len(raw)//3)
        verts=points[tags>>16]
        tint=np.clip(np.rint((tags&65535)*(255/(32768.*boost))),0,255)
        attrs={'POSITION':self.add('f',3,verts,34962,bounds=True)}
        if aft:attrs['TEXCOORD_0']=self.add('f',2,alignment_uv(self.ship['key'],verts+pivot),34962)
        if normals is not None:attrs['NORMAL']=self.add('f',3,normals,34962)
        colors=np.full((len(verts),4),255,dtype=np.uint8)
        colors[:,:3]=tint[:,None]
        attrs['COLOR_0']=self.add('B',4,colors,34962,norm=True)
        # glTF reserves the all-ones value of index components.
        indices=self.add('H' if len(verts)<65536 else 'I',1,ids,34963)
        self.stats.update(dict(triangles=int(mask.sum()),vertices=len(verts),primitives=1))
        return dict(attributes=attrs,indices=indices,material=m,mode=4)

    def add_part(self,j,drive,axis,pivot,speed,points,tri,paint,turned,normals):
        name=f'{DRIVES[drive]} {j:02}'
        rel=points-pivot
        smooth=np.zeros(len(tri),dtype=bool);smooth[turned]=True
        prim=[]
        aligned=alignment_mask(self.ship['key'],points,tri,paint)
        for s in np.unique(paint[:,0]):
            selected=paint[:,0]==s
            for aft in (False,True) if aligned[selected].any() else (False,):
                use=selected&(aligned==aft)
                hard=use&~smooth
                if hard.any():prim.append(self.primitive(rel,tri,paint,int(s),hard,aft,pivot))
                bend=use&smooth
                if bend.any():prim.append(self.primitive(rel,tri,paint,int(s),bend,aft,pivot,normals[use[turned]]))
        self.stats.update(glass_triangles=int(np.count_nonzero(paint[:,0]==13)))
        node={'name':name,'translation':pivot.tolist(),'mesh':len(self.g['meshes']),'extras':dict(
            drive=drive,axis=axis,angularRate=speed,phase=float(pivot[0])*.0006 if drive==3 else 0.0)}
        self.g['meshes'].append(dict(name=name,primitives=prim))
        nd=len(self.g['nodes'])
        self.g['nodes'][0]['children'].append(nd)
        self.g['nodes'].append(node)
        self.stats.update(parts=1)
        if drive:
            # The clip spans the editorial duration. Revolute pivots use quaternion
            # slerp. Traverse motors have the same sinusoidal offset as the film.
            axis=np.asarray(axis,dtype=float)
            axis/=np.linalg.norm(axis)
            # Traverse interpolation stays below 0.0004 degrees at 0.35 rad/s.
            # 48 Hz aligns each held pose with a half-frame of a 24 fps master.
            n=360*48+1 if drive==3 else math.ceil(360*abs(speed)/(math.pi*.43))+1
            times=np.linspace(0.,360.,n,dtype='f4')
            angle=times.astype(float)*speed
            if drive==3:angle=.85*np.sin(angle+node['extras']['phase'])
            q=np.column_stack((np.sin(.5*angle)[:,None]*axis[None,:],np.cos(.5*angle)))
            node['rotation']=q[0].tolist()
            self.anim['channels'].append(dict(sampler=len(self.anim['samplers']),target={'node':nd,'path':'rotation'}))
            if n not in self.clocks:self.clocks[n]=self.add('f',1,times,bounds=True)
            key=(drive,tuple(axis),speed,node['extras']['phase'])
            if key not in self.rotations:self.rotations[key]=self.add('f',4,q)
            self.anim['samplers'].append(dict(input=self.clocks[n],output=self.rotations[key],interpolation='LINEAR'))
            self.stats.update(joints=1)

    def write(self):
        key=self.ship['key']
        for j,(part,shade) in enumerate(zip(parts(key,self.lod),corners(key,self.lod),strict=True)):
            self.add_part(j,*part,*shade)
        if self.anim['samplers']:self.g['animations']=[self.anim]
        self.g['buffers']=[{'byteLength':len(self.data)}]
        encoded=json.dumps(self.g,separators=(',',':'),ensure_ascii=False).encode()
        encoded+=b' '*(-len(encoded)%4)
        self.data.extend(b'\0'*(-len(self.data)%4))
        size=12+8+len(encoded)+8+len(self.data)
        return (struct.pack('<4sIII4s',b'glTF',2,size,len(encoded),b'JSON')+encoded+
                struct.pack('<I4s',len(self.data),b'BIN\0')+self.data)

def export(high=True):
    MODELS.mkdir(parents=True,exist_ok=True)
    results={}
    for ship in SHIPS:
        k=ship['key']
        w=Writer(ship,2 if high or k in ('needle','picket','pod','razor') else 1)
        data=w.write()
        results[k]=(dict(w.stats),data)
        if high:(MODELS/f'{k}.glb').write_bytes(data)
        print(f"{k:8s} {w.lod}  {len(data)/1e6:5.2f} MB {w.stats['triangles']:7,} triangles  {w.stats['joints']} moving parts",flush=True)
    if high:
        h=['file','class','role','bytes','vertices','triangles','parts','joints','primitives','smooth_triangles','glass_triangles']
        with (MODELS/'Manifest.csv').open('w',encoding='utf-8',newline='') as f:
            wr=csv.writer(f)
            wr.writerow(h)
            for k,(stats,data) in results.items():
                wr.writerow([f'{k}.glb',FLEET[k]['name'],FLEET[k]['role'],len(data),*[stats.get(m,0) for m in h[4:]]])
    return results

if __name__=='__main__':export()
