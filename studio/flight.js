// Timed local departures in the same frame as the carrier meshes. A stream
// lasts only as long as its compiled near-hull path. No far-flight extrapolation.
import {Vector3,Quaternion,Group} from 'three'
import {$,state,shipBy,launches,clamp,button,seg,stat,fmt,pad,icon,showDialog,length} from './core.js'
const V=Vector3
const quat=new Quaternion()
const which=k=>k==='judge'?'razor':state.launchType==='pod'?'pod':'needle'
const laneNumber=l=>l.slot+1
const vector=(a,t)=>new V(
    a.p[0]+a.v[0]*t+a.a[0]*t*t*.5,
    a.p[1]+a.v[1]*t+a.a[1]*t*t*.5,
    a.p[2]+a.v[2]*t+a.a[2]*t*t*.5
)
const decimal=t=>t.toLocaleString('en-US',{minimumFractionDigits:3,maximumFractionDigits:3})
const shade={needle:'#8dd7ff',razor:'#f59878',pod:'#f8bf72'}
const tick=(s)=>`${decimal(s)} s`
const opts=(k,v,name)=>`<option value="${k}" ${k===v?'selected':''}>${name}</option>`
function upper(arr,n){
    let left=0,right=arr.length
    while(left<right){const mid=(left+right)>>>1;if(arr[mid]<=n)left=mid+1;else right=mid}
    return left
}
function samplePod(slot,t,pose){
    const p=slot.p,age=t-slot.cue
    if(age<=0){pose.position.fromArray(p);pose.quaternion.identity();return}
    const u=clamp(age*slot.rate,0,slot.samples.length-1)
    const a=slot.samples[Math.floor(u)],b=slot.samples[Math.ceil(u)],f=u-Math.floor(u)
    pose.position.fromArray(a[0]).lerp(new V(...b[0]),f)
    pose.quaternion.fromArray(a[1]).normalize().slerp(quat.fromArray(b[1]).normalize(),f)
}
Object.assign(state,{launchType:'needle',custody:0,playing:false,rate:1})
export class Flight{
    constructor(view,body){
        this.view=view;this.body=body
        this.canvas=$('#tracks')
        this.ctx=this.canvas.getContext('2d')
        this.activeLane=-1
        this.pose=new Group()
    }
    prepare(){
        this.k=which(state.ship);this.pods=this.k==='pod'
        this.drone=shipBy[this.k]
        this.all=launches[this.k]
        this.items=this.k==='razor'?this.all.filter(r=>r.hull===state.custody):this.all
        this.departures=this.pods?this.items.map(v=>v.cue).sort((a,b)=>a-b):this.items.flatMap(x=>x.departures).sort((a,b)=>a-b)
        this.start=this.pods?this.departures[0]-1:Math.min(...this.items.map(v=>v.open))-.15
        this.end=this.departures.at(-1)+(this.pods?3.7:this.items[0].coast)
        this.time=this.departures[0]+(this.pods?3.29:3.72)
        this.activeLane=-1
        state.playing=false
        this.bounds=[];this.craft=[]
        this.paths=this.items.map(v=>{
            const line=[]
            if(this.pods){
                const part=this.body('rackpod').group.clone()
                this.craft.push(part);this.view.interior.add(part)
                for(let i=0;i<=48;i++){
                    samplePod(v,v.cue+(this.end-v.cue)*i/48,this.pose)
                    line.push(this.pose.position.clone())
                }
            }else{
                for(let i=0;i<=24;i++)line.push(vector(v,i*v.coast/24))
            }
            this.bounds.push(...line)
            return line
        })
        this.update();this.panel()
    }
    panel(){
        const craft=this.drone,sel=this.pods?'mount':'slot'
        const n=this.items.length
        const series=this.k==='razor'?
           `<div class="select"><select aria-label="Custody hull" id="custody">${[0,1,2,3].map(k=>opts(k,state.custody,'Hull '+(k+1)+' of 4')).join('')}</select>${icon('down',14)}</div>`:
           `<div class="seg slim">${seg('launch',[['needle','Gannet'],['pod','Pharos']],this.k)}</div>`
        $('#stageopts').innerHTML=series+`
           <div class="select"><select id="slot" aria-label="Trace one ${sel}">
              ${opts(-1,-1,`All ${n} ${sel}s`)}
              ${this.items.map((p,i)=>opts(i,-1,`${this.pods?'Mount':'Slot'} ${pad(laneNumber(p))}`)).join('')}
           </select>${icon('down',14)}</div>`
        $('#spec').innerHTML=`<div id="flight-readout" style="--tint:${shade[this.k]}">
          <div class="flight-metrics">
             <div class="bay-head"><span class="eyebrow"><span class="spark"></span>Near-hull paths</span><h2>${craft.name} release</h2><p id="lane-readout"></p></div>
             <span></span>
             <div class="stat"><span class="eyebrow">Released</span><strong id="released"></strong><small id="released-note"></small></div>
             <div class="stat"><span class="eyebrow">Remaining</span><strong id="held"></strong><small id="held-note"></small></div>
             <button class="text-button" data-do="flight-notes">Launch record ${icon('arrow',15)}</button>
          </div>
          <div class="flight-bar">
            ${button('play-flight','play','Play departures','',false)}
            <output id="flight-time"></output>
            <input type="range" min="0" max="100000" id="release-time" value="0" aria-label="Departure clock">
            ${button('replay','reset','Rewind departures')}
            <div class="select"><select id="flight-rate" aria-label="Playback rate">${[.25,.5,1,2].map(n=>opts(n,state.rate,n+' ×')).join('')}</select>${icon('down',14)}</div>
          </div>
         </div>`
        this.readout()
    }
    changeLane(l){this.activeLane=l;$('#slot').value=l;this.readout();this.view.wake()}
    get clock(){return this.time}
    note(){
        const s=shipBy[state.ship],all=this.departures
        const q=this.activeLane===-1?this.items[0]:this.items[this.activeLane]
        const m=this.k==='razor',p=this.pods
        const nominal=all.length*this.drone.tonnes
        const desc=p?'The navigator and the civil witness depart on separate lighters. The tracks show the changing motion relative to the banking hull.':
            `Each point marks one live departure. Paths stop ${fmt(q.coast,1)} s after release, when the craft leaves its constrained launch lane. The service diagram omits the later independent trajectories. The lines remain visible through the hull so that the two sides can be compared.`
        const control=p?
         `<p>Mount ${pad(q.slot+1)} releases at ${tick(q.cue)}. Its center sits at ${q.p.map(x=>fmt(x,2)).join(' / ')} m in X / Y / Z. The time samples use the film’s exact carrier and lighter poses every 0.05 s. The atlas interpolates positions and orientations between samples.</p>`:
         `<p>Slot ${pad(q.slot+1)} opens at ${tick(q.open)}. Its first unit exits at ${tick(q.departures[0])}, leaving ${fmt((q.departures[0]-q.open)*1000,2)} ms between opening and launch. It dispatches ${fmt(q.departures.length)} machines. The average gap in this slot is ${fmt(1000*(q.departures.at(-1)-q.departures[0])/(q.departures.length-1),3)} ms.</p>
         <p>The center starts at ${q.p.map(n=>fmt(n,2)).join(' / ')} m in X / Y / Z. Its initial speed in the parent frame is ${fmt(Math.hypot(...q.v),2)} m/s. The nominal pitch between successive launches in this stream at release speed is ${length(Math.hypot(...q.v)*(q.departures[1]-q.departures[0]))}. This simple spacing test omits rotation and acceleration after launch.</p>`
        showDialog('Flight deck / Local paths',`<h2>${this.drone.name} release</h2><p>${s.name}${m?' '+(state.custody+1):''} · ${fmt(all.length)} units · ${fmt(nominal)} t</p>
          <div class="facts">${stat('First',tick(all[0]))}${stat('Last',tick(all.at(-1)))}${stat('Span',tick(all.at(-1)-all[0]))}</div>
          <p>${desc}</p>
          ${m?`<p>Each Assize releases one quarter of 8,192 Vanes. Four custody vessels supply 64 parallel streams. Select another hull to see its offset in the shared schedule.</p>`:''}
          <h3>${this.activeLane===-1?'First '+(p?'mount':'slot'):'Selected '+(p?'mount':'slot')}</h3>
          ${control}
          <h3>Reading the clock</h3>
          <p>Times refer to the start of the battle, excluding the prologue. The model uses the compiled departure schedule. The playback rate is a target. Each screen update computes the state at the displayed time and may skip intermediate launches.</p>
          <p>The counters report this load on one parent hull only. Select any ${p?'mount':'slot'} from the dropdown to trace it. The permanent structure omits the animated sliding doors. ${p?'Amber tracks follow each release.':'Point markers are enlarged for clarity.'}</p>
          <div class="chapter-actions"><button class="text-button" data-do="hull-record">Hull record ${icon('arrow',14)}</button>
             ${m?'':`<button class="text-button" data-do="ballast">Try the balance ${icon('arrow',14)}</button>`}
          </div>`)
    }
    setTime(t){this.time=clamp(t,this.start,this.end);this.update();this.readout();this.view.wake()}
    setRate(n){state.rate=n}
    play(go=!state.playing){
        state.playing=go
        if(go&&this.time>=this.end-.0001)this.setTime(this.start)
        const b=$('#play-flight')||$('[data-do="play-flight"]')
        if(!b)return
        b.innerHTML=icon(go?'pause':'play')
        b.setAttribute('aria-label',go?'Pause departures':'Play departures')
        b.setAttribute('aria-pressed',String(go));b.title=b.getAttribute('aria-label')
        this.view.wake()
    }
    scrub(v){this.play(false);this.setTime(this.start+(this.end-this.start)*v)}
    readout(){
        const total=this.departures.length,released=upper(this.departures,this.time),hold=total-released
        const cur=this.activeLane===-1?null:this.items[this.activeLane]
        $('#flight-time').textContent=tick(this.time)
        $('#released').textContent=fmt(released)+' / '+fmt(total)
        $('#held').textContent=fmt(hold*this.drone.tonnes)+' t'
        $('#held-note').textContent=fmt(hold)+' units aboard'
        let note
        if(cur)note=this.pods?`Mount ${pad(cur.slot+1)} · ${cur.cue<=this.time?'Clear':'Locked'} · ${tick(cur.cue)}`
            :`Slot ${pad(cur.slot+1)} · ${upper(cur.departures,this.time)} / ${cur.departures.length} sent`
        else note=this.pods?'Two banks of eight mounts':`${this.items.length} lanes · ${fmt(Math.hypot(...this.items[0].v))} m/s at exit`
        $('#lane-readout').textContent=note
        $('#released-note').textContent=fmt(released*this.drone.tonnes)+' t released'
        const f=(this.time-this.start)/(this.end-this.start)
        const r=$('#release-time');r.value=f*100000
        r.style.setProperty('--val',100*f+'%')
        r.setAttribute('aria-valuetext',tick(this.time))
    }
    update(){
        const t=this.time
        if(this.pods)for(let i=0;i<this.items.length;i++)samplePod(this.items[i],t,this.craft[i])
        this.body(state.ship).motion(t-(this.pods?2.37:0))
        this.view.dirty=true
    }
    tick(dt){
        if(!state.playing)return
        this.time=Math.min(this.end,this.time+dt*state.rate)
        this.update();this.readout()
        if(this.time>=this.end)this.play(false)
    }
    draw(w,h){
        const d=Math.min(2,window.devicePixelRatio||1)
        if(this.canvas.width!==Math.round(w*d)||this.canvas.height!==Math.round(h*d)){
           this.canvas.width=Math.round(w*d);this.canvas.height=Math.round(h*d)
        }
        const ctx=this.ctx
        ctx.setTransform(d,0,0,d,0,0);ctx.clearRect(0,0,w,h)
        const project=v=>this.view.project(v,w,h)
        const outline=(p,r)=>{ctx.beginPath();ctx.arc(p.x,p.y,r,0,2*Math.PI);ctx.stroke()}
        const dot=(p,r)=>{ctx.beginPath();ctx.arc(p.x,p.y,r,0,2*Math.PI);ctx.fill()}
        const t=this.time,key=this.activeLane
        let chosen
        this.projections=[]
        for(const [i,line] of this.paths.entries()){
            const l=this.items[i],active=key===i,dim=key!==-1&&!active
            const ps=line.map(project),a=ps[0]
            this.projections.push(ps)
            const ink=active?'#ffd59e':shade[this.k],ready=this.pods?l.cue<=t:l.open<=t
            ctx.strokeStyle=ink;ctx.fillStyle=ink
            ctx.globalAlpha=dim?.083:active?.88:.39
            ctx.lineWidth=active?1.7:.95
            if(!ready)ctx.setLineDash([3,5])
            ctx.beginPath();ctx.moveTo(a.x,a.y)
            for(const q of ps.slice(1))ctx.lineTo(q.x,q.y)
            ctx.stroke();ctx.setLineDash([])
            ctx.globalAlpha=dim?.2:ready?.99:.53
            ctx.lineWidth=active?1.6:1.16
            outline(a,active?5.65:this.pods?3.54:2.7)
            if(active)chosen=a
            if(this.pods){
                const here=project(this.craft[i].position)
                if(active||ready){outline(here,active?10:5.72);if(active)chosen=here}
                continue
            }
            if(!ready)continue
            const r=clamp(this.view.pxPerMetre*.056*this.drone.length,.76,2.3)
            const stop=upper(l.departures,t)
            const start=upper(l.departures,t-l.coast)
            const points=[]
            for(let j=start;j<stop;j++){
                const pos=project(vector(l,t-l.departures[j]))
                points.push(pos)
            }
            ctx.globalAlpha=dim?.026:active?.4:.154
            for(const q of points)dot(q,r*2.74)
            ctx.globalAlpha=dim?.22:.946
            ctx.fillStyle=active?'#ffe8c5':this.k==='razor'?'#ffc0aa':'#d5f3ff'
            for(const q of points)dot(q,active?r*1.45:r)
        }
        ctx.globalAlpha=1
        if(chosen){
            ctx.lineWidth=1.5;ctx.strokeStyle='#ffdca5'
            outline(chosen,10.5)
        }
    }
    pick(x,y){
        let best=11,idx=-1
        for(const [i,line] of (this.projections||[]).entries())for(const p of line){
            const dist=Math.hypot(x-p.x,y-p.y)
            if(dist<best){best=dist;idx=i}
        }
        this.changeLane(idx)
    }
}

