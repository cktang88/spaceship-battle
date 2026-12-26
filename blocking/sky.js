// A low-resolution angular background gives the orbital plane and the
// shoulder of Edda a fixed place in the lens. No depth-tested objects are
// placed in this buffer. The orbital origin is effectively at infinity.
import {Vector3 as V, Matrix4} from 'three'
import {bytes,aspect} from './scene.js'
import {ramp,rgb} from './lighting.js'

const pole=new V(.182,.976,-.12).normalize()
const tilt=new Matrix4().makeRotationZ(.2).multiply(new Matrix4().makeRotationX(.16))
const stars=(()=>{
    let seed=5676
    const random=()=>((seed=Math.imul(1664525,seed)+1013904223|0)>>>0)/4294967296
    return Array.from({length:3600},()=>{
        const y=2*random()-1,r=Math.sqrt(1-y*y),w=2*Math.PI*random()
        return {v:new V(r*Math.cos(w),y,r*Math.sin(w)),size:.54+random()**3*.9,alpha:.2+random()*.66}
    })
})()
function distant(view){
    const {ctx,take,w,h,scale}=view
    ctx.fillStyle='#050a10'
    ctx.fillRect(0,0,w,h)
    ctx.fillStyle='#d3e0ee'
    const lo=1/Math.sqrt(1+take.tan*take.tan*(1+1/aspect**2))
    for(const s of stars){
        const z=s.v.dot(take.forward)
        if(z<lo)continue
        const x=w*.5+s.v.dot(take.side)*scale/z,y=h*.5-s.v.dot(take.up)*scale/z
        if(x<0||x>w||y<0||y>h)continue
        const size=s.size*(view.small?.7:1)
        ctx.globalAlpha=s.alpha*.79
        ctx.fillRect(x,y,size,size)
    }
    ctx.globalAlpha=1
    const z=take.forward.dot(take.sun)
    if(z>0){
        const x=w*.5+take.sun.dot(take.side)*scale/z,y=h*.5-take.sun.dot(take.up)*scale/z
        const r=scale*.00339/z
        if(x+60*r<0||x-60*r>w||y+60*r<0||y-60*r>h)return
        const glow=ctx.createRadialGradient(x,y,0,x,y,60*r)
        const tint=take.clip.id===46?'#b0d5ff':'#ffe2b8'
        glow.addColorStop(0,'#ffffff')
        glow.addColorStop(.015,'#fffbf4')
        glow.addColorStop(.021,tint+'b2')
        glow.addColorStop(.07,tint+'27')
        glow.addColorStop(.25,tint+'09')
        glow.addColorStop(1,tint+'00')
        ctx.fillStyle=glow
        ctx.fillRect(0,0,w,h)
    }
}
let cloud,rings
function density(r,blur){
    if(r<=1||r>=2.83)return 0
    const f=4096/1.83
    const l=Math.min(9,Math.max(0,31-Math.clz32(blur*f)))
    const a=rings[l],pos=(r-1)*f/(1<<l)
    const j=Math.min(a.length-2,pos|0)
    return a[j]+(a[j+1]-a[j])*(pos-j)
}
function load(data){
    cloud=bytes(data.cloud)
    rings=[Float32Array.from(bytes(data.rings),v=>2*v/255)]
    for(let i=1;i<=9;i++){
        const next=new Float32Array(4096>>i),last=rings[i-1]
        for(let j=0;j<next.length;j++)next[j]=.5*(last[2*j]+last[2*j+1])
        rings.push(next)
    }
}

