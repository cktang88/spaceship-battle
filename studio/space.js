import {Vector3 as V} from 'three'
import {Orbit} from './orbit.js'
import {$,state,ports,portBy,populations,polities,niceScale,fmt,clamp,escape} from './core.js'

export const openPorts=()=>ports.filter(p=>p.opens<=state.time||(state.pending&&p.seed<=state.time))
export const snapshot=()=>Object.fromEntries(populations.filter(s=>s.year===state.time).map(s=>[s.id,s.people]))
export function pathToSol(id){
    const chain=[]
    while(id>=0){const p=portBy[id];chain.push(p);id=p.parent}
    return chain.reverse()
}
export const visiblePort=p=>p.opens<=state.time||(state.pending&&p.seed<=state.time)
const fixedPositions=new Map(ports.map(p=>[p.id,new V(p.x,p.y,p.z)]))
const labelPriorities=['Rán','Sol','Sirius','Tau Ceti','Alpha Centauri',"Barnard's Star",'Vega','Procyon','Fomalhaut','Ross 614','Altair']
export class StarView{
    constructor(onPick){
        this.host=$('#sky')
        this.ctx=this.host.getContext('2d')
        this.tool=$('#tag')
        this.onPick=onPick
        this.frame=0;this.hover=undefined
        this.orbit=new Orbit(this.host,()=>this.wake(),(x,y)=>this.pick(x,y))
        this.orbit.home=()=>this.reset()
        this.orbit.onManual=()=>{this.symmetry=false;this.removeTip()}
        this.orbit.reset(1.9,.8)
        this.points=[]
        this.observer=new ResizeObserver(()=>this.wake())
        this.observer.observe($('#mapbox'))
        this.host.addEventListener('pointermove',e=>{
            if(e.pointerType==='touch'||this.orbit.pointers.size||state.page!=='stars')return
            const r=this.host.getBoundingClientRect()
            const x=e.clientX-r.left,y=e.clientY-r.top
            const p=this.at(x,y,13)
            if(!p){this.removeTip();return}
            this.hover=p.id;this.host.classList.add('active-bay')
            const a=p.raw
            this.tool.innerHTML=`<strong>${escape(a.system)}</strong><span>${fmt(a.r_ly,2)} ly · ${a.opens<=state.time?fmt(p.people)+' people':'Opens '+a.opens}</span>`
            this.tool.style.left=clamp(x+15,3,r.width-207)+'px'
            this.tool.style.top=clamp(y-60,5,r.height-65)+'px'
            this.tool.classList.add('visible')
        })
        this.host.addEventListener('pointerleave',()=>this.removeTip())
        this.host.addEventListener('pointerdown',()=>this.removeTip())
    }
    removeTip(){
        this.hover=undefined;this.tool.classList.remove('visible')
        this.host.classList.remove('active-bay')
    }
    reset(){
        this.removeTip();this.symmetry=false
        this.orbit.goto({yaw:1.9,pitch:.8,zoom:1,panX:0,panY:0})
    }
    at(x,y,rad=17){
        let n=rad,choice
        for(const p of this.points){
            const d=Math.hypot(x-p.x,y-p.y)
            if(d<n){choice=p;n=d}
        }
        return choice
    }
    pick(x,y){const p=this.at(x,y);if(p){this.onPick(p.id);this.removeTip()}}
    wake(){if(!this.frame&&state.page==='stars')this.frame=requestAnimationFrame(()=>this.draw())}
    // Keep light-year units fixed throughout orbital rotation. y is north in
    // the display and the original HYG z coordinate points north in the data.
    axes(w,h){
        const camera=new V(...this.orbit.vector)
        const right=new V().crossVectors(new V(0,1,0),camera).normalize()
        const up=new V().crossVectors(camera,right)
        // Fit all 357 reference sites at the home attitude, including pending ports.
        const unit=Math.max(.01,Math.min((w-20)/81,(h-20)/71))
        return {camera,right,up,unit}
    }
    focus(id=state.port){
        this.removeTip()
        const r=this.host.getBoundingClientRect(),a=this.axes(r.width,r.height)
        const pos=fixedPositions.get(id),vec=new V(pos.x,pos.z,-pos.y)
        const zoom=Math.max(2.41,this.orbit.zoom),scale=a.unit*zoom
        this.orbit.goto({panX:-vec.dot(a.right)*scale,panY:vec.dot(a.up)*scale,zoom})
    }
    ensureVisible(){
        const p=this.points.find(p=>p.id===state.port)
        const r=this.host.getBoundingClientRect()
        if(p&&(p.x<37||p.y<27||p.x>r.width-37||p.y>r.height-27))this.focus()
    }
    draw(){
        this.frame=0
        if(state.page!=='stars')return
        this.orbit.tween?.()
        const r=$('#mapbox').getBoundingClientRect(),w=Math.round(r.width),h=Math.round(r.height)
        if(!w||!h)return
        const d=Math.min(window.devicePixelRatio||1,2.4),ctx=this.ctx
        this.host.width=Math.round(w*d);this.host.height=Math.round(h*d)
        ctx.setTransform(d,0,0,d,0,0)
        const {up,right,camera,unit}=this.axes(w,h),k=unit*this.orbit.zoom
        const center={x:w/2+this.orbit.panX,y:h/2+this.orbit.panY}
        const project=v=>({x:center.x+v.dot(right)*k,y:center.y-v.dot(up)*k,z:v.dot(camera)})
        const circle=(x,y,r,fill)=>{ctx.beginPath();ctx.arc(x,y,r,0,2*Math.PI);fill?ctx.fill():ctx.stroke()}
        const line=(a,b)=>{ctx.beginPath();ctx.moveTo(a.x,a.y);ctx.lineTo(b.x,b.y);ctx.stroke()}
        const rad = this.orbit.zoom
        ctx.lineWidth=1
        const labels=[]
        for(let dist=10;dist<50;dist+=10){
            ctx.strokeStyle='rgba(132,165,190,.145)'
            ctx.beginPath()
            for(let i=0;i<=128;i++){
                const angle=i*Math.PI/64
                const p=project(new V(dist*Math.sin(angle),0,dist*Math.cos(angle)))
                if(!i)ctx.moveTo(p.x,p.y);else ctx.lineTo(p.x,p.y)
            }
            ctx.stroke()
            if(dist%20===0){
                const p=project(right.clone().multiplyScalar(-dist))
                labels.push([p.x-7,p.y+13,dist+' ly'])
            }
        }
        ctx.strokeStyle='rgba(123,156,180,.08)'
        for(let i=0;i<5;i++){
            const p=new V(40*Math.sin(i*Math.PI/5),0,40*Math.cos(i*Math.PI/5))
            line(project(p),project(p.clone().negate()))
        }
        ctx.fillStyle='#5c7888';ctx.font='10px Plex, monospace';ctx.textAlign='right'
        for(const [x,y,label] of labels)if(x>ctx.measureText(label).width+5&&x<w-5&&y>15&&y<h-6)ctx.fillText(label,x,y)
        const list=openPorts(),C=snapshot()
        const route=pathToSol(state.port)
        const mainIds=new Set(route.map(p=>p.id)),isRoute=p=>mainIds.has(p.id)
        const pts=list.map(a=>{
            const fixed=fixedPositions.get(a.id)
            return {...project(new V(fixed.x,fixed.z,-fixed.y)),id:a.id,raw:a,done:a.opens<=state.time,people:C[a.id]||0}
        }).sort((a,b)=>a.z-b.z)
        this.points=pts
        const all=Object.fromEntries(pts.map(p=>[p.id,p]))
        const dim=p=>state.country!=='all'&&p.raw.polity!==state.country
        const ink=p=>p.done?polities[p.raw.polity]:'#9aafc1'
        for(const p of pts){
            const parent=all[p.raw.parent]
            if(!parent||mainIds.has(p.id))continue
            ctx.globalAlpha=dim(p)?.06:p.done?.31:.27
            ctx.strokeStyle=ink(p)
            ctx.lineWidth=p.done?.76:.71
            if(!p.done)ctx.setLineDash([3,4])
            line(parent,p)
            if(!p.done)ctx.setLineDash([])
        }
        ctx.globalAlpha=1
        const sel=all[state.port]
        if(sel){
            ctx.lineWidth=1.7
            for(const tip of route.slice(1)){
                const b=all[tip.id],a=all[tip.parent]
                if(!a||!b)continue
                ctx.strokeStyle='rgba(251,184,113,.91)'
                if(!b.done)ctx.setLineDash([4,5])
                line(a,b);ctx.setLineDash([])
            }
            ctx.strokeStyle='rgba(242,184,123,.27)'
            ctx.lineWidth=.9
            const fixed=fixedPositions.get(state.port)
            if(fixed.z!==0){
                ctx.setLineDash([2,4])
                line(sel,project(new V(fixed.x,0,-fixed.y)))
                ctx.setLineDash([])
            }
        }
        const intersects=p=>p.x>=-20&&p.x<=w+20&&p.y>=-20&&p.y<=h+20
        for(const p of pts){
            if(!intersects(p))continue
            const hot=state.port===p.id,major=mainIds.has(p.id)
            const solar=p.id===0
            const depth=clamp((p.z+43)/85,.25,1)
            const radius=Math.max(hot?4.13:1.21,(solar?3.55:1.1+Math.max(0,Math.log10(p.people+1)-3.5)*.381)*clamp(1+.131*(rad-1),.86,1.61))
            const col=hot?'#ffbe78':ink(p)
            ctx.globalAlpha=dim(p)&&!major?.11:major?1:.696+.304*depth
            ctx.fillStyle=col;ctx.strokeStyle=col
            if(p.done){
                const R=radius*(major?6.8:4.76),g=ctx.createRadialGradient(p.x,p.y,0,p.x,p.y,R)
                g.addColorStop(0,col+(major?'c3':'8b'));g.addColorStop(.34,col+(major?'39':'1c'));g.addColorStop(1,col+'00')
                ctx.fillStyle=g;circle(p.x,p.y,R,true)
                ctx.fillStyle=col;circle(p.x,p.y,radius,true)
                if(solar||major){ctx.fillStyle='#fff6df';circle(p.x,p.y,radius*.574,true)}
            }else{
                ctx.lineWidth=1.05;circle(p.x,p.y,Math.max(1.9,radius),false)
            }
            if(hot){
                ctx.lineWidth=1.12;ctx.strokeStyle='#f5b877'
                circle(p.x,p.y,10.37,false)
                ctx.strokeStyle='#f8bd7da1';ctx.lineWidth=1
                for(let i=0;i<4;i++){
                    const a=i*Math.PI/2,c=Math.cos(a),s=Math.sin(a)
                    line({x:p.x+c*13,y:p.y+s*13},{x:p.x+c*17.83,y:p.y+s*17.83})
                }
            }
        }
        ctx.globalAlpha=1
        const rectangles=[]
        const writeLabel=(p,major)=>{
            if(!p||!intersects(p))return false
            const selected=state.port===p.id
            const text=p.raw.system
            ctx.font=(selected?'600 14px ':major?'550 12px ':'450 11px ')+'Inter, sans-serif'
            const tw=ctx.measureText(text).width,space=selected?21:9
            const choices=[[space,4],[-tw-space,4],[-tw/2,-space-2],[-tw/2,space+9],[space*.79,-space*.91],[-tw-space,-space*.81]]
            for(const [dx,dy] of choices){
                const x=p.x+dx,y=p.y+dy
                if(x<6||y<17||x+tw>w-7||y>h-6)continue
                const box=[x-4,y-13,x+tw+4,y+5]
                if(rectangles.some(a=>box[0]<a[2]&&box[2]>a[0]&&box[1]<a[3]&&box[3]>a[1]))continue
                if(!major&&pts.some(q=>q.x>box[0]-1&&q.x<box[2]+1&&q.y>box[1]-1&&q.y<box[3]+1&&q.id!==p.id))continue
                ctx.lineWidth=3.7;ctx.lineJoin='round';ctx.strokeStyle='rgba(6,11,16,.92)'
                ctx.textAlign='left';ctx.strokeText(text,x,y)
                ctx.fillStyle=selected?'#ffd299':major?'#fff1d4':'#c1d2e1'
                ctx.fillText(text,x,y);rectangles.push(box)
                return true
            }
        }
        for(const p of route.slice().reverse())writeLabel(all[p.id],true)
        if(state.nlabels){
            function rank(p){
                const i=labelPriorities.indexOf(p.raw.system)
                return i<0?p.people:2e10-i*1e8
            }
            for(const p of pts.slice().sort((a,b)=>rank(b)-rank(a))){
                if(rectangles.length>(w>750?13:6))break
                if(!isRoute(p)&&!dim(p)&&p.done)writeLabel(p,false)
            }
        }
        const bar=$('#star-scale')
        if(bar){
            const {dist,pixels}=niceScale(k,w<470?47:w<650?72:111)
            bar.textContent=fmt(dist,2)+' ly';bar.style.setProperty('--span',pixels+'px')
        }
        if(this.orbit.tween)this.wake()
    }
}
