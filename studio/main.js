import {
 $, $$, state, ships, systems, bays, shipBy, sysBy, years, changes, ports, portBy, census, sensitivity, polities,
 hullColor, emblems, families, emblems as flags, idxByYear, icon, stat, button, seg, fmt, metric, mass, length,
 escape, pad, normalize, clamp, unpack, ticker, drawGrid, download, notify, showDialog, closeDialog, meshKey, meshStats, isFine, fineNode
} from './core.js'
import {ModelView} from './mesh.js'
import {roomKeys} from './rooms.js'
import {StarView,openPorts,snapshot,pathToSol,visiblePort} from './space.js'
import {setupHistory,updateHistory,statesIn,plot} from './history.js'
import {records,weigh,heat} from './records.js'

const d=document
const defaultPort=ports.find(s=>s.system==='Rán')
const small=()=>matchMedia('(max-width: 850px)').matches
const ship=()=>shipBy[state.ship], system=()=>sysBy[state.bay]
const homeList=()=>state.page==='fleet'&&state.mode!=='cut'
const fleetRacks=k=>bays.filter(b=>b.hull===k)
const selectedBay=()=>fleetRacks(state.ship).find(b=>b.id===state.bay)
const label=(a,b)=>`<span class="eyebrow">${a}</span><strong>${b}</strong>`
const localPeople=s=>s?fmt(s):'0'
let railKind='',model,map,yearTimer,menuOpen=false
Object.assign(state,{motion:false,isolate:false,query:'',port:defaultPort.id})
const weightedCount=ships.reduce((v,s)=>v+(s.units||0),0)
const shapeChoice=()=>`<div class="select">
 <select id="view-axis" aria-label="Viewing angle">${[
 ['free','Oblique'],['side','Broadside'],['top','Dorsal'],['keel','Ventral'],['fore','Bow'],['aft','Stern']
 ].map(([name,text])=>`<option value="${name}"${state.axis===name?' selected':''}>${text}</option>`).join('')}${
     state.mode==='hull'&&ship().studies?.length?
     `<optgroup label="Close views">${ship().studies.map((p,i)=>`<option value="study-${i}" ${state.axis==='study-'+i?'selected':''}>${escape(({Stern:'Drives',Registration:'Registry',Bearing:'Director'})[p.name]||p.name)}</option>`).join('')}</optgroup>`:''
 }</select>${icon('down',14)}</div>`
