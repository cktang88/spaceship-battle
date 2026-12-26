import {Vector3 as V} from 'three'
import {Depth} from './depth.js'
import {drivePower,ramp} from './lighting.js'
import {SkyBackdrop} from './sky.js'
import {stageEffects} from './links.js'
import {D,aspect,mint,X,Y,Z,gate,mouth,socket,teams,branches,keel,districts} from './scene.js'

const mono='Plex, monospace', font='Inter, sans-serif'
const tau=2*Math.PI
const frost='#91c7fb'
export const clamp=(v,lo,hi)=>Math.max(lo,Math.min(hi,v))
export function distance(d){
    const m=d<1?d*1000:d
    const num=k=>Number(m.toFixed(k)).toString()
    return num(m>=100?0:m>=10?1:2)+(d<1?' m':' km')
}
function decade(d){
    const base=10**Math.floor(Math.log10(d))
    const step=d/base
    return base*(step>=7.5?10:step>=3.5?5:step>=1.5?2:1)
}
function edge(list,p){return list.every(r=>p.x0>=r.x1+4||p.x1<r.x0-4||p.y0>r.y1+3||p.y1<r.y0-3)}
function colorWithAlpha(hex,a){return hex+Math.floor(clamp(a,0,1)*255).toString(16).padStart(2,'0')}
function pulse(time,tag){
    const t=(time*.31+tag*.083)%1
    const rise=x=>{x=clamp(x,0,1);return x*x*(3-2*x)}
    return rise((t-.10)/.025)*rise((.29-t)/.1)+rise((t-.32)/.025)*rise((.56-t)/.13)
}
function wire(ctx,path,style,width=1,dash=null,close=false,fill=null){
    if(path.length<2)return
    ctx.beginPath()
    ctx.moveTo(path[0].x,path[0].y)
    for(let i=1;i<path.length;i++)ctx.lineTo(path[i].x,path[i].y)
    if(close)ctx.closePath()
    if(fill){ctx.fillStyle=fill;ctx.fill()}
    if(style){
        if(dash)ctx.setLineDash(dash)
        ctx.strokeStyle=style;ctx.lineWidth=width;ctx.stroke()
        if(dash)ctx.setLineDash([])
    }
}
function segment(ctx,x,y,u,v,style,width=1,dash=null){wire(ctx,[{x,y},{x:u,y:v}],style,width,dash)}
function dot(ctx,x,y,r,fill,stroke=null,width=1){
    if(!(r>0))return
    ctx.beginPath();ctx.arc(x,y,r,0,tau)
    if(fill){ctx.fillStyle=fill;ctx.fill()}
    if(stroke){ctx.strokeStyle=stroke;ctx.lineWidth=width;ctx.stroke()}
}
function halo(ctx,x,y,r,style){
    if(r<=0||r>4096)return
    const g=ctx.createRadialGradient(x,y,0,x,y,r)
    g.addColorStop(0,style)
    g.addColorStop(1,style.slice(0,7)+'00')
    dot(ctx,x,y,r,g)
}
function arrow(ctx,a,b,line,scale=4){
    let x=b.x-a.x,y=b.y-a.y
    const l=Math.hypot(x,y)
    if(l<.001)return
    x*=scale/l;y*=scale/l
    wire(ctx,[{x:b.x-x-y*.6,y:b.y-y+x*.6},b,{x:b.x-x+y*.6,y:b.y-y-x*.6}],line,1.2)
}
const grain=(()=>{
    let seed=6811
    const rand=()=>((seed=Math.imul(1664525,seed)+1013904223|0)>>>0)/4294967296
    return Array.from({length:830},()=>[rand(),rand(),.18+rand()**4*.68,.12+rand()*.55])
})()
export function landmarks(take) {
    const {id}=take.clip
    if(id===50||id===48)return []
    if(id===46)return [[new V(-3.124,1,-2.11),'Sirius receiver']]
    const points=[[gate,'Weighhouse']]
    if(id<=7||id>=49)points.push([new V(-25,-8.7,6),'Reserve rack'])
    if(id>=17&&id<=24)points.push([socket,'Socket at strike'])
    if(id>=27&&id<=45)points.push([mouth,'Intake stop'])
    return points
}
function fit(take,options,ratio){
    const {clip}=take
    const top=options.mode==='plan'||options.mode==='lens'&&options.back==='plan'
    const az=top?0:options.turn+clip.view[0]
    const el=top?90:clamp(options.pitch+clip.view[1],-85,85)
    let size=clip.view[2]*Math.max(1,ratio/1.77)
    const centre=take.origin.clone()
    if(options.field){
        const cam=take.mapCamera(az,el,new V(),100,ratio)
        const r=new V().setFromMatrixColumn(cam.matrixWorld,0)
        const u=new V().setFromMatrixColumn(cam.matrixWorld,1)
        const f=new V().setFromMatrixColumn(cam.matrixWorld,2)
        let minX=Infinity,minY=Infinity,maxX=-Infinity,maxY=-Infinity,maxF=-Infinity,minF=Infinity
        const include=(p,b=0)=>{
            const x=p.dot(r),y=p.dot(u),z=p.dot(f)
            minX=Math.min(minX,x-b);minY=Math.min(minY,y-b)
            maxX=Math.max(maxX,x+b);maxY=Math.max(maxY,y+b)
            minF=Math.min(minF,z-b);maxF=Math.max(maxF,z+b)
        }
        for(const p of take.path)include(p)
        for(const [p,name] of landmarks(take))include(p,name.includes('receiver')||name.includes('Weighhouse')?16:0)
        for(const a of take.tracks)if(a.priority>=60&&a.h<100){
            for(const s of [a.samples[0],a.samples[a.samples.length-1]])include(s.p,s.s.x*a.span*.52)
        }
        if(clip.id>=17&&clip.id<=23)for(const branch of branches)for(const p of branch)include(p)
        centre.setScalar(0).addScaledVector(r,.5*(minX+maxX)).addScaledVector(u,.5*(minY+maxY)).addScaledVector(f,.5*(minF+maxF))
        size=Math.max((maxX-minX)*1.22,(maxY-minY)*ratio*1.39,1.5)
    }
    if(options.follow?.node.visible)centre.copy(options.follow.center)
    centre.add(options.pan)
    size=clamp(size*options.zoom,.04,750)
    return {az,el,centre,size,camera:take.mapCamera(az,el,centre,size,ratio)}
}
export class Display{
    constructor(canvas,small=false){
        this.canvas=canvas
        this.ctx=canvas.getContext('2d',{alpha:false})
        this.small=small
        this.depth=new Depth()
        this.sky=new SkyBackdrop()
        this.hits=[]
    }
    point(p) {
        const m=this.m
        const x=m[0]*p.x+m[4]*p.y+m[8]*p.z+m[12]
        const y=m[1]*p.x+m[5]*p.y+m[9]*p.z+m[13]
        const z=-(m[2]*p.x+m[6]*p.y+m[10]*p.z+m[14])
        const s=this.lens?this.scale/z:this.scale
        return {x:this.w*.5+x*s,y:this.h*.5-y*s,z,s}
    }
    ok(p,margin=0){
        return p.z>this.camera.near&&p.x>-margin&&p.x<this.w+margin&&p.y>-margin&&p.y<this.h+margin
    }
    near(x,y) {
        const px=x-this.offx,py=y-this.offy
        let best=Infinity,found=null
        for(const hit of this.hits){
            let dist=hit.box?(px>=hit.box.x0&&px<=hit.box.x1&&py>=hit.box.y0&&py<=hit.box.y1?-1:1e6):Math.hypot(px-hit.x,py-hit.y)
            if(dist<hit.r&&dist<best){best=dist;found=hit}
        }
        if(best<3.25)return found
        for(let i=0;i<this.pickCount;i+=3){
            const x=this.picks[i],y=this.picks[i+1]
            const dist=Math.hypot(px-x,py-y)
            if(dist<(this.compact?8:5)&&dist<best){
                const a=this.take.flights.identify(this.picks[i+2])
                best=dist;found={x,y,r:5,a}
            }
        }
        return found
    }
    paint(take,options,playing){
        const {canvas,ctx,small}=this
        const bw=canvas.clientWidth,bh=canvas.clientHeight
        if(bw<2||bh<2)return
        const lens=this.lens=small?options.mode!=='lens':options.mode==='lens'
        this.options=options
        this.take=take
        this.pickCount=0
        this.hits=[]
        this.labels=[]
        this.blocked=[]
        this.compact=!small&&bw<630
        const dpr=this.dpr=Math.max(.85,Math.min(small?2.25:playing?1.25:2,small?Math.max(1.5,devicePixelRatio):Math.max(playing?1:1.5,devicePixelRatio),Math.sqrt(2800000/(bw*bh))))
        if(canvas.width!==Math.round(bw*dpr)||canvas.height!==Math.round(bh*dpr)){
            canvas.width=Math.round(bw*dpr)
            canvas.height=Math.round(bh*dpr)
        }
        ctx.setTransform(1,0,0,1,0,0)
        ctx.fillStyle='#050a0f';ctx.fillRect(0,0,canvas.width,canvas.height)
        ctx.setTransform(dpr,0,0,dpr,0,0)
        if(take.clip.id===48){
            if(small){ctx.fillStyle='#afbecb';ctx.font='12px '+mono;ctx.textAlign='center';ctx.fillText('END TITLE',bw/2,bh*.53)}
            return
        }
        let w=bw,h=bh
        if(lens){w=Math.min(bw,(small?bh:Math.max(96,bh-120))*aspect);h=w/aspect}
        this.w=w;this.h=h
        this.offx=(bw-w)/2;this.offy=(bh-h)/2
        ctx.save()
        ctx.translate(this.offx,this.offy)
        ctx.beginPath();ctx.rect(0,0,w,h);ctx.clip()
        ctx.lineCap='round';ctx.lineJoin='round'
        if(lens){
            this.camera=take.camera
            this.scale=w/(2*take.tan)
        }else{
            Object.assign(this,fit(take,options,w/h))
            this.scale=w/this.size
        }
        this.m=this.camera.matrixWorldInverse.elements
        const lit=lens&&options.lit
        if(lit)this.sky.paint(this,playing)
        else this.backdrop()
        if(!lens&&options.grid)this.grid()
        const objects=[],points=[],fields=[]
        for(const a of take.tracks){
            if(!a.node.visible)continue
            if(options.group>=0&&a.group!==undefined&&a.group!==options.group)continue
            if(options.group>=0&&a.h===103&&options.group!==4+a.tag)continue
            const p=this.point(a.center),rad=a.span*a.node.scale.x
            // In a close orthographic view the distant 33.5 km port can
            // occlude the entire working area. The film camera still sees
            // the station, as do Field and the wider observer scales.
            if(!lens&&!options.field&&a.h===10&&this.size<39)continue
            if(!lens&&Math.abs(p.z-640)>this.size*1.15+rad*.55)continue
            if(a.h>=100){fields.push([a,p]);continue}
            const extent=rad*Math.abs(p.s)
            if(extent<(lens?2.4:5)&&p.z>0){
                if(this.ok(p,2))points.push([a,p,extent])
            }else if(this.ok(p,extent*1.5)||lens&&Math.abs(p.z)<rad&&take.eye.distanceTo(a.center)<rad){
                objects.push([a,p,extent])
            }
        }
        if(!lens){
            if(options.routes)this.storyPaths()
            if(options.camera)this.frustum()
            if(options.grid)this.waypoints()
            if(options.routes)for(const [a,p,s] of [...objects,...points,...fields])this.trail(a,p,s)
        }
        // Station slats are reconstructed from their measured pitch and
        // timing. They occupy the gate until the interlock releases.
        const ring=objects.find(([a])=>a.h===10)
        if(ring&&ring[2]>11)for(const b of take.shutters){
            const p=this.point(b.center),s=b.span*Math.abs(p.s)
            if(this.ok(p,s))objects.push([b,p,s])
        }
        if(lens)for(const [a,p] of fields)if(a.h===100)this.field(a,p)
        this.depth.render(this,objects,fields)
        stageEffects(this)
        if(!lens&&options.follow?.sparse&&options.follow.node.visible){
            const selected=options.follow,p=this.point(selected.center)
            if(options.routes)this.trail(selected,p,8)
            this.contact(selected,p,8)
        }
        for(const [a,p,s] of objects)if(!a.place){
            if(lit&&s>6&&a.h<10&&a.split<=1&&a.thrust>.005&&a.level>.005)this.exhaust(a)
            if(a.h===4&&a.level>.05)this.signal(a,s)
            if(!lens&&this.ok(p,0))this.contact(a,p,s)
        }
        for(const [a,p,s] of points)this.speck(a,p,s)
        for(const [a,p] of fields)if(!lens||a.h!==100)this.field(a,p)
        if(lens)this.finder()
        else{
            if(options.camera)this.cameraMark()
            if(!small){
                if(options.tags)this.caption()
                this.scaleBar()
                this.compass()
            }
        }
        ctx.restore()
        if(lens&&!small){
            ctx.save();ctx.font='11px '+mono;ctx.fillStyle='#9ab2bf';ctx.textAlign='left'
            ctx.fillText('LENS   /   '+take.clip.slug+'    ·    '+take.mm.toFixed(1)+' MM',this.offx+5,this.offy+h+25)
            if(w>=590){
                const off=Math.acos(clamp(take.sun.dot(take.forward),-1,1))/D
                ctx.textAlign='center'
                const message=options.reading?options.reading.a.label+'   ·   '+options.reading.info:
                    lit?'STAR  '+Math.round(off)+'° OFF AXIS   ·   EXP ×'+take.exposure.toFixed(2):'FLEET COLOURS'
                ctx.fillText(message,this.offx+w/2,this.offy+h+25,w-355)
            }
            ctx.textAlign='right';ctx.fillText('2.39 ∶ 1',this.offx+w-5,this.offy+h+25)
            ctx.restore()
        }
    }
    backdrop(){
        const {ctx,w,h,lens}=this
        const glow=ctx.createRadialGradient(w*.52,h*.46,4,w*.52,h*.46,Math.hypot(w,h)*.58)
        glow.addColorStop(0,lens?'#142737':'#142631')
        glow.addColorStop(.53,lens?'#0c1824':'#0c1923')
        glow.addColorStop(1,lens?'#04080e':'#060d14')
        ctx.fillStyle=glow;ctx.fillRect(0,0,w,h)
        ctx.fillStyle='#d7e5ee'
        const n=Math.min(grain.length,Math.ceil(w*h/(lens?470:960)))
        for(let i=0;i<n;i++){
            const [u,v,b,a]=grain[i]
            ctx.globalAlpha=a*(lens?.82:.5)
            const size=.4+b*.7
            ctx.fillRect(u*w,v*h,size,size)
        }
        ctx.globalAlpha=1
    }
    grid(){
        const {ctx,w,h,scale,centre,size}=this
        const step=decade((this.compact?44:62)/scale)
        const y=this.floor=Math.abs(centre.y)<size*.20?0:centre.y-size*.12
        const x0=Math.round(centre.x/step)*step,z0=Math.round(centre.z/step)*step
        const density=Math.max(Math.sin(Math.abs(this.el)*D),.2)
        const reach=Math.ceil(size/step*(w<h?1.85:1.32))
        const r=step*reach
        const g=ctx.createRadialGradient(w*.51,h*.5,0,w*.51,h*.5,Math.hypot(w,h)*.58)
        g.addColorStop(0,'#60879751');g.addColorStop(.46,'#587d903e');g.addColorStop(.84,'#49697c20');g.addColorStop(1,'#42637c00')
        const point=(x,z)=>this.point(new V(x,y,z))
        ctx.globalAlpha=.52+density*.48
        for(let j=-reach;j<=reach;j++){
            let x=x0+j*step,z=z0+j*step
            wire(ctx,[point(x-r,z),point(x+r,z)],g,j%5===0?1:.65)
            wire(ctx,[point(x,z-r),point(x,z+r)],g,j%5===0?1:.65)
        }
        ctx.globalAlpha=1
        if(this.small)return
        const o=point(x0,z0)
        dot(ctx,o.x,o.y,1.4,'#486a7e')
    }
    waypoints(){
        const {ctx,take}=this
        for(const [q,name] of landmarks(take)){
            if(q===socket&&this.size<12&&!this.options.field)continue
            const p=this.point(q)
            if(!this.ok(p)||Math.abs(p.z-640)>this.size*1.15)continue
            const behind=take.tracks.some(a=>a.node.visible&&(a.h===10||a.h===100||a.h===11)&&a.center.distanceTo(q)<.1)
            if(behind)continue
            const tone=name.includes('Intake')?teams[4]:name.includes('Socket')?teams[1]:teams[3]
            const n=5
            segment(ctx,p.x-n,p.y,p.x+n,p.y,tone,1)
            segment(ctx,p.x,p.y-n,p.x,p.y+n,tone,1)
            dot(ctx,p.x,p.y,8,null,tone+'88',1)
            this.labels.push({name,p,colour:tone,rank:68,size:9})
        }
    }

