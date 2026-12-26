// Software raster stage for Three.js. Draw the reduced film assets into a
// reusable depth buffer so file://, CPU-only browsers and iOS use one path.
import {Matrix4,Vector3} from 'three'
import {geometry,team,teams} from './scene.js'
import {LightPass} from './lighting.js'
import {paintFlights} from './flights.js'

const shades=[.75,.9,.97,1.16,1.06,.56,.5,1,.95,1,.68,.56,.61,.48,1.1,.9,.47,.46]
const lamp=[0xc3f5ff,0x8bd6ff,0xff9557,0xff7869,0xffc461,0xffe6c5,0xf89059,0xaff1ff,0x66a8c0,0xffeece]
const tables=[...teams,'#5a7081'].map((code,ix)=>{
    const rgb=Number.parseInt(code.slice(1),16)
    const colors=new Uint32Array(32*128)
    for(let k=0;k<32;k++)for(let i=0;i<128;i++){
        const m=(.39+i/128*.87)*(shades[k]||1)
        let tone=rgb
        if(k>=18)tone=lamp[k-18]||0xe1f0ff
        else if(k>=7&&k<=10)tone=0xe7ae76
        else if(k===3)tone=0xeceff1
        else if(k===4)tone=0xc5d3da
        const r=tone>>16&255,g=tone>>8&255,b=tone&255
        const mix=k>=18?1:m*(ix===6?.69:1)
        colors[k*128+i]=(255<<24)|(Math.min(255,b*mix)<<16)|(Math.min(255,g*mix)<<8)|Math.min(255,r*mix)
    }
    return colors
})

