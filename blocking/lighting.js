// Staging light. All vectors here are in camera coordinates with +Z forward.
// Evaluate the principal camera-facing facets. The film renderer also traces
// occlusion, reflected light and volumetric effects, which this pass omits.
import {Vector3 as V} from 'three'

const clamp=u=>Math.min(1,Math.max(0,u))
export function ramp(lo,hi,x){const t=clamp((x-lo)/(hi-lo));return t*t*(3-2*t)}
// Sounding's five measuring faces. The load follows the staged acceleration.
// The brief return at startup has a separate envelope from ignition.inl.
const cues=[279.24,280.05,280.852,281.662,282.78]
function station(y,z){
    return Math.abs(z)>.62?(z<0?1:0)+(y<-.0748752?2:0):Math.abs(z)<.31?4:-1
}
function dryBank(t){
    const u=Math.min(t,307),f=(u-279)/28
    const pitch=(1.4*Math.sin(.022*u)-56.7*ramp(257,299,u))*Math.PI/180
    const yaw=(.83+1.61*Math.sin(.014*u)+39.61*ramp(267,302,u))*Math.PI/180
    const force=(-8.73801993+29.21473789*f)*Math.cos(pitch)*Math.cos(yaw)
        +(-7.0273473-35.84754083*f)*Math.sin(pitch)
        -(-6.46669815-8.58394947*f)*Math.cos(pitch)*Math.sin(yaw)
    const gate=cues.map(c=>ramp(c,c+.42,u))
    const area=gate.reduce((sum,v,i)=>sum+.9*Math.PI*v*(i===4?233.588383*245.96569:167.891656*176.787845),0)
    const axial=area>1?9600*Math.max(0,force)/area:0
    return cues.map((c,i)=>({load:axial*gate[i]*ramp(310.33,307,t),
        start:ramp(c,c+.174,t)*ramp(c+.716,c+.227,t)}))
}
export function drivePower(a,y,z,bank){
    if(a.h!==0)return a.thrust
    const bell=bank[station(y,z)]
    return bell?bell.load+.214*bell.start:0
}
function returnLight(bank,ly,lz){
    const i=station(ly,lz)
    if(i<0)return 0
    const y=(ly-(i===4?-.0748752:i<2?.10031607:-.25006652))/(i===4?.23358838:.16789165)
    const z=(lz-(i===4?0:i%2?-.81476134:.81476134))/(i===4?.24596569:.17678785)
    const r=Math.hypot(y,z),side=Math.abs(z)
    // Integrate the fine rings over the coarser facets of this model.
    const near=ramp(.17,.287,side)*ramp(.763,.625,side)
    const line=(x,h)=>Math.max(0,Math.min(h,x+.04)-Math.max(-h,x-.04))/.08
    const outer=line(r-.869,.0067)*(.049+.65*near)
    const ring=line(r-.748,.0121)*(.22+.78*near)
    const inner=line(Math.abs(y)-.187,.016)*ramp(.52,.398,side)
    return (.34*outer+ring+.62*inner+.034*clamp(1-1.03*r))*(.257*Math.sqrt(bank[i].load)+1.073*bank[i].start)
}
const f5=x=>x*x*x*x*x
// Display transfer from develop.inl. Leave a small lift under the working
// model for the backlit cuts where the ship's contour is the only cue.
const channel=x=>Math.min(255,255*Math.sqrt(x*(2.24*x+.245)/(x*(2.12*x+.814)+.183)))
export function rgb(r,g,b){return 0xff000000|channel(b)<<16|channel(g)<<8|channel(r)}
function power(actor,m,t,y,z){
    const h=actor.h,hot=h>=6&&h<=9
    let gain=actor.level
    if(m===18||m===23||m===21)gain*=.0682
    if(m===19)gain*=h===0?.028:h===3?.014:.064
    if(m===20)gain*=.076
    if(m===22)gain*=h===4?.154:.046
    if(h===5&&m===22)gain*=.63
    if(h===10)gain*=m===25?.021:.22
    if(hot&&m===20)gain*=.126+.41*Math.max(0,actor.act-1)
    if(hot&&m===21)gain*=.4
    if(m===19||m===20){
        const tag=actor.tag>=100000?((actor.tag-100000)&8191):actor.tag
        const phase=actor.clock*5+475*y+tag*.83
        gain*=actor.thrust*(.96+.037*Math.sin(phase)+.014*Math.cos(phase*4))
        if(m===19){
            if(h===3)gain*=(.08+.92*ramp(.033,.47,actor.thrust))*(.09+.91*ramp(.00085,.00059,Math.abs(y+.00036)))
        }
    }
    if(m===22&&h===4){
        const p=actor.clock*.31-Math.floor(actor.clock*.31)
        gain*=.15+ramp(.1,.126,p)*ramp(.29,.19,p)+ramp(.32,.345,p)*ramp(.56,.43,p)
    }
    if(m===22&&h===5)gain*=.44+.24*Math.sin(actor.clock*.54)**2
    if(m===25&&h===10)gain*=actor.act
    if(m===27&&h===10)gain*=ramp(0,.41,actor.act)
    return Math.max(0,gain)
}

