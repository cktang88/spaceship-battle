// A handful of load-bearing connections explain the edit. Use the staging
// functions' local attachment points and timing, leaving photon effects out.
import {Vector3 as V} from 'three'
import {gate,mouth} from './scene.js'
const cold='#abe2ff',brass='#ffc482',red='#ff8c70'
function ease(a,b,t){
    const f=Math.min(1,Math.max(0,(t-a)/(b-a)))
    return f*f*(3-2*f)
}
function env(t,a,b,c,d){return ease(a,a+b,t)*ease(c+d,c,t)}
export function connections(take){
    const id=take.clip.id
    if(![49,7,9,10,11,12,13,23,24,30,31,41].includes(id))return []
    const t=take.stationTime,age=(take.local+.5)/24
    const pick=(h,tag=0,occ=0)=>take.tracks.find(a=>a.h===h&&a.tag===tag&&!a.split&&a.occ===occ&&a.node.visible)
    const at=(body,x,y,z)=>new V(x,y,z).applyMatrix4(body.node.matrixWorld)
    const offset=(p,x,y,z)=>p.clone().add(new V(x,y,z))
    const result=[]
    const line=(a,b,colour,power=1)=>{if(power>.025)result.push({a,b,colour,power})}
    const hook=pick(18)?.center
    if(id===49&&hook){
        for(let i=0;i<2;i++){
            const frigate=pick(7,0,i)
            if(frigate)line(hook,offset(frigate.center,-.82,.043,.153),brass)
        }
    }else if(id===7){
        // During the establishing roll, Assize is still materialising.
        // The admission line exists before the lead hull becomes visible.
        const center=new V(31.2-.052*(t-66),4.89,-20.48+.041*(t-66))
        line(offset(center,-12,1.9,17),offset(center,12,-1.47,-17),brass,env(age,1.31,2.36,5.76,3.23))
    }else if(id>=9&&id<=12){
        const shoal=new V(-4.8+.297*(t-89),5.22-.046*(t-89),1.4-.127*(t-89))
        if(id===10){
            const a=pick(7),b=pick(7,0,1)
            if(a&&b){
                const x=at(a,.91,0,0),y=at(b,.92,0,0)
                const mid=x.clone().lerp(y,.5)
                const range=ease(3.86,5.26,age)**2*8.07
                mid.addScaledVector(shoal.clone().sub(mid).normalize(),range)
                const glow=env(age,.61,2.43,4.62,1.73)
                line(x,mid,brass,glow);line(y,mid,brass,glow)
            }
        }else if(hook){
            const lead=id===9&&pick(2,14)
            const tip=lead?at(lead,.441,.01,.07):offset(shoal,.436,-.023,-.084)
            const lock=ease(72.4,89.8,t)*ease(90.8,89.51,t)
            line(hook,offset(hook,7.736,1.29,-3.481),brass,.75)
            if(t<90.21&&lock>.026)line(tip,tip.clone().lerp(hook,lock),cold,ease(90.03,89.57,t))
        }
    }else if(id===13){
        const ship=pick(5),donor=pick(1)
        if(ship&&donor)for(const sign of [1,-1]){
            line(at(donor,.52*sign,.111,-.385),offset(ship.center,.262+sign*.981,.451,.337),cold,env(age,1.577,1.074,6.34,2.14))
        }
    }else if(id===23||id===24){
        const other=pick(18,0,1)?.center
        if(other&&hook){
            const latch=ease(.412,.01,t-165.291),back=ease(.917,.04,t-171.338)
            line(other,other.clone().lerp(hook,latch),brass,latch)
            line(hook,offset(hook,2.07,1.4,-9.43),brass,latch*.76)
            line(gate.clone().lerp(other,back),gate,brass,back)
        }
    }else if(id===30||id===31){
        const donor=pick(1),escort=pick(1,993)
        if(donor&&escort)line(at(donor,.31,.121,.497),offset(escort.center,-.161,-.12,.457),cold,1-ease(1.51,4.051,age))
        const d=Math.max(0,t-213.25)**2
        const p=offset(mouth,-11.52+.273*(t-212)+.00561*d,5.27-.00373*d,-1.2+.00031*d)
        const destination=mouth.clone().addScaledVector(p.clone().sub(mouth).normalize(),1.673)
        line(offset(p,.919,-.059,.226),destination,cold,env(t,212.22,3.476,223.697,2.54))
    }else if(id===41){
        const assize=pick(6),carrier=pick(0)
        if(assize&&carrier){
            const wound=at(carrier,.41,1.312,.99)
            const lift=wound.clone().lerp(offset(carrier.center,-2.36,4.174,1.857),ease(2.35,6.13,age))
            line(at(assize,1.46,0,0),lift,red,env(age,.31,.83,1.72,.657))
            if(age>2.35)line(wound,lift,cold,1-ease(3.45,6.54,age))
        }
    }
    return result
}
