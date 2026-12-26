// Independent check of the browser decoder. Lagrange interpolation through
// the packed integer knots should reproduce the faster Newton path exactly.
import fs from 'node:fs'
import {inflateSync} from 'node:zlib'
import assert from 'node:assert/strict'
import {Matrix4,Quaternion,Vector3} from 'three'
import {Flights} from './flights.js'
import {LightPass,drivePower} from './lighting.js'
const doc=fs.readFileSync('blocking/Blocking.html','utf8')
const archive=JSON.parse(doc.split('<script type="application/json" id="archive">')[1].split('</script>')[0])
const value=new Float64Array(8),times=new Int32Array(4),values=new Float64Array(16)
let worst=0,worstGlow=0,total=0,arcs=0
for(const [index,clip] of archive.clips.entries()){
    const raw=Uint8Array.from(inflateSync(Buffer.from(archive.frames[index][4],'base64')))
    const flights=new Flights(raw,clip.count)
    const head=new DataView(raw.buffer)
    const n=head.getUint32(0,true),m=head.getUint32(4,true),address=12+4*(clip.count+1)
    const start=address+6*n
    let k=0,count=0
    for(let i=0;i<n;i++){
        const begin=raw[address+3*n+i],end=raw[address+4*n+i],controls=raw[address+5*n+i]
        for(let j=0;j<controls;j++){
            times[j]=controls===1?begin:begin+Math.floor(.5+(end-begin)*j/(controls-1))
            for(let xyz=0;xyz<4;xyz++){
                const at=start+k+4*xyz*m
                const x=raw[at]|(raw[at+m]<<8)|(raw[at+2*m]<<16)|(raw[at+3*m]<<24)
                values[4*j+xyz]=x/(xyz===3?80:100000)
            }
            k++
        }
        for(let f=begin;f<=end;f++){
            flights.evaluate(i,f,value,0)
            let x=0,y=0,z=0,g=0
            for(let j=0;j<controls;j++){
                let weight=1
                for(let q=0;q<controls;q++)if(q!==j)weight*=(f-times[q])/(times[j]-times[q])
                x+=weight*values[4*j];y+=weight*values[4*j+1]
                z+=weight*values[4*j+2];g+=weight*values[4*j+3]
            }
            const a=x-value[0],b=y-value[1],c=z-value[2]
            worst=Math.max(worst,a*a+b*b+c*c)
            worstGlow=Math.max(worstGlow,Math.abs(Math.max(0,g)-value[3]))
            count++
        }
    }
    assert.equal(k,m)
    assert.equal(count,clip.flightSamples)
    if(clip.id===22){
        const f=Math.floor(clip.cue*24)
        flights.place(f,[])
        const v=flights.frameData
        for(const g of [4,5]){
            let x=0,y=0,z=0,n=0
            for(let k=0;k<8*flights.live;k+=8){
                if((v[k+7]>>13)!==g)continue
                n++;x+=v[k];y+=v[k+1];z+=v[k+2]
            }
            assert.equal(n,395)
            const ref=g===4?[7.25,-.67,-6.39]:[15.68,16.93,-8.22]
            assert(Math.hypot(x/n-ref[0],y/n-ref[1],z/n-ref[2])<.30)
            console.log('Shot 22',g===4?'low':'high',n,'centroid km',...[x/n,y/n,z/n].map(a=>a.toFixed(3)))
        }
    }
    total+=count
    arcs+=n
}
assert(worst<1e-16&&worstGlow<1e-10)
console.log('Compared',total,'positions on',arcs,'arcs. Maximum browser interpolation difference',Math.sqrt(worst)*1e3,'m')

