"""Read-only checks for the distributed offline blocking viewer, standard Python."""
import base64,csv,json,math,struct,zlib,sys,hashlib,os
from collections import Counter
from pathlib import Path

HERE=Path(__file__).resolve().parent
ROOT=HERE.parent
def read():
    html=(HERE/'Blocking.html').read_text(encoding='utf-8')
    obj=json.loads(html.split('<script type="application/json" id="archive">',1)[1].split('</script>',1)[0])
    return obj
def unpack(s):
    return zlib.decompress(base64.b64decode(s,validate=True))
def cue(c):
    return min(c['count']-1,max(0,math.floor(c['cue']*24)))
def compare_capture(c,chunk):
    with (HERE/'.work'/f"{c['id']}.bin").open('rb') as source:
        assert struct.unpack('<4i',source.read(16))==(0x54415233,c['id'],c['start']-576,c['count'])
        def skip(width):
            count,=struct.unpack('<I',source.read(4))
            source.seek(count*width,1)
        for k in range(c['count']):
            assert source.read(44)==chunk[44*k:44*k+44],(c['id'],k)
            source.seek(44,1)
            if k%3==0 or k==c['count']-1:skip(28)
            skip(76)
            skip(40)
def cameras(d):
    f=struct.Struct('<11f')
    frames=[]
    assert len(d['clips'])==len(d['frames'])==51
    for c,raw in zip(d['clips'],d['frames']):
        data=unpack(raw[0])
        if '--capture' in sys.argv:compare_capture(c,data)
        chunk=list(f.iter_unpack(data))
        assert len(chunk)==c['count'] and c['start']==len(frames)
        assert 0<=c['cue']<c['count']/24 and 0<=c['at']<c['count']
        if c['id']!=48:assert base64.b64decode(c['img'])[:2]==b'\xff\xd8'
        assert all(4<r[7]<150 and abs(math.hypot(*r[3:7])-1)<2e-6 for r in chunk)
        assert all(math.isfinite(x) for r in chunk for x in r)
        km=sum(math.dist(p[:3],q[:3]) for p,q in zip(chunk,chunk[1:]))
        assert abs(km-c['km'])<.00004,(c['slug'],km,c['km'])
        assert all(abs(b[10]-a[10]-(.015625 if c['id']==16 else 1/24))<.00005 for a,b in zip(chunk,chunk[1:]))
        frames.extend((c['id'],v) for v in chunk)
    assert len(frames)==9216
    if '--capture' in sys.argv:print('Standalone camera payloads match the director capture byte for byte')
    print('Checked 9,216 frame-centre camera poses and 51 shot ranges')
    compare(frames,ROOT/'design/Blockout.csv')
    compare(frames,ROOT/'workshop/survey30/report.csv',True)
def compare(frames,ref,survey=False):
    if not ref.exists():return
    revisions=Counter()
    rows=0
    maxima=[0.]*3
    with ref.open() as f:
        for r in csv.DictReader(f):
            rows+=1
            i=int(r['frame'])+576
            n,c=frames[i]
            assert n==int(r['shot'])
            if survey:
                # movie.cpp reports the third of four shutter samples. With
                # the .48-frame shutter this is .06 frames after the centre.
                # Estimate that pose locally for the separate study check.
                # clearance.cpp --poses checks the actual centres directly.
                sid,p=frames[i+1]
                assert sid==n
                sign=1 if sum(a*b for a,b in zip(c[3:7],p[3:7]))>=0 else -1
                c=[.94*a+.06*b*(sign if 3<=k<=6 else 1) for k,(a,b) in enumerate(zip(c,p))]
                norm=math.hypot(*c[3:7])
                c[3:7]=[v/norm for v in c[3:7]]
            x,y,z,w=c[3:7]
            forward=(-2*(x*z+y*w),-2*(y*z-x*w),2*(x*x+y*y)-1)
            up=(2*(x*y-z*w),1-2*(x*x+z*z),2*(y*z+x*w))
            asv=lambda k:[float(r[k+'_'+a]) for a in 'xyz']
            di=math.dist(c[:3],asv('eye'))
            da=max(math.dist(forward,asv('forward')),math.dist(up,asv('up')))
            df=abs(c[7]-float(r['hfov']))
            # One milliradian for the interpolation check allows for the
            # subframe kick right at the radiator break in shot 26.
            revised=di>.00015 or da>(.001 if survey else .00005) or df>(.0003 if survey else .0001)
            if revised:revisions[n]+=1
            if survey or not revised:maxima=[max(b,v) for b,v in zip(maxima,[di,da,df])]
    print('Compared',rows,'interpolated study poses at shutter sample 3 of 4' if survey else 'earlier 8 Hz layout samples')
    if not survey or revisions:print('Revised takes',dict(revisions))
    print('Remaining maxima in km, unit direction and degrees',','.join('%.3g'%m for m in maxima))
    if survey:assert not revisions,dict(revisions)
