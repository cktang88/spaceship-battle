import {clamp} from './core.js'

// Same interaction vocabulary for the two independent three-dimensional views.
export class Orbit {
    constructor(host,update,pick){
        this.host=host;this.update=update;this.pick=pick
        this.pointers=new Map()
        this.panX=0;this.panY=0;this.yaw=-.62;this.pitch=.36;this.zoom=1
        this.justDragged=false
        this.onManual=()=>{}
        const point=e=>({x:e.clientX,y:e.clientY,secondary:e.button!==0||e.shiftKey})
        host.addEventListener('contextmenu',e=>e.preventDefault())
        host.addEventListener('pointerdown',e=>{
            this.stop();host.setPointerCapture(e.pointerId)
            this.justDragged=false
            this.pointers.set(e.pointerId,point(e))
            this.start=point(e)
            host.classList.add('dragging')
            if(this.pointers.size>1)this.justDragged=true
        })
        host.addEventListener('pointermove',e=>{
            const prev=this.pointers.get(e.pointerId)
            if(!prev)return
            const p=point(e),dx=p.x-prev.x,dy=p.y-prev.y
            p.secondary=prev.secondary||e.shiftKey
            if(this.pointers.size===1){
                if(!this.justDragged&&Math.hypot(p.x-this.start.x,p.y-this.start.y)<3)return
                this.onManual()
                if(p.secondary){this.panX+=dx;this.panY+=dy}
                else{
                    this.yaw-=dx*.008
                    this.pitch=clamp(this.pitch+dy*.008,-Math.PI/2+.0001,Math.PI/2-.0001)
                }
            }else{
                const arg=Array.from(this.pointers.keys()).find(k=>k!==e.pointerId)
                const q=this.pointers.get(arg)
                const old=Math.hypot(q.x-prev.x,q.y-prev.y),next=Math.hypot(q.x-p.x,q.y-p.y)
                if(old>4&&next>4)this.zoom=clamp(this.zoom*next/old,.21,18)
                this.panX+=dx*.5;this.panY+=dy*.5
                this.onManual()
            }
            this.pointers.set(e.pointerId,p)
            this.justDragged=true;this.update()
        })
        const end=e=>{
            if(!this.pointers.has(e.pointerId))return
            this.pointers.delete(e.pointerId)
            if(this.pointers.size===0){
                host.classList.remove('dragging')
                if(!this.justDragged&&e.type==='pointerup'&&e.button===0){
                    const r=host.getBoundingClientRect();this.pick(e.clientX-r.left,e.clientY-r.top)
                }
            }
        }
        for(const type of ['pointerup','pointercancel','lostpointercapture'])host.addEventListener(type,end)
        host.addEventListener('wheel',e=>{
            e.preventDefault()
            this.stop();this.onManual()
            const r=host.getBoundingClientRect(),cx=e.clientX-r.left-r.width/2,cy=e.clientY-r.top-r.height/2
            const scale=Math.exp(-clamp(e.deltaY*(e.deltaMode===1?14:1),-240,240)*.00145)
            this.changeZoom(scale,cx,cy)
        },{passive:false})
        host.addEventListener('dblclick',e=>{e.preventDefault();this.home()})
        host.addEventListener('keydown',e=>{
            if(!['ArrowLeft','ArrowRight','ArrowUp','ArrowDown','Home','+','=','-','_'].includes(e.key))return
            e.preventDefault();e.stopPropagation()
            this.stop();this.onManual()
            if(e.key==='Home'){this.home();return}
            if('+=-_'.includes(e.key)){this.changeZoom('+-'.indexOf(e.key)===1||e.key==='_'?.82:1.22);return}
            this.yaw+=({'ArrowLeft':.13,'ArrowRight':-.13})[e.key]||0
            this.pitch=clamp(this.pitch+({'ArrowDown':-.11,'ArrowUp':.11}[e.key]||0),-Math.PI/2+.0001,Math.PI/2-.0001)
            this.update()
        })
    }
    get vector(){
        const {yaw,pitch}=this
        return [Math.cos(pitch)*Math.sin(yaw),Math.sin(pitch),Math.cos(pitch)*Math.cos(yaw)]
    }
    changeZoom(f,cx=0,cy=0){
        this.stop()
        const s=clamp(this.zoom*f,.21,18)/this.zoom
        this.zoom*=s
        this.panX=cx+(this.panX-cx)*s
        this.panY=cy+(this.panY-cy)*s
        this.update()
    }
    reset(yaw,pitch){
        this.stop();this.zoom=1;this.panX=0;this.panY=0;this.yaw=yaw;this.pitch=pitch
        this.update()
    }
    stop(){this.tween=null}
    goto(setting){
        const t=performance.now(),span=matchMedia('(prefers-reduced-motion: reduce)').matches?0:440
        const tweens=Object.keys(setting).map(key=>{
            let a=this[key],b=setting[key]
            if(key==='yaw'){
                while(a-b>Math.PI)a-=Math.PI*2
                while(a-b<-Math.PI)a+=Math.PI*2
            }
            return [key,a,b]
        })
        this.tween=()=>{
            const q=span?clamp((performance.now()-t)/span,0,1):1
            for(const [k,a,b] of tweens)this[k]=a+(b-a)*(q*q*(3-2*q))
            if(q===1)this.stop()
        }
        this.update()
    }
}