const faceOption=h=>{
    const active=isFine(h.key)
    const light=model.renderer?button('port-light','daylight','Rán light · Sun, Edda and rings at the port. Toggle inspection fill.','Rán light',state.portLight):''
    if(!fineNode(h.key))return `<span class="quality-count">${fmt(h.triangles)} triangles · Full detail</span>`+light
    return `<span class="quality-count">${fmt(meshStats(h.key).triangles)} triangles</span>`+light+
        button('fine',active?'check':'cube',active?'Return to lighter mesh':'Show all '+fmt(+fineNode(h.key).dataset.triangles)+' triangles','Fine detail',active)
}
function changeDetail(study=''){
    const key=state.ship
    if(!fineNode(key))return
    const target=isFine(key)?'':key
    const pending=$('#loading')
    pending.textContent=target?'Loading fine geometry':'Restoring interactive mesh'
    pending.hidden=false
    requestAnimationFrame(()=>requestAnimationFrame(()=>{
        if(state.ship===key&&state.mode==='hull'&&state.page==='fleet'){
            state.fine=target
            try{
                if(!target&&model.focusSite)model.axis('free')
                fleetPage({reset:false})
                if(study)model.axis(study)
            }
            catch(err){
                state.fine='';fleetPage({reset:false})
                notify('Fine geometry could not open on this device')
            }
        }
        pending.hidden=true
    }))
}
const displayScale=(id='scale-bar')=>`<span class="scale-bar" id="${id}"></span>`
const fleetBadge=s=>`<span class="sigil" style="--tint:${hullColor[s.flag]}">${icon(emblems[s.flag],14)}${s.flag}</span>`
const arrowPair=`<div class="pair">
 <button class="icon-btn" aria-label="Previous item" data-step="-1">${icon('left',15)}</button>
 <button class="icon-btn" aria-label="Next item" data-step="1">${icon('right',15)}</button>
</div>`
function setMenu(open){
    menuOpen=open&&small()
    d.body.classList.toggle('menu-open',menuOpen)
    $('#scrim').hidden=!menuOpen
    $('#menu').setAttribute('aria-expanded',String(menuOpen))
    $('#rail').inert=!menuOpen&&small()
    $('#main').inert=menuOpen
    if(menuOpen){
        const focus=$('#rail input')||$('#rail [aria-current="true"]')||$('#rail button')
        focus?.focus({preventScroll:true});reveal()
    }
}
function reveal(){
    const row=$('#list [aria-current="true"]'),host=$('#list')
    if(row){
        const a=row.getBoundingClientRect(),b=host.getBoundingClientRect()
        if(a.top<b.top+2||a.bottom>b.bottom-2)host.scrollTop+=a.top-b.top-(b.height-a.height)*.45
    }
}
function curatedPorts(){
    return openPorts().filter(p=>state.country==='all'||p.polity===state.country)
}
function planetOptions(){
    const name=normalize(state.query.trim())
    let result=curatedPorts().filter(p=>!name||normalize(p.system+' '+p.id).includes(name))
    if(!name){
        const anchors=['Sol','Sirius','Rán','Tau Ceti']
        result.sort((a,b)=>{
            const i=anchors.indexOf(a.system),j=anchors.indexOf(b.system)
            return (i<0?5:i)-(j<0?5:j)||a.r_ly-b.r_ly
        })
    }
    return result
}
function railHead(){
    const k=homeList()?'hulls':state.page==='stars'?'ports':state.page==='lineage'?'history':'systems'
    if(k===railKind)return
    railKind=k
    let head=''
    switch(k){
        case 'hulls':head=`<div class="rail-title"><span>Fleet index</span><span class="count">${pad(ships.length)}</span></div>`;break
        case 'systems':head=`<button data-do="exit-cut" class="backline">${icon('left',16)} Fleet index</button><div class="rail-title"><span>Compartments</span><span class="count" id="baycount"></span></div>`;break
        case 'history':head=`<div class="rail-title"><span>Systems</span><span id="baycount" class="count"></span></div>`;break
        case 'ports':head=`<div class="rail-title"><span>Star systems</span><span id="portcount" class="count"></span></div>
            <label class="search">${icon('search',16)}<input type="search" id="search" placeholder="Find a star or HYG ID" aria-label="Find a star or HYG ID" value="${escape(state.query)}"></label>
            <div class="select wide"><select id="country" aria-label="Filter by 2300 affiliation">
                ${['all',...Object.keys(polities)].map(k=>`<option value="${k}" ${k===state.country?'selected':''}>${k==='all'?'All affiliations':k}</option>`).join('')}
            </select>${icon('down',14)}</div>`
    }
    $('.list-head').innerHTML=head+`<button class="icon-btn rail-close" data-do="close-index" aria-label="Close index">${icon('close')}</button>`
    $('#list').scrollTop=0
}
function rail(refresh=true){
    const oldFocus=d.activeElement?.closest('#list button')
    const focused=oldFocus?.dataset
    railHead()
    const list=$('#list')
    let html='',mobile=''
    if(homeList()){
        let previous
        for(const s of ships){
            if(s.flag!==previous){
                html+=`<div class="group-head">${fleetBadge(s)}<span class="faint"></span></div>`
                previous=s.flag
            }
            html+=`<button class="item ship" data-ship="${s.key}" aria-current="${s.key===state.ship}" title="${s.name} · ${s.role}">
              <img src="data:image/png;base64,${s.mark}" alt="">
              <span class="item-name"><b>${s.name}</b><small>${s.role}</small></span>
              <span class="rownum">${s.units?fmt(s.units):'—'}</span>
            </button>`
        }
        mobile=ship().name+' · '+ship().role
    }else if(state.page==='stars'){
        const loc=planetOptions(),pop=snapshot()
        $('#portcount').textContent=fmt(loc.length)
        html=loc.map(p=>`<button data-port="${p.id}" class="item port" aria-current="${p.id===state.port}" title="${escape(p.system)}">
              <span class="sun ${p.opens>state.time?'pending':''}" style="--tint:${polities[p.polity]}"></span>
              <span class="item-name"><b>${escape(p.system)}</b><small>${p.opens<=state.time?(p.id===0?'Origin':`Opened ${p.opens}`):`Due ${p.opens}`}</small></span>
              <span class="rownum">${p.opens<=state.time?metric(pop[p.id]):'Pending'}</span>
            </button>`).join('')
        if(!html)html=`<div class="no-results">No matching systems for ${state.time}.<br><button class="text-button" data-do="reset-stars">Show all ports</button></div>`
        mobile=portBy[state.port].system+' · '+state.time
    }else{
        const timeline=state.page==='lineage'
        const selected=timeline?statesIn(state.time):fleetRacks(state.ship)
        $('#baycount').textContent=timeline?`${selected.filter(b=>b.tonnes>0).length} / ${systems.length}`:pad(selected.length)
        html=selected.map(s=>{
            const sys=sysBy[s.id]
            return `<button class="item system ${s.tonnes===0?'off':''}" data-system="${s.id}" aria-current="${s.id===state.bay}" title="${sys.family} · ${sys.room} · ${fmt(s.tonnes,3)} t">
              <span class="bayid">${s.id}</span><span class="spark" style="--tint:${families[sys.family]}"></span>
              <span class="item-name"><b>${sys.room}</b></span>
              ${timeline?`<span class="rownum">${s.tonnes?fmt(s.percent,1)+'%':'—'}</span>`:''}
            </button>`
        }).join('')
        mobile=timeline?`${system().room} · ${state.time}`:`${ship().name} · ${system().room}`
    }
    if(focused){
        const index=Array.from(list.querySelectorAll('button')).indexOf(oldFocus)
        list.innerHTML=html
        if(index>=0)list.querySelectorAll('button')[index]?.focus({preventScroll:true})
    }else list.innerHTML=html
    list.className='list '+railKind
    $('#menu span').textContent=mobile
    if(refresh)reveal()
}
function suggest(k){
    return k==='gate'?'judge':k==='ark'?'sound':k==='needle'?'razor':k==='razor'?'needle':k==='thorn'?'picket':k==='picket'?'thorn':k==='judge'?'sound':k==='writ'?'tender':k==='pod'?'picket':k==='tender'?'writ':k==='dock'?'ark':'ark'
}
function fleetPage({reload=true,reset=true}={}){
    const h=ship()
    const cut=state.mode==='cut',cmp=state.mode==='compare',flight=state.mode==='launch'
    if(state.ship===state.compare)state.compare=suggest(h.key)
    if(!cut)state.isolate=false
    if(cut&&!selectedBay())state.bay=fleetRacks(h.key)[0].id
    const mechanisms=meshStats(h.key).joints
    if(!mechanisms||cut||flight)state.motion=false
    if(reset){state.axis='free';state.spin=false;state.motion=false}
    $('#fleet').dataset.mode=state.mode
    $('#shiptitle').innerHTML=`<div class="eyebrow">${fleetBadge(h)}<span class="divide">/</span>${h.role}</div>
        <h1 id="shipname">${h.name}</h1>`
    const labels=[['hull','Hull','cube'],['cut','Cutaway','cut']]
    if(['sound','judge'].includes(h.key))labels.push(['launch','Launch','fleet'])
    labels.push(['compare','Compare','scale'])
    $('#modes').innerHTML=seg('mode',h.bays?labels:labels.filter(v=>v[0]!=='cut'),state.mode)
    $('#stageopts').innerHTML=cut?
        `<div class="explode"><span>Separate</span><input type="range" id="separate" min="0" max="100" step="1" value="${Math.round(state.expanded*100)}" aria-label="Separate compartments" style="--val:${state.expanded*100}%" ${state.isolate?'disabled':''}></div>
        ${button('isolate',state.isolate?'lineage':'expand',state.isolate?'See all bays':'Isolate compartment',state.isolate?'Show all':'Isolate',state.isolate)}`
        :cmp?`<label for="other" class="eyebrow">Alongside</label><div class="select"><select id="other" aria-label="Compare to">${ships.filter(k=>k.key!==state.ship).map(k=>`<option value="${k.key}" ${k.key===state.compare?'selected':''}>${k.name}</option>`).join('')}</select>${icon('down',14)}</div>`:flight?'':faceOption(h)
    $('#modelTools').innerHTML=`<div class="controls">${shapeChoice()}
        ${button('spin','orbit',state.spin?'Pause rotation':'Rotate continuously','',state.spin)}
        ${mechanisms&&!cut&&!flight?button('motion',state.motion?'pause':'play',state.motion?'Pause mechanisms':'Animate mechanisms','',state.motion):''}
        ${!cmp&&!state.isolate&&!flight?button('tags','name','Toggle labels','',state.annotations):''}
        ${button('reset','reset','Reset camera')}
        <span class="tool-sep"></span>
        ${button('export','download','Save interactive GLB')}
      </div>
      <span class="instructions">${state.mode==='hull'&&h.studies?.length?'Close views in angle menu':'Drag to orbit · Scroll to zoom'}</span>
      <div class="controls">${displayScale()}${button('minus','minus','Zoom out')}${button('plus','plus','Zoom in')}</div>`
    if(cut)cutawayData()
    else if(cmp)compareData()
    else if(!flight){
        $('#spec').innerHTML=`<div class="stats">
          ${stat('Length',fmt(h.length)+' m')}${stat('Beam',fmt(h.beam)+' m')}${stat('Height',fmt(h.height)+' m')}
          ${stat('Loaded mass',mass(h.tonnes,3),h.tonnes?fmt(h.tonnes)+' tonnes':'No mass listed for the reserve berth')}
          ${stat('Passengers',h.crew===null?'—':fmt(h.crew))}
          ${stat('In service',h.units===null?'—':fmt(h.units))}
        </div>
        <div class="duo"><article><div class="eyebrow">Design</div><p>${h.special}</p></article>
           <article><div class="eyebrow">Constraint</div><p>${h.weakness}</p></article>
           <button class="text-button" data-do="details">Technical record ${icon('arrow',16)}</button>
        </div>`
    }
    rail()
    if(reload)model.load({reset})
    else{if(cut)model.select();model.wake()}
}
function cutawayData(){
    const q=selectedBay(),s=system(),v=ship()
    const bodyMass=fmt(q.tonnes,3)+' t',active=state.ship==='sound'
    const room=q.id==='25'&&active?'Rail control and transfer':q.room
    const dim=[q.dx_m,q.dy_m,q.dz_m].map(m=>fmt(m,m<20?2:1)).join(' × ')+' m'
    $('#spec').innerHTML=`<div class="bay-spec" style="--tint:${families[s.family]}">
       <div class="bay-head"><div class="eyebrow"><b>${q.id}</b><span class="spark"></span>${q.family} / Schematic</div>
        <h2>${room}</h2><p>${escape(q.fit||roomKeys[q.id])}</p></div>
       <span></span>
       ${stat('Allocated mass',mass(q.tonnes,3),bodyMass,fmt(100*q.tonnes/v.tonnes,2)+'% of loaded mass')}
       ${stat('Envelope · L × H × B',dim,'Schematic dimensions',q.payload_t?`+ ${fmt(q.payload_t)} t carried`:'No embarked load assigned')}
       <div class="bay-actions">${arrowPair}<button class="text-button" data-do="details">Full record ${icon('arrow',15)}</button></div>
     </div>
     <div class="cut-note"><span><span class="eyebrow">On failure</span> ${escape(q.response||s.breach)}${/[.!?]$/.test(q.response||s.breach)?'':'.'}</span>
       <button class="text-button" data-do="to-history">Trace evolution ${icon('arrow',15)}</button></div>`
}
function compareData(){
    const h=ship(),q=shipBy[state.compare]
    const ext=x=>Math.max(x.length,x.height,x.beam)
    const [big,little]=ext(q)>ext(h)?[q,h]:[h,q]
    $('#spec').innerHTML=`<div class="comparison">
       <div><div class="eyebrow">Same scale · Largest span</div><h2>${fmt(ext(big)/ext(little),2)} ×</h2>
       <p>${big.name} compared with ${little.name}</p></div>
       <div class="compare-table"><table><thead><tr><th>Class</th><th>Length</th><th>Beam</th><th>Height</th><th>Loaded</th></tr></thead>
       <tbody>${[h,q].map(x=>`<tr><td>${x.name}</td><td>${length(x.length)}</td><td>${length(x.beam)}</td><td>${length(x.height)}</td><td>${mass(x.tonnes)}</td></tr>`).join('')}</tbody></table></div>
      </div>`
}
function mapPage({refresh=true,focus=false}={}){
    if(!visiblePort(portBy[state.port])){state.port=0;map.reset()}
    const p=portBy[state.port],pop=snapshot(),here=census.find(s=>s.year===state.time)
    const route=pathToSol(p.id)
    const pol=polities[p.polity]
    rail(refresh)
    $('#maptitle').innerHTML=`<div class="heading"><div class="eyebrow accent"><span class="rule"></span>Local volume · 52 ly${state.time===2300?' / Pre-battle':''}</div>
       <h1>Settlement</h1></div>
       <div class="map-summary">${stat('Open ports',fmt(here.ports))}${stat('Underway',fmt(here.underway))}${stat('Beyond Sol',metric(here.offworld),fmt(here.offworld)+' people')}</div>`
    $('#mapTools').innerHTML=`<div class="controls">
       ${button('focus','focus','Center selection')}
       ${button('pending','clock','Show missions underway','',state.pending)}
       ${button('tags','name','Toggle star labels','',state.nlabels)}
       ${button('reset','reset','Reset map')}
       <span class="tool-sep"></span>
       ${button('scenarios','lineage','Compare scenarios','Compare runs')}
      </div><div class="map-key">${Object.entries(polities).map(([name,color])=>`<span style="--tint:${color}"><span class="spark"></span><span>${name}</span><span>${name.split(' ')[0]==='Solar'?'Compact':name.split(' ')[0]}</span></span>`).join('')}${state.pending?'<span><i class="sun pending" style="--tint:#9aafc1"></i>Underway</span>':''}</div>
      <div class="controls">${displayScale('star-scale')}${button('minus','minus','Zoom out')}${button('plus','plus','Zoom in')}</div>`
    let content=$('#starDetails .location')
    if(!content){$('#starDetails').innerHTML=`<div class="location"></div><div class="time-row">${ticker()}</div>`;content=$('#starDetails .location')}
    content.innerHTML=`<div class="point-spec">
       <div class="bay-head"><div class="eyebrow" style="--tint:${pol}"><span class="spark"></span>${p.polity} · 2300</div>
       <h2>${escape(p.system)}</h2></div>
       ${stat('From Sol',fmt(p.r_ly,3)+' ly')}${stat(p.id===0?'Origin':'Opens',p.id===0?'Sol':p.opens)}
       ${stat('Residents',p.opens<=state.time?fmt(pop[p.id]):'Pending',state.time===2300?'Before the battle':'Local population')}
       <button class="text-button" data-do="details">Port record ${icon('arrow',15)}</button>
       </div>
       <div class="itinerary"><span class="eyebrow">Seed route</span><span>${route.map(q=>`<button class="name-link" data-port="${q.id}">${escape(q.system)}</button>`).join(icon('right',12))}</span></div>`
    updateTicker()
    map.removeTip();map.wake()
    if(focus)requestAnimationFrame(()=>map.ensureVisible())
}
function updateTicker(){
    const i=idxByYear(state.time)
    for(const p of $$('.ticker')){
        p.querySelector('output').textContent=state.time
        const r=p.querySelector('.year-input')
        r.value=i;r.style.setProperty('--val',100*i/(years.length-1)+'%')
        r.setAttribute('aria-valuetext',state.time)
        for(const q of p.querySelectorAll('.periods button'))q.classList.toggle('on',Number(q.dataset.year)===state.time)
        for(const q of p.querySelectorAll('[data-year-step]'))q.disabled=i+Number(q.dataset.yearStep)<0||i+Number(q.dataset.yearStep)>=years.length
        const btn=p.querySelector('[data-do="run-years"]')
        btn.innerHTML=icon(state.auto?'pause':'play')
        btn.title=state.auto?'Pause timeline':'Play timeline';btn.setAttribute('aria-label',btn.title);btn.setAttribute('aria-pressed',String(state.auto))
    }
}
function setYear(y,manual=true){
    if(manual)stopYears()
    if(!years.some(d=>d.year===y))return
    state.time=y
    if(state.page==='lineage'){updateHistory();rail(false)}
    if(state.page==='stars')mapPage({refresh:false})
    updateTicker()
}
function stopYears(){
    state.auto=false
    clearInterval(yearTimer)
    updateTicker()
}
function runYears(){
    if(state.auto){stopYears();return}
    state.auto=true
    if(state.time===2300)setYear(2026,false)
    updateTicker()
    yearTimer=setInterval(()=>{
        if(!state.auto)return
        const i=idxByYear(state.time)
        setYear(years[Math.min(i+1,years.length-1)].year,false)
        if(state.time===2300)stopYears()
    },state.page==='stars'?850:1700)
}
function setPage(name){
    stopYears()
    setMenu(false)
    state.playing=false
    state.page=name
    for(const page of ['fleet','lineage','stars']){
        $('#'+page).hidden=page!==name
        $('nav [data-page="'+page+'"]').setAttribute('aria-current',String(page===name))
    }
    if(name==='fleet')fleetPage()
    else if(name==='lineage'){rail();updateHistory();updateTicker()}
    else mapPage({focus:true})
    d.body.dataset.page=name
    d.title='TARE — '+({fleet:'Fleet',lineage:'Engineering',stars:'Settlement'})[name]
}
function selectHull(k){
    if(!shipBy[k])return
    if(k!==state.ship)state.fine=''
    state.ship=k;state.isolate=false
    if(state.mode!=='compare')state.mode='hull'
    if(state.compare===k)state.compare=suggest(k)
    setMenu(false);fleetPage()
}
function selectSystem(id){
    const prev=state.bay
    state.bay=id;setMenu(false)
    if(state.page==='lineage'){state.measure='room';rail();updateHistory();updateTicker();return}
    if(!selectedBay()){state.bay=prev;return}
    if(state.mode!=='cut'){
        state.mode='cut';state.isolate=false;fleetPage()
    }else{
        if(state.isolate)model.defaultPose()
        rail();cutawayData();model.select()
    }
}
function selectStar(id){
    if(!portBy[id]||portBy[id].seed>state.time)return
    if(!visiblePort(portBy[id]))state.pending=true
    state.port=id;state.query=''
    if(state.country!=='all'&&state.country!==portBy[id].polity)state.country='all'
    if($('#search'))$('#search').value=''
    if($('#country'))$('#country').value=state.country
    setMenu(false);mapPage({focus:true})
}
function step(j){
    const shift=(list,current)=>list[(list.indexOf(current)+list.length+j)%list.length]
    if(state.page==='stars'){
        const choices=planetOptions().map(p=>p.id)
        if(choices.length)selectStar(shift(choices,state.port))
    }else if(homeList())selectHull(shift(ships.map(s=>s.key),state.ship))
    else selectSystem(shift((state.page==='lineage'?systems:fleetRacks(state.ship)).map(v=>v.id),state.bay))
}