    storyPaths(){
        const {ctx,take}=this
        const {id}=take.clip
        const road=(points,progress,tint,weight=1,reveal=true)=>{
            const arr=points.map(p=>this.point(p))
            const n=clamp(Math.round(progress),0,arr.length-1)
            wire(ctx,arr.slice(0,n+1),tint+'b9',weight)
            wire(ctx,arr.slice(n),tint+'85',weight,[5,5])
            if(reveal)for(let k=8;k<arr.length-4;k+=25)if(this.ok(arr[k]))arrow(ctx,arr[k-1],arr[k],tint+'c1',4)
        }
        if(id>=17&&id<=23){
            if(this.size>23||id===17||id===22){
                const at=(take.stationTime-124)/41.29*80
                const g=this.options.group
                if(g<0||g===4)road(branches[0],at,'#8acbff',1.75)
                if(g<0||g===5)road(branches[1],at,'#8acbff',1.4)
            }
        }
        if(id>=34&&id<=45&&(this.options.field||this.size>32)){
            if(id<=43)road(keel,(take.stationTime-279)*4,teams[0],1.8,true)
            for(const p of districts)road(p,(take.stationTime-230)*4,teams[2],1.12,false)
        }
    }
    trail(a,p,size){
        const {take,ctx,options}=this
        const {h,priority,tag}=a
        if(h===101||h===103||h===102||h===106||h===11||h===10||h===16||h===17||a.samples.length<2)return
        const chosen=a===options.follow
        const close=a.samples
        if(!chosen&&a.group!==undefined&&priority<35)return
        if(!chosen&&!a.sparse&&h!==4&&h!==9&&priority<35&&size<9)return
        if(!chosen&&(h===0||h===5)&&take.clip.id>=34&&take.clip.id<=45&&(options.field||this.size>32)&&!a.split)return
        const colour=a.colour
        const past=[],future=[]
        const short=!chosen&&(h===9||h===3&&tag>0)
        for(const u of close){
            if(short&&(u.frame<take.local-14||u.frame>take.local+6))continue
            if(u.frame>take.local)future.push(this.point(u.actual||u.p))
            else past.push(this.point(u.actual||u.p))
        }
        past.push(p);future.unshift(p)
        const alpha=chosen?1:priority>68?.82:priority>35?.5:.4
        if(options.grid&&priority>58&&!this.small&&this.ok(p)&&tag<17){
            const under=this.point(new V(a.center.x,this.floor,a.center.z))
            if(Math.abs(p.y-under.y)>9){
                segment(ctx,p.x,p.y,under.x,under.y,colour+'41',.85,[2,4])
                dot(ctx,under.x,under.y,1.75,null,colour+'55',.85)
            }
        }
        const width=chosen?1.85:short?.88:priority>55?1.29:.89
        wire(ctx,past,colorWithAlpha(colour,alpha),width)
        if(!short)wire(ctx,future,colorWithAlpha(colour,alpha*.82),width,[4,4])
        if((chosen||priority>65)&&future.length>1){
            const b=future[future.length-1]
            if(Math.hypot(p.x-b.x,p.y-b.y)>18)arrow(ctx,future[future.length-2],b,colour+'ad',4)
        }
    }
    frustum(){
        const {ctx,take:t}=this
        // Four corners of the real gate at a finite display distance.
        const origin=this.point(t.eye)
        const pitch=t.tan*t.depth
        const corners=[[-1,1],[1,1],[1,-1],[-1,-1]].map(([x,y])=>
            this.point(t.aim.clone().addScaledVector(t.side,pitch*x).addScaledVector(t.up,pitch*y/aspect)))
        const far=this.point(t.aim)
        for(let j=0;j<4;j++){
            const u=corners[j],v=corners[(j+1)%4]
            wire(ctx,[origin,u,v],null,1,null,true,mint+(j===0?'0f':'08'))
            wire(ctx,[origin,u],mint+(j<2?'80':'5f'),.95,j<2?null:[4,4])
        }
        wire(ctx,corners,mint+'96',1,null,true,mint+'0f')
        wire(ctx,[origin,far],mint+'d1',.9,[2,5])
        dot(ctx,far.x,far.y,2.1,mint)
        const k=t.local,pts=t.path.map(p=>this.point(p))
        wire(ctx,pts,'#0c1c26bb',3.55)
        wire(ctx,pts.slice(0,k+1),mint,1.9)
        wire(ctx,pts.slice(k),mint+'d7',1.8,[5,4])
        for(let i=0;i<pts.length;i+=24){
            const p=pts[i]
            dot(ctx,p.x,p.y,1.45,mint)
        }
        for(const p of [pts[0],pts[pts.length-1]])dot(ctx,p.x,p.y,3,'#0a181d',mint,1.05)
        if(this.small)return
        const distance=Math.hypot(pts[0].x-pts[pts.length-1].x,pts[0].y-pts[pts.length-1].y)
        if(distance>108)for(const [i,name] of [[0,'IN'],[pts.length-1,'OUT']]){
            const p=pts[i]
            if(Math.hypot(p.x-origin.x,p.y-origin.y)>30&&this.ok(p))this.labels.push({name,p,rank:28,colour:mint,size:2,sub:true})
        }
    }
    cameraMark(){
        const {take,ctx,small}=this
        const p=this.point(take.eye),look=this.point(take.aim)
        if(!this.ok(p,8))return
        halo(ctx,p.x,p.y,21,mint+'42')
        ctx.save()
        ctx.translate(p.x,p.y)
        ctx.rotate(Math.atan2(look.y-p.y,look.x-p.x))
        if(small)ctx.scale(.72,.72)
        ctx.fillStyle=mint;ctx.strokeStyle='#0d2125';ctx.lineWidth=1.12
        ctx.beginPath();ctx.rect(-8,-5,10,10)
        ctx.moveTo(2,-2.3);ctx.lineTo(9,-5.6);ctx.lineTo(9,5.6);ctx.lineTo(2,2.3);ctx.closePath();ctx.fill();ctx.stroke()
        ctx.restore()
        this.labels.push({name:'Camera',p,colour:mint,size:16,rank:98})
    }
    contact(a,p,size){
        const {take,options,small,ctx}=this
        if(small||!this.ok(p))return
        const b=clamp(size*.38+5,6,32)
        if(options.follow===a){
            dot(ctx,p.x,p.y,b+3,null,a.colour+'af',1)
            dot(ctx,p.x,p.y,2,a.colour)
        }
        const data={x:p.x,y:p.y,r:Math.max(b,this.compact?14:7),a}
        this.hits.push(data)
        if(a.priority<1&&options.follow!==a)return
        const rank=options.follow===a?130:a.priority
        this.labels.push({name:a.label,p,colour:a.colour,rank,size,a,hit:data})
    }
    speck(a,p,size){
        const {ctx,lens,small}=this
        if(!this.ok(p))return
        const ix=(p.y*this.dpr|0)*this.depth.w+(p.x*this.dpr|0)
        if(this.depth.z[ix]>(lens?1/p.z:-p.z))return
        const strength=Math.min(2.65,Math.max(.99,size*.44))
        const r=small?Math.min(.92,strength*.7):strength
        if(a.h===4&&a.level>.35||a.priority>75)halo(ctx,p.x,p.y,r*4,a.colour+'70')
        dot(ctx,p.x,p.y,r,a.colour+'e8')
        if(!lens)this.contact(a,p,size)
    }
    exhaust(a){
        // Mouth centroids and radii are measured from the assembled hull.
        // Project a short expanding cone, rejecting hidden samples against
        // the same reciprocal-depth buffer as the ship.
        const {take,ctx,depth,dpr}=this
        const drone=a.h===3||a.h===9,hot=a.h>=6&&a.h<=8
        const lips=take.archive.lighting.jets[a.h],q=new V(),p=new V()
        ctx.save()
        ctx.globalCompositeOperation='lighter'
        for(const [x,y,z,size,cold,halfY,halfZ] of lips){
            q.set(x,y,z).applyMatrix4(a.node.matrixWorld)
            const r=size*a.node.scale.x
            const power=drivePower(a,y,z,depth.light.bank)
            if(power<.0001)continue
            if(halfZ){
                // The Gannet has a pair of transverse slits. Their diffuse
                // wake stays aligned with each mouth throughout the roll.
                const facing=clamp(p.copy(q).sub(take.eye).normalize().dot(a.norm),0,1)
                const level=power*a.level*ramp(.081,.574,power)*(.29+.56*facing)*take.exposure
                if(level<.004)continue
                const count=clamp(Math.round(2*halfZ*this.point(q).s/2),1,13)
                const dy=2*halfZ/count,w=Math.max(.51*halfY,dy*.4)
                for(let j=0;j<count;j++){
                    q.set(x,y,z+(j+.5-count*.5)*dy).applyMatrix4(a.node.matrixWorld)
                    for(let d=.74;d<1.68+power*2.5;d+=.41){
                        const point=this.point(p.copy(q).addScaledVector(a.norm,-r*d))
                        if(!this.ok(point))continue
                        const ix=(point.y*dpr|0)*depth.w+(point.x*dpr|0)
                        if(depth.z[ix]>1/Math.max(.0003,point.z-w))continue
                        const e=level*Math.exp(-.92*(d-.74))/Math.max(1,count*w/r)
                        halo(ctx,point.x,point.y,Math.max(.67,w*point.s*1.9),colorWithAlpha('#6a9fc2',e))
                    }
                }
                continue
            }
            const escort=a.h===1||a.h===2
            if(escort&&Math.abs(z)>.062)continue
            const beam=a.h===0?.51+.77*power:escort?1.01+1.73*power:drone?3.4+8.2*power:2.1+4.55*power
            const energy=power*a.level*(a.h===0?.074:escort?.096:hot?.286:1)*(drone?1.72:1)*take.exposure
            const tint=a.h===0?'#a6c8e3':cold?'#488dff':'#ff6329'
            for(let d=.18;d<beam;){
                const t=d/beam,spread=.51+.119*d
                const point=this.point(p.copy(q).addScaledVector(a.norm,-r*d))
                d+=1.09*spread
                if(!this.ok(point))continue
                const ix=(point.y*dpr|0)*depth.w+(point.x*dpr|0)
                if(depth.z[ix]>1/Math.max(.0003,point.z-r*.55))continue
                const rr=r*point.s*spread
                if(rr<.16||rr>this.w*.27)continue
                const powerAtPoint=energy*(.51/spread)**2*Math.exp(-2.43*t)
                if(powerAtPoint<.012)continue
                halo(ctx,point.x,point.y,Math.max(.98,rr*2.1),colorWithAlpha(tint,powerAtPoint))
                if(t<.23){
                    halo(ctx,point.x,point.y,rr*5,colorWithAlpha(tint,powerAtPoint*.22*take.glow))
                    halo(ctx,point.x,point.y,Math.max(.88,rr),colorWithAlpha(cold?'#daf7ff':'#ffdbbb',powerAtPoint))
                }
            }
        }
        ctx.restore()
    }
    signal(a,size){
        // The two repeaters, phase and envelope are those of
        // Stage::evacuation. Make the pair legible on the last lighter.
        const power=clamp((a.level-.035)/.965,0,1)*(.293+.731*pulse(this.take.stationTime,a.tag))
        const radius=clamp(size*.014,.69,2.5)*(.52+.83*power)
        for(const sign of [-1,1]){
            const p=this.point(new V(.00824,-.00355,.03192*sign).applyMatrix4(a.node.matrixWorld))
            if(!this.ok(p))continue
            halo(this.ctx,p.x,p.y,radius*6.5,colorWithAlpha('#ffa548',power))
            dot(this.ctx,p.x,p.y,radius,colorWithAlpha('#fff0bc',.36+.64*power))
        }
    }
    field(a,p){
        const {ctx,lens,take}=this
        const {h,node,colour}=a
        if(p.z<.0003)return
        const rad=p.s*node.scale.x
        const outOfRange=!this.ok(p,h===103?6:rad*2)
        if(outOfRange||!lens&&Math.abs(p.z-640)>this.size*1.3)return
        const orbit=(u,v,f=1,start=0,end=tau)=>{
            const path=[]
            for(let i=0;i<=56;i++){
                const t=start+(end-start)*i/56
                const q=new V().addScaledVector(u,f*Math.cos(t)).addScaledVector(v,f*Math.sin(t)).applyMatrix4(node.matrixWorld)
                const s=this.point(q)
                if(s.z>0&&Math.abs(s.x)<this.w*8&&Math.abs(s.y)<this.h*8)path.push(s)
            }
            return path
        }
        if(h===100){
            const r=clamp(rad,.5,1.4*Math.max(this.w,this.h))
            halo(ctx,p.x,p.y,r*2.36,colour+'5d')
            if(r>1.9){
                const ring=orbit(Y,Z,1.46)
                wire(ctx,ring,colour+'76',1.1)
                dot(ctx,p.x,p.y,r,'#03060b',colour+'cd',1.27)
                dot(ctx,p.x,p.y,r*1.095,null,colour+'61',.85)
                wire(ctx,orbit(Y,Z,1.24,0,Math.PI),colour+'df',1.1)
                wire(ctx,orbit(Y,Z,1.6,1.41,5.32),colour+'86',.89)
            }else dot(ctx,p.x,p.y,r,colour)
        }else if(h===101&&rad>3){
            const alpha=clamp(a.level,.21,1)
            for(const [i,j] of [[X,Y],[X,Z],[Y,Z]]){
                wire(ctx,orbit(i,j),colorWithAlpha(frost,.28+.38*alpha),.98,[4,3],true,colorWithAlpha(frost,.035*alpha))
            }
        }else if(h===102&&Math.abs(take.stationTime-307)<.7){
            const r=clamp(rad*.26,4,22)
            dot(ctx,p.x,p.y,r,null,mint,1.3)
            halo(ctx,p.x,p.y,r*2,mint+'b8')
        }else if(h===103&&!lens){
            if(this.size<12)return
            const d=this.point(a.center.clone().addScaledVector(a.norm,.22))
            dot(ctx,p.x,p.y,7,null,frost+'ce',.8)
            arrow(ctx,p,{x:p.x+(d.x-p.x)*4,y:p.y+(d.y-p.y)*4},frost,4)
        }else if(h===106){
            const strength=clamp(a.level,0,1)
            for(const f of [.36,.65,.9,1]){
                const path=orbit(Y,Z,f)
                wire(ctx,path,colorWithAlpha(colour,.15+strength*.5),1,[6,3],true,colour+'08')
            }
        }else return
        if(!lens)this.contact(a,p,h===103?13:rad*2)
    }
    finder(){
        const {ctx,w,h,small}=this
        const x=w/2,y=h/2,edge=small?5:15,l=small?10:17,tone='#d4e5e977'
        for(const u of [1,-1])for(const v of [1,-1]){
            const a=u>0?edge:w-edge,b=v>0?edge:h-edge
            wire(ctx,[{x:a+l*u,y:b},{x:a,y:b},{x:a,y:b+l*v}],tone,.86)
        }
        const k=small?4:7
        segment(ctx,x-k,y,x+k,y,'#bfe4f1a0',.8)
        segment(ctx,x,y-k,x,y+k,'#bfe4f1a0',.8)
        const r=this.options.reading,pt=r?.point
        if(!pt||pt.x<0||pt.x>1||pt.y<0||pt.y>1)return
        const px=w*pt.x,py=h*pt.y,size=small?5:10
        const mark=[{x:px-size,y:py},{x:px,y:py-size},{x:px+size,y:py},{x:px,y:py+size}]
        wire(ctx,mark,'#06121bcc',3.5,null,true)
        wire(ctx,mark,mint,1.4,null,true)
        if(r.vx===undefined)return
        const dx=r.vx*w,dy=r.vy*h,speed=Math.hypot(dx,dy)
        if(speed<1.4)return
        const len=clamp(.18*speed,1.7*size,5*size)
        const a={x:px+dx*(size+3)/speed,y:py+dy*(size+3)/speed}
        const b={x:a.x+dx*len/speed,y:a.y+dy*len/speed}
        wire(ctx,[a,b],'#071221cf',3.2)
        wire(ctx,[a,b],mint,1.2)
        arrow(ctx,a,b,mint,small?3:5)
    }

