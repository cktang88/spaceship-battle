// Canvas fallback for readers with WebGL2 disabled. It still projects and
// depth-tests the original 3D meshes, using a smaller shading model.
import { Matrix4 } from 'three'
export class Software {
    constructor(canvas){
        this.canvas=canvas
        this.ctx=canvas.getContext('2d',{alpha:true,willReadFrequently:false})
        if(!this.ctx)throw new Error('No canvas context')
    }
    size(w,h,ratio){
        const r=Math.min(2,Math.max(1.5,ratio),Math.sqrt(1800000/(w*h)))
        w=Math.round(w*r);h=Math.round(h*r)
        if(this.canvas.width===w&&this.canvas.height===h&&this.image)return
        this.canvas.width=w;this.canvas.height=h
        this.image=this.ctx.createImageData(w,h)
        this.z=new Float32Array(w*h)
        this.vert=new Float32Array(1);this.normal=new Float32Array(1)
    }
    render(scene,overlay,cam,below=0){
        const w=this.canvas.width,h=this.canvas.height
        const buffer=this.image.data,depth=this.z
        const units=w/(cam.right-cam.left)
        buffer.fill(0)
        const mat=new Matrix4()
        const cm=cam.matrixWorldInverse.elements
        // Project the same Rán key and two inspection lights into screen axes.
        const light=(a,b,c)=>{
            const inv=1/Math.hypot(a,b,c)
            return [(cm[0]*a+cm[4]*b+cm[8]*c)*inv,-(cm[1]*a+cm[5]*b+cm[9]*c)*inv,(cm[2]*a+cm[6]*b+cm[10]*c)*inv]
        }
        const [sx,sy,sz]=light(-.38,.90,-.18),[fx,fy,fz]=light(.24,.114-1.105*below,.96),[rx,ry,rz]=light(.83,.202,-.512)
        const [hx,hy,hz]=[sx,sy,sz+1].map(a=>a/Math.max(.00001,Math.sqrt(2+2*sz)))
        for(const root of [scene,overlay]){
            depth.fill(-Infinity)
            root.updateMatrixWorld()
            root.traverseVisible(item=>{
                if(!item.isMesh)return
                const material=item.material, g=item.geometry
                mat.multiplyMatrices(cam.matrixWorldInverse,item.matrixWorld)
                const m=mat.elements
                const a=g.attributes.position.array
                const colors=g.attributes.color
                if(this.vert.length<a.length)this.vert=new Float32Array(a.length)
                const p=this.vert, normal=!material.flatShading&&g.attributes.normal?.array
                if(normal&&this.normal.length<a.length)this.normal=new Float32Array(a.length)
                const sn=this.normal
                const dx=(.5-(cam.right+cam.left)*.5/(cam.right-cam.left))*w
                const dy=(.5+(cam.bottom+cam.top)*.5/(cam.top-cam.bottom))*h
                for(let i=0;i<a.length;i+=3){
                    const x=a[i],y=a[i+1],z=a[i+2]
                    p[i]=dx+units*(m[0]*x+m[4]*y+m[8]*z+m[12])
                    p[i+1]=dy-units*(m[1]*x+m[5]*y+m[9]*z+m[13])
                    p[i+2]=units*(m[2]*x+m[6]*y+m[10]*z+m[14])
                    if(normal){
                        const u=normal[i],v=normal[i+1],w=normal[i+2]
                        sn[i]=m[0]*u+m[4]*v+m[8]*w
                        sn[i+1]=-m[1]*u-m[5]*v-m[9]*w
                        sn[i+2]=m[2]*u+m[6]*v+m[10]*w
                    }
                }
                const matColor=material.color,emit=material.emissive,level=material.emissiveIntensity||0
                const br=matColor.r,bg=matColor.g,bb=matColor.b
                const er=emit?emit.r*level:0,eg=emit?emit.g*level:0,eb=emit?emit.b*level:0
                const index=g.index?.array,n=index?index.length:a.length/3
                // The two Rán escort classes share one centerline alignment
                // return. Its UV is fitted to the same transverse plane as
                // the embedded GLB map. Avoid lighting the outer throats.
                const align=material.userData.alignment&&g.attributes.uv?.array
                const [_,ry,rz]=align?material.userData.aperture:[0,0,0]
                const footprint=align?Math.max(.019,1/(units*ry)):0
                let alignment=1
                const fade=(a,b,value)=>{
                    const u=Math.max(0,Math.min(1,(a-value)/(a-b)))
                    return u*u*(3-2*u)
                }
                const diffuse=1-.38*material.metalness
                const exponent=12+146*(1-material.roughness)**3
                const hot=.054+.571*material.metalness
                const gain=scene===root?1:1.61
                let R,G,B,ra,ga,ba
                const lightPixel=(x,y,z)=>{
                    const day=Math.max(0,x*sx+y*sy+z*sz)
                    const fill=Math.max(0,x*fx+y*fy+z*fz)*(1+1.67*below),rim=Math.max(0,x*rx+y*ry+z*rz)
                    const glossy=day*hot*Math.pow(Math.max(0,x*hx+y*hy+z*hz),exponent)
                    const cold=(1-z)*(1-z)*(.009+.019*rim)
                    const r=ra*(.076+.157*fill+.201*rim+day*1.29)+glossy+er*alignment+.71*cold
                    const g=ga*(.094+.216*fill+.264*rim+day*1.124)+glossy*.91+eg*alignment+.81*cold
                    const b=ba*(.139+.291*fill+.397*rim+day*.962)+glossy*.78+eb*alignment+cold
                    R=290*Math.sqrt(r/(1+r));G=290*Math.sqrt(g/(1+g));B=290*Math.sqrt(b/(1+b))
                }
                const idx=index
                for(let j=0;j<n;j+=3){
                    const f=(idx?idx[j]:j),i0=f*3,i1=idx?idx[j+1]*3:i0+3,i2=idx?idx[j+2]*3:i0+6
                    const x0=p[i0],y0=p[i0+1],z0=p[i0+2],x1=p[i1],y1=p[i1+1],x2=p[i2],y2=p[i2+1]
                    const xlo=Math.max(0,Math.ceil(Math.min(x0,x1,x2)-.5)),xhi=Math.min(w-1,Math.floor(Math.max(x0,x1,x2)-.5))
                    if(xlo>xhi)continue
                    const ylo=Math.max(0,Math.ceil(Math.min(y0,y1,y2)-.5)),yhi=Math.min(h-1,Math.floor(Math.max(y0,y1,y2)-.5))
                    if(ylo>yhi)continue
                    const ax=x1-x0,ay=y1-y0,az=p[i1+2]-z0,bx=x2-x0,by=y2-y0,bz=p[i2+2]-z0
                    const nx=ay*bz-az*by,ny=az*bx-ax*bz,nz=ax*by-ay*bx
                    if(Math.abs(nz)<1e-4)continue
                    const facing=nz<0?1:-1
                    ra=br*diffuse*gain*(colors?colors.getX(f):1)
                    ga=bg*diffuse*gain*(colors?colors.getY(f):1)
                    ba=bb*diffuse*gain*(colors?colors.getZ(f):1)
                    const scale=normal?0:-facing/Math.sqrt(nx*nx+ny*ny+nz*nz)
                    if(!normal&&!align)lightPixel(nx*scale,ny*scale,nz*scale)
                    const dux=by/nz,dvx=-ay/nz,duy=-bx/nz,dvy=ax/nz
                    for(let y=ylo;y<=yhi;y++){
                        let u=dux*(xlo+.5-x0)+duy*(y+.5-y0),v=dvx*(xlo+.5-x0)+dvy*(y+.5-y0)
                        for(let x=xlo;x<=xhi;x++,u+=dux,v+=dvx){
                            if(u<-.00001||v<-.00001||u+v>1.00001)continue
                            const z=z0+az*u+bz*v,i=x+y*w
                            if(z<depth[i])continue
                            depth[i]=z
                            if(align){
                                const s0=2*f,s1=2*idx[j+1],s2=2*idx[j+2],t=1-u-v
                                const sz=4*Math.abs(align[s0]*t+align[s1]*u+align[s2]*v-.5)
                                const sy=4*Math.abs(align[s0+1]*t+align[s1+1]*u+align[s2+1]*v-.5)
                                const stripe=fade(.057+footprint,Math.abs(.057-footprint),sy)*Math.min(1,.057/footprint)
                                alignment=sz*rz>62?0:stripe*fade(.555+footprint,.403-footprint,sz)
                                if(!normal)lightPixel(nx*scale,ny*scale,nz*scale)
                            }
                            if(normal){
                                const t=1-u-v
                                const vx=facing*(t*sn[i0]+u*sn[i1]+v*sn[i2])
                                const vy=facing*(t*sn[i0+1]+u*sn[i1+1]+v*sn[i2+1])
                                const vz=Math.max(.0003,facing*(t*sn[i0+2]+u*sn[i1+2]+v*sn[i2+2]))
                                const factor=1/Math.sqrt(vx*vx+vy*vy+vz*vz)
                                lightPixel(vx*factor,vy*factor,vz*factor)
                            }
                            const k=i*4
                            buffer[k]=R;buffer[k+1]=G;buffer[k+2]=B
                            buffer[k+3]=255*material.opacity
                        }
                    }
                }
            })
        }
        this.ctx.putImageData(this.image,0,0)
    }
}
