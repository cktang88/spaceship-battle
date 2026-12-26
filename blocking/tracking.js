// Independent readings in the two clocks. Hull speed uses physical time,
// while the drift in the camera uses seconds of the finished cut.
import {Vector3 as V,Quaternion} from 'three'
import {D,aspect} from './scene.js'

function sample(a,f){
    const s=a.samples
    let i=0,j=s.length-1
    while(j-i>1){const k=(i+j)>>1;if(s[k].frame<=f)i=k;else j=k}
    const p=s[i],q=s[j],x=Math.min(1,Math.max(0,(f-p.frame)/Math.max(1,q.frame-p.frame)))
    const result=p.p.clone().lerp(q.p,x)
    if(a.split){
        const local=a.pin.clone().multiply(p.s.clone().lerp(q.s,x))
        local.applyQuaternion(p.q.clone().slerp(q.q,x))
        result.add(local)
    }
    return result
}
function projection(take,p,k){
    const data=take.data,offset=11*k
    const q=new Quaternion().fromArray(data,offset+3).normalize().invert()
    const at=p.clone().sub(new V().fromArray(data,offset)).applyQuaternion(q)
    if(at.z>=-take.camera.near)return null
    const w=-2*at.z*Math.tan(data[offset+7]*D*.5)
    return {x:.5+at.x/w,y:.5-at.y*aspect/w}
}
function drift(rate,horizontal){
    const percent=Math.abs(rate*100)
    if(percent<.12)return ''
    const label=horizontal?(rate>0?'Right':'Left'):(rate>0?'Down':'Up')
    return label+' '+(percent>999?'>999':percent.toFixed(percent<10?1:0))+'%'
}
export function measure(take,a){
    if(!a)return null
    if(!a.node.visible)return {a,info:'Outside this part of the shot'}
    const k=take.local,k0=Math.max(a.first,k-2),k1=Math.min(a.last,k+2)
    const reading={a,range:a.center.distanceTo(take.eye)}
    const p=projection(take,a.center,k)
    if(p){
        reading.point=p
        const x=p.x<0?'left':p.x>1?'right':''
        const y=p.y<0?'above':p.y>1?'below':''
        if(x||y)reading.info='Off frame · '+[y,x].filter(Boolean).join(' ')
    }else reading.info='Behind the camera'
    if(k1>k0){
        const p0=sample(a,k0),p1=sample(a,k1)
        const physical=take.data[k1*11+10]-take.data[k0*11+10]
        reading.speed=p0.distanceTo(p1)/physical
        if(!reading.info){
            const u=projection(take,p0,k0),v=projection(take,p1,k1)
            if(u&&v){
                const seconds=(k1-k0)/24
                reading.vx=(v.x-u.x)/seconds
                reading.vy=(v.y-u.y)/seconds
                const axes=[drift(reading.vx,true),drift(reading.vy,false)].filter(Boolean)
                reading.info=axes.length?axes.join('   ')+' /s':'Steady in frame'
            }
        }
    }
    if(!reading.info)reading.info='Centre in frame'
    return reading
}
function chosenFlight(take,group){
    // Pick a real member of the isolated formation closest to the optical
    // axis. A rearward contact is still selectable on the observer map.
    const flights=take.flights,v=flights.frameData,p=new V()
    let best=null,score=Infinity
    const distance=position=>{
        p.copy(position).sub(take.eye)
        const forward=p.dot(take.forward)
        return forward<=0?1e6-forward:Math.hypot(p.dot(take.side),aspect*p.dot(take.up))/forward
    }
    for(const a of take.tracks){
        if(a.group!==group||!a.node.visible)continue
        const rank=distance(a.center)
        if(rank<score){score=rank;best=a}
    }
    const dot=new V()
    for(let k=0;k<8*flights.live;k+=8){
        if((v[k+7]>>13)!==group)continue
        const rank=distance(dot.fromArray(v,k))
        if(rank<score){score=rank;best=k}
    }
    return typeof best==='number'?flights.identify(best):best
}
export function principal(take,group=-1){
    if(group>=0)return chosenFlight(take,group)
    const h=+take.clip.control
    const choices=take.tracks.filter(a=>a.node.visible&&a.h===h)
    if(!choices.length)return take.tracks.find(a=>a.node.visible&&a.priority>50)
    // Prefer one of the named, framed bodies over a more distant classmate.
    let best=choices[0],score=-Infinity
    for(const a of choices){
        const q=projection(take,a.center,take.local)
        const aim=q?Math.hypot(q.x-.5,q.y-.5):10
        const rank=a.priority-Math.min(18,aim*22)
        if(rank>score){score=rank;best=a}
    }
    return best
}
