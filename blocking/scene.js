// Three.js coordinates are the production coordinates. One world unit = one km.
// Decode just the active take and cache the small indexed meshes across cuts.
import {Scene, Object3D, Mesh, MeshBasicMaterial, PerspectiveCamera, OrthographicCamera, Vector3 as V,
    Quaternion, BufferGeometry, BufferAttribute, CubicBezierCurve3} from 'three'
import {unzlibSync} from 'fflate'
import {Flights,DRONE_BASE,flightName} from './flights.js'

export const D=Math.PI/180, aspect=1920/804
export const mint='#80e3cf', white='#dce6eb'
export const X=new V(1,0,0),Y=new V(0,1,0),Z=new V(0,0,1)
export const gate=new V(38,1,-4),mouth=new V(27,-7.8,.2),socket=new V(10.682,7.286,-9.362)
const origin=new V(-10.63,4.13,6.174)
export const branches=[-1,1].map(sign=>new CubicBezierCurve3(origin,origin.clone().add(new V(4.163,sign*14.12,sign*3.7)),
    socket.clone().add(sign<0?new V(-6.24,-19.51,6.03):new V(-2,14,6)),
    sign<0?socket:socket.clone().add(new V(12,7,-4))).getPoints(80))

const names=['Sounding','Weir','Shoal','Gannet','Pharos','Cradle','Assize','Writ','Harrow','Vane','Weighhouse','Reserve rack']
const aux={15:'Relay',16:'Shutter',18:'Steering eye',25:'Ice cylinder',26:'Shepherd',27:'Visitor',100:'Intake',101:'Shield',102:'Registration',103:'Flight',104:'Gannet',105:'Vane',106:'Standing wave'}
export const teams=['#80bdf8','#fe836d','#f5c174','#b8c7d3','#c6acfb','#7de5d5']
export function team(h) {
    if(h===4||h===5||h===25)return 2
    if(h>=6&&h<=9||h===105)return 1
    if(h<4||h===103||h===104||h===101)return 0
    return h===100||h===106?4:h===102?5:3
}
export function title(a,c) {
    const {h,tag,split}=a
    if(tag>=DRONE_BASE)return flightName(tag-DRONE_BASE)
    if(h===17)return 'Launch lip'
    if(h===103)return tag?'High decoy':'Low flight'
    if(h===27&&c.id===51)return 'Fragment'
    if(h===10&&c.id===46)return 'Sirius receiver'
    if(h===18&&c.id===49)return 'Tow eye'
    if(h===18&&[23,24].includes(c.id)&&a.occ===1)return 'Return splice'
    if(h===7&&[10,49].includes(c.id)&&tag===0)return a.occ?'Writ B':'Writ A'
    if(h===3&&c.id===16&&tag===1837)return 'Gannet 1837'
    if(h===3&&c.id===18&&tag===0)return 'Outrider'
    if(h===3&&c.id===20&&a.occ)return 'Wing 0'+a.occ
    if(h===3&&c.id===18)return 'Outrider wing '+(tag-113)
    if(h===9&&c.id===19)return 'Vane '+tag
    if(h===3&&c.id===23)return 'Strike '+(tag+1)
    if(h===1&&[13,25,26].includes(c.id)&&tag===0)return 'Weir · donor'
    if(h===1&&c.id===30)return tag===993?'Weir · release':'Weir · hold'
    let name=names[h]||aux[h]||'Prop'
    if(h===5||h===4||h===6)name+=' '+String(tag+1).padStart(2,'0')
    if(split)name+=' / '+split
    return name
}
export function priority(a,c){
    let {h,tag,split,occ}=a
    let main=+c.control===h
    if(tag>=DRONE_BASE)return 0
    if(h===103||h===100||h===106||h===102)return 96
    if(h===101)return main?94:0
    if(h===0||h===10)return 86-(split>1?40:0)+(main?10:0)
    if(h===5)return (main?79:64)+(tag===0?13:0)+(c.id===35&&tag===1?10:0)
    if(h===4)return (c.id===47&&tag===15)?110:(c.id===37||c.id===38)?(tag===0||tag===15?82:33):0
    if(h===6)return tag===0?86:main?61:34
    if(h===9&&c.id===19)return tag===499||tag===751?71:0
    if(h===3&&(c.id===16||c.id===18||c.id===20))return tag===0||tag===1837?(occ?35:100):0
    if(h===3&&c.id===23&&tag===0)return 85
    if(h===7&&[49,10,24].includes(c.id)&&tag===0)return 81-(split>1?42:0)
    if(h===8&&[23,24].includes(c.id))return 76-(split>1?42:0)
    if(h===1&&c.id===30&&tag===993)return 88
    if(h===1&&tag===0||h===2&&tag<20)return (main?87:46)-(split>1?42:0)-occ*7
    if(h===18||h===25||h===26||h===27||h===11)return main?94:63
    if(h===15||h===16)return 36
    return 0
}
export function bytes(z){
    const bin=atob(z),u8=new Uint8Array(bin.length)
    for(let i=0;i<u8.length;i++)u8[i]=bin.charCodeAt(i)
    return unzlibSync(u8)
}
const shapes=new Map()
export function geometry(archive,h,split,lod) {
    const id=h*10+split, shapeset=archive.shapes[id]
    lod=Math.min(lod,shapeset.length-2)
    const key=id*3+lod
    if(shapes.has(key))return shapes.get(key)
    const src=bytes(shapeset[lod+1]),dv=new DataView(src.buffer,src.byteOffset,src.byteLength)
    const gain=dv.getFloat32(0,true),nv=dv.getUint32(4,true),nf=dv.getUint32(8,true)
    const pos=new Int16Array(src.buffer,src.byteOffset+12,nv*3)
    const faces=new Uint16Array(src.buffer,src.byteOffset+12+6*nv,nf*3)
    const g=new BufferGeometry()
    g.setAttribute('position',new BufferAttribute(Float32Array.from(pos,v=>v*gain),3))
    g.setIndex(new BufferAttribute(faces,1))
    g.userData.material=new Uint8Array(src.buffer,src.byteOffset+12+6*(nv+nf),nf)
    g.userData.tint=new Uint8Array(src.buffer,src.byteOffset+12+6*nv+7*nf,nf)
    const joints=archive.rigs[id].drives
    const ends=new Uint16Array(src.buffer,src.byteOffset+12+6*nv+8*nf,joints.length)
    g.userData.parts=joints.map(([drive,x,y,z,px,py,pz,speed],i)=>({
        drive,axis:new V(x,y,z).normalize(),pivot:new V(px,py,pz),speed,end:ends[i]
    }))
    g.computeBoundingBox()
    g.computeBoundingSphere()
    shapes.set(key,g)
    return g
}
const sharedEmpty=new BufferGeometry(),sharedMaterial=new MeshBasicMaterial()
function track(row,c,data){
    let [h,tag,split,occ,delta,x,y,z,series]=row
    const samples=[]
    const node=h<100?new Mesh(sharedEmpty,sharedMaterial):new Object3D()
    const colour=teams[team(h)]
    for(let k=0;k<series.length;){
        const frame=series[k++]
        x+=series[k++]/delta
        y+=series[k++]/delta
        z+=series[k++]/delta
        const p=new V(x,y,z),q=new Quaternion(),s=new V(1,1,1)
        let weight=1,offset=0,thrust=0,heat=0,act=0
        q.set(series[k++]/32760,series[k++]/32760,series[k++]/32760,series[k++]/32760).normalize()
        if(h===101||h===106)s.set(series[k++]/1e5,series[k++]/1e5,series[k++]/1e5)
        else if(h>=100||split||[15,18,27].includes(h))s.setScalar(series[k++]/1e5)
        if(h===100||h===101||h===106)weight=series[k++]/100
        if(h<100){
            weight=series[k++]/1000
            offset=series[k++]/1000
            thrust=series[k++]/1000
            heat=series[k++]/1000
            act=series[k++]/1000
        }
        samples.push({frame,p,q,s,weight,offset,thrust,heat,act})
    }
    const a={h,tag,split,occ,node,samples,colour,
        first:samples[0].frame,last:samples[samples.length-1].frame,
        span:h<100?Math.max(...data.shapes[h*10+split][0]):0,
        center:new V(),pin:new V(),norm:new V()}
    a.label=title(a,c)
    a.priority=priority(a,c)
    if(split){
        // The original pivot survives a cut. Anchor the label and trail
        // to the central point of the moving piece instead of that pivot.
        geometry(data,h,split,0).boundingBox.getCenter(a.pin)
        for(const s of samples)s.actual=a.pin.clone().multiply(s.s).applyQuaternion(s.q).add(s.p)
    }
    return a
}
function interpolate(a,k,t){
    const {node,norm,first,last,samples}=a
    // Birth and disappearance are measured on the 24 fps edit clock.
    node.visible=k>=first&&k<=last
    if(!node.visible)return
    let i=0,j=samples.length-1
    while(j-i>1){let m=i+j>>1;if(samples[m].frame<=k)i=m;else j=m}
    const u=samples[i],v=samples[j],f=Math.min(1,(k-u.frame)/Math.max(v.frame-u.frame,1))
    node.position.lerpVectors(u.p,v.p,f)
    node.quaternion.slerpQuaternions(u.q,v.q,f)
    node.scale.lerpVectors(u.s,v.s,f)
    a.level=u.weight+(v.weight-u.weight)*f
    a.clock=t+u.offset+(v.offset-u.offset)*f
    a.thrust=u.thrust+(v.thrust-u.thrust)*f
    a.heat=u.heat+(v.heat-u.heat)*f
    a.act=u.act+(v.act-u.act)*f
    norm.copy(X).applyQuaternion(node.quaternion)
    a.center.copy(a.pin).multiply(node.scale).applyQuaternion(node.quaternion).add(node.position)
}
// Stage::station has six plates in each of 24 radial cassettes. Rebuild
// their exact scalar opening law instead of shipping 144 repeated tracks.
function cassette(k,i,data) {
    const h=i+19
    const node=new Mesh(sharedEmpty,sharedMaterial)
    node.quaternion.setFromAxisAngle(X,k*Math.PI/12)
    const radial=Y.clone().applyQuaternion(node.quaternion)
    const start=318.26+.024*(k%6)+.088*i, duration=322.81+.056*i-start
    const place=(v,t)=>{
        let opened=Math.min(1,Math.max(0,(t-start)/duration))
        opened*=opened*(3-2*opened)
        const r=(i+.5)*1.944
        node.position.copy(v).addScaledVector(X,-2.70+(i-2.5)*.167).addScaledVector(radial,r+(12.73-r)*opened)
        plate.level=.29+.469*opened
        plate.clock=t
    }
    const plate={h,node,center:node.position,split:0,priority:0,place,level:1,heat:0,thrust:0,act:0,clock:0,tag:k*6+i,span:Math.max(...data.shapes[h*10][0])}
    return plate
}
export class Take{
    constructor(index,archive) {
        this.archive=archive
        this.index=index
        const c=this.clip=archive.clips[index]
        this.camera=new PerspectiveCamera(45,aspect,.0003,2000)
        this.map=new OrthographicCamera(-1,1,1,-1,.00001,2500)
        this.world=new Scene()
        const [cc,tt,ss,ll,active]=archive.frames[index]
        this.flights=new Flights(bytes(active),c.count)
        const floats=bytes(cc)
        this.data=new Float32Array(floats.buffer,floats.byteOffset,floats.byteLength/4)
        const sky=bytes(ss)
        this.sky=new Float32Array(sky.buffer,sky.byteOffset,sky.byteLength/4)
        this.sun=new V()
        this.solar=new V()
        this.planet=new V()
        this.lampTrack=JSON.parse(new TextDecoder().decode(bytes(ll)))
        this.tracks=JSON.parse(new TextDecoder().decode(bytes(tt))).map(x=>track(x,c,archive))
        this.flights.register(this.tracks)
        this.tracks.sort((a,b)=>b.priority-a.priority)
        this.world.add(this.camera)
        for(const a of this.tracks)this.world.add(a.node)
        this.gate=this.tracks.find(a=>a.h===10)
        this.shutters=[]
        if(c.id!==46&&this.gate&&archive.shapes[190]){
            for(let k=0;k<24;k++)for(let i=0;i<6;i++)this.shutters.push(cassette(k,i,archive))
            for(const b of this.shutters)this.world.add(b.node)
        }
        this.path=Array.from({length:c.count},(_,k)=>new V().fromArray(this.data,11*k))
        this.origin=new V()
        this.forward=new V()
        this.side=new V()
        this.up=new V()
        this.aim=new V()
        this.place(0)
    }
    place(f){
        const {camera,data,clip,origin}=this
        this.local=Math.max(0,Math.min(clip.count-1,f|0))
        const i=11*this.local
        this.eye=camera.position.fromArray(data,i)
        camera.quaternion.fromArray(data,i+3).normalize()
        this.forward.copy(Z).negate().applyQuaternion(camera.quaternion)
        this.side.copy(X).applyQuaternion(camera.quaternion)
        this.up.copy(Y).applyQuaternion(camera.quaternion)
        this.fov=data[i+7]
        this.roll=data[i+8]
        this.exposure=data[i+9]
        this.stationTime=data[i+10]
        this.sun.fromArray(this.sky,i)
        this.solar.fromArray(this.sky,i+3)
        this.planet.fromArray(this.sky,i+6)
        this.day=this.sky[i+9]
        this.glow=this.sky[i+10]
        this.lamps=this.lampTrack[Math.min(this.lampTrack.length-1,Math.round(this.local/3))][1]
        this.tan=Math.tan(this.fov*D*.5)
        this.mm=18/this.tan
        camera.fov=2*Math.atan(this.tan/aspect)/D
        camera.updateProjectionMatrix()
        this.depth=clip.view[3]
        this.aim.copy(this.eye).addScaledVector(this.forward,this.depth)
        for(const a of this.tracks)interpolate(a,this.local,this.stationTime)
        this.flights.place(this.local,this.tracks)
        for(const b of this.shutters)b.place(this.gate.center,this.stationTime)
        this.world.updateMatrixWorld(true)
        if(clip.view.length>4)origin.fromArray(clip.view,4)
        else origin.lerpVectors(this.eye,this.aim,.55)
        return this
    }
    mapCamera(azimuth,elevation,centre,width,ratio){
        const {map}=this
        const yaw=azimuth*D,pitch=elevation*D
        const from=new V(Math.sin(yaw)*Math.cos(pitch),Math.sin(pitch),Math.cos(yaw)*Math.cos(pitch))
        map.position.copy(centre).addScaledVector(from,640)
        map.up.copy(elevation===90?Z.clone().negate():Y)
        map.lookAt(centre)
        map.left=-width*.5
        map.right=-map.left
        map.top=width*.5/ratio
        map.bottom=-map.top
        map.updateProjectionMatrix()
        map.updateMatrixWorld(true)
        return map
    }
}


