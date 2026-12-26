import * as THREE from 'three'
import { $, state, shipBy, sysBy, bays, families, length, unpack, clamp, niceScale, escape, notify, launches, meshKey } from './core.js'
import { roomMesh, roomGeometry } from './rooms.js'
import { Software } from './software.js'
import { Orbit } from './orbit.js'
import { Flight } from './flight.js'
import { finish, portLight } from './surface.js'

const V=THREE.Vector3
const cache=new Map()
const sternDrives=__STERN_DRIVES__
const globalDisplay=()=>state.page==='fleet'
const DPR=()=>Math.min(2,window.devicePixelRatio||1)
const corners=[]
for(let i=0;i<8;i++)corners.push(new V((i&1)?.5:-.5,(i&2)?.5:-.5,(i&4)?.5:-.5))

// Private subset reader for the real GLBs embedded by build.py. No network,
// fetch, worker, server, decoder CDN or dynamic imports are involved.
function body(key){
    const id=meshKey(key)
    if(cache.has(id))return cache.get(id)
    const bytes=unpack(id),data=new DataView(bytes.buffer,bytes.byteOffset,bytes.byteLength)
    const n=data.getUint32(12,true),off=28+n
    const g=JSON.parse(new TextDecoder().decode(bytes.subarray(20,20+n)))
    function attr(i){
        const a=g.accessors[i],view=g.bufferViews[a.bufferView]
        const T=({5126:Float32Array,5123:Uint16Array,5125:Uint32Array,5121:Uint8Array})[a.componentType]
        const count=({VEC2:2,VEC3:3,VEC4:4,SCALAR:1})[a.type]
        const ar=new T(bytes.buffer,bytes.byteOffset+off+(view.byteOffset||0)+(a.byteOffset||0),count*a.count)
        return new THREE.BufferAttribute(ar,count,!!a.normalized)
    }
    const materials=[]
    const group=new THREE.Group(), drives=[]
    for(const node of g.nodes.slice(1)){
        const b=new THREE.Group()
        b.position.fromArray(node.translation);b.name=node.name
        if(node.extras.drive){
            const {axis,angularRate,phase,drive}=node.extras
            drives.push({pivot:b,axis:new V(...axis).normalize(),speed:angularRate,phase,drive})
        }
        for(const prim of g.meshes[node.mesh].primitives){
            const geo=new THREE.BufferGeometry()
            geo.setAttribute('position',attr(prim.attributes.POSITION))
            geo.setAttribute('color',attr(prim.attributes.COLOR_0))
            if(prim.attributes.TEXCOORD_0!==undefined)geo.setAttribute('uv',attr(prim.attributes.TEXCOORD_0))
            geo.setIndex(attr(prim.indices))
            geo.computeBoundingSphere()
            const smooth=prim.attributes.NORMAL!==undefined
            if(smooth)geo.setAttribute('normal',attr(prim.attributes.NORMAL))
            const {classKey,referenceEnvelope_m}=g.asset.extras
            const mat=finish(g.materials[prim.material],classKey,referenceEnvelope_m,node.translation,smooth)
            materials.push(mat)
            const mesh=new THREE.Mesh(geo,mat)
            mesh.name=mat.name;mesh.castShadow=true;mesh.receiveShadow=true
            b.add(mesh)
        }
        group.add(b)
    }
    const result={key,group,materials,drives,
        vertices:shipBy[key]?.hull.map(p=>new V(...p)),
        motion(t){
            for(const j of drives){
                const phase=j.drive===3?.85*Math.sin(t*j.speed+j.phase):t*j.speed
                j.pivot.quaternion.setFromAxisAngle(j.axis,phase)
            }
        },
        ghost(flag){
            for(const mat of materials){
                mat.color.copy(mat.userData.color).multiplyScalar(flag?.38:1)
                mat.emissiveIntensity=mat.userData.emission*(flag?.03:1)
                if(mat.transparent!==flag){
                    mat.transparent=flag
                    mat.opacity=flag?.27:1
                    mat.forceSinglePass=true
                    mat.needsUpdate=true
                }
            }
        }
    }
    cache.set(id,result)
    return result
}