export class SkyBackdrop{
    paint(view,playing){
        const {take,ctx,w,h,small}=view
        distant(view)
        if(!take.archive.lighting.cloud||take.clip.id===46)return
        const {planet,sun,solar,forward,side,up,tan}=take
        const pn=planet.dot(pole),sn=sun.dot(pole),pc=planet.lengthSq(),e=take.exposure
        const frac=sn*pn<=0?1:.48
        // If the optical cone is entirely above the ring plane and misses
        // the atmospheric limb there is no horizon pass on this frame.
        const cone=Math.atan(tan*Math.sqrt(1+1/aspect**2))
        if(planet.dot(forward)<Math.cos(cone+Math.asin(1.09/Math.sqrt(pc)))*Math.sqrt(pc)&&
           Math.sign(pn)*forward.dot(pole)<-Math.sin(cone))return
        if(!cloud)load(take.archive.lighting)
        if(!this.node){
            this.node=document.createElement('canvas')
            this.ctx=this.node.getContext('2d',{alpha:true})
        }
        const W=Math.round(Math.min(small?(playing?282:482):(playing?528:1080),w*view.dpr))
        const H=Math.round(W/aspect)
        if(this.node.width!==W||this.node.height!==H||!this.image){
            this.node.width=W;this.node.height=H
            this.image=this.ctx.createImageData(W,H)
            this.word=new Uint32Array(this.image.data.buffer)
        }
        const word=this.word
        word.fill(0)
        const m=new Matrix4().makeRotationY(Math.PI+.31+take.stationTime*.000142).multiply(tilt).elements
        const da=2*tan/W,sx=da*side.x,sy=da*side.y,sz=da*side.z
        for(let j=0;j<H;j++){
            const row=da*((H-1)*.5-j),left=da*((1-W)*.5)
            let u=forward.x+left*side.x+row*up.x
            let v=forward.y+left*side.y+row*up.y
            let w0=forward.z+left*side.z+row*up.z
            for(let i=0,k=j*W;i<W;i++,k++,u+=sx,v+=sy,w0+=sz){
                const inv=1/Math.sqrt(u*u+v*v+w0*w0)
                const x=u*inv,y=v*inv,z=w0*inv
                const pv=planet.x*x+planet.y*y+planet.z*z
                const b2=pv>0?pc-pv*pv:8
                const ang=pole.x*x+pole.y*y+pole.z*z
                const t=Math.abs(ang)>.00001?pn/ang:-1
                if(b2>1.17&&(t<=0||t>5.3))continue
                let red=.00025,green=.001,blue=.0024,hit=1e5,show=false
                const ds=sun.x*x+sun.y*y+sun.z*z
                if(b2<=1){
                    const alt=Math.sqrt(1-b2)
                    hit=pv-alt
                    const a=x*hit-planet.x,b=y*hit-planet.y,c=z*hit-planet.z
                    const ld=a*sun.x+b*sun.y+c*sun.z,day=ramp(-.095,.17,ld)
                    const a0=m[0]*a+m[4]*b+m[8]*c,a1=m[1]*a+m[5]*b+m[9]*c,a2=m[2]*a+m[6]*b+m[10]*c
                    const fu=(.5+Math.atan2(a0,-a2)/(2*Math.PI))*512-.5
                    const fv=Math.max(0,Math.min(254.999,(.5-Math.asin(Math.max(-1,Math.min(1,a1)))/Math.PI)*256-.5))
                    const col=Math.floor(fu),row=fv|0,du=fu-col,dv=fv-row
                    const j0=(row*512+(col&511))*3,j1=(row*512+(col+1&511))*3
                    const w00=(1-du)*(1-dv)/255,w01=du*(1-dv)/255,w10=(1-du)*dv/255,w11=du*dv/255
                    const cr=cloud[j0]*w00+cloud[j1]*w01+cloud[j0+1536]*w10+cloud[j1+1536]*w11
                    const cg=cloud[j0+1]*w00+cloud[j1+1]*w01+cloud[j0+1537]*w10+cloud[j1+1537]*w11
                    const cb=cloud[j0+2]*w00+cloud[j1+2]*w01+cloud[j0+1538]*w10+cloud[j1+1538]*w11
                    let mask=1
                    const ring=-(a*pole.x+b*pole.y+c*pole.z)/sn
                    if(ring>0)mask=Math.exp(-density(Math.sqrt(1+ring*(ring+2*ld)),.0036+da*3)/Math.max(.1,Math.abs(sn)))
                    const haze=Math.exp(-alt*6.3)*(.09+day*.91)*(.28+.72*mask)
                    const scatter=Math.max(ld+.06,0)**.79
                    const beam=scatter*mask*day*.69
                    const rim=Math.exp(-alt*17)*(.029+1.5*day),fog=day*scatter*.31
                    const floor=.43+.095*Math.max(-b,0)
                    red+=cr*(.004*floor+solar.x*beam)+.027*haze+.19*rim+.015*fog
                    green+=cg*(.008*floor+solar.y*beam)+.066*haze+.39*rim+.029*fog
                    blue+=cb*(.014*floor+solar.z*beam)+.127*haze+.65*rim+.045*fog
                    show=true
                }else if(b2<1.17){
                    const alt=Math.sqrt(b2)-1,ld=(ds*pv-planet.dot(sun))/(1+alt)
                    const day=.015+ramp(-.155,.28,ld),a=day*Math.exp(-alt*212),b=day*Math.exp(-alt*104),c=day*Math.exp(-alt*43)
                    red+=.109*a+.046*b+.006*c
                    green+=.257*a+.091*b+.014*c
                    blue+=.561*a+.178*b+.028*c
                    show=true
                }
                if(t>0&&t<hit){
                    const r2=pc+t*(t-2*pv)
                    if(r2>1&&r2<8.01){
                        const r=Math.sqrt(r2),mu=Math.abs(ang),tau=density(r,da*.55*t/(.15+mu))
                        if(tau>0){
                            const align=t*ds-planet.dot(sun)
                            const shade=align<0?ramp(.972,1.021,Math.sqrt(Math.max(0,r2-align*align))):1
                            const alpha=1-Math.exp(-tau/mu),glow=1/(1.052-ds)
                            const power=frac*(.32+.079*glow+.008*glow*glow)*(.062+.938*shade)*.92
                            const ice=ramp(1.91,2.56,r)
                            red+=alpha*(solar.x*power*(.325-.075*ice)-red)
                            green+=alpha*(solar.y*power*(.298-.007*ice)-green)
                            blue+=alpha*(solar.z*power*(.275+.048*ice)-blue)
                            show=true
                        }
                    }
                }
                if(show)word[k]=rgb(e*red,e*green,e*blue)
            }
        }
        this.ctx.putImageData(this.image,0,0)
        ctx.drawImage(this.node,0,0,w,h)
    }
}
