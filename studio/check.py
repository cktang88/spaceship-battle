"""Verify the binary scene exports against the film meshes and current ledgers.
Run after a full build, from the project root with environment.sh sourced."""
import json, csv, struct, math, base64, zlib
from pathlib import Path
import numpy as np
from embed import packet, surface_arrays
from models import ROOT, MODELS, SHIPS, parts, material, corners, alignment_texture

HERE=ROOT/'studio'
T={5126:'<f4',5123:'<u2',5125:'<u4',5121:'u1'}
D={'VEC2':2,'VEC3':3,'VEC4':4,'SCALAR':1}
def decode(blob):
    tag,version,size,n,typ=struct.unpack_from('<4sIII4s',blob)
    assert (tag,version,size,typ)==(b'glTF',2,len(blob),b'JSON')
    meta=json.loads(blob[20:20+n])
    buflen,kind=struct.unpack_from('<I4s',blob,20+n)
    assert kind==b'BIN\0' and buflen==len(blob)-n-28
    def attr(index):
        a=meta['accessors'][index]
        v=meta['bufferViews'][a['bufferView']]
        off=n+28+v['byteOffset']+a.get('byteOffset',0)
        data=np.frombuffer(blob,T[a['componentType']],a['count']*D[a['type']],off)
        return data.reshape(a['count'],D[a['type']])
    return meta,attr

def angular_error(node,clock,keys):
    """Independent mid-interval slerp test against the source motor function."""
    axis,rate,drive=node['extras']['axis'],node['extras']['angularRate'],node['extras']['drive']
    assert drive in (1,2,3)
    assert clock[0]==0 and clock[-1]==360 and (np.diff(clock)>0).all()
    v=np.asarray(axis,dtype=float);v/=np.linalg.norm(v)
    assert np.max(np.abs(np.linalg.norm(keys,axis=-1)-1))<1.e-6
    assert np.min(np.sum(keys[1:]*keys[:-1],axis=1))>0.
    assert np.allclose(node['rotation'],keys[0],atol=1.e-7)
    def direct(t):
        a=t*rate
        if drive==3:a=.85*np.sin(a+.0006*node['translation'][0])
        return np.column_stack((np.sin(a/2)[:,None]*v[None,:],np.cos(a/2)))
    reference=direct(clock)
    assert np.max(np.abs(reference-keys))<1.e-6
    mid=(clock[1:]+clock[:-1])*.5
    test=keys[1:]+keys[:-1]
    test/=np.linalg.norm(test,axis=-1)[:,None]
    exact=direct(mid)
    err=4*np.arcsin(np.linalg.norm(test-exact,axis=-1)/2)
    return math.degrees(float(err.max()))