def shapes(d):
    tri=joints=0
    assert all(str(h*10) in d['shapes'] for h in range(19,25))
    assert d['version']==3 and set(d['shapes'])==set(d['rigs'])
    for key,(dims,*layers) in d['shapes'].items():
        assert min(dims)>0 and layers
        rig=d['rigs'][key]
        if int(key)%10==0 and int(key)//10 in (*range(12),18,25):assert rig['detail']==1
        pieces=rig['drives']
        for drive,x,y,z,px,py,pz,speed in pieces:
            if drive:
                assert abs(math.hypot(x,y,z)-1)<1.e-5 and abs(speed)>0
                joints+=1
        for l,encoded in enumerate(layers):
            src=unpack(encoded)
            unit,n,m=struct.unpack_from('<fII',src)
            assert len(src)==12+6*n+8*m+2*len(pieces) and n>=3 and m>=1
            assert unit>0 and max(memoryview(src)[12+6*n:12+6*(m+n)].cast('H'))<n
            start=12+6*(m+n)
            assert max(src[start:start+m])<=27
            ends=struct.unpack_from(f'<{len(pieces)}H',src,start+2*m)
            assert ends[-1]==n and list(ends)==sorted(ends)
            if l==0:assert all(b>a for a,b in zip((0,*ends),ends)),(key,ends)
            if l==0:tri+=m
            if key=='30' and l==0:assert m==5024,'Unexpected Gannet geometry'
    assert joints>=22
    print('Checked',len(d['shapes']),'mesh sets with',tri,'triangles at their highest level and',joints,'moving assemblies')
def lighting(d):
    l=d['lighting']
    assert len(l['materials'])==28 and len(l['yard'])==len(l['july'])==5 and len(l['hot'])==172
    assert all(len(m)==10 and 0<m[6]<=1 and min(m)>=0 for m in l['materials'])
    assert all(a[0]<=b[0] for a,b in zip(l['hot'],l['hot'][1:]))
    if 'cloud' in l:
        assert len(unpack(l['cloud']))==512*256*3
        assert len(unpack(l['rings']))==4096
    jets=[b for ship in l['jets'] for b in ship]
    assert len(l['jets'])==10 and len(jets)==88
    assert all(b[3]>0 and b[4] in (0,1) for b in jets)
    slots=l['jets'][3]
    assert len(slots)==2 and len([a for a in jets if a[6]])==2
    for x,y,z,r,cold,hy,hz in slots:
        assert abs(x+.01666)<.00001 and abs(y+.00036)<.00001 and abs(abs(z)-.003625)<.00001
        assert abs(2*hy-.00174)<.00001 and abs(2*hz-.00625)<.00001 and cold
    num=0
    for c,(cam,raw,sky,lights,_) in zip(d['clips'],d['frames']):
        field=list(struct.iter_unpack('<11f',unpack(sky)))
        assert len(field)==c['count']
        assert all(abs(math.hypot(*r[:3])-1)<2.e-6 and min(r[3:6])>0 for r in field)
        assert all((r[0]>0)==(c['id']==46) for r in field)
        lamps=json.loads(unpack(lights))
        assert [k for k,rows in lamps]==sorted({*range(0,c['count'],3),c['count']-1})
        for k,rows in lamps:
            assert len(rows)<=6 and all(len(r)==7 and r[6]>0 and all(math.isfinite(x) for x in r) for r in rows)
            num+=len(rows)
    print('Checked 9,216 light states,',num,'local source samples and',len(jets),'nozzle mouths')
    mismatches=[k for k,v in d['hashes'].items() if (ROOT/k).exists() and hashlib.sha256((ROOT/k).read_bytes()).hexdigest()!=v]
    directory=ROOT/os.environ.get('TARE_MESH_DIR','workshop/meshes')
    mismatches.extend(k for k,v in d['hulls'].items() if (directory/k).exists() and hashlib.sha256((directory/k).read_bytes()).hexdigest()!=v)
    checked=sum((directory/k).exists() for k in d['hulls'])
    if mismatches:print('Production sources changed since capture',mismatches)
    else:print('Capture agrees with locally available sources and',checked,'mesh hashes')
    if '--strict' in sys.argv:
        assert all((ROOT/k).exists() for k in d['hashes'])
        assert not mismatches and checked==len(d['hulls']),mismatches