// Read the packed close subject poses exactly as the viewer does. Transform
// all three fixed production detail levels through those poses. A centred
// origin alone says nothing about a wingtip crossing the edge of the lens.
const folder=process.env.TARE_MESH_DIR
function shape(name,lod){
    const src=fs.readFileSync(folder+'/'+name+lod+'.dat')
    assert.equal(src.readUInt32LE(24),1)
    assert.equal(src.readUInt32LE(28),0)
    return new Float32Array(src.buffer,src.byteOffset+64,src.readUInt32LE(60)*3)
}
function edges(points,m,scale){
    let left=1e10,right=-1e10,top=1e10,bottom=-1e10
    for(let j=0;j<points.length;j+=3){
        const x=points[j],y=points[j+1],z=points[j+2]
        const d=-(m[2]*x+m[6]*y+m[10]*z+m[14])
        if(d<.0003)throw Error('Near plane intersects the subject')
        const u=960+(m[0]*x+m[4]*y+m[8]*z+m[12])*scale/d
        const v=402-(m[1]*x+m[5]*y+m[9]*z+m[13])*scale/d
        left=Math.min(left,u);right=Math.max(right,u)
        top=Math.min(top,v);bottom=Math.max(bottom,v)
    }
    return [Math.min(left,top,1920-right,804-bottom),right-left]
}
if(folder){
    for(const [id,tag] of [[16,1837],[18,0],[20,0],[47,15]]){
        const index=archive.clips.findIndex(c=>c.id===id)
        const [cam,actors]=archive.frames[index]
        const name=id===47?'pod':'needle'
        const props=JSON.parse(inflateSync(Buffer.from(actors,'base64')).toString())
        const row=props.find(a=>a[0]===(id===47?4:3)&&a[1]===tag&&a[3]===0)
        const pose=row[8],q=new Quaternion()
        const cameras=inflateSync(Buffer.from(cam,'base64'))
        const data=new Float32Array(cameras.buffer,cameras.byteOffset,cameras.length/4)
        const meshes=[0,1,2].map(lod=>shape(name,lod))
        let closest=1e10,at=0,wide=0,thin=1e10,cropped=0
        const center=new Vector3(...row.slice(5,8))
        assert.equal(pose.length,13*archive.clips[index].count)
        for(let k=0;k<pose.length;k+=13){
            const f=pose[k],i=11*f
            assert.equal(f,k/13)
            center.add(new Vector3().fromArray(pose,k+1).divideScalar(row[4]))
            const view=new Matrix4().makeRotationFromQuaternion(q.fromArray(data,i+3).normalize())
            view.setPosition(new Vector3().fromArray(data,i)).invert()
            const body=new Matrix4().makeRotationFromQuaternion(q.fromArray(pose,k+4).normalize()).setPosition(center)
            const m=view.multiply(body).elements
            const scale=960/Math.tan(data[i+7]*Math.PI/360)
            let margin=1e9
            for(const points of meshes){
                const [d,width]=edges(points,m,scale)
                wide=Math.max(wide,width)
                thin=Math.min(thin,width)
                margin=Math.min(margin,d)
            }
            if(margin<closest){closest=margin;at=f}
            if(margin<0)cropped++
        }
        console.log('Shot',id,'width range',thin.toFixed(2),wide.toFixed(2),'minimum margin',closest.toFixed(3),
            'px at frame',at,'cropped frames',cropped)
        if(id===18)assert.equal(cropped,0)
    }
}
const light=new LightPass()
const blank=new Vector3()
for(let i=0;i<5;i++){
    const cue=[279.24,280.05,280.852,281.662,282.78][i]
    const y=i===4?-.076:i<2?.095:-.249,z=i===4?0:i%2?-.817:.817
    for(const t of [cue-.01,cue+.18,310.4]){
        light.setup({stationTime:t,archive,eye:blank,side:blank,up:blank,forward:blank,solar:blank,sun:blank,
            planet:blank,clip:{id:39},lamps:[]})
        const power=drivePower({h:0},y,z,light.bank)
        if(t<cue||t>310)assert.equal(power,0)
        else assert(power>.20)
    }
}
console.log('All five carrier ignition cues and shutdown verified')