def inspect(buf,key,lod):
    meta,attr=decode(buf)
    extras=meta['asset']['extras']
    assert extras['classKey']==key and extras['sourceLOD']==lod
    assert extras['units']=='metres'
    escort=key in ('tender','picket')
    if escort:
        assert len(meta['images'])==len(meta['textures'])==1
        tex=meta['images'][meta['textures'][0]['source']]
        view=meta['bufferViews'][tex['bufferView']]
        start=28+struct.unpack_from('<I',buf,12)[0]+view['byteOffset']
        assert buf[start:start+view['byteLength']]==alignment_texture(key)
        assert meta['samplers'][0]['wrapS']==meta['samplers'][0]['wrapT']==33071
    original=list(parts(key,lod))
    optical=list(corners(key,lod))
    assert len(optical)==len(original)
    nd=meta['nodes']
    assert nd[0]['children']==list(range(1,len(original)+1))
    clips=meta.get('animations',[{'channels':[],'samplers':[]}])[0]
    joints={channel['target']['node']:clips['samplers'][channel['sampler']] for channel in clips['channels']}
    maxdelta=0.;maxrot=0.;ntri=0;low=np.full(3,np.inf);high=-low
    for j,(drive,axis,pivot,speed,xyz,tri,paint) in enumerate(original):
        node=nd[j+1]
        assert np.allclose(node['translation'],pivot,atol=1.e-6)
        e=node['extras']
        assert e['drive']==drive and e['angularRate']==speed and tuple(e['axis'])==tuple(axis)
        assert bool(drive)==(j+1 in joints)
        if drive:
            sample=joints[j+1]
            t=attr(sample['input']).reshape(-1).astype('f8')
            q=attr(sample['output']).astype('f8')
            maxrot=max(maxrot,angular_error(node,t,q))
        primitives=meta['meshes'][node['mesh']]['primitives']
        turned,reference=optical[j]
        curved=np.zeros(len(tri),dtype=bool);curved[turned]=True
        visited=set();seen=0
        aft=np.zeros(len(tri),bool)
        if escort:
            lamps=np.isin(paint[:,0],(18,19))
            aft[lamps]=xyz[tri[lamps,0],0]<-.409*extras['referenceEnvelope_m'][0]
        for pr in primitives:
            mat=meta['materials'][pr['material']]
            slot=mat['extras']['filmMaterial']
            returning=mat['extras'].get('alignmentReturn',False)
            expected,boost=material(slot,key,returning)
            smooth="NORMAL" in pr["attributes"]
            assert (slot,smooth,returning) not in visited and mat==expected
            visited.add((slot,smooth,returning))
            idx=attr(pr['indices']).reshape(-1,3)
            coords=attr(pr['attributes']['POSITION'])+pivot[None]
            color=attr(pr['attributes']['COLOR_0'])
            assert ('TEXCOORD_0' in pr['attributes'])==returning
            if returning:
                assert slot in (18,19)
                assert np.all(coords[:,0]<-.409*extras['referenceEnvelope_m'][0])
                yc,ry,rz=(-52,120.42,113.44) if key=='tender' else (-22.87,55.02,41.55)
                uv=attr(pr['attributes']['TEXCOORD_0']).astype(float)-.5
                assert np.max(np.abs(uv[:,0]*4*rz-coords[:,2]))<.0001
                assert np.max(np.abs(uv[:,1]*4*ry+yc-coords[:,1]))<.0001
                assert mat['emissiveTexture']=={'index':0}
                assert np.allclose(mat['emissiveFactor'],np.array([.197,.293,.362])*.62*.12)
            mask=(paint[:,0]==slot)&(curved==smooth)&(aft==returning)
            match=tri[mask]
            assert idx.shape==match.shape
            if smooth:
                n=attr(pr['attributes']['NORMAL'])
                assert np.max(np.abs(np.linalg.norm(n,axis=1)-1.))<1e-6
                assert np.array_equal(n[idx],reference[mask[turned]]), (key,slot,'normal mismatch')
                seen+=len(match)
            low=np.minimum(low,coords.min(0));high=np.maximum(high,coords.max(0))
            dist=np.max(np.abs(coords[idx]-xyz[match]))
            maxdelta=max(maxdelta,float(dist))
            # Every per-triangle tint must survive vertex splitting. Reconstruct
            # the expected normalized eight-bit vertex code from each source key.
            rgb=color[idx]
            assert (rgb[:,:,0]==rgb[:,:,1]).all() and (rgb[:,:,0]==rgb[:,:,2]).all() and (rgb[:,:,3]==255).all()
            target=np.clip(np.rint(paint[mask,1]*(255/(32768*boost))),0,255)
            assert np.array_equal(rgb[:,:,0],np.broadcast_to(target[:,None],idx.shape))
            ntri+=len(idx)
        assert visited=={(s,flag,h) for h in (False,True) for flag in (False,True)
                         for s in np.unique(paint[(curved==flag)&(aft==h),0])}
        assert seen==len(turned)
    envelope=np.asarray(extras['referenceEnvelope_m'])
    assert np.allclose(high-low,envelope,atol=.005,rtol=1.e-6)
    assert maxdelta<.007,(key,maxdelta)
    assert maxrot<.0004,(key,maxrot)
    return ntri,len(joints),maxdelta,maxrot

def close_rows(orig,packed):
    assert len(orig)==len(packed)
    for r,s in zip(orig,packed):
        for k,v in r.items():
            assert k in s
            if isinstance(s[k],str):assert s[k]==v,(k,s[k],v)
            elif s[k] is not None:assert s[k]==float(v),(k,s[k],v)

def rows(name):
    file=ROOT/'design'/name
    with file.open(encoding='utf-8-sig',newline='') as f:
        return list(csv.DictReader(f,delimiter='|' if file.suffix=='.psv' else ','))