def tracks(d):
    counts=Counter()
    meshes={}
    staged=Counter()
    largest=[]
    offsets=Counter()
    # Independent projection of small, near-camera hero props. A transposed
    # camera basis or missing frame-centre offset can move one off screen.
    intended={16:(3,1837),18:(3,0),20:(3,0),47:(4,15)}
    seen=set()
    for c,(cam,raw,*_) in zip(d['clips'],d['frames']):
        n=c['id']
        actors=json.loads(unpack(raw))
        assert len(actors)==c['n']
        kinds=Counter(t[0] for t in actors)
        assert n==48 or kinds[int(c['control'])]>0
        if n==2:assert [2,40] not in [a[:2] for a in actors]
        if n==5:assert [1,19] not in [a[:2] for a in actors]
        if n==20:assert {a[3] for a in actors if a[:2]==[3,0]}==set(range(6))
        if n in (15,16):assert kinds[17]==48
        if n==19:assert len({t[1] for t in actors if t[0]==9 and 499<=t[1]<865})==366
        if n==22:assert kinds[103]==2
        if n==41:assert kinds[101]==1 and kinds[3]>=16
        if n==38:assert kinds[4]==16
        if n==42:assert kinds[0]==6 and kinds[102]==1
        if n==45 or n==46:assert kinds[5]==3
        for h,tag,split,occ,res,x,y,z,a in actors:
            counts[h]+=1
            if h<100:assert str(10*h+split) in d['shapes'],(n,h,split)
            width=8
            if h in (101,106):width+=3
            elif h>=100 or split or h in (15,18,27):width+=1
            if h in (100,101,106):width+=1
            if h<100:width+=5
            assert len(a)%width==0
            if h in (3,9) and tag>=100000:
                code=tag-100000
                key=(n,code%8192,code//8192)
                mask=((1<<(a[-width]-a[0]+1))-1)<<a[0]
                assert not mask&meshes.get(key,0),(key,'Overlapping resolved bodies')
                meshes[key]=meshes.get(key,0)|mask
            if h in (3,9) and tag<100000 and a[0]<=cue(c)<=a[-width]:staged[n]+=1
            prev=-1
            for i in range(0,len(a),width):
                k,dx,dy,dz=a[i:i+4]
                assert prev<k<c['count'],(n,h,tag,prev,k)
                if width>4:assert abs(math.hypot(*a[i+4:i+8])/32760-1)<.0001
                if prev>=0:
                    if h in (3,9) or split or h==4 and n in (37,38,47):assert k==prev+1
                    speed=24*math.hypot(dx,dy,dz)/(res*(k-prev))
                    if speed>25:largest.append((round(speed,2),n,h,tag,k))
                x+=dx/res;y+=dy/res;z+=dz/res
                assert max(abs(x),abs(y),abs(z))<1000
                if occ==0 and intended.get(n)==(h,tag):
                    dx,dy,dz,q,r,s,w,fov,*_=struct.unpack_from('<11f',unpack(cam),k*44)
                    delta=(x-dx,y-dy,z-dz)
                    dot=lambda a,b,c:delta[0]*a+delta[1]*b+delta[2]*c
                    right=dot(1-2*(r*r+s*s),2*(q*r+s*w),2*(q*s-r*w))
                    up=dot(2*(q*r-s*w),1-2*(q*q+s*s),2*(r*s+q*w))
                    forward=dot(-2*(q*s+r*w),-2*(r*s-q*w),2*(q*q+r*r)-1)
                    assert forward>0 and max(abs(right),abs(up)*1920/804)<forward*math.tan(math.radians(fov/2)),(n,k)
                    # Confirm mount distance in the moving carrier and
                    # branch frames. For the other two cameras check the
                    # complete offset in the fixed stage basis. Subject
                    # positions in these tracks are rounded to 1 mm.
                    u=(k+.5)/c['count']
                    ease=u*u*(3-2*u)
                    if n==16:
                        arm=(-.068+.017*u,.012+.018*ease,.019+.041*ease)
                        lens=57.8-6.12*u
                    elif n==18:
                        arm=(-.0394-.0014*u,.0164-.0012*u,.0252+.0022*u)
                        lens=58.6-1.19*u
                    elif n==20:
                        arm=(-.081-.059*u,.024+.051*u,.058+.054*u)
                        lens=65-5.41*u
                    else:
                        arm=(.102-.192*u,.097-.054*u,.254+.074*u)
                        lens=56.31+5.78*u
                    err=abs(math.hypot(*delta)-math.hypot(*arm)) if n in (16,18) else math.dist(delta,[-v for v in arm])
                    assert err<.000005 and abs(lens-fov)<.00005,(n,k,err,lens,fov)
                    offsets[n]=max(offsets[n],err)
                    seen.add((n,k))
                prev=k
    assert len(seen)==sum(c['count'] for c in d['clips'] if c['id'] in intended)
    print('Projected all',len(seen),'frame centres for the four near-camera subjects independently')
    print('Largest packed subject offset errors in mm',{n:round(e*1e6,3) for n,e in offsets.items()})
    print('Checked',sum(counts.values()),'object tracks')
    if largest:print('Track boundary review',len(largest),sorted(largest,reverse=True)[:12])
    return meshes,staged

def activity(d,meshes,staged):
    samples=segments=events=0
    kinds=Counter()
    groups=Counter()
    early=0
    attachments=set()
    review=[]
    worst=0
    for c,(camera,*_,motion) in zip(d['clips'],d['frames']):
        state=unpack(motion)
        n,m,q=struct.unpack_from('<III',state)
        offset=struct.unpack_from(f"<{c['count']+1}I",state,12)
        pos=12+4*len(offset)
        assert pos+6*n+16*m+40*q==len(state)
        assert offset[0]==0 and offset[-1]==q==c['events'] and list(offset)==sorted(offset)
        def array(count,fmt):
            nonlocal pos
            step=struct.calcsize(fmt)
            out=bytearray(step*count)
            for j in range(step):
                out[j::step]=state[pos:pos+count]
                pos+=count
            return struct.iter_unpack(fmt,out)
        names,last={},{}
        local=cue(c)
        roles=Counter()
        contacts=Counter()
        points=frames=0
        for tag,group,a,b,order in array(n,'<H4B'):
            assert group<=10 and tag<8192 and 0<=a<=b<c['count']
            assert 1<=order<=min(b-a+1,4)
            assert last.get((tag,group),-1)<a
            last[tag,group]=b
            names.setdefault(group,set()).add(tag)
            key=(c['id'],tag,group)
            if key in meshes:meshes[key]&=~(((1<<(b-a+1))-1)<<a)
            groups[group]+=b-a+1
            if a<=local<=b:roles[group]+=1
            frames+=b-a+1
            points+=order
        assert m==points and frames==c['flightSamples']
        assert 0<=c['flightError']<.001801
        worst=max(worst,c['flightError'])
        for x,y,z,strength in array(m,'<4i'):
            assert max(abs(x),abs(y),abs(z))<100000000 and 0<=strength<=240
        for index,(*coords,width,power,kind,colour) in enumerate(array(q,'<10i')):
            assert 0<=kind<6 and 0<=colour<16777216
            assert width>=0 and power>=0 and max(map(abs,coords))<1000000000
            kinds[kind]+=1
            if offset[local]<=index<offset[local+1]:contacts[kind]+=1
            if c['id'] in (13,23,26) and kind in (0,1):attachments.add((c['id'],width,kind))
        assert pos==len(state)
        if c['id']==16:assert 1837 not in names[0]
        if c['id']==17:assert len(names[0])>=5800 and len(names[1])>=2400
        if c['id']==18:assert len(names[0])==6400
        if c['id']==19:assert len(names[1])>7000
        if c['id']==21:assert min(len(names[2]),len(names[3]))>=1100
        if c['id']==22:
            assert names[4]==set(range(745,1140)) and names[5]==set(range(1140,1535))
            assert names[6]==set(range(596,745))
        if c['id']==23:assert names[7]==set(range(93))
        if c['id']==41:assert names[10]==set(range(516))
        if c['id']!=48:
            cameraBytes=unpack(camera)
            clock=struct.unpack_from('<11f',cameraBytes,44*local)[10]
            # Inside an open channel the director directly stages a visible
            # machine during the last 350 ms before launch. Its resolved
            # mesh can therefore precede its first airborne path sample.
            for (shot,tag,g),mask in meshes.items():
                if shot!=c['id'] or not mask:continue
                assert g in (0,1) and 15<=shot<=19,(shot,tag,g)
                launch=117.49+.002985*tag if g==0 else 129+.0024*tag
                while mask:
                    bit=mask&-mask
                    k=bit.bit_length()-1
                    t=struct.unpack_from('<f',cameraBytes,k*44+40)[0]
                    assert -.00002<launch-t<.35002,(shot,k,tag,g,launch-t)
                    if k==local:roles[g]+=1
                    early+=1
                    mask^=bit
            label={49:'11 Jul',50:'28 Jul',51:'03 Aug'}.get(c['id'],f'{clock:.4f}')
            actors=staged[c['id']]
            review.append([c['slug'],c['name'],c['start']+local,local,label,sum(roles.values())+actors,
                *[roles[j] for j in range(11)],actors,*[contacts[j] for j in range(6)]])
        segments+=n;samples+=frames;events+=q
    assert len(groups)==11 and len(kinds)==6
    assert {(13,12800,0),(23,2700,1),(26,16000,0),(26,12000,1)}<=attachments
    print(f"Verified hand-offs for {len(meshes):,} resolved paths and {early:,} pre-launch poses")
    print(f"Checked {samples:,} smallcraft samples in {segments:,} arcs, all 11 formations")
    print(f"Maximum centre interpolation error across the complete field {1000*worst:.5f} m")
    print(f"Checked {events:,} contact samples, including {kinds[2]:,} travelling impulses and {kinds[1]:,} beams")
    if '--report' in sys.argv:
        with (HERE/'Cues.csv').open('w',newline='',encoding='utf-8') as out:
            writer=csv.writer(out,lineterminator='\n')
            writer.writerow(['Shot','Name','Screen frame','Local frame','Station s or date','Drone paths',
                'Gannet launch','Vane launch','Gannet crossing','Vane crossing','Low strike','High decoy',
                'Interceptors','Socket raid','Gannet patrols','Vane patrols','Shield detail','Close formation',
                'Links','Beams','Impulses','Flashes','Gas','Repairs'])
            writer.writerows(review)
        print('Saved',len(review),'cue readings to blocking/Cues.csv')
if __name__=='__main__':
    d=read()
    cameras(d)
    shapes(d)
    lighting(d)
    activity(d,*tracks(d))

