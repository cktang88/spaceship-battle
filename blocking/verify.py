"""Read-only checks for the distributed offline blocking viewer, standard Python."""
import base64,csv,json,math,struct,zlib,sys,hashlib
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
def cameras(d):
    f=struct.Struct('<11f')
    frames=[]
    assert len(d['clips'])==len(d['frames'])==51
    for c,raw in zip(d['clips'],d['frames']):
        chunk=list(f.iter_unpack(unpack(raw[0])))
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
    print('Checked 9,216 frame-centre camera poses and 51 shot ranges')
    ref=ROOT/'design/Blockout.csv'
    if not ref.exists():return
    revisions=Counter()
    rows=0
    maxima=[0.]*3
    with ref.open() as f:
        for r in csv.DictReader(f):
            rows+=1
            n,c=frames[int(r['frame'])+576]
            assert n==int(r['shot'])
            x,y,z,w=c[3:7]
            forward=(-2*(x*z+y*w),-2*(y*z-x*w),2*(x*x+y*y)-1)
            up=(2*(x*y-z*w),1-2*(x*x+z*z),2*(y*z+x*w))
            asv=lambda k:[float(r[k+'_'+a]) for a in 'xyz']
            di=math.dist(c[:3],asv('eye'))
            da=max(math.dist(forward,asv('forward')),math.dist(up,asv('up')))
            df=abs(c[7]-float(r['hfov']))
            if di>.00015 or da>.00005 or df>.0001:revisions[n]+=1
            else:maxima=[max(b,v) for b,v in zip(maxima,[di,da,df])]
    print('Compared',rows,'earlier 8 Hz layout samples')
    print('Revised takes',dict(revisions))
    print('Remaining maxima in km, unit direction and degrees',','.join('%.3g'%m for m in maxima))
def shapes(d):
    tri=joints=0
    assert all(str(h*10) in d['shapes'] for h in range(19,25))
    assert d['version']==2 and set(d['shapes'])==set(d['rigs'])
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
    assert joints>=22
    print('Checked',len(d['shapes']),'mesh sets with',tri,'triangles at their highest level and',joints,'moving assemblies')
def lighting(d):
    l=d['lighting']
    assert len(l['materials'])==28 and len(l['yard'])==5 and len(l['hot'])==172
    assert all(len(m)==10 and 0<m[6]<=1 and min(m)>=0 for m in l['materials'])
    assert all(a[0]<=b[0] for a,b in zip(l['hot'],l['hot'][1:]))
    if 'cloud' in l:
        assert len(unpack(l['cloud']))==512*256*3
        assert len(unpack(l['rings']))==4096
    jets=[b for ship in l['jets'] for b in ship]
    assert len(l['jets'])==10 and len(jets)>0
    assert all(b[3]>0 and b[4] in (0,1) for b in jets)
    num=0
    for c,(cam,raw,sky,lights) in zip(d['clips'],d['frames']):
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
    if mismatches:print('Production sources changed since capture',mismatches)
    else:print('Capture agrees with locally available source and mesh hashes')
def tracks(d):
    counts=Counter()
    largest=[]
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
        if n==22:assert kinds[103]==2 and kinds[104]>80 and kinds[105]>80
        if n==41:assert kinds[101]==1 and kinds[3]>=16
        if n==38:assert kinds[4]==16
        if n==42:assert kinds[0]==6 and kinds[102]==1
        if n==45 or n==46:assert kinds[5]==3
        for h,tag,split,occ,res,x,y,z,a in actors:
            counts[h]+=1
            if h<100:assert str(10*h+split) in d['shapes'],(n,h,split)
            width=4
            if h not in (104,105):
                width+=4
                if h in (101,106):width+=3
                elif h>=100 or split or h in (15,18,27):width+=1
                if h in (100,101,106):width+=1
                if h<100:width+=5
            assert len(a)%width==0
            prev=-1
            for i in range(0,len(a),width):
                k,dx,dy,dz=a[i:i+4]
                assert prev<k<c['count'],(n,h,tag,prev,k)
                if width>4:assert abs(math.hypot(*a[i+4:i+8])/32760-1)<.0001
                if prev>=0:
                    speed=24*math.hypot(dx,dy,dz)/(res*(k-prev))
                    if speed>25:largest.append((round(speed,2),n,h,tag,k))
                x+=dx/res;y+=dy/res;z+=dz/res
                assert max(abs(x),abs(y),abs(z))<1000
                if occ==0 and intended.get(n)==(h,tag) and abs(k-c['cue']*24)<=1.55:
                    dx,dy,dz,q,r,s,w,fov,*_=struct.unpack_from('<11f',unpack(cam),k*44)
                    delta=(x-dx,y-dy,z-dz)
                    dot=lambda a,b,c:delta[0]*a+delta[1]*b+delta[2]*c
                    right=dot(1-2*(r*r+s*s),2*(q*r+s*w),2*(q*s-r*w))
                    up=dot(2*(q*r-s*w),1-2*(q*q+s*s),2*(r*s+q*w))
                    forward=dot(-2*(q*s+r*w),-2*(r*s-q*w),2*(q*q+r*r)-1)
                    assert forward>0 and max(abs(right),abs(up)*1920/804)<forward*math.tan(math.radians(fov/2)),(n,k)
                    seen.add(n)
                prev=k
    assert seen==set(intended)
    print('Projected the four near-camera hero cues independently')
    print('Checked',sum(counts.values()),'object tracks')
    if largest:print('Track boundary review',len(largest),sorted(largest,reverse=True)[:12])
if __name__=='__main__':
    d=read()
    cameras(d)
    shapes(d)
    lighting(d)
    tracks(d)