    caption(){
        const {ctx,w,h,compact}=this
        const limit=compact?6:10
        const list=this.labels.sort((a,b)=>b.rank-a.rank)
        const boxes=[]
        const top=compact?53:71,base=compact?45:56
        boxes.push({x0:0,x1:w,y0:0,y1:top})
        boxes.push({x0:0,x1:w,y0:h-base,y1:h})
        boxes.push({x0:w-65,x1:w,y0:h-158,y1:h})
        boxes.push({x0:0,x1:compact?110:160,y0:h-(compact?74:102),y1:h})
        if(this.options.reading)boxes.push({x0:0,x1:compact?244:283,y0:h-(compact?151:188),y1:h-50})
        const counts=new Map()
        let placed=0
        const anchors=list.filter(q=>q.rank>59)
        for(const item of list){
            const {p,rank,name,colour,size,sub,hit,a}=item
            if(placed>=limit||!this.ok(p))continue
            const cat=a?a.h:200
            const cutoff=cat===4||cat===103||cat===7||cat===1||cat===18?2:cat===5?3:1
            if(a&&(counts.get(cat)||0)>=cutoff&&rank<90)continue
            if(a&&a.split&&counts.has('cut'+a.h))continue
            if(placed>=6&&rank<42)continue
            if(compact&&rank<55)continue
            if(a&&a.h===101&&rank<90)continue
            const f=sub?'10px '+mono:'500 '+(compact?'11px':'12px')+' '+font
            ctx.font=f
            const nameW=Math.ceil(ctx.measureText(name).width)
            const textH=sub?14:compact?17:19
            const halfY=clamp(size*.19+13,sub?8:15,compact?38:64)
            const arm=clamp(size*.19+8,9,compact?29:43)
            const right=p.x<w*.5?1:-1
            const above=p.y<h*.52?-1:1
            let slot=null
            for(const depth of [1,1.58,2.17]){
                for(const [a,b] of [[1,1],[-1,1],[1,-1],[-1,-1]]){
                    const side=right*a,up=above*b
                    const knee={x:p.x+side*arm*depth,y:p.y+up*halfY*depth}
                    const edgeX=knee.x+side*9
                    const left=edgeX+(side<0?-nameW-5:5)
                    const rect={x0:left-4,x1:left+nameW+4,y0:knee.y-textH/2,y1:knee.y+textH/2}
                    if(rect.x0<6||rect.x1>w-6||!edge(boxes,rect))continue
                    if(anchors.some(q=>q!==item&&q.p.x>=rect.x0-4&&q.p.x<=rect.x1+4&&q.p.y>=rect.y0-4&&q.p.y<=rect.y1+4))continue
                    slot={knee,edgeX,left,rect}
                    break
                }
                if(slot)break
            }
            if(!slot)continue
            const {knee,edgeX,left,rect}=slot
            wire(ctx,[p,knee,{x:edgeX,y:knee.y}],colour+'95',.8)
            if(size<10)dot(ctx,p.x,p.y,1.85,colour)
            ctx.fillStyle='#09151edf';ctx.fillRect(rect.x0,rect.y0,rect.x1-rect.x0,textH)
            ctx.fillStyle=colour;ctx.textBaseline='middle';ctx.textAlign='left'
            ctx.fillText(name,left,knee.y+.25)
            boxes.push(rect)
            counts.set(cat,(counts.get(cat)||0)+1)
            if(a&&a.split)counts.set('cut'+a.h,1)
            if(hit)this.hits.push({...hit,box:rect})
            placed++
        }
        this.placed=placed
    }
    scaleBar(){
        const {ctx,scale,compact,h}=this
        const km=decade((compact?40:70)/scale)
        const span=km*scale
        const x=compact?15:25,y=h-(compact?50:66)
        const tone='#87a7b7'
        segment(ctx,x,y,x+span,y,tone,1.15)
        segment(ctx,x,y-4,x,y+1,tone,1)
        segment(ctx,x+span*.5,y-2,x+span*.5,y,tone,.8)
        segment(ctx,x+span,y-4,x+span,y+1,tone,1)
        ctx.font='10px '+mono;ctx.fillStyle='#a2bbcb'
        ctx.textAlign='left';ctx.textBaseline='middle'
        ctx.fillText(distance(km),x+span+8,y-1)
    }
    compass(){
        if(this.compact||this.h<390)return
        const {ctx,w}=this
        const m=this.camera.matrixWorldInverse.elements,x=w-61,y=111
        ctx.font='10px '+mono;ctx.textAlign='center';ctx.textBaseline='middle'
        for(const [i,tone,name] of [[0,'#9bc9dd','X'],[4,'#8fcebc','Y'],[8,'#b79488','Z']]){
            const px=m[i],py=-m[i+1]
            if(px*px+py*py<.055)continue
            segment(ctx,x,y,x+22*px,y+22*py,tone,.85)
            dot(ctx,x+22*px,y+22*py,1.55,tone)
            ctx.fillStyle=tone
            ctx.fillText(name,x+34*px,y+34*py)
        }
        dot(ctx,x,y,2,'#acbcc4')
    }
}