function goMode(k){
    if(k==='cut'&&!ship().bays)return
    if(k==='launch'&&!['sound','judge'].includes(state.ship))return
    state.isolate=false;state.mode=k
    setMenu(false)
    if(state.page!=='fleet')setPage('fleet');else fleetPage()
}
function halt(){
    if(state.auto)stopYears()
    if(state.page!=='fleet')return
    if(state.playing)model.flight.play(false)
    if(state.spin){state.spin=false;model.refreshSpin()}
    if(state.motion)motion()
}
function motion(){
    if(!meshStats(state.ship).joints||['launch','cut'].includes(state.mode))return
    state.motion=!state.motion
    const q=$('#modelTools [data-do="motion"]')
    if(q){
        q.setAttribute('aria-pressed',String(state.motion))
        q.title=state.motion?'Pause mechanisms':'Animate mechanisms'
        q.setAttribute('aria-label',q.title);q.innerHTML=icon(state.motion?'pause':'play')
    }
    model.wake()
}
function act(k){
    if(k in records){halt();records[k]();return}
    const stars=state.page==='stars',orbit=stars?map.orbit:model.control
    if(!['export','save-history','save-stars'].includes(k))closeDialog()
    switch(k){
        case 'log-scale':state.logScale=!state.logScale;plot();break
        case 'exit-cut':goMode('hull');break
        case 'close-index':setMenu(false);$('#menu').focus();break
        case 'reset':stars?map.reset():model.reset();break
        case 'plus':orbit.changeZoom(1.28);break
        case 'minus':orbit.changeZoom(.78125);break
        case 'spin':
           state.spin=!state.spin;if(state.spin)model.holdScale()
           if(!model.focusSite){state.axis='free';$('#view-axis').value='free'}
           model.refreshSpin();model.wake();break
        case 'motion':motion();break
        case 'fine':changeDetail();break
        case 'port-light':
            state.portLight=!state.portLight
            $('#stageopts [data-do="port-light"]').setAttribute('aria-pressed',String(state.portLight))
            model.wake();break
        case 'tags':{
            if(!stars&&model.focusSite)return
            const key=stars?'nlabels':'annotations'
            state[key]=!state[key]
            const b=$(`#${stars?'mapTools':'modelTools'} [data-do="tags"]`)
            if(b)b.setAttribute('aria-pressed',String(state[key]))
            stars?map.wake():model.wake();break
        }
        case 'isolate':
           state.isolate=!state.isolate;model.defaultPose();state.spin=false
           fleetPage({reload:false,reset:false})
           break
        case 'export':
           download(isFine(state.ship)?state.ship+'.glb':`${ship().name.toLowerCase().replaceAll(' ','-')}-atlas.glb`,unpack(meshKey(state.ship)),'model/gltf-binary');break
        case 'to-history':
           state.time=2300;state.measure='room';setPage('lineage');break
        case 'reach-hull':
           state.ship='sound';state.mode='cut';state.isolate=false;setPage('fleet');break
        case 'to-cut':goMode('cut');break
        case 'show-sortie':
           state.ship='sound';state.launchType='needle';goMode('launch');break
        case 'to-sortie':
           state.launchType=state.bay==='25'&&state.mode==='cut'?'pod':'needle'
           goMode('launch');break
        case 'play-flight':model.flight.play();break
        case 'replay':model.flight.scrub(0);break
        case 'flight-notes':halt();model.flight.note();break
        case 'reset-stars':
           state.query='';state.country='all';state.pending=true
           $('#search').value='';$('#country').value='all'
           mapPage();break
        case 'focus':map.focus();break
        case 'pending':
           state.pending=!state.pending
           if(!visiblePort(portBy[state.port]))state.port=portBy[state.port].parent
           mapPage();break
        case 'visit-ran':
           state.country='all';state.query='';state.time=2300;state.port=defaultPort.id
           if($('#country'))$('#country').value='all'
           if($('#search'))$('#search').value=''
           setPage('stars');map.reset();break
        case 'run-years':runYears();break
    }
}
function clicked(e){
    const q=e.target.closest('button,[data-year]')
    if(!q||q.disabled)return
    const v=q.dataset
    const focus=q===d.activeElement&&e.detail===0
    if(q.id==='about')return act('about')
    if(q.id==='menu')return setMenu(!menuOpen)
    if(q.id==='close')return closeDialog()
    if(q.id==='scrim')return act('close-index')
    if(v.load)return weigh(v.load)
    if(v.page){setPage(v.page);return}
    if(v.ship){selectHull(v.ship);return}
    if(v.port){closeDialog();selectStar(+v.port);return}
    if(v.system){selectSystem(v.system);return}
    if(v.mode){goMode(v.mode)}
    if(v.launch){
        state.launchType=v.launch
        goMode('launch')
    }
    if(v.measure){state.measure=v.measure;updateHistory()}
    if(v.step)step(+v.step)
    if(v.year)setYear(+v.year)
    if(v.yearStep)setYear(years[idxByYear(state.time)+Number(v.yearStep)]?.year)
    if(v.do)act(v.do)
    if(focus&&!q.isConnected){
        const id=Object.keys(v)[0]
        if(id)$('section:not([hidden]) [data-'+id+'="'+v[id]+'"]')?.focus({preventScroll:true})
    }
}
function edit(e){
    const q=e.target
    if(q.classList.contains('year-input')){setYear(years[q.value].year);return}
    switch(q.id){
        case 'search':state.query=q.value;rail(false);$('#list').scrollTop=0;break
        case 'separate':state.expanded=q.value/100;q.style.setProperty('--val',q.value+'%');model.select();break
        case 'release-time':model.flight.scrub(q.value/100000);break
        case 'hold-needle':case 'hold-pod':weigh();break
        case 'heat-temp':case 'heat-factor':heat();break
    }
}
function choose(e){
    const q=e.target
    switch(q.id){
        case 'view-axis':
            if(q.value.startsWith('study-')&&fineNode(state.ship)&&!isFine(state.ship))changeDetail(q.value)
            else model.axis(q.value)
            break
        case 'other':state.compare=q.value;fleetPage();$('#other').focus({preventScroll:true});break
        case 'country':
           state.country=q.value;state.query='';$('#search').value=''
           const options=planetOptions()
           if(!options.some(x=>x.id===state.port)&&options.length)state.port=options[0].id
           mapPage({focus:true});break
        case 'slot':model.flight.changeLane(Number(q.value));break
        case 'custody':state.custody=+q.value;goMode('launch');$('#custody').focus({preventScroll:true});break
        case 'flight-rate':model.flight.setRate(+q.value);break
    }
}
function keyboard(e){
    if(e.altKey||e.ctrlKey||e.metaKey||e.defaultPrevented||$('#info').open)return
    const k=e.key,rect=e.target
    if(k==='Escape'&&menuOpen){e.preventDefault();act('close-index');return}
    if(rect.id==='search'&&k==='Enter'){
        const p=planetOptions()[0]
        if(p)selectStar(p.id)
        return
    }
    if(rect.closest('select,input,textarea')||k===' '&&rect.closest('button,a'))return
    if(menuOpen)return
    const site=state.page==='fleet',history=state.page==='lineage'
    let accepted=true
    if(['1','2','3'].includes(k))setPage(['fleet','lineage','stars'][Number(k)-1])
    else if(['ArrowLeft','ArrowRight'].includes(k)){
        step(k==='ArrowLeft'?-1:1)
    }else if(!site&&['ArrowUp','ArrowDown'].includes(k)){
        const i=clamp(idxByYear(state.time)+(k==='ArrowUp'?-1:1),0,years.length-1)
        setYear(years[i].year)
    }else if(k===' ')act(site?state.mode==='launch'?'play-flight':'spin':'run-years')
    else if(!history&&'=-+_'.includes(k))act('=+'.includes(k)?'plus':'minus')
    else if(!history&&k.toLowerCase()==='r')act('reset')
    else if(!history&&k.toLowerCase()==='a'&&(!site||!['launch','compare'].includes(state.mode)))act('tags')
    else if(k==='?')act('about')
    else accepted=false
    if(accepted)e.preventDefault()
}
function boot(){
    for(const e of $$('i[data-icon]'))e.outerHTML=icon(e.dataset.icon)
    for(const s of $$('.space'))drawGrid(s)
    setupHistory()
    model=new ModelView(selectSystem)
    map=new StarView(selectStar)
    d.addEventListener('click',clicked)
    d.addEventListener('input',edit)
    d.addEventListener('change',choose)
    d.addEventListener('keydown',keyboard)
    const info=$('#info')
    info.addEventListener('click',e=>{
        if(e.target!==info)return
        const b=info.getBoundingClientRect()
        if(e.clientX<b.left||e.clientX>b.right||e.clientY<b.top||e.clientY>b.bottom)closeDialog()
    })
    window.addEventListener('resize',()=>{if(!small()||!menuOpen)setMenu(false)})
    document.addEventListener('visibilitychange',()=>{if(document.hidden&&state.auto)stopYears()})
    const resize=new ResizeObserver(()=>plot())
    resize.observe($('#chart'))
    setPage('fleet')
    d.fonts.ready.then(()=>{model.wake();map.wake();plot()})
}
try{boot()}catch(err){
    document.body.dataset.error=err.message
    showDialog('Opening the atlas',`<h2>Could not start the viewer</h2><p>${escape(err.message)}</p>
       <p>Open this HTML file in a current browser with JavaScript and Canvas enabled. The full 3D models are also in <code>design/models</code>.</p>`)
    $('#close').onclick=closeDialog
    throw err
}