function lightScene(shadow){
    const scene=new THREE.Scene()
    // Rán's actual sun vector and warm channel ratios in the ship frame.
    // A cool, dim fill keeps the opposite flank legible during inspection.
    const sky=new THREE.HemisphereLight(0xd9e8ff,0x768fb5,shadow?.48:1.19)
    const key=new THREE.DirectionalLight(new THREE.Color(1,1.29/1.48,1.103/1.48),shadow?3.78:3.45)
    key.castShadow=shadow
    key.shadow.mapSize.set(1536,1536)
    key.shadow.bias=-.00041;key.shadow.radius=1.54
    const fill=new THREE.DirectionalLight(0xa5cfff,shadow?.741:1.66)
    const rim=new THREE.DirectionalLight(0xc2deff,shadow?1.237:2.51)
    scene.add(sky,key,fill,rim)
    const sun=new V(-.38,.9,-.18).normalize()
    const right=new V().crossVectors(new V(0,1,0),sun).normalize()
    const up=new V().crossVectors(sun,right)
    let radius=0
    // Preserve the full shadow depth and aim. Crop only its orthographic
    // bounds when the instrument occupies a small part of a large hull.
    // The bounds stay fixed through manual orbits, preventing shimmer.
    function shadowCrop(site,coverage=0){
        const c=key.shadow.camera
        const size=site?Math.min(radius,Math.max(site.width,coverage)*1.04):radius
        const target=new V()
        if(site&&size<radius)target.fromArray(site.aim)
        const x=target.dot(right),y=target.dot(up)
        if(c.left===x-size&&c.bottom===y-size&&c.right===x+size)return false
        c.left=x-size;c.right=x+size;c.bottom=y-size;c.top=y+size
        c.updateProjectionMatrix()
        key.shadow.bias=-.00041*size/radius
        key.shadow.normalBias=size*.00036
        key.shadow.needsUpdate=true
        return true
    }
    return {scene,key,fill,rim,shadowCrop,resize(r){
        key.position.copy(sun).multiplyScalar(r*2.1)
        fill.position.set(.24,.114,.96).multiplyScalar(r*2.4)
        rim.position.set(.83,.202,-.512).multiplyScalar(r*2.1)
        const c=key.shadow.camera
        radius=r
        c.near=.05*r;c.far=r*6
        shadowCrop(null)
    }}
}

function extent(pts,right,up,offset){
    let minX=Infinity,maxX=-Infinity,minY=Infinity,maxY=-Infinity
    const dx=offset?offset.dot(right):0,dy=offset?offset.dot(up):0
    for(const v of pts){
        const x=v.dot(right)+dx,y=v.dot(up)+dy
        minX=Math.min(x,minX);maxX=Math.max(x,maxX)
        minY=Math.min(y,minY);maxY=Math.max(y,maxY)
    }
    return {minX,maxX,minY,maxY,cx:(maxX+minX)*.5,cy:(maxY+minY)*.5,w:maxX-minX,h:maxY-minY}
}
function boundingVertices(mesh){
    mesh.updateMatrix()
    return corners.map(v=>v.clone().applyMatrix4(mesh.matrix))
}

