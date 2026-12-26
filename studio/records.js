import {
 $, state, bays, shipBy, sysBy, changes, systems, years, ships, ports, portBy, sensitivity,
 census, populations, families, fmt, length, mass, power, area, metric, stat, icon,
 idxByYear, escape, showDialog, download, launches, meshStats, isFine
} from './core.js'
import {roomKeys} from './rooms.js'
import {pathToSol,snapshot} from './space.js'

const table=(headers,rows)=>`<div class="table-scroll"><table>
  <thead><tr>${headers.map(h=>`<th>${h}</th>`).join('')}</tr></thead>
  <tbody>${rows.map(r=>`<tr>${r.map(c=>`<td>${c}</td>`).join('')}</tr>`).join('')}</tbody>
</table></div>`
const action=(id,name)=>`<button data-do="${id}" class="text-button">${name} ${icon('arrow',15)}</button>`
const facts=items=>`<div class="facts">${items.map(([k,v])=>stat(k,v)).join('')}</div>`
const tryStudy=(ship)=>ship.key==='sound'?action('ballast','Test alternative ballast'):''
const allBays=k=>bays.filter(x=>x.hull===k)
const credit=`Star positions adapted from HYG 4.2, David Nash, Astronexus (https://www.astronexus.com/hyg). HYG and the selected, regrouped, converted and time-shifted star tables are licensed under CC BY-SA 4.0 (https://creativecommons.org/licenses/by-sa/4.0/).`
const mapCaveat=`<p>The source catalogue has incomplete coverage, uncertain distances and unresolved multiple stars. A straight-line projection from 2000 to 2300 holds each star at its 2300 coordinates for the whole simulation. Begin with objects within 16 pc, retain positive luminosities up to 85 solar and drop candidates beyond 52 ly. A brighter entry claims the local 0.45 ly neighbourhood. Where HYG has no velocity, that component stays fixed.</p>`
function about(){
    showDialog('TARE / Field atlas',`<h2>The balance at Rán</h2>
    <p>On 3 August 2300 three shelter ships approach an exchange anchor. The other side of its balance should hold 48 million tonnes of ice. One of the two signatories spent it.</p>
    <p>Both fleets have already received their last political instructions. A ruling from Tau Ceti cannot reach the port today. Two machines must decide what they can legally sacrifice.</p>
    <div class="chapter-actions">${action('story','Read the incident report')}${action('ballast','Test the balance')}</div>
    <h3>Explore the study</h3>
    <p>This is a speculative film design archive. All fleets, settlements, policy decisions, field weapons and transit physics are fictional. The clock on the masthead marks the incident. The map and engineering calendar can travel independently of it.</p>
    <p>Drag either view to orbit. Scroll at a point to zoom there. Hold Shift while dragging to pan. A two-finger gesture pans and zooms. Double-click to reset. In Fleet, the leaders on the hull open the related service compartments. Select a colored mechanism in Cutaway, then choose Isolate to see it alone.</p>
    ${table(['Key','Action'],[
        ['1 · 2 · 3','Fleet · Engineering · Settlement'],['← →','Previous or next item'],['↑ ↓','Earlier or later year in the two time studies'],
        ['Arrow keys','Rotate a focused 3D view'],['+ or –','Zoom in or out'],['R','Reset the active view'],['A','Toggle labels'],['Space','Start or stop rotation or time'],['Esc','Close index or dialog']
    ])}
    <p>With a button, input or selector focused, its native keys take precedence. Current renderer · ${$('#model').dataset.renderer}.</p>
    <h3>Source and rights</h3>
    <p>All 12 external models come from the film geometry. The default view adds cool inspection lights to the sun at Rán. In WebGL, choose <strong>Rán light</strong> under Hull for the sun, planet and rings at a fixed exposure. The sun casts shadows. The five broad sky sources are unoccluded. Reflections between parts and changing loads belong to the film.</p>
    <p>WebGL samples the continuous coating in each ship’s local coordinates. The two fixed structures use the station tile pattern. Registration marks appear on selected hulls. Software rendering uses the same base materials without those fine variations. Use the angle selector in Hull to jump into a close inspection view. The scroll wheel zooms about the pointer. Double-click to restore the oblique view. Only the active high-resolution mesh stays in memory. The full-resolution GLBs are in <code>design/models</code>. The scene dressing, moving shutters, camera effects and projected fields belong to the film.</p>
    <p>Interiors are interpretive service diagrams with masses, centers and envelopes from the ship plans. Distributed systems share a representative allocation. Sizes alone do not prove packing, access, shield performance or survivability.</p>
    ${mapCaveat}<p>${credit}</p>
    <p>The displayed field of distant pinpoints is procedural. Only the settlement plot uses stellar data.</p>
    <div class="chapter-actions">${action('credits','Software & type licenses')}${action('scenarios','Settlement model')}${action('history-info','Ship model')}</div>`)
}
function story(){
    showDialog('Incident report / Plot details',`<h2>The missing reserve</h2>
    <h3>11 July 2300 · Edda</h3>
    <p>Iria Sen, First Convenor of the Solar Compact, spends the jointly sealed ice to bring a garrison home from an unsanctioned blockade. The public inventory still shows a full berth. A rescue order for a vessel already safe allows her to break the joint seal.</p>
    <h3>28 July · South Arc</h3>
    <p>A passing body grazes a shepherd in Edda’s rings, stripping a sheet of rocky debris from its surface. Most of the shepherd survives. Three pressure districts at South Arc detach during the six-day warning. These Cradles carry the last 96,000 sleepers in the danger zone.</p>
    <h3>3 August · The Weighhouse</h3>
    <p>After the shelters cast off, debris severs the service bridge. The test doors reveal sunlight where the ice once cast a shadow. Elected pilot Tavi Or files a local petition under a standing Tau Ceti ruling. No live answer can arrive in time.</p><p>Either a crossing or a failed-transfer audit would send proof of Sen’s withdrawal to Sirius. She invokes a physical quarantine to stop both. Assize holds the warrant and can direct the anchor’s single dry intake. The image of a distant horizon distorts light. The destructive load travels through a separate fictional field.</p>
    <p>Sounding’s navigator Ebb and independent witness Fallow can spend their own hull. The old comparator will accept a certified empty frame in place of the reserve. Every Gannet and Pharos must leave before it takes custody.</p>
    <div class="chapter-actions">${action('ballast','Test the balance')}${action('visit-ran','Locate Rán')}${action('show-sortie','Inspect the release')}</div>`)
}
// Recompute the examiner's counterexamples from the inventory instead of
// trusting the count in the hearing. Bases are integer tonnes.
const classes=['tender','picket','pod','needle'].map(k=>shipBy[k])
function otherLoads(){
    const [a,b,c,d]=classes, target=shipBy.ark.units*shipBy.ark.tonnes
    const out=[]
    for(let i=0;i<=a.units;i++)for(let j=0;j<=b.units;j++)for(let k=0;k<=c.units;k++){
        const u=(target-a.tonnes*i-b.tonnes*j-c.tonnes*k)/d.tonnes
        if(u>=0&&u<=d.units&&Number.isInteger(u))out.push([i,j,k,u,i+j+k+u])
    }
    return out.sort((a,b)=>a[4]-b[4])
}
function ballast(){
    const loads=otherLoads()
    const sample=loads[0]
    const other=sample.slice(0,4).map((n,j)=>n?`${fmt(n)} ${classes[j].name}${n===1?'':'s'}`:'').filter(Boolean)
    const range=(id,h)=>`<label class="balance-slider"><span>${h.name} units held</span><input id="${id}" type="range" min="0" max="${h.units}" value="0" style="--val:0%"><output>0</output></label>`
    showDialog('Counterexamples / Plot details',`<h2>Does the balance care?</h2>
     <p>Three registered Cradles need one counterweight of ${fmt(shipBy.ark.tonnes*shipBy.ark.units)} t. The scale can trim 48 t either way. Leave a few units aboard to test the margin.</p>
     <div id="weigh">
       ${range('hold-needle',shipBy.needle)}${range('hold-pod',shipBy.pod)}
       <div class="chapter-actions presets">
        <button class="word-btn" data-load="0,0">Dry</button><button class="word-btn" data-load="1,0">One Gannet</button>
        <button class="word-btn" data-load="0,1">One Pharos</button><button class="word-btn" data-load="${shipBy.needle.units},${shipBy.pod.units}">Full load</button>
       </div>
       <div id="balance-result" aria-live="polite"></div>
     </div>
     <h3>Why surrender one carrier?</h3>
     <p>Mass alone leaves ${loads.length} exact combinations using the four other Assembly classes. One is ${other.slice(0,-1).join(', ')} and ${other.at(-1)}. That grouping contains ${sample[4]} separate frames.</p>
     <p>The fictional booking requires one continuous weighing loop, qualified under a factory proof load. Welding ships together inside the crossing window preserves separate certificates. A yard needs 18 days or more to qualify a combined frame. The arithmetic alone cannot justify the choice.</p>
     <details><summary>All ${loads.length} exact loads</summary>${table([...classes.map(h=>h.name),'Frames'],loads.map(row=>row.map(n=>fmt(n))))}</details>
     <p>The test holds dry mass at its registered value. It assumes an intact hull, external reaction through the drive field and no material loss. An embarked machine or living occupant would independently disqualify the hull. The 48 t tolerance applies at latch. Even 49 t of missing material would defeat an otherwise exact match if no adjustment were available.</p>
     <div class="chapter-actions">${action('show-sortie','Inspect launch timing')}${action('story','Incident report')}</div>`)
    weigh()
}
export function weigh(load){
    const n=$('#hold-needle'),p=$('#hold-pod')
    if(load)[n.value,p.value]=load.split(',')
    for(const el of [n,p]){
        el.style.setProperty('--val',el.value/el.max*100+'%')
        el.nextElementSibling.textContent=fmt(Number(el.value))
    }
    const retained=n.value*shipBy.needle.tonnes+p.value*shipBy.pod.tonnes
    const target=shipBy.ark.units*shipBy.ark.tonnes
    const dry=shipBy.sound.tonnes-shipBy.needle.units*shipBy.needle.tonnes-shipBy.pod.units*shipBy.pod.tonnes
    const total=dry+retained,rx=Math.max(0,Math.abs(total-target)-48)
    $('#balance-result').innerHTML=`<div class="result ${rx?'rejected':''}">
      <span>${rx?'Outside tolerance':'Within tolerance'}</span><strong>${fmt(total)} t</strong>
    </div><p>${rx?`Retained load adds ${fmt(retained)} t. Even full trim leaves ${fmt(rx)} t excess.`:`The carrier matches all three transports. Its weighing loop still needs to be intact.`}</p>`
}
function hull(){
    const s=shipBy[state.ship],massRows=allBays(state.ship)
    const load=massRows.reduce((t,r)=>t+r.payload_t,0)
    const stats=meshStats(s.key)
    const ctr=s.units!==null?`${fmt(s.units)} here`:'Site object'
    const header=`<h2>${s.name}</h2><p>${s.role} · ${s.flag} · ${ctr}</p>`
    let note=''
    switch(s.key){
        case 'sound':note='A continuous proof-tested loop qualifies the carrier as substitute ballast. Five main stern openings and six reserves share the thrust load with four buried vector stations and a spare. At the start of the dive the required force points 102.5° off the bow. A conventional forward-only installation misses the turn. Choose Director in the Hull angle menu to see one of the two shielded aft heads. The carapace traverses above a fixed ring with an azimuth scale.';break
        case 'judge':note='Four custody hulls reach the same intake. Their controls move a bounded projection of a distant black hole. An independent artificial load carries the destructive pull. A compact mass placed at the port itself would destroy the scene.';break
        case 'gate':note='The model contains the permanent anchor and rotating flywheels. Sliding panels, the tow eye and projected fields are separate scene elements. Its old comparator accepts one qualified dry frame once the booking has sealed.';break
        case 'ark':note='Each spindle holds 32,000 evacuated civilians. The three spindles share a single booking. All 96,000 passengers remain sedated in sealed cells.';break
        case 'dock':note='The empty berth is a scenic structure. The ship registry assigns it neither a compartment plan nor a loaded mass.';break
        case 'pod':note='Two rows of eight machines hang below Sounding. Each refuge has a double pressure barrier. Two recessed side bars repeat the forward beacon code. The amber hoops mark the pressure envelope. The forward service room on Sounding controls all sixteen mounts.';break
        case 'tender':note='Each wing carries five thermal banks. In the Thermal view, two dark rails retain eleven red bars. A small gap below each rail lets the hot material expand. The Valve view shows the cold side of the exchanger. The aft handoff fits under one of the wings. When the field return breaks, coolant vents from the opposite shoulder. The forward and aft projectors share a protected load spine.';break
        case 'picket':note='The paired look-ahead windows form a 117.55 m stereo baseline. A narrow trench above each prow helps keep the optical trains cold. The outer shield leaves room for each scanner bearing to turn.';break
        case 'needle':note='Stern shows two recessed slots. Each active plane is 6.25 m wide and 1.74 m high, with 72 narrow returns recessed 2.34 m from the trailing edge. The outer folds shield the working surfaces. Choose Ventral for the thermal vanes and the lower half of the optical baseline. The vane hinges are modeled in a fixed flight position. Launching all 6,400 interceptors takes 384,000 t off Sounding.';break
        case 'razor':note='Each of four Assize ships carries 2,048 Vanes. The loaded masses include them exactly once.';break
    }
    const payloads=massRows.filter(x=>x.payload_t)
    const qty={'sound13':'6,400 Gannets','sound25':'16 Pharos','judge13':'2,048 Vanes'}
    showDialog('Technical record / 2300',header+
        facts([['Longitudinal',length(s.length)],['Transverse',length(s.beam)],['Vertical',length(s.height)],
          ['Loaded',s.tonnes?fmt(s.tonnes)+' t':'Unlisted'],['Passengers',s.crew===null?'—':fmt(s.crew)],['Compartments',s.bays||'—']])+
        `<p>${s.special} ${s.weakness}</p>${note?`<p>${note}</p>`:''}
        ${load?`<h3>Per hull</h3>${table(['Entry','Mass'],[['Loaded',fmt(s.tonnes)+' t'],
              ...payloads.map(b=>[qty[s.key+b.id], '−'+fmt(b.payload_t)+' t']),
              ['After release',fmt(s.tonnes-load)+' t']])}
              <div class="chapter-actions">${tryStudy(s)} ${action('to-sortie','Inspect launch timing')}</div>`:''}
        ${massRows.length?`<h3>Service mass</h3>${table(['Family','Bays','Allocation','Share'],Object.keys(families).map(family=>{
             const a=massRows.filter(x=>x.family===family)
             if(!a.length)return null
             const val=a.reduce((sum,b)=>sum+b.tonnes,0)
             return [`<span class="spark" style="--tint:${families[family]}"></span> ${family}`,a.length,fmt(val,3)+' t',fmt(val*100/(s.tonnes-load),2)+'%']
         }).filter(Boolean))}<p>Allocations above exclude released craft. Family shares use the mass after release.</p>`:''}
        ${s.drive?`<h3>Drive aperture</h3>
        ${table(['Full-resolution measurements','Value'],[
            ['Openings',fmt(s.drive.mouths)],
            ['Combined face area',fmt(s.drive.area_m2,2)+' m²'],
            ['Ideal axial acceleration',fmt(s.drive.test_axial_m_s2,1)+' m/s²']])}
        <p>The axial test uses 90% of all openings at a fictional operating limit of 5 MN/m², with the registered mass. It sets aside steering, heat, power and duty cycle. A larger number alone does not establish a maneuver.</p>`:''}
        <h3>Geometry</h3>
        <p>The ${isFine(s.key)||s.lod===2?'full-detail':'interactive'} mesh has ${fmt(stats.triangles)} triangles in ${stats.parts} ${stats.parts===1?'part':'parts'}. ${stats.joints?`${stats.joints} ${stats.joints===1?'pivot runs':'pivots run'} on the model clock. Use the play control in Hull to inspect mechanism travel at twice that rate.`:'This model has fixed geometry.'} The reference envelope is measured before joint motion, in metres with +X forward and +Y up.</p>
        <p>On ${fmt(stats.smooth)} triangles, the renderer blends surface normals across bends up to 35°. Hard edges retain flat shading.${stats.glass?` ${fmt(stats.glass)} triangles have dark reflective optical glass.`:''}</p>
        <div class="chapter-actions">${action('export','Save this GLB')}${massRows.length?action('to-cut','Open cutaway'):''}</div>
        <p>The download matches the selected exterior mesh. Full-resolution versions ship separately in <code>design/models</code>. Each GLB preserves the geometry, corner normals, tint and base materials. WebGL adds directional variations in the finish and the registration marks. Only a thin alignment line emits at the center of Weir’s and Shoal’s sterns. Their outer drives stay dark. Sounding shows a coasting load in the atlas and a low working load in the download. Gannet uses its own channel sample. Lamp and thermal loads change in the film. Fields, debris and separate sliding panels belong to the film.</p>`)
}
function bay(){
    const s=shipBy[state.ship],b=allBays(s.key).find(q=>q.id===state.bay),k=sysBy[b.id]
    const c=changes.find(c=>c.id===b.id&&c.year===2300)
    const pos=[b.x_m,b.y_m,b.z_m].map(v=>fmt(v,3)).join(' / ')+' m'
    const dim=[b.dx_m,b.dy_m,b.dz_m].map(v=>fmt(v,3)).join(' × ')+' m'
    let extra=''
    if(s.key==='sound'&&b.id==='25')extra=`<p>The forward bay is the control and transfer room. Sixteen Pharos hang in two rows of eight on separate underside clamps. Their centers run from x = ${fmt(launches.pod[0].p[0])} to ${fmt(launches.pod.at(-1).p[0])} m, at y = ${fmt(launches.pod[0].p[1])} m and z = ±${fmt(Math.abs(launches.pod[0].p[2]))} m. Separate moves the service diagram, leaving the actual mounts fixed.</p>`
    if(b.id==='13'&&b.payload_t)extra=`<p>${s.key==='sound'?'The 6,400 Gannets leave through 24 alternating outboard slots. Each stream follows a separate lane.':'Each of four Assize vessels carries 2,048 Vanes. Sixteen exits per hull feed 64 timed streams across the four ships.'} The highlighted box accounts for a distributed flight system. Individual stowage is omitted.</p>`
    showDialog(`${s.name} / ${b.id} · ${k.family}`,`<h2>${k.room}</h2><p>${escape(b.fit||roomKeys[b.id])}</p>
      ${facts([['Allocated',fmt(b.tonnes,3)+' t'],['Payload',fmt(b.payload_t)+' t'],['Combined',fmt(b.tonnes+b.payload_t,3)+' t']])}
      ${extra}
      <h3>General arrangement</h3>
      ${table(['Local axes','Metres and degrees'],[['Center · X / Y / Z',pos],['Length × height × beam',dim],['Roll about X',fmt(b.roll,2)+'°']])}
      <p>Offsets refer to the hull center. +X points toward the bow, +Y points up, and Z spans the beam. The separation control exaggerates the offsets. Isolate returns the selected bay to a neutral roll.</p>
      <p>These service envelopes track routed volume and mass by function. Distributed parts may sit elsewhere on the hull. The generated fittings illustrate the function. They do not validate clearances or packing.</p>
      <h3>On failure</h3>
      <p>${escape(b.response||k.breach)}</p>
      <div class="chapter-actions">${action('to-history','Trace evolution')}${b.payload_t?action('to-sortie','Inspect launch timing'):''}${action('hull-record','Hull record')}</div>`)
}
function history(){
    const d=years[idxByYear(state.time)]
    const system=sysBy[state.bay]
    const xs=changes.filter(v=>v.id===system.id)
    showDialog('Engineering / Model notes',`<h2>The ${state.time} design</h2>
       <p>Each date describes a different reference vehicle. The series starts with a station and visiting craft in 2026. It reaches Sounding in 2300. The dates and technologies are scenario assumptions.</p>
       ${facts([['Systems fitted',d.activeBays+' / 36'],['Power',power(d.electricMW)],['Radiating area',area(d.radiating_km2)]])}
       <h3>Why not fit a larger plant?</h3>
       <p>The 36 systems compete for the same registered hull mass. A heavier plant has to displace other equipment, raise the target weight or ride on a separate hull. A bigger power supply also needs a path for its waste heat. A separate hull cannot repair a blocked path through damaged equipment.</p>
       <p>The chart gives the ideal emitting area for idle waste using the Stefan–Boltzmann law with emissivity 0.88, a 3 K background and a clear view of space. Hold temperature constant to see what a heavier duty cycle would cost, or vary temperature to test that assumption.</p>
       <div id="heat-study">
          <label class="balance-slider"><span>Waste multiplier</span><input id="heat-factor" type="range" min="0.5" max="4" value="1" step="0.05"><output></output></label>
          <label class="balance-slider"><span>Hot side</span><input id="heat-temp" type="range" min="250" max="1800" value="${d.hotK}" step="1"><output></output></label>
          <div class="balance-answers" aria-live="polite"></div>
       </div>
       <p>The equation is an ideal lower bound. It ignores mutual heating, shadowing, pipe conductance, transient storage and material limits. The slider varies rejected heat independently of installed power.</p>
       <h3>How to read the allocation</h3><p>Select Log to compare the early decades on a logarithmic axis. Each tenfold increase takes the same vertical distance. A separate zero line marks systems that have no allocation yet.</p>
       <p>The flagship lineage uses a 2026 baseline and each decade from 2030 through 2300. Length, mass, power, waste heat and technology are assigned at each date. These 29 rows hold 1,044 subsystem entries. They use six weighted milestones with later starts for certain branches. Interpolated percentages in the phase names indicate time between milestones. They measure neither readiness nor probability.</p>
       <p>Allotments share each period’s mass in proportion to their weights, rounded by largest remainders to whole kilograms. Sounding’s final engineering trend includes 384,000 t of Gannets in bay 13 and 256,000 t of Pharos in bay 25. The Fleet cutaway lists these payloads separately.</p>
       <p>The settlement study reads ${d.drafts} shipyard tier${d.drafts===1?'':'s'}, a reach of ${fmt(d.span,1)} ly and a per-port launch ceiling of ${d.capacity} project${d.capacity===1?'':'s'} per decade from this row.</p>
       <details><summary>All dates · ${system.room}</summary>
          ${table(['Year','Installed','Share','Phase'],xs.map(c=>[c.year,fmt(c.tonnes,3)+' t',fmt(c.percent,4)+'%',c.phase]))}
       </details><div class="chapter-actions">${action('save-history','Save engineering data')}${action('reach-hull','Inspect final bay')}</div>`)
    heat()
}
export function heat(){
    const a=$('#heat-factor'),b=$('#heat-temp')
    for(const e of [a,b])e.style.setProperty('--val',(e.value-e.min)/(e.max-e.min)*100+'%')
    a.nextElementSibling.textContent=fmt(+a.value,2)+' ×'
    b.nextElementSibling.textContent=fmt(+b.value)+' K'
    const d=years[idxByYear(state.time)]
    const waste=d.idleWasteMW*a.value,radiator=waste/(.88*5.670374419e-8*(Number(b.value)**4-81))
    const factor=a.value*(d.hotK**4-81)/(Number(b.value)**4-81)
    $('.balance-answers').innerHTML=facts([['Waste',power(waste)],['Ideal area',area(radiator)],['Relative area',fmt(factor,3)+' ×']])
}
function port(){
    const s=portBy[state.port],year=state.time,pop=snapshot()
    const here=census.find(d=>d.year===year)
    const route=pathToSol(s.id)
    const local=s.id===0
    const children=ports.filter(v=>v.parent===s.id&&v.seed<=year)
    const hop=p=>`<button class="name-link" data-port="${p.id}">${escape(p.system)}</button>`
    const entries=populations.filter(v=>v.id===s.id&&v.year<=year)
    showDialog(`Settlement / ${year}`,`<h2>${escape(s.system)}</h2>
      <p>HYG ${s.id} · ${escape(s.spectrum)} · ${s.polity} in 2300</p>
      ${facts([['Origin distance',fmt(s.r_ly,3)+' ly'],[local?'First row':'Port opens',s.opens],['Residents',s.opens<=year?fmt(pop[s.id]):'Pending']])}
      ${local?`<p>Sol begins at 8.2 billion. At this date ${fmt(here.offworld)} people live beyond Sol, spread across ${fmt(here.ports-1)} other commissioned ports.</p>`:
      `<h3>From ${hop(route.at(-2))}</h3><p>A ${fmt(s.hop_ly,3)} ly leg, seeded in ${s.seed}. ${s.opens<=year?`The founding party moved ${fmt(s.founders)} people from the parent system in ${s.opens}.`:`The yard needs a light-speed confirmation and setup. It expects to receive its first residents in ${s.opens}.`}</p>`}
      ${year===2300?`<p>The 2300 estimate precedes the battle.${['Rán','Sirius'].includes(s.system)?` The crossing moves 96,000 people from Rán to Sirius. Applying that transfer alone changes this port’s estimate from ${fmt(s.people)} to ${fmt(s.people+(s.system==='Rán'?-96000:96000))}. Other casualties and movements are excluded.`:''}</p>`:''}
      ${route.length>1?table(['Seed route','Hop','Seeded','Open'],route.map(p=>[hop(p),p.id===0?'—':fmt(p.hop_ly,3)+' ly',p.id===0?'—':p.seed,p.opens])):''}
      ${children.length?`<details><summary>Outgoing projects · ${children.length}</summary>
       ${table(['Target','Seed','Open','Hop'],children.sort((a,b)=>a.seed-b.seed||a.hop_ly-b.hop_ly).map(p=>[hop(p),p.seed,p.opens,fmt(p.hop_ly,3)+' ly']))}</details>`:''}
      ${entries.length?`<details><summary>Local census through ${year}</summary>${table(['Year','People'],entries.map(v=>[v.year,fmt(v.people)]))}</details>`:''}
      <h3>Stellar frame · 2300</h3>
      ${facts(['x','y','z'].map(k=>[k,fmt(s[k],4)+' ly']))}
      <p>Positions use HYG Cartesian axes with Sol at the origin. The display is orthographic. A dotted perpendicular links the selected port to the equatorial plane. Seed routes show the founding link, independent of later traffic or political allegiance.</p>
      <p>The project score at this site is ${fmt(s.grade,4)}. It is a fictional index of resource value and political interest. Habitability and planets are outside the catalogue.</p>
      <div class="chapter-actions">${action('scenarios','Compare runs')}${action('save-stars','Save settlement data')}</div>
      <p>${credit}</p>`)
}
function scenarios(){
    const ref=sensitivity[0],control=sensitivity.find(q=>q.run==='shorter reach')
    const decrease=(key)=>fmt(100*(1-control[key]/ref[key]),1)+'%'
    const caps=s=>s[0].toUpperCase()+s.slice(1)
    showDialog('Settlement / Controls',`<h2>Five routes to 2300</h2>
      <p>A 20% cut in reach reduces the number of open ports by ${decrease('ports')}. The offworld population falls by ${decrease('offworld')}. The same migration budget can concentrate people in fewer systems.</p>
      <div class="run-key"><span><b></b> Open ports</span><span><b></b> People beyond Sol</span></div>
      <div class="run-bars">${sensitivity.map(s=>`<div>
          <div>${caps(s.run)}</div><div>${[['ports',fmt(s.ports)],['offworld',metric(s.offworld)]].map(([k,v],i)=>`<span style="--w:${s[k]/ref[k]*100}%"><i></i><small>${v}</small></span>`).join('')}</div>
      </div>`).join('')}</div>
      <p>Bar lengths compare each measure against its own reference outcome. The map shows the reference run, ending with a pre-battle census. All five experiments use the same site priorities.</p>
      ${table(['Run','Reach','Delay','Growth','Ports','Underway'],sensitivity.map(s=>[caps(s.run),fmt(s.reach_factor,1)+' ×',s.delay_y+' y',fmt(s.growth*100,2)+'%',s.ports,s.underway]))}
      ${table(['Run','Sol','Beyond Sol','Rán'],sensitivity.map(s=>[caps(s.run),fmt(s.sol),fmt(s.offworld),fmt(s.ran)]))}
      <h3>What drives a crossing?</h3>
      <p>Every decade, ports at least eight years old with 30,000 residents can bid for unclaimed sites within reach. A deterministic score combines the site grade, distance, small tie-breaking variations and a modest Sol advantage. Yard limits restrict both individual ports and total launches.</p>
      <p>The reference experiment starts with 8.2 billion people at Sol. Natural change at Sol follows an assumed curve. Elsewhere, crowding reduces the listed annual base growth by up to 45%. On opening day each port debits its parent for up to 12% of that parent’s residents. Later migrants come out of Sol’s population. Annual passage capacity and the receiving grade limit that flow.</p>
      <p>A seed arrives before residents. The parent waits for confirmation by ordinary light and a construction interval. Ring links then allow very fast transfer. With folds disabled, this model sends no port seeds. It omits slow colony voyages and the uncrewed scouts of 2080.</p>
      <p>Hollow marks are missions underway. A dashed route signals a pending commissioning. The colors assign each destination its final 2300 political affiliation at every date. Alignment depends on modeled costs to Sol, Rán and Tau Ceti.</p>
      <h3>What the data can establish</h3>
      ${mapCaveat}
      <p>Membership, grade, growth, technology and politics are invented inputs. A few controls illustrate dependency on assumptions. They are not confidence limits.</p>
      <p>${credit}</p>
      <div class="chapter-actions">${action('save-stars','Save data and attribution')}</div>`)
}
function jsonFile(file,v){download(file,JSON.stringify(v,null,2),'application/json')}
export const records={
    about,story,ballast,scenarios,
    details:()=>state.page==='stars'?port():state.mode==='cut'?bay():hull(),
    'hull-record':hull,'history-info':history,
    'save-history':()=>jsonFile('Tare-engineering.json',{basis:'Fictional engineering study for TARE. Metric tonnes, metres, megawatts.',systems,years,changes,bays}),
    'save-stars':()=>jsonFile('Tare-local-volume.json',{credit,basis:'Fictional expansion. Fixed HYG 2300 coordinates in light-years. 2300 affiliations, reference map. 2300 figures are before the battle.',ports,census,populations,sensitivity}),
    credits:()=>showDialog('Attribution / Licenses',`<p>${credit}</p>`+$('#credits').innerHTML)
}