export class Depth{
    constructor(){
        this.node=document.createElement('canvas')
        this.ctx=this.node.getContext('2d',{alpha:true})
        this.view=new Matrix4()
        this.light=new LightPass()
        this.spin=new Matrix4()
        this.part=new Matrix4()
        this.offset=new Vector3()
        this.vbo=new Float64Array(0)
        this.tmp=new Float64Array(20)
    }
    begin(view){
        const w=Math.ceil(view.w*view.dpr),h=Math.ceil(view.h*view.dpr)
        if(this.node.width!==w||this.node.height!==h||!this.frame){
            this.node.width=w
            this.node.height=h
            this.frame=this.ctx.createImageData(w,h)
            this.word=new Uint32Array(this.frame.data.buffer)
            this.z=new Float32Array(w*h)
        }
        this.word.fill(0)
        this.z.fill(-1e8)
        this.w=w
        this.h=h
        this.pp=view
        this.scale=view.scale*view.dpr
        this.perspective=view.lens
        this.lit=view.lens&&view.options?.lit
        if(this.lit)this.light.setup(view.take)
    }
    render(view,actors,fields=[]) {
        this.begin(view)
        // The intake is drawn with its placement diagram before the ships.
        // Seed a spherical depth surface so foreground hulls still cross it.
        if(view.lens)for(const [a,p] of fields){
            if(a.h!==100||p.z<=view.camera.near)continue
            const d=view.dpr,x=p.x*d,y=p.y*d,r0=a.node.scale.x
            const radius=p.s*r0*d,rr=radius*radius
            const x0=Math.max(0,Math.floor(x-radius)),x1=Math.min(this.w,Math.ceil(x+radius))
            const y0=Math.max(0,Math.floor(y-radius)),y1=Math.min(this.h,Math.ceil(y+radius))
            for(let j=y0;j<y1;j++)for(let i=x0;i<x1;i++){
                const inside=1-((i+.5-x)**2+(j+.5-y)**2)/rr
                if(inside<=0)continue
                this.z[j*this.w+i]=1/Math.max(view.camera.near,p.z-r0*Math.sqrt(inside))
            }
        }
        let count=0
        for(const [a,p,size] of actors){
            if(!a.node.visible||a.h>=100)continue
            const radius=a.span*a.node.scale.x*.88
            if(view.lens&&p.z+radius<view.camera.near)continue
            const lod=a.place?2:size>(a.h===10?64:119)?0:size>31?1:2
            const g=a.node.geometry=geometry(view.take.archive,a.h,a.split,lod)
            this.view.multiplyMatrices(view.camera.matrixWorldInverse,a.node.matrixWorld)
            this.mesh(g,tables[a.place?6:team(a.h)],a)
            count++
        }
        paintFlights(view)
        this.ctx.putImageData(this.frame,0,0)
        view.ctx.drawImage(this.node,0,0,view.w,view.h)
        view.count=count
    }
    mesh(g,palette,actor){
        const p=g.attributes.position.array,tri=g.index.array,colour=g.userData.material
        const {lit,light,part,spin,offset}=this
        if(lit)light.use(actor,this.view.elements)
        const n=p.length/3
        if(this.vbo.length<n*6)this.vbo=new Float64Array(Math.ceil(n*1.2)*6)
        const v=this.vbo
        const cx=this.w/2,cy=this.h/2,scale=this.scale,persp=this.perspective,near=this.pp.camera.near
        let start=0
        for(const joint of g.userData.parts){
            let e=this.view.elements
            if(joint.drive){
                let angle=joint.speed*actor.clock
                if(joint.drive===3)angle=.85*Math.sin(angle+.6*joint.pivot.x)
                spin.makeRotationAxis(joint.axis,angle)
                offset.copy(joint.pivot).applyMatrix4(spin).negate().add(joint.pivot)
                spin.setPosition(offset)
                e=part.multiplyMatrices(this.view,spin).elements
            }
            const end=joint.end*3
            for(let j=start*2,i=start;i<end;i+=3,j+=6){
                const x=p[i],y=p[i+1],z=p[i+2]
                const a=e[0]*x+e[4]*y+e[8]*z+e[12]
                const b=e[1]*x+e[5]*y+e[9]*z+e[13]
                const c=-(e[2]*x+e[6]*y+e[10]*z+e[14])
                const mag=persp?scale/c:scale
                v[j]=a; v[j+1]=b; v[j+2]=c
                v[j+3]=cx+mag*a; v[j+4]=cy-mag*b
                v[j+5]=persp?1/c:-c
            }
            start=end
        }
        for(let k=0,i=0;i<tri.length;i+=3,k++){
            const a=tri[i]*6,b=tri[i+1]*6,c=tri[i+2]*6
            if(v[a+2]<near&&v[b+2]<near&&v[c+2]<near)continue
            const clip=persp&&(v[a+2]<near||v[b+2]<near||v[c+2]<near)
            if(!clip){
                if(Math.min(v[a+3],v[b+3],v[c+3])>this.w||Math.max(v[a+3],v[b+3],v[c+3])<0||
                    Math.min(v[a+4],v[b+4],v[c+4])>this.h||Math.max(v[a+4],v[b+4],v[c+4])<0)continue
                // A subpixel facet can miss every sample centre. Reject it
                // before evaluating the light sources on that surface.
                if(lit&&(Math.ceil(Math.min(v[a+3],v[b+3],v[c+3])-.5)>Math.floor(Math.max(v[a+3],v[b+3],v[c+3])-.5)||
                    Math.ceil(Math.min(v[a+4],v[b+4],v[c+4])-.5)>Math.floor(Math.max(v[a+4],v[b+4],v[c+4])-.5)))continue
            }
            const x1=v[b]-v[a],y1=v[b+1]-v[a+1],z1=v[b+2]-v[a+2]
            const x2=v[c]-v[a],y2=v[c+1]-v[a+1],z2=v[c+2]-v[a+2]
            const nx=y1*z2-z1*y2,ny=z1*x2-x1*z2,nz=x1*y2-y1*x2
            const norm=Math.sqrt(nx*nx+ny*ny+nz*nz)
            if(norm<1e-20)continue
            const flip=(persp?nx*v[a]+ny*v[a+1]+nz*v[a+2]:nz)>0?-1:1
            let pixel
            if(lit){
                const f=flip/norm
                pixel=light.shade(colour[k],g.userData.tint[k]/128,nx*f,ny*f,nz*f,
                    (v[a]+v[b]+v[c])/3,(v[a+1]+v[b+1]+v[c+1])/3,(v[a+2]+v[b+2]+v[c+2])/3,
                    (p[a/2]+p[b/2]+p[c/2])/3,(p[a/2+1]+p[b/2+1]+p[c/2+1])/3,(p[a/2+2]+p[b/2+2]+p[c/2+2])/3)
            }else{
                const value=(-.52*nx+.76*ny-.39*nz)*flip/norm
                const index=Math.max(0,Math.min(127,Math.floor(12+value*110)))
                pixel=palette[(colour[k]<<7)+index]
            }
            if(clip){
                this.clip(a,b,c,near,pixel)
            }else{
                this.triangle(v[a+3],v[a+4],v[a+5],v[b+3],v[b+4],v[b+5],v[c+3],v[c+4],v[c+5],pixel)
            }
        }
    }
    clip(a,b,c,near,pixel){
        // Clip in camera space before the divide. The P1 and 01 cameras
        // actually move inside the reserve rack.
        const v=this.vbo,out=this.tmp
        let j=0,prev=c
        for(const i of [a,b,c]){
            const front=v[i+2]>=near
            if(front!==(v[prev+2]>=near)){
                const t=(near-v[prev+2])/(v[i+2]-v[prev+2])
                out[j++]=this.w/2+this.scale*(v[prev]+t*(v[i]-v[prev]))/near
                out[j++]=this.h/2-this.scale*(v[prev+1]+t*(v[i+1]-v[prev+1]))/near
                out[j++]=1/near
            }
            if(front){out[j++]=v[i+3];out[j++]=v[i+4];out[j++]=v[i+5]}
            prev=i
        }
        for(let i=6;i<j;i+=3)this.triangle(out[0],out[1],out[2],out[i-3],out[i-2],out[i-1],out[i],out[i+1],out[i+2],pixel)
    }
    triangle(x0,y0,z0,x1,y1,z1,x2,y2,z2,rgb){
        const w=this.w,h=this.h
        const xMin=Math.max(0,Math.ceil(Math.min(x0,x1,x2)-.5))
        const xMax=Math.min(w-1,Math.floor(Math.max(x0,x1,x2)-.5))
        if(xMin>xMax)return
        const yMin=Math.max(0,Math.ceil(Math.min(y0,y1,y2)-.5))
        const yMax=Math.min(h-1,Math.floor(Math.max(y0,y1,y2)-.5))
        if(yMin>yMax)return
        const dx1=x1-x0,dx2=x2-x0,dy1=y1-y0,dy2=y2-y0
        const area=dx1*dy2-dx2*dy1
        if(Math.abs(area)<1e-7)return
        const inv=1/area
        const uY=-dx2*inv,uX=dy2*inv,vY=dx1*inv,vX=-dy1*inv
        const dx=xMin+.5-x0,dy=yMin+.5-y0
        let u0=dx*uX+dy*uY,v0=dx*vX+dy*vY
        const depth=this.z,word=this.word
        for(let y=yMin;y<=yMax;y++,u0+=uY,v0+=vY){
            let u=u0,v=v0,t=y*w+xMin
            for(let x=xMin;x<=xMax;x++,t++,u+=uX,v+=vX){
                if(u>=0&&v>=0&&u+v<=1){
                    const d=z0+(z1-z0)*u+(z2-z0)*v
                    if(d>depth[t]){depth[t]=d;word[t]=rgb}
                }
            }
        }
    }
}

