// The director supplies the endpoints at each frame centre. Clip the whole
// segment in 3D before division, including pulses that leave the lens. Test
// reciprocal depth in perspective and linear depth on the observer map.
import {Vector3 as V} from 'three'
import {ramp} from './lighting.js'

const clamp=(v,a,b)=>Math.max(a,Math.min(b,v))
const TAU=2*Math.PI
const transparent=(tone,opacity)=>tone+Math.round(clamp(opacity,0,1)*255).toString(16).padStart(2,'0')
function flare(ctx,x,y,r,tone,strength){
    if(r<.28||strength<.012)return
    const glow=ctx.createRadialGradient(x,y,0,x,y,r)
    glow.addColorStop(0,transparent(tone,strength))
    glow.addColorStop(.21,transparent(tone,strength*.63))
    glow.addColorStop(.56,transparent(tone,strength*.16))
    glow.addColorStop(1,tone+'00')
    ctx.fillStyle=glow
    ctx.fillRect(x-r,y-r,r*2,r*2)
}
function hidden(view,x,y,z){
    const {depth,dpr}=view
    const ix=Math.floor(x*dpr),iy=Math.floor(y*dpr)
    if(ix<0||iy<0||ix>=depth.w||iy>=depth.h)return true
    return depth.z[iy*depth.w+ix]>z
}
function clip(view,a,b){
    const p=view.point(a),q=view.point(b)
    const near=view.camera.near
    if(p.z<=near&&q.z<=near)return null
    if(p.z<=near||q.z<=near){
        const cut=a.clone().lerp(b,(near-p.z)/(q.z-p.z))
        Object.assign(p.z<=near?p:q,view.point(cut))
    }
    const dx=q.x-p.x,dy=q.y-p.y
    let left=0,right=1
    // Restrict the segment to the rectangle, in projected coordinates.
    for(const [x,d,bound] of [[p.x,dx,view.w],[p.y,dy,view.h]]){
        if(Math.abs(d)<1e-12){if(x<0||x>bound)return null;continue}
        let low=-x/d,high=(bound-x)/d
        if(low>high)[low,high]=[high,low]
        left=Math.max(left,low);right=Math.min(right,high)
        if(right<=left)return null
    }
    const z0=view.lens?1/p.z:-p.z,z1=view.lens?1/q.z:-q.z
    return {p,q,dx,dy,left,right,z0,z1}
}
function beam(view,{a,b,colour,power,width,kind}){
    const {ctx,lens,small}=view
    const bound=clip(view,a,b)
    if(!bound)return
    const {p,dx,dy,left,right,z0,z1}=bound
    const span=(right-left)*Math.sqrt(dx*dx+dy*dy)
    if(span<.42)return
    const sustained=kind===0,pulse=kind===2
    const charge=clamp(Math.sqrt(power*(pulse?2.45:sustained?1.72:1.54)),0,1)
    const scale=lens?view.scale*(z0+(z1-z0)*(left+right)*.5):view.scale
    const radius=small?.43:sustained?.82:.56
    const thick=clamp(radius+width*scale*.52,radius,small?1.4:2.73)
    const alpha=charge*(sustained?.96:lens?.83:.59)
    const n=Math.min(1420,Math.max(3,Math.ceil(span/1.35)))
    ctx.beginPath()
    let continuing=false,head=null
    for(let i=0;i<=n;i++){
        const t=left+(right-left)*i/n
        const x=p.x+t*dx,y=p.y+t*dy,z=z0+t*(z1-z0)
        const margin=lens?width*z*z*.77:.0012
        if(hidden(view,x,y,z+margin)){continuing=false;continue}
        if(continuing)ctx.lineTo(x,y)
        else ctx.moveTo(x,y)
        continuing=true
        if(i===n&&right>.999)head={x,y}
    }
    ctx.strokeStyle=colour
    if(lens){
        ctx.globalAlpha=alpha*.12;ctx.lineWidth=thick*4.7;ctx.stroke()
        ctx.globalAlpha=alpha*.28;ctx.lineWidth=thick*1.87;ctx.stroke()
    }
    ctx.globalAlpha=alpha;ctx.lineWidth=thick;ctx.stroke()
    if(pulse&&head){
        ctx.globalAlpha=1
        flare(ctx,head.x,head.y,thick*4.6,colour,charge*.61)
        flare(ctx,head.x,head.y,thick*1.84,'#fff1d6',charge)
    }
    ctx.globalAlpha=1
}
function bloom(view,{a,b,colour,power,width,kind}){
    const {ctx,lens,small}=view,p=view.point(a)
    if(p.z<view.camera.near||!view.ok(p))return
    // Preserve the captured position and firing time. Match the quieter
    // stern returns introduced in the final drive-lighting pass.
    const {clip,stationTime}=view.take
    if(clip.id===39&&kind===3&&Math.abs(width-.311)<1e-5){
        width=(stationTime<282.78?.1723:.2397)*.49
        power*=.086/.481
        colour='#cdeeff'
    }
    if((clip.id===42||clip.id===43)&&kind===3&&Math.abs(width-.61)<1e-5){
        width=.286
        power*=.032*ramp(1.67,0,stationTime-308.66)
    }
    const reach=lens?1/Math.max(view.camera.near,p.z-.82*width):-p.z+width
    if(hidden(view,p.x,p.y,reach))return
    const alpha=clamp(Math.sqrt(power),0,1)
    const size=clamp(width*p.s,.88,lens?view.w*.135:19)
    if(kind===5){
        // Tangent of the moving wound on the shield. A schematic return
        // loop indicates the opening and closing of the repair front.
        const n=a.clone().sub(b).normalize(),eye=lens?view.take.eye.clone().sub(a).normalize():
            new V().setFromMatrixColumn(view.camera.matrixWorld,2)
        const q=view.point(b),angle=Math.atan2(p.y-q.y,p.x-q.x)
        ctx.beginPath()
        ctx.ellipse(p.x,p.y,size*Math.max(.17,Math.abs(n.dot(eye))),size,angle,0,TAU)
        ctx.strokeStyle=transparent('#c9eaff',alpha*.79);ctx.lineWidth=small?.71:1.21;ctx.stroke()
        flare(ctx,p.x,p.y,size*1.2,colour,alpha*.31)
    }else if(kind===4){
        if(size<1.2)return
        const gain=lens?.48:.31
        flare(ctx,p.x,p.y,size*1.18,colour,gain*alpha)
        flare(ctx,p.x,p.y,size*.47,'#ffe8ca',gain*clamp(power,0,1))
    }else{
        const r=(small?.58:1.26)+size*(lens?.83:.57)
        flare(ctx,p.x,p.y,r*1.8,colour,alpha*(lens?.54:.41))
        flare(ctx,p.x,p.y,r*.71,colour,alpha)
        flare(ctx,p.x,p.y,Math.max(.88,r*.32),'#fff2d4',alpha)
    }
}
export function stageEffects(view){
    const {options,take,ctx,lens}=view
    if(!options.routes&&!options.fire)return
    ctx.save()
    if(lens&&options.lit)ctx.globalCompositeOperation='lighter'
    for(const e of take.flights.contacts()){
        if(e.kind===0?!options.routes:!options.fire)continue
        if(e.kind<3)beam(view,e)
        else bloom(view,e)
    }
    ctx.restore()
}
