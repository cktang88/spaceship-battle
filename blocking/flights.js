// The small craft are numerous enough that allocating a Three.js object
// per point would stall the transport. Keep each flight in stage coordinates
// and only materialise a contact when the observer selects one.
import {Vector3 as V} from 'three'

const TAGS=8192
export const flightGroups=['Gannet launch','Vane launch','Gannet crossing','Vane crossing','Low strike','High decoy',
    'Interceptors','Socket raid','Gannet patrols','Vane patrols','Shield detail','Close formation']
const groups=['Gannet','Vane','Merge · Gannet','Merge · Vane','Low flight','High decoy','Interceptor',
    'Socket raid','Screen · Gannet','Screen · Vane','Shield detail']
const compact=[false,true,false,true,false,false,true,false,false,true,false]
const MASK=8191
export const DRONE_BASE=100000
export function flightName(code){return groups[code>>13]+' '+(code&MASK)}
function unpack(raw,start,n,width){
    const out=new Uint8Array(n*width)
    for(let i=0;i<width;i++)for(let j=0,k=i;j<n;j++,k+=width)out[k]=raw[start++]
    return out
}

export class Flights{
    constructor(raw,frames){
        const head=new DataView(raw.buffer,raw.byteOffset,raw.byteLength)
        const n=this.length=head.getUint32(0,true),m=head.getUint32(4,true),fx=head.getUint32(8,true)
        const offset=12+4*(frames+1)
        this.spans=new Uint32Array(raw.buffer,raw.byteOffset+12,frames+1)
        this.events=new Int32Array(unpack(raw,offset+6*n+16*m,fx,40).buffer)
        this.metadata=unpack(raw,offset,n,6)
        this.address=new Uint32Array(n)
        this.label=new Uint32Array(n)
        this.knot=new Float64Array(m*4)
        this.step=new Uint8Array(m)
        this.live=0
        this.byGroup=new Uint16Array(flightGroups.length)
        this.present=new Set()
        this.frameData=new Float64Array(n*8)
        this.mesh=n?new Uint8Array(TAGS*groups.length):null
        this.focus=null
        if(!n)return
        const values=new Int32Array(unpack(raw,offset+6*n,m,16).buffer)
        const {metadata,knot,step}=this
        for(let i=0,start=0;i<n;i++){
            const p=6*i,span=metadata[p+4]-metadata[p+3],count=metadata[p+5]
            this.label[i]=(metadata[p+2]<<13)|(metadata[p+1]<<8)|metadata[p]
            this.present.add(metadata[p+2])
            this.address[i]=start
            for(let j=0;j<count;j++){
                step[start+j]=count<2?0:Math.round(j*span/(count-1))
                const s=4*(start+j)
                for(let k=0;k<4;k++)knot[s+k]=values[s+k]/(k===3?80:100000)
            }
            // Newton interpolation through the same integer frames chosen
            // at capture. No interpolation between disjoint intervals.
            for(let r=1;r<count;r++)for(let j=start+count-1;j>=start+r;j--){
                const delta=step[j]-step[j-r]
                // Both terms are differences of order r-1 at adjacent
                // knots. Only the time denominator spans r intervals.
                for(let k=4*j;k<4*j+4;k++)knot[k]=(knot[k]-knot[k-4])/delta
            }
            start+=count
        }
    }
    evaluate(i,frame,out,k){
        const {metadata,knot,step}=this
        const t=frame-metadata[6*i+3],start=this.address[i]
        let j=start+metadata[6*i+5]-1
        let x=knot[4*j],y=knot[4*j+1],z=knot[4*j+2],glow=knot[4*j+3]
        let dx=0,dy=0,dz=0
        for(--j;j>=start;j--){
            const h=t-step[j],p=j*4
            dx=x+dx*h;dy=y+dy*h;dz=z+dz*h
            x=knot[p]+h*x;y=knot[p+1]+h*y;z=knot[p+2]+h*z;glow=knot[p+3]+h*glow
        }
        out[k]=x;out[k+1]=y;out[k+2]=z;out[k+3]=Math.max(0,glow)
        out[k+4]=dx;out[k+5]=dy;out[k+6]=dz;out[k+7]=this.label[i]
    }
    register(bodies){
        this.resolved=new Map()
        for(const a of bodies)if(a.h===3||a.h===9){
            a.group=a.tag<DRONE_BASE?11:(a.tag-DRONE_BASE)>>13
            this.present.add(a.group)
            if(a.tag>=DRONE_BASE){
                a.code=a.tag-DRONE_BASE
                const tracks=this.resolved.get(a.code)||[]
                tracks.push(a)
                this.resolved.set(a.code,tracks)
            }
        }
    }
    place(frame,bodies){
        this.frame=frame
        if(!this.present.size)return
        const {metadata,label,mesh,frameData,byGroup,focus}=this
        if(mesh)mesh.fill(0)
        byGroup.fill(0)
        for(const a of bodies)if(a.node.visible&&a.group!==undefined){
            if(mesh&&a.tag>=DRONE_BASE)mesh[a.tag-DRONE_BASE]=1
            byGroup[a.group]++
        }
        let visible=0
        for(let i=0;i<this.length;i++){
            if(frame<metadata[i*6+3]||frame>metadata[i*6+4])continue
            const code=label[i]
            if(mesh[code])continue
            byGroup[code>>13]++
            this.evaluate(i,frame,frameData,visible++*8)
        }
        this.live=visible
        if(focus)this.update(focus)
    }
    identify(k){
        return this.contact(this.frameData[k+7],new V().fromArray(this.frameData,k))
    }
    contact(code,center){
        const red=compact[code>>13]
        return {label:flightName(code),h:red?105:104,tag:code&MASK,code,split:0,sparse:true,
            colour:red?'#fe836d':'#80bdf8',priority:130,span:red?.032:.038,
            node:{visible:true,scale:{x:1}},center}
    }
    update(a){
        const sample=a.samples[this.frame-a.first]
        a.node.visible=!!sample
        if(sample)a.center.copy(sample.p)
    }
    follow(a){
        if(!a||a.code===undefined){this.focus=null;return a}
        // A craft can move between a mesh and a glint many times. Keep
        // one contact across that hand-off, including pre-release poses.
        if(!a.sparse)a=this.contact(a.code,a.center.clone())
        const frames=[],value=new Float64Array(8)
        for(let i=0;i<this.length;i++){
            if(this.label[i]!==a.code)continue
            for(let j=this.metadata[6*i+3];j<=this.metadata[6*i+4];j++){
                this.evaluate(i,j,value,0)
                frames[j]={frame:j,p:new V().fromArray(value)}
            }
        }
        for(const track of this.resolved.get(a.code)||[]){
            for(const sample of track.samples)frames[sample.frame]=sample
        }
        a.first=a.last=this.frame
        while(frames[a.first-1])a.first--
        while(frames[a.last+1])a.last++
        a.samples=frames.slice(a.first,a.last+1)
        this.focus=a
        this.update(a)
        return a
    }
    *contacts(){
        const {events:v,spans,frame}=this
        for(let i=10*spans[frame];i<10*spans[frame+1];i+=10){
            const a=new V(v[i],v[i+1],v[i+2]).multiplyScalar(1e-6)
            const b=new V(v[i+3],v[i+4],v[i+5]).multiplyScalar(1e-6)
            yield {a,b,width:v[i+6]*1e-6,power:v[i+7]/4096,kind:v[i+8],colour:'#'+v[i+9].toString(16).padStart(6,'0')}
        }
    }
}