export class LightPass{
    setup(take){
        this.take=take
        this.bank=dryBank(take.stationTime)
        const {side,up,forward,eye,planet}=take, table=take.archive.lighting
        this.table=table
        const basis=(u,r,g,b,v,k=0)=>[side.dot(u),up.dot(u),forward.dot(u),r,g,b,v,k]
        const sun=take.solar
        this.distant=[basis(take.sun,sun.x,sun.y,sun.z,take.clip.id===46?3.6e-7:2.87e-6)]
        if(take.clip.id!==46){
            const patches=planet.lengthSq()<5?table.july:table.yard
            for(const [x,y,z,r,g,b,v] of patches)this.distant.push(basis(new V(x,y,z),r,g,b,v))
        }
        this.local=take.lamps.map(([x,y,z,r,g,b,radius])=>{
            const p=new V(x,y,z).sub(eye)
            if(take.clip.id===39&&Math.abs(radius-.481)<1e-5){
                // Regrade the older survey fill at the current mouth.
                const carrier=take.tracks.find(a=>a.h===0)
                if(carrier)p.addScaledVector(carrier.norm,.219)
                radius=take.stationTime<282.78?.1723:.2397
                const glow=Math.max(r,g,b)*.185/1.852
                r=.61*glow;g=.824*glow;b=.948*glow
            }
            return basis(p,r,g,b,0,radius*radius)
        })
    }
    use(actor,model){
        this.actor=actor
        const drive=Math.max(0,actor.heat)
        const k=drive<.42?715+605*drive/.42:1320+250*(drive-.42)/1.1
        this.kelvin=k
        const hot=t=>this.table.hot[Math.max(0,Math.min(171,Math.round((t-715)/5)))]
        this.heater=hot(k)
        this.grille=hot(k-260)
        this.lights=this.distant
        for(const lamp of this.local){
            const x=lamp[0]-model[12], y=lamp[1]-model[13], z=lamp[2]+model[14]
            const range=11*Math.sqrt(lamp[7])+actor.node.scale.x*actor.span
            if(x*x+y*y+z*z>range*range)continue
            if(this.lights===this.distant)this.lights=this.distant.slice()
            this.lights.push(lamp)
        }
    }
    shade(m,tint,nx,ny,nz,x,y,z,lx,ly,lz){
        const actor=this.actor,h=actor.h
        const returnFace=(h===1||h===2)&&lx<-.409*actor.span&&(m===18||m===19)
        const dry=h===0&&lx<-4&&(m===18||m===19)
        const slit=h===3&&m===19
        const coat=dry?insulator:returnFace?recess:slit?collimator:this.table.materials[m],rough4=coat[6]**4
        const inv=-1/Math.sqrt(x*x+y*y+z*z+1e-16)
        const vx=inv*x,vy=inv*y,vz=inv*z
        const nv=Math.max(.0002,nx*vx+ny*vy+nz*vz)
        const red=tint*coat[0],green=tint*coat[1],blue=tint*coat[2]
        const lift=.036+.063*f5(1-nv)
        let r=.0022+lift*red,g=.0031+lift*green,b=.0048+lift*blue
        const lights=this.lights
        for(let i=0;i<lights.length;i++){
            const q=lights[i]
            let dx=q[0],dy=q[1],dz=q[2],factor=1,variance=q[6]
            if(q[7]){
                dx-=x;dy-=y;dz-=z
                const d2=dx*dx+dy*dy+dz*dz,k=q[7]
                if(d2>121*k)continue
                const inv=1/Math.sqrt(d2+1e-9)
                dx*=inv;dy*=inv;dz*=inv
                const angle=k/(k+d2)
                factor=angle*ramp(121*k,64*k,d2)
                variance=.25*angle
            }
            const nl=dx*nx+dy*ny+dz*nz
            if(nl<=0)continue
            const hx=dx+vx,hy=dy+vy,hz=dz+vz
            const denom=1/Math.sqrt(hx*hx+hy*hy+hz*hz+1e-16)
            const nh=clamp((nx*hx+ny*hy+nz*hz)*denom)
            const v=clamp((vx*hx+vy*hy+vz*hz)*denom)
            const a2=Math.min(1,rough4+variance),a1=1-a2
            const w=1-nh*nh*a1
            const spec=.5*a2/(w*w*(nl*Math.sqrt(nv*nv*a1+a2)+nv*Math.sqrt(nl*nl*a1+a2)))
            const f=f5(1-v)
            const fr=coat[3]+(1-coat[3])*f,fg=coat[4]+(1-coat[4])*f,fb=coat[5]+(1-coat[5])*f
            factor*=nl
            r+=q[3]*factor*(red*(1-fr)+fr*spec)
            g+=q[4]*factor*(green*(1-fg)+fg*spec)
            b+=q[5]*factor*(blue*(1-fb)+fb*spec)
        }
        if(m===11||m===12||m===24){
            let hot=m===11?this.grille:this.heater
            const time=this.take.stationTime
            if(this.actor.h===1&&time>181&&time<192&&this.kelvin>1320){
                // The overload travels along one outboard return on Weir.
                const x=Math.abs(lx+.35)
                const heat=ramp(-.01,.20,lz)*ramp(1.12,.235,x)
                const front=ramp(.15+.62*x,2.66+.49*x,time-181)
                const k=1320+(this.kelvin-1320)*heat*front-(m===11?260:0)
                hot=this.table.hot[Math.max(0,Math.min(171,Math.round((k-715)/5)))]
            }
            r+=hot[0];g+=hot[1];b+=hot[2]
        }else if(dry){
            const energy=returnLight(this.bank,ly,lz)*actor.level
            r+=energy*.68;g+=energy*.928;b+=energy*1.138
        }else if(returnFace){
            const q=h===1?.12042:.05502
            const v=Math.abs(ly+(h===1?.052:.02287))/q
            const u=Math.abs(lz)/(h===1?.11344:.04155)
            const energy=actor.level*actor.thrust*ramp(.16,.03,v)*ramp(.6,.4,u)*.62
            r+=energy*.197;g+=energy*.293;b+=energy*.362
        }else if(m>=18){
            const gain=power(this.actor,m,this.take.stationTime,ly,lz)
            r+=coat[7]*gain;g+=coat[8]*gain;b+=coat[9]*gain
        }
        const e=this.take.exposure
        return rgb(e*r,e*g,e*b)
    }
}
const collimator=[.034,.046,.058,.04,.04,.04,.351,71,94,117]
const insulator=[.0097,.0147,.018,.04,.04,.04,.39]
const recess=[.0104,.0136,.0173,.04,.04,.04,.461]