export class ModelView{
    constructor(onPick){
        this.host=$('#model')
        this.labels=$('#labels')
        this.onPick=onPick
        this.cam=new THREE.OrthographicCamera()
        this.main=lightScene(true);this.detail=lightScene(false)
        this.root=new THREE.Group();this.interior=new THREE.Group()
        this.main.scene.add(this.root);this.detail.scene.add(this.interior)
        this.ray=new THREE.Raycaster()
        this.doors=null
        this.keys=[];this.frame=0;this.second=0;this.t0=0
        this.initialise()
        this.flight=new Flight(this,body)
        this.control=new Orbit(this.host,()=>this.wake(),(x,y)=>this.pick(x,y))
        this.control.home=()=>this.reset()
        this.focusSite=null
        this.control.onManual=()=>{
            this.holdScale()
            if(state.spin){state.spin=false;this.refreshSpin()}
            const preset=$('#view-axis')
            if(!this.focusSite&&preset&&preset.value!=='free'){preset.value='free';state.axis='free'}
        }
        this.sizeObserver=new ResizeObserver(()=>this.wake())
        this.sizeObserver.observe(this.host)
        document.addEventListener('visibilitychange',()=>{if(!document.hidden)this.wake()})
        this.host.addEventListener('pointerup',()=>this.wake())
        this.host.addEventListener('pointermove',e=>{
            if(state.page!=='fleet'||state.mode!=='cut'||state.isolate||this.control.pointers.size)return
            if(e.pointerType==='touch')return
            const rect=this.host.getBoundingClientRect()
            const id=this.findBay(e.clientX-rect.left,e.clientY-rect.top)
            this.host.title=id?`${id} · ${sysBy[id].room}`:''
            this.host.classList.toggle('active-bay',!!id)
        })
    }
    initialise(force=false){
        const canvas=document.createElement('canvas')
        canvas.setAttribute('aria-hidden','true')
        this.host.replaceChildren(canvas)
        this.canvas=canvas
        let gl=force?null:canvas.getContext('webgl2',{alpha:true,antialias:true,powerPreference:'low-power',premultipliedAlpha:true,preserveDrawingBuffer:true})
        if(gl){
            try{
                const r=new THREE.WebGLRenderer({canvas,context:gl,antialias:true,alpha:true,preserveDrawingBuffer:true})
                r.autoClear=false
                r.setClearColor(0,0)
                r.toneMapping=THREE.ACESFilmicToneMapping
                r.toneMappingExposure=1.107
                r.outputColorSpace=THREE.SRGBColorSpace
                r.shadowMap.enabled=true
                r.shadowMap.type=THREE.PCFShadowMap
                r.shadowMap.autoUpdate=false
                this.renderer=r
                canvas.addEventListener('webglcontextlost',e=>{
                    e.preventDefault()
                    this.renderer=null;this.initialise(true);this.wake()
                    state.portLight=false
                    $('#stageopts [data-do="port-light"]')?.remove()
                    notify('3D view switched to software rendering')
                },{once:true})
            }catch(err){
                console.warn('Software rendering selected',err.message)
                this.renderer=null;return this.initialise(true)
            }
        }else{
            this.renderer=null;this.soft=new Software(canvas)
        }
        this.host.dataset.renderer=this.renderer?'WebGL 2':'Canvas 2D'
        this.lastSize=''
    }
    clear(){
        const interiors=this.interior.children
        for(const o of interiors)if(o.userData.bay)o.material.dispose()
        if(this.outline){this.outline.geometry.dispose();this.outline.material.dispose();this.outline=null}
        this.root.clear();this.interior.clear()
        // A large opt-in mesh is discarded as soon as it leaves the stage.
        for(const [id,b] of cache)if(id.startsWith('fine-')&&id!==meshKey(state.ship)){
            b.group.traverse(item=>item.geometry?.dispose())
            for(const m of b.materials)m.dispose()
            cache.delete(id)
        }
        this.labels.replaceChildren();this.prev=null
        this.rooms=[];this.keys=[];this.anchor=null
        this.outline=null
    }
    load({reset=true}={}){
        if(!globalDisplay())return
        const {ship:k,mode}=state
        const item=shipBy[k]
        this.clear()
        this.flight.canvas.hidden=mode!=='launch'
        state.playing=false
        this.host.classList.remove('active-bay');this.host.title=''
        this.host.setAttribute('aria-label',`${item.name} in 3D. Drag to orbit. Arrow keys rotate while focused. Use plus and minus to zoom.`)
        this.keys=[k];if(mode==='compare')this.keys.push(state.compare)
        this.scale=Math.max(...this.keys.map(key=>Math.max(shipBy[key].length,shipBy[key].beam,shipBy[key].height)))
        this.shellMax=this.scale
        for(const key of this.keys){
            const b=body(key)
            b.group.position.set(0,0,0);b.group.visible=true
            b.ghost(mode==='cut')
            this.root.add(b.group);b.motion(this.second)
        }
        if(mode==='cut'){
            this.rooms=bays.filter(b=>b.hull===k).map(b=>{
                const part=roomMesh(b)
                part.userData.bay=b
                this.interior.add(part)
                return part
            })
            this.outline=new THREE.LineSegments(new THREE.EdgesGeometry(new THREE.BoxGeometry(1,1,1)),new THREE.LineBasicMaterial({color:0xffdb98,opacity:.99,transparent:true,depthTest:false}))
            this.outline.renderOrder=7
            this.interior.add(this.outline)
            if(k==='sound'){
                this.anchor=new THREE.Group()
                for(let i=0;i<16;i++){
                    const part=body('rackpod').group.clone()
                    part.position.fromArray(launches.pod[i].p)
                    part.userData.id='25'
                    this.anchor.add(part)
                }
                this.interior.add(this.anchor)
            }
            this.select()
        }
        if(mode==='launch')this.flight.prepare()
        this.main.resize(this.scale*(mode==='compare'?1.63:.781))
        this.detail.resize(this.scale*1.34)
        this.dirty=true
        if(reset)this.defaultPose()
        this.wake()
    }
    select(){
        if(state.mode!=='cut')return
        const isolate=!!state.isolate,e=state.expanded
        body(state.ship).group.visible=!isolate
        const wire=this.outline
        this.extentRoom=[]
        this.scale=this.shellMax
        for(const m of this.rooms){
            const b=m.userData.bay,active=b.id===state.bay
            m.visible=active||!isolate
            m.geometry=roomGeometry(b.id,b.hull,isolate&&active)
            if(!m.visible)continue
            if(isolate){
                m.position.set(0,0,0)
                m.rotation.x=0
                this.scale=Math.max(...m.scale.toArray())
            }else{
                let dy=1+e*2.51,dz=1+e*1.16,dx=1+e*.394
                if(state.ship==='gate')dy=dz=1+e*.139
                else if(['judge','thorn','writ','razor'].includes(state.ship)){
                    dx=1+e*1.49;dy=1+e*.38;dz=1+e*1.23
                }
                m.position.set(b.x_m*dx,b.y_m*dy,b.z_m*dz);m.rotation.x=b.roll*Math.PI/180
            }
            m.material.color.setScalar(active?(isolate?.79:1.15):.546)
            m.material.emissive.set(active?families[b.family]:0)
            m.material.emissiveIntensity=active?(isolate?.031:.094):0
            if(active){
                this.active=m
                wire.position.copy(m.position);wire.quaternion.copy(m.quaternion)
                wire.scale.copy(m.scale).multiplyScalar(1.048);wire.visible=!isolate
            }
            this.extentRoom.push(...boundingVertices(m))
        }
        if(this.anchor)this.anchor.visible=!isolate
        this.wake()
    }
    defaults(){
        let yaw=-.69,pitch=.389
        const k=state.mode==='compare'&&state.compare==='gate'?'gate':state.ship
        if(k==='gate'){yaw=-1.044;pitch=.136}
        if(k==='dock'){yaw=.749;pitch=.471}
        if(['judge','writ','thorn','razor'].includes(k)){yaw=.721;pitch=.197}
        if(k==='needle'){yaw=-.611;pitch=.578}
        if(k==='tender'){yaw=.663;pitch=.442}
        if(k==='pod'){yaw=.622;pitch=.316}
        if(k==='picket'){yaw=.894;pitch=.453}
        if(state.mode==='cut'&&state.isolate){yaw=.716;pitch=.419}
        if(state.mode==='cut'&&!state.isolate&&k!=='gate'){yaw=.498;pitch=.512}
        if(state.mode==='launch'){
            if(k==='judge'){yaw=.623;pitch=.286}
            else if(this.flight.pods){yaw=.613;pitch=-.396}
            else {yaw=.464;pitch=.693}
        }
        if(state.mode==='compare'&&k!=='gate'){yaw=0;pitch=.019}
        return {yaw,pitch,zoom:1,panX:0,panY:0}
    }
    refreshSpin(){
        const b=$('#modelTools [data-do="spin"]')
        if(b){
            b.setAttribute('aria-pressed',String(state.spin))
            b.setAttribute('aria-label',state.spin?'Pause rotation':'Rotate continuously')
            b.title=b.getAttribute('aria-label')
        }
    }
    holdScale(){if(!this.fixedScale)this.fixedScale=this.currentBase}
    axis(axis='free'){
        this.fixedScale=0
        state.axis=axis;state.spin=false;this.refreshSpin()
        const el=$('#view-axis')
        if(el)el.value=axis
        const labels=$('#modelTools [data-do="tags"]')
        if(labels)labels.disabled=false
        const settings=this.defaults()
        if(axis==='side'){settings.yaw=0;settings.pitch=0}
        if(axis==='top'){settings.yaw=0;settings.pitch=Math.PI/2-.00001}
        if(axis==='fore'){settings.yaw=Math.PI/2;settings.pitch=0}
        if(axis==='aft'){settings.yaw=-Math.PI/2;settings.pitch=0}
        if(axis==='keel'){settings.yaw=0;settings.pitch=-Math.PI/2+.00001}
        this.focusSite=null
        if(axis.startsWith('study-')&&state.mode==='hull'){
            const site=shipBy[state.ship].studies[Number(axis.slice(6))]
            if(site){
                const eye=new V(...site.eye).normalize()
                this.focusSite=site
                if(labels)labels.disabled=true
                this.control.reset(Math.atan2(eye.x,eye.z),Math.asin(eye.y))
                return
            }
        }
        this.control.goto(settings)
    }
    defaultPose(){
        this.focusSite=null
        this.fixedScale=0
        state.axis='free'
        const f=this.defaults()
        this.control.reset(f.yaw,f.pitch)
        const el=$('#view-axis');if(el)el.value='free'
    }
    reset(){this.axis('free')}
    findBay(x,y){
        if(!this.rooms.length||state.isolate)return
        const rect=this.host.getBoundingClientRect()
        this.ray.setFromCamera(new THREE.Vector2(2*x/rect.width-1,1-2*y/rect.height),this.cam)
        const hits=this.ray.intersectObjects(this.rooms,false)
        if(hits.length)return hits[0].object.userData.id
        if(this.anchor&&this.ray.intersectObject(this.anchor,true).length)return '25'
    }
    pick(x,y){
        if(state.mode==='launch')this.flight.pick(x,y)
        if(state.mode==='cut'&&!state.isolate){
            const id=this.findBay(x,y)
            if(id)this.onPick(id)
        }
    }
    wake(){
        if(!this.frame&&globalDisplay()&&!document.hidden)this.frame=requestAnimationFrame(t=>this.draw(t))
    }
    camLayout(w,h){
        const cam=this.cam
        const orbitDir=new V(...this.control.vector),right=new V().crossVectors(new V(0,1,0),orbitDir).normalize()
        const up=new V().crossVectors(orbitDir,right).normalize()
        const a=body(state.ship),size=state.isolate?this.extentRoom:a.vertices
        let box=extent(size,right,up)
        if(state.mode==='compare'){
            const b=body(state.compare)
            const aux=extent(b.vertices,right,up)
            const gap=this.scale*.12
            a.group.position.copy(up).multiplyScalar(gap/2-box.minY).addScaledVector(right,-box.cx)
            b.group.position.copy(up).multiplyScalar(-gap/2-aux.maxY).addScaledVector(right,-aux.cx)
            box={cx:0,cy:(box.h-aux.h)*.5,w:Math.max(box.w,aux.w),h:box.h+aux.h+gap}
        }else if(state.mode==='launch'){
            box=extent(a.vertices.concat(this.flight.bounds),right,up)
        }else if(state.mode==='cut'&&!state.isolate){
            box=extent(a.vertices.concat(this.extentRoom),right,up)
        }
        const maxX=w*(w<620?.916:.871),maxY=h*(w<620?.825:.873)
        if(this.focusSite&&state.mode==='hull'){
            const target=new V(...this.focusSite.aim)
            box.cx=right.dot(target);box.cy=up.dot(target)
            this.currentBase=Math.min(w,2.2*h)/this.focusSite.width
        }else this.currentBase=this.fixedScale||Math.min(maxX/box.w,maxY/box.h)
        const unit=this.control.zoom*this.currentBase
        this.pxPerMetre=unit
        const cx=box.cx-this.control.panX/unit,cy=box.cy+this.control.panY/unit
        const cen=right.clone().multiplyScalar(cx).addScaledVector(up,cy)
        cam.position.copy(cen).addScaledVector(orbitDir,3.66*this.scale)
        cam.lookAt(cen)
        cam.left=-.5*w/unit;cam.right=-cam.left;cam.bottom=-.5*h/unit;cam.top=-cam.bottom
        cam.near=.072*this.scale;cam.far=8.6*this.scale
        cam.updateProjectionMatrix();cam.updateMatrixWorld()
    }
    draw(t){
        this.frame=0
        if(!globalDisplay()||document.hidden||!this.keys.length)return
        const w=this.host.clientWidth,h=this.host.clientHeight
        if(w<=1||h<=1)return
        const actor=this.renderer,r=DPR()
        const s=`${w}/${h}/${r}`
        if(s!==this.lastSize){
            this.fixedScale=0
            if(actor){
                actor.setPixelRatio(r);actor.setSize(w,h,false)
            }else this.soft.size(w,h,r)
            this.lastSize=s
        }
        const step=Math.min(.075,Math.max(0,(t-this.t0)*.001))
        this.t0=t
        const c=this.control
        if(c.tween)c.tween()
        if(state.spin)c.yaw+=step*.249
        if(state.motion){
            this.second+=step*2
            for(const k of this.keys)body(k).motion(this.second)
            this.dirty=true
        }
        if(state.mode==='launch')this.flight.tick(step)
        this.camLayout(w,h)
        // Let the inspection fill reach the equipment below the keel.
        // The sun, shadow camera and other lights stay in the ship frame.
        const below=Math.max(0,-Math.sin(c.pitch))**2
        if(actor){
            portLight.value=state.mode==='hull'&&state.portLight
            this.main.fill.position.set(.24,.114-1.105*below,.96).multiplyScalar(this.shellMax*2.4)
            this.main.fill.intensity=.741+1.24*below
            const site=state.mode==='hull'&&this.focusSite
            const extent=site?(Math.hypot(w,h)*.6+Math.hypot(c.panX,c.panY))/this.pxPerMetre:0
            const changed=this.main.shadowCrop(site,extent)
            const shadow=this.dirty||changed||state.mode==='compare'
            actor.shadowMap.needsUpdate=shadow
            actor.clear()
            actor.render(this.main.scene,this.cam)
            this.dirty=false
            if(state.mode==='cut'||state.mode==='launch'&&this.flight.pods){
                actor.clearDepth()
                actor.render(this.detail.scene,this.cam)
            }
        }else this.soft.render(this.main.scene,this.detail.scene,this.cam,below)
        this.notes(w,h)
        if(state.mode==='launch')this.flight.draw(w,h)
        const {dist,pixels}=niceScale(this.pxPerMetre,w<470?47:w<650?76:119)
        for(const line of [$('#scale-bar'),$('#compact-scale')])if(line){
            line.style.setProperty('--span',pixels+'px')
            line.textContent=length(dist)
        }
        if(c.tween||state.spin||state.motion||state.playing)this.wake()
    }
    project(p,w,h){
        const q=p.clone().project(this.cam)
        return {x:(q.x+1)*w*.5,y:(1-q.y)*h*.5}
    }
    notes(w,h){
        const {ship:k,mode,annotations}=state, S=shipBy[k]
        let lines='',tags=''
        let hullBox
        if(mode==='hull'){
            const a=body(k),right=new V().setFromMatrixColumn(this.cam.matrixWorld,0)
            const up=new V().setFromMatrixColumn(this.cam.matrixWorld,1),base=this.project(a.group.position,w,h)
            const box=extent(a.vertices,right,up),m=this.pxPerMetre
            hullBox={l:base.x+box.minX*m,r:base.x+box.maxX*m,t:base.y-box.maxY*m,b:base.y-box.minY*m}
        }
        // At short desktop heights the quality or isolate control can extend
        // a few pixels into the stage. Reserve its full hit area for clicks.
        const origin=this.labels.getBoundingClientRect()
        const bar=$('#stageopts').getBoundingClientRect()
        const avoid=bar.width>0&&bar.top<origin.top&&bar.bottom>origin.top-14
        const label=(position,name,id,sy=0,sx=0,small=false)=>{
            const {x,y}=this.project(position,w,h)
            if(x<0||x>w||y<0||y>h)return
            let xsign=sx||(x>w*.5?1:-1)
            const ysign=sy||(y<h*.5?-1:1)
            const width=(name.length+(id?3:0))*6.74+23
            if(xsign===1&&x+width+39>w)xsign=-1
            if(xsign===-1&&x-width-39<0)xsign=1
            let y1=clamp(y+ysign*Math.min(86,h*.27),21,h-23)
            let leftLimit=6,rightLimit=w-width-6
            if(hullBox){
                const allowL=hullBox.l>width+24,allowR=w-hullBox.r>width+24
                if(allowL||allowR){
                    xsign=allowL&&allowR?(x<w*.5?-1:1):allowL?-1:1
                    if(xsign>0)leftLimit=hullBox.r+15
                    else rightLimit=hullBox.l-width-15
                }else if(this.control.zoom<=1.05){
                    const outside=ysign<0?hullBox.t-18:hullBox.b+18
                    y1=clamp(ysign<0?Math.min(y1,outside):Math.max(y1,outside),19,h-21)
                }
            }
            const x2=x+xsign*(Math.abs(y1-y)*.74+18)
            const px=clamp(x2-(xsign===-1?width:0),leftLimit,rightLimit)
            if(w<=410&&px+width>w-78)y1=Math.min(y1,h-53)
            if(avoid&&px+width>bar.left-origin.left-6)
                y1=Math.min(h-21,Math.max(y1,bar.bottom-origin.top+23))
            const linkX=xsign===1?px:px+width
            const x1=x+Math.sign(linkX-x)*Math.max(0,Math.min(Math.abs(y1-y)*.78,Math.abs(linkX-x)-16))
            lines+=`<path d="M${x},${y} L${x1},${y1} H${linkX}" /><circle cx="${x}" cy="${y}" r="3.15"/>`
            const text=`${id?`<b>${id}</b>`:''}${escape(name)}`
            const style=`style="left:${px}px;top:${y1}px;width:${width}px"`
            tags+=id?`<button class="leader" data-system="${id}" title="Show ${escape(sysBy[id].room)}" ${style}>${text}</button>`:`<div class="leader" ${style}>${text}</div>`
        }
        if(mode==='compare'){
            const entries=[]
            for(const [j,key] of this.keys.entries()){
                const b=body(key),s=shipBy[key],p=this.project(b.group.position,w,h)
                const right=new V().setFromMatrixColumn(this.cam.matrixWorld,0)
                const up=new V().setFromMatrixColumn(this.cam.matrixWorld,1)
                const box=extent(b.vertices,right,up)
                const top=p.y-box.maxY*this.pxPerMetre
                const overlap=p.x+box.minX*this.pxPerMetre<(w>640?165:126)
                const y=overlap&&top>39?top-23:clamp(p.y,21,h-21)
                const span=Math.max(box.w,box.h)*this.pxPerMetre
                if(span<13&&p.x>0&&p.x<w&&p.y>0&&p.y<h){
                    lines+=`<circle class="locator" cx="${p.x}" cy="${p.y}" r="10"/><path d="M${p.x-16} ${p.y}h5M${p.x+11} ${p.y}h5M${p.x} ${p.y-16}v5M${p.x} ${p.y+11}v5"/>`
                }
                entries.push({y,span,s})
            }
            // A huge anchor can leave barely a pixel for a drone. Keep the
            // labels separate even in that extreme or after an offscreen pan.
            const margin=Math.min(25,h/5)
            const separation=Math.min(56,h-2*margin)
            entries[0].y=clamp(entries[0].y,margin,h-margin-separation)
            entries[1].y=clamp(entries[1].y,entries[0].y+separation,h-margin)
            for(const {y,span,s} of entries){
                tags+=`<div class="compare-label" style="top:${y}px">${escape(s.name)}<small>${length(Math.max(s.length,s.beam,s.height))}${span<13?' · '+(span<1?'&lt;1':Math.round(span))+' px':''}</small></div>`
            }
        }else if(mode==='cut'&&!state.isolate){
            if(!this.renderer&&this.active){
                const ps=boundingVertices(this.active).map(v=>this.project(v,w,h))
                for(let i=0;i<8;i++)for(const shift of [1,2,4])if(!(i&shift)){
                    const a=ps[i],b=ps[i+shift]
                    lines+=`<path class="boundary" d="M${a.x},${a.y}L${b.x},${b.y}"/>`
                }
            }
            if(annotations){
                label(this.active.position,k==='sound'&&state.bay==='25'?'Rail control':sysBy[state.bay].room,null,-1,1)
                if(k==='sound'&&state.bay==='25'&&w>570)label(this.anchor.children[7].position,'16 physical mounts',null,1,-1)
            }
        }else if(mode==='hull'&&annotations&&!this.focusSite){
            let visible=S.labels
            const [x,y,z]=this.control.vector
            const stern=sternDrives[k+'-'+(meshKey(k).startsWith('fine-')?2:S.lod)]
            if(stern&&x<-.84){
                visible=stern
            }else if(stern&&x>.84){
                // On the bow axis, skip every fitting behind the forebody.
                visible=S.labels.filter(([,name,pos])=>pos[0]>.17*S.length&&
                    (k!=='picket'||name==='Scan pupil'))
            }else if(['needle','tender','picket','pod','sound'].includes(k)){
                // Use the nearer side of paired components. Hidden couplers
                // and the underside sensor appear from their working aspect.
                const pair=k==='needle'?
                    (y<-.62?[4,3]:x<-.82?[0,2]:x>.72?[1,6]:y>.78?[5,6]:[0,1]):
                    k==='tender'?(y<-.46?[4,2]:y>.37?[0,1]:[2,3]):
                    k==='picket'?(x<-.57?[1]:y>.63?[0,2]:[0,1]):
                    k==='sound'?(x<-.77?[0,3]:x>.64?[1,2]:[0,2]):[0,1]
                visible=pair.map(i=>{
                    const [id,name,pos]=S.labels[i]
                    // The measured Gannet face is 2.34 m inside the opening.
                    // At an oblique angle it sits behind the lip, so put the
                    // leader in the opening, at the trailing edge instead.
                    const px=k==='needle'&&i===0&&x>-.82?-S.length*.5:pos[0]
                    return [id,name,[px,pos[1],pos[2]*(z<0?-1:1)]]
                })
            }
            visible.slice(0,w<475?1:2).forEach(([id,name,pos],i)=>label(new V(...pos),name,id,i%2?-1:1,i%2?1:-1))
        }
        const markup=(lines?`<svg viewBox="0 0 ${w} ${h}" width="100%" height="100%">${lines}</svg>`:'')+tags
        if(this.prev!==markup){this.labels.innerHTML=markup;this.prev=markup}
    }
}