// Deposit a subpixel light return on four adjacent samples. Colour is
// unpremultiplied RGBA on the little-endian canvas, as in depth.js.
function deposit(word,i,rgb,coverage){
    if(coverage<.004)return
    const old=word[i],a=(old>>>24)*(1-coverage),alpha=a+255*coverage
    if(a<.5){word[i]=rgb|(Math.round(alpha)<<24);return}
    const w=a/alpha,q=1-w
    const r=(old&255)*w+(rgb&255)*q
    const g=(old>>8&255)*w+(rgb>>8&255)*q
    const b=(old>>16&255)*w+(rgb>>16&255)*q
    word[i]=(Math.round(alpha)<<24)|(b+.5<<16)|(g+.5<<8)|(r+.5|0)
}
const blue=0xffb777,red=0x6b81ff,ice=0xffdbab,copper=0x91adff
export function paintFlights(view){
    view.pickCount=0
    const {take,depth,options,lens,m,small,dpr}=view
    const {frameData:v,live}=take.flights
    if(!live||options.group===11)return
    if(!lens&&!small&&(!view.picks||view.picks.length<3*live))view.picks=new Float32Array(3*live)
    const {w,h,scale,word,z:depths}=depth
    const lit=depth.lit,routes=options.routes
    const reach=view.size*1.15
    for(let k=0;k<live*8;k+=8){
        const code=v[k+7],group=code>>13
        if(options.group>=0&&group!==options.group)continue
        const x=v[k],y=v[k+1],z=v[k+2]
        const dist=-(m[2]*x+m[6]*y+m[10]*z+m[14])
        if(lens?dist<.0003:Math.abs(dist-640)>reach)continue
        const mag=lens?scale/dist:scale
        const px=(m[0]*x+m[4]*y+m[8]*z+m[12])*mag
        const py=-(m[1]*x+m[5]*y+m[9]*z+m[13])*mag
        const cx=w*.5+px,cy=h*.5+py
        if(cx<1||cx>=w-1||cy<1||cy>=h-1)continue
        const at=lens?1/dist:-dist
        if(depths[(cy|0)*w+(cx|0)]>at)continue
        const enemy=compact[group]
        if(!lens&&!small){
            const i=view.pickCount
            view.picks[i]=cx/dpr;view.picks[i+1]=cy/dpr;view.picks[i+2]=k;view.pickCount+=3
        }
        const flight=group===4||group===5
        const a=v[k+4],b=v[k+5],c=v[k+6]
        const dz=lens?(m[2]*a+m[6]*b+m[10]*c)/dist:0
        let dx=(m[0]*a+m[4]*b+m[8]*c)*mag+px*dz
        let dy=-(m[1]*a+m[5]*b+m[9]*c)*mag+py*dz
        const speed=Math.sqrt(dx*dx+dy*dy)+.000001
        const size=(enemy?.032:.038)*mag
        // The lens mark follows the visible hull length. Map wakes are
        // short velocity vectors on the local display plane.
        const limit=small?5:14
        const len=Math.min(limit,lens?Math.max(.3,.74*size):routes?Math.max(.79*size,Math.min(3.9*speed,8*dpr)):size*.56)
        dx*=len/speed;dy*=len/speed
        const energy=Math.max(0,v[k+3])
        const gain=Math.min(.99,(lit?.35:.53)+(lit?.52:.49)*energy)
        const alpha=gain*Math.min(1,(lit?.29:.48)+size*.4)*(flight?1:small?.8:.92)
        const tint=enemy?(energy>.59?copper:red):(energy>.56||flight?ice:blue)
        const steps=Math.max(1,Math.ceil(len/.8))
        for(let j=0;j<=steps;j++){
            const u=j/steps,shift=(lens?.49:.19)-u
            const tx=cx+dx*shift-.5,ty=cy+dy*shift-.5
            const ix=Math.floor(tx),iy=Math.floor(ty)
            if(ix<0||ix>=w-1||iy<0||iy>=h-1)continue
            const offset=iy*w+ix
            if(depths[offset]>at)continue
            const amount=alpha*(1-(lens?.34:.78)*u)
            const fx=tx-ix,fy=ty-iy
            deposit(word,offset,tint,(1-fx)*(1-fy)*amount)
            deposit(word,offset+1,tint,fx*(1-fy)*amount)
            deposit(word,offset+w,tint,(1-fx)*fy*amount)
            deposit(word,offset+w+1,tint,fx*fy*amount)
        }
    }
}