def payload():
    markup=(HERE/'Atlas.html').read_text(encoding='utf-8')
    def tag_value(marker):
        start=markup.index('>',markup.index(marker))+1
        return markup[start:markup.index('</script>',start)]
    encoded=tag_value('<script type="application/json" id="payload">')
    packed=json.loads(encoded)
    assert all(v not in markup for v in ['__FLEET__','__BUNDLE__','__STYLE__','__LICENSES__','__INTER__','__PLEX__'])
    for k in ['sound','tender','ark','judge','writ','thorn','gate','dock']:
        encoded=tag_value(f'id="fine-{k}"')
        assert packet(zlib.decompress(base64.b64decode(encoded,validate=True)),restore=True)==(MODELS/f'{k}.glb').read_bytes()
    assert len(markup.encode('utf-8'))<48_000_000
    contents={k:zlib.decompress(base64.b64decode(v,validate=True)) for k,v in packed.items()}
    data=json.loads(contents.pop('atlas'))
    for k,v in surface_arrays().items():assert contents.pop(k)==v
    return data,{k:packet(v,restore=True) for k,v in contents.items()}

def gannet_callouts(data):
    """Recover the measured slots and inspect the glass at both extremes."""
    ship=next(s for s in data['ships'] if s['key']=='needle')
    assert ship['lod']==2
    labels={name:np.asarray(p) for _,name,p in ship['labels']}
    _,_,_,_,points,faces,paints=next(parts('needle',2))
    blue=points[faces[paints[:,0]==19]]
    assert np.min(np.abs(blue[:,:,2]))>.49
    assert np.max(abs(blue[:,:,0]+16.66))<.00002
    gross=0.
    for side in [-1,1]:
        target=labels['Drive slot'].copy()
        target[2]*=side
        subset=blue[blue[:,:,2].mean(axis=1)*side>0]
        low=subset.min(axis=(0,1));high=subset.max(axis=(0,1))
        assert np.max(np.abs(.5*(low+high)-target))<.00002
        assert np.max(np.abs(high-low-[0.,1.74,6.25]))<.00002
        assert len(subset)==2*(72+2)   # two rail faces and 72 ribs
        gross+=np.prod(high[1:]-low[1:])
        for key,slot in [('Upper optic',13),('Keel optic',13),('Heat vane',12),('Aft datum',9)]:
            centre=labels[key].copy();centre[2]*=side
            candidates=points[faces[paints[:,0]==slot]].mean(axis=1)
            if key=='Aft datum':
                # The stencil reads on opposite wings. Its two diagonals
                # differ, so test the common centre of the quad.
                pair=candidates[candidates[:,2]*side>0]
                assert len(pair)==2
                candidates=pair.mean(axis=0,keepdims=True)
            assert np.min(np.linalg.norm(candidates-centre,axis=1))<.00015,(key,centre)
    assert abs(gross-21.75)<.00002
    print('Verified two 6.25 × 1.74 m slots, four optical panes, thermal vanes and aft markings.',flush=True)

def engineering(data):
    raw=rows('engineering/drive/fleet.csv')
    faces=rows('engineering/drive/mounts.csv')
    count=0
    for s in data['ships']:
        k=s['key']
        if 'drive' in s:
            a=next(r for r in raw if r['hull']==k)
            for entry,value in s['drive'].items():
                assert value==float(a[entry]),(k,entry)
            m=[r for r in faces if r['hull']==k and r['detail']=='2']
            assert len(m)==s['drive']['mouths']
            A=sum((4 if r['shape']=='rectangle' else np.pi)*float(r['r_y_m'])*float(r['r_z_m']) for r in m)
            assert abs(A-s['drive']['area_m2'])<1e-4
            assert np.isclose(.9*A*5e6/(1000*s['tonnes']),s['drive']['test_axial_m_s2'])
        for c in s['studies']:
            assert np.linalg.norm(c['eye'])>0 and c['width']>0 and c['name']
            count+=1
    assert count>20
    print(f'Verified {count} close inspection cameras and engineering table.',flush=True)