// The interval across an edit is a guide, distinct from the stored poses.
// These two long courses are the cubic and train timing from Stage::carrier
// and Stage::train. The camera and near actors always use the recorded pose.
const normal=new V(.423,-.834,-.362).normalize()
const last=mouth.clone().addScaledVector(normal,-5.4)
const pitchPoint=new V(19.01,4.13,5.862)
const course=new CubicBezierCurve3(pitchPoint,pitchPoint.clone().add(new V(1.77333333,0,-.01866667)),last.clone().addScaledVector(normal,-7.84),last)
export const keel=Array.from({length:122},(_,i)=>{
    const t=279+i/4
    return t<307?course.getPoint((t-279)/28):last.clone().addScaledVector(normal,.84*(t-307))
})
export const districts=[[0,.94,-1.41],[-3.34,-1.55,3.57],[-5.34,3.68,-5.22]].map(([off,y,z],j)=>{
    const arr=[]
    for(let i=0;i<=460;i++){
        const t=230+i*.25,ramp=Math.max(0,Math.min(1,(t-318)/10))
        const x=-42+.208*t+.193*Math.max(0,t-322)**2+off+j*.71*ramp*ramp*(3-2*ramp)
        arr.push(new V(Math.min(x,gate.x),y,z))
        if(x>=gate.x)break
    }
    return arr
})