def tables(data):
    for table,path in [('bays','plans/bays.csv'),('years','log/designs.csv'),('changes','log/changes.csv'),
                       ('ports','log/ports.csv'),('census','log/census.csv'),('populations','log/decades.csv'),
                       ('sensitivity','log/sensitivity.csv')]:
        close_rows(rows(path),data[table])
    close_rows(rows('plans/fleet.csv'),data['ships'][:-1])
    assert len(data['bays'])==321 and len(data['systems'])==36
    assert len({(s['hull'],s['id']) for s in data['bays']})==321
    assert all(b['fit'] and b['response'] for b in data['bays'])
    sound={s['id']:s for s in data['bays'] if s['hull']=='sound'}
    assert sound['13']['payload_t']==384000 and sound['25']['payload_t']==256000
    assert next(s for s in data['bays'] if s['hull']=='judge' and s['id']=='13')['payload_t']==106496
    assert sum(round(x['tonnes']*1000) for x in sound.values())==48_000_000*1000
    yrs=data['years'];assert [x['year'] for x in yrs]==[2026,*range(2030,2301,10)]
    for d in yrs:
        y=d['year'];entries=[c for c in data['changes'] if c['year']==y]
        assert len(entries)==len(set(c['id'] for c in entries))==36
        total=sum(round(c['tonnes']*1000) for c in entries)
        assert total==int(d['tonnes']*1000)
        if y==2300:
            for c in entries:
                b=sound[c['id']]
                assert abs(c['tonnes']-b['tonnes']-b['payload_t'])<.0001
        sky=d['idleWasteMW']/(.88*5.670374419e-8*(d['hotK']**4-3**4))
        assert abs(sky-d['radiating_km2'])<5.1e-8
        census=next(x for x in data['census'] if x['year']==y)
        pop={p['id']:p['people'] for p in data['populations'] if p['year']==y}
        assert len(pop)==census['ports']
        assert sum(pop.values())==census['sol']+census['offworld']
    pts={s['id']:s for s in data['ports']}
    assert len(pts)==357
    for s in pts.values():
        n=s
        for i in range(50):
            if n['parent']==-1:break
            p=pts[n['parent']]
            assert n['seed']>=p['opens']+8 and n['opens']>n['seed']
            assert n['via']==p['system']
            n=p
        assert n['system']=='Sol'
    assert data['census'][-1]['ran']==8793472 and data['census'][-1]['offworld']==631977015
    for k,h,total in [('needle',1,6400),('razor',4,8192)]:
        stream=data['launches'][k];departures=0
        for parent in range(h):
            obs=[q for q in stream if q['hull']==parent]
            assert len(obs)==(24 if h==1 else 16)
            assert sum(len(q['departures']) for q in obs)==total/h
            for q in obs:
                assert q['open']<q['departures'][0]
                assert np.all(np.diff(q['departures'])>0)
                departures+=len(q['departures'])
        assert departures==total
    pods=data['launches']['pod']
    assert len(pods)==16
    for i,p in enumerate(pods):
        q=np.array([-1589+303.425*(i//2),-555,507 if i%2 else -507])
        assert np.max(abs(q-p['p']))<.001
        assert np.max(abs(q-p['samples'][0][0]))<.01
        assert np.max(abs(np.linalg.norm(np.asarray([x[1] for x in p['samples']]),axis=1)-1))<1e-5
    print('Verified 321 allocations, 29 engineering dates, 1,044 changes, 357 routes, 5 controls, 14,608 departures.',flush=True)

def run():
    data,web=payload()
    tables(data)
    gannet_callouts(data)
    engineering(data)
    total=webtotal=joints=0
    manifest={s["file"]:s for s in csv.DictReader((MODELS/"Manifest.csv").open())}
    assert len(manifest)==len(data["ships"])
    maxdist=maxrot=0
    for ship in data['ships']:
        key=ship['key'];lod=ship['lod']
        full=inspect((MODELS/f'{key}.glb').read_bytes(),key,2)
        proxy=inspect(web[key],key,lod)
        assert ship['triangles']==proxy[0]
        record=manifest[key+'.glb']
        assert int(record['triangles'])==full[0] and int(record['joints'])==full[1]
        assert int(record['smooth_triangles'])==sum(len(c[0]) for c in corners(key,2))
        assert int(record['glass_triangles'])==sum(np.count_nonzero(p[-1][:,0]==13) for p in parts(key,2))
        print(f"{key:8s} {full[0]:7d} full triangles  {proxy[0]:6d} web  {full[1]} pivots  {full[2]*1000:.4f} mm  {full[3]:.7f} deg",flush=True)
        total+=full[0];joints+=full[1];webtotal+=proxy[0]
        maxdist=max(maxdist,full[2],proxy[2]);maxrot=max(maxrot,full[3],proxy[3])
    inspect(web['rackpod'],'pod',0)
    print(f"Totals {total:,} full triangles, {webtotal:,} web triangles, {joints} pivots.")
    print(f"Largest component errors {maxdist*1000:.4f} mm and {maxrot:.7f} deg at animation segment midpoints.")

if __name__=='__main__':run()
