async ({exhaustive,graphics,checkLoss})=>{
    const $=q=>document.querySelector(q),$$=q=>Array.from(document.querySelectorAll(q))
    let total=0
    const reports=[]
    const need=(condition,message)=>{
        total++
        if(!condition)throw new Error(`Check ${total} · ${message}`)
    }
    const section=label=>{console.log('Atlas check',label,total);reports.push([label,total])}
    const field=(q,val,event='input')=>{
        const el=$(q)
        need(el,q+' field exists')
        el.value=val;el.dispatchEvent(new Event(event,{bubbles:true}))
    }
    const click=(q)=>{
        const el=$(q)
        need(el,'Missing button '+q)
        if(el instanceof HTMLButtonElement)el.click()
        else el.dispatchEvent(new MouseEvent('click',{bubbles:true}))
    }
    const cmd=k=>click(`[data-do="${k}"]`)
    const page=k=>click(`[data-page="${k}"]:not(body)`)
    const mode=k=>click(`[data-mode="${k}"]:not(section)`)
    const key=k=>document.body.dispatchEvent(new KeyboardEvent('keydown',{key:k,bubbles:true,cancelable:true}))
    const close=()=>click('#close')
    const frames=()=>new Promise(r=>requestAnimationFrame(()=>requestAnimationFrame(r)))
    const text=q=>$(q).textContent
    const active=q=>$(q).getAttribute('aria-pressed')==='true'
    const healthy=()=>{
        const s=$('section:not([hidden])')
        need(!document.body.dataset.error,'Runtime errors')
        need(!/\b(NaN|undefined|Infinity)\b/.test(s.textContent),'Undefined UI values in '+s.id)
        need([s,$('#main'),document.body].every(e=>e.scrollWidth<=e.clientWidth+2),'Horizontal overflow at '+innerWidth+' / '+s.id)
    }
    const canvas=document.createElement('canvas')
    canvas.width=151;canvas.height=79
    const cg=canvas.getContext('2d',{willReadFrequently:true})
    async function content(selector='#model canvas'){
        await frames()
        healthy()
        const src=$(selector)
        need(src&&src.width&&src.height,'No '+selector+' image')
        cg.clearRect(0,0,151,79)
        cg.drawImage(src,0,0,151,79)
        const a=cg.getImageData(0,0,151,79).data
        let hash=0,on=0,lit=0
        for(let i=0;i<a.length;i+=4){
            if(a[i+3]>2){on++;lit+=Math.max(a[i],a[i+1],a[i+2])}
            hash=(hash*31+a[i]+a[i+1]*3+a[i+2]*11+a[i+3])|0
        }
        need(on>8,selector+' too few visible pixels '+on)
        need(lit/on>8,selector+' unlit geometry')
        return {hash,on,brightness:Math.round(lit/on)}
    }
    need($('#model').dataset.renderer===graphics,'Expected '+graphics+', found '+$('#model').dataset.renderer)
    need(document.fonts.check('400 14px Inter')&&document.fonts.check('400 11px Plex'),'Embedded fonts')
    need(!$$('script[src], link[rel=stylesheet], img:not([src^="data:"])').length,'Unexpected network dependency')
    need($('#shipname').textContent==='Gannet','Initial hull')
    const drone=await content()
    if(graphics==='WebGL 2'){
        need(!active('[data-do="port-light"]'),'Starts in inspection light')
        cmd('port-light')
        const sky=await content()
        need(active('[data-do="port-light"]')&&sky.hash!==drone.hash,'Rán light at fixed exposure')
        need(sky.on===drone.on,'Lighting preserves the projected silhouette')
        cmd('port-light')
        need((await content()).hash===drone.hash,'Inspection light restored')
    }else need(!$('[data-do="port-light"]'),'No shader controls on the fallback')
    need($$('#list .ship').length===12,'All 12 models')
    need($$('#spec .stat').length===6,'Six figures')
    need($$('#labels button').length>0,'Hull labels')
    click('#about')
    need($('#info').open&&text('#modal').includes('David Nash'),'HYG attribution')
    cmd('credits');need(text('#modal').includes('Three.js')||text('#modal').includes('three 0.'),'Three license')
    close()
    click('[data-ship="sound"]')
    const first=await content()
    cmd('details')
    need(text('#modal').includes('48,000,000'),'Carrier tare')
    cmd('ballast')
    need($$('#modal details tbody tr').length===36,'All alternative loads')
    click('[data-load="1,0"]')
    need(text('#balance-result').includes('12 t excess'),'Twelve-tonne trim failure')
    click('[data-load="0,1"]')
    need(text('#balance-result').includes('15,952 t excess'),'One lighter')
    click('[data-load="0,0"]')
    need(text('#balance-result').includes('Within tolerance'),'Dry frame')
    close()
    section('Structure, credits and counterexamples')
    const host=$('#model')
    const r=host.getBoundingClientRect(),x=r.left+r.width*.52,y=r.top+r.height*.55
    // Synthetic pointer events use an active pointer only in the companion
    // Playwright code. Here test the focusable keyboard equivalent and wheel.
    host.focus()
    host.dispatchEvent(new KeyboardEvent('keydown',{key:'ArrowRight',bubbles:true,cancelable:true}))
    const turned=await content()
    need(turned.hash!==first.hash,'Orientation changed')
    host.dispatchEvent(new WheelEvent('wheel',{bubbles:true,cancelable:true,clientX:x,clientY:y,deltaY:-194}))
    const zoomed=await content()
    need(zoomed.on>turned.on,'Closer orthographic camera')
    cmd('reset');await frames()
    key('a');await frames()
    need(!$$('#labels button').length,'Labels hidden')
    key('a');await frames()
    need($$('#labels button').length>0,'Labels restored')
    field('#view-axis','fore','change');await frames()
    need($('#view-axis').value==='fore','Bow view')
    cmd('motion');need(active('[data-do="motion"]'),'Actuator playing');cmd('motion')
    cmd('spin');need(active('[data-do="spin"]'),'Orbit playing');cmd('spin')
    cmd('reset');await frames()
    click('#labels button');await frames()
    need($('#fleet').dataset.mode==='cut','Hull label opens compartment')
    need($$('#list .system').length===36,'Sounding 36 allocations')
    click('[data-system="25"]');cmd('details')
    need(text('#modal').includes('555')&&text('#modal').includes('507'),'Separate clamp centers')
    close()
    commandIsolate()
    function commandIsolate(){
        cmd('isolate')
        need($('#separate').disabled&&active('[data-do="isolate"]'),'Isolate control')
    }
    const isolated=await content()
    click('[data-system="19"]')
    const magazine=await content()
    need(magazine.hash!==isolated.hash,'Distinct room mechanisms')
    cmd('isolate');field('#separate',82)
    need($('#separate').style.getPropertyValue('--val')==='82%','Separation range')
    await content()
    mode('compare');field('#other','razor','change')
    need(text('#spec').includes('262.5'),'Same-scale 8400 m to 32 m ratio')
    need($$('#spec tbody tr').length===2,'Comparison records')
    await content()
    section('Camera, selection, separation, isolation and comparison')
    mode('launch')
    need($$('#slot option').length===25,'24 Gannet lanes')
    field('#release-time',0);need(text('#released').startsWith('0 /'),'Launch time minimum')
    field('#release-time',100000)
    need(text('#released')==='6,400 / 6,400'&&text('#held')==='0 t','All Gannets released')
    cmd('play-flight');need(active('[data-do="play-flight"]'),'Playable clock');cmd('play-flight')
    field('#slot',4,'change');need(text('#lane-readout').includes('05'),'Selected lane')
    field('#release-time',50000)
    await content('#tracks')
    cmd('flight-notes');need(text('#modal').includes('Slot 05'),'Lane metadata');close()
    click('[data-launch="pod"]')
    need($$('#slot option').length===17,'16 Pharos mounts')
    field('#release-time',0)
    need(text('#held')==='256,000 t','Loaded lighters')
    field('#release-time',100000)
    need(text('#released')==='16 / 16','All Pharos released')
    await content()
    click('[data-ship="judge"]');mode('launch')
    let sent=0
    for(let j=0;j<4;j++){
        field('#custody',j,'change')
        need($$('#slot option').length===17,'16 Vane lanes on hull '+j)
        field('#release-time',0);need(text('#held')==='106,496 t','Active nested Vane mass')
        field('#release-time',100000)
        need(text('#released')==='2,048 / 2,048','All carried Vanes')
        sent+=Number(text('#released').split(' /')[0].replace(',',''))
    }
    need(sent===8192,'Vanes across the inspection fleet')
    field('#release-time',46500)
    await content('#tracks')
    section('14,608 scheduled departures across five parent hulls')
    mode('hull')
    const ids=$$('#list .ship').map(el=>el.dataset.ship)
    const checks={}
    let totalBays=0
    for(const id of ids){
        click(`[data-ship="${id}"]`)
        const title=text('#shipname')
        need($('#list [aria-current="true"]').dataset.ship===id,'Selected hull '+id)
        if(exhaustive||['dock','sound','judge','gate','needle'].includes(id))checks[id]=await content()
        if(id==='needle'){
            const list=$$('#view-axis optgroup option')
            need(list.length>=4&&list[0].textContent==='Slot','Physical detail sights')
            field('#view-axis','study-0','change')
            const slot=await content()
            need(slot.hash!==checks[id].hash&&slot.on>100,'Close view of collimator')
            need(!$$('#labels button').length&&$('[data-do="tags"]').disabled,'No projected callouts over details')
            cmd('spin');cmd('spin')
            need($('#view-axis').value==='study-0','Detail orbit keeps the local pivot')
            field('#view-axis','free','change');await frames()
            need($('#view-axis').value==='free'&&$$('#labels button').length,'Detail camera resets')
        }
        if(id==='dock'){
            need(!$('button[data-mode="cut"]'),'Dock has no invented bays')
            continue
        }
        mode('cut')
        const codes=$$('#list .system').map(q=>q.dataset.system)
        totalBays+=codes.length
        for(const code of exhaustive?codes:[codes[0],codes.at(-1)]){
            click(`#list [data-system="${code}"]`)
            need(text('#spec .eyebrow b')===code,'Correct bay index '+title+' '+code)
            need(text('#spec .bay-head p').length>=12&&text('.cut-note').length>=22,'Class-specific fit and response '+id+' '+code)
            need(!text('#spec').includes('undefined'),'Defined bay data')
        }
        if(id==='pod'){
            click('#list [data-system="25"]')
            need(text('#spec').includes('capture spine')&&!text('#spec').includes('Sixteen'),'Nonrecursive lighter fit')
        }
        mode('hull')
    }
    need(totalBays===321,'321 service allocations')
    need(new Set(Object.values(checks).map(s=>s.hash)).size===Object.keys(checks).length,'Distinct exterior images')
    if(exhaustive){
        click('[data-ship="tender"]')
        const full=document.getElementById('fine-tender').dataset
        const compact=text('.quality-count')
        need(!active('[data-do="fine"]'),'Compact initial mesh')
        field('#view-axis','study-0','change')
        await frames();await frames()
        need($('#view-axis').value==='study-0','Close-up selected the fine geometry')
        need(active('[data-do="fine"]')&&text('.quality-count').includes(Number(full.triangles).toLocaleString('en-US')),'Opt-in high-detail mesh')
        await content()
        cmd('details')
        need(text('#modal').includes(Number(full.smooth).toLocaleString('en-US'))&&text('#modal').includes('dark reflective optical glass'),'Normal and glass counts')
        close()
        cmd('fine')
        await frames();await frames()
        need(!active('[data-do="fine"]')&&text('.quality-count')===compact,'Lighter mesh restored')
        need($('#view-axis').value==='free','Restoring light mesh resets close-up')
    }
    section('Twelve external models and 321 allocations')
    key('2')
    need(!$('#lineage').hidden,'Keyboard engineering')
    need($$('#chart rect[data-year]').length===29,'29 graph positions')
    const chartYear=(i)=>field('#lineage input.year-input',i)
    for(let i=0;i<29;i++){
        chartYear(i)
        const t=Number(text('#lineage output'))
        need(t===(i===0?2026:2020+10*i),'Epoch index '+i)
        const rows=$$('#list [data-system]')
        need(rows.length===36&&rows.every(q=>q.title.includes(' t')),'36 system records at '+t)
        need(text('#era-stats')&&!text('#era-stats').includes('NaN'),'Engineering metrics '+t)
    }
    click('#list [data-system="20"]')
    need(active('[data-measure="room"]'),'Selecting a system plots its own mass')
    cmd('log-scale')
    need(active('[data-do="log-scale"]'),'Logarithmic axis')
    for(const measure of ['room','tonnes','metres','electricMW','idleWasteMW','radiating_km2']){
        click(`[data-measure="${measure}"]`)
        need(!/NaN|Infinity/.test($('#chart').innerHTML),'Finite graph '+measure)
    }
    click('#chart rect[data-year="2026"]')
    need(text('#lineage output')==='2026','Click on chart for baseline')
    need(text('#history-here').includes('No dedicated allocation'),'Absent system in 2026')
    chartYear(28)
    cmd('history-info')
    need(text('.balance-answers').includes('1.32 km²'),'Idle radiator study')
    field('#heat-factor',2)
    need(text('.balance-answers').includes('2.64 km²'),'Power doubles radiator area')
    field('#heat-temp',800)
    need(!text('.balance-answers').includes('2.64 km²'),'Variable radiator temperature')
    cmd('reach-hull')
    need($('#fleet').dataset.mode==='cut'&&text('#spec .eyebrow b')==='20','Flagship link')
    section('29 dates, 1,044 system states, six chart series and heat study')
    key('3')
    const mapYear=(i)=>field('#stars input.year-input',i)
    need(!$('#stars').hidden&&$$('#list .port').length===357,'357 systems including pending')
    need(text('.point-spec h2')==='Rán','Rán selection')
    need(text('.itinerary').includes('Sirius'),'Founding route')
    await content('#sky')
    click('#starDetails [data-do="details"]')
    need(text('#modal').includes('8,697,472'),'Pre/post Rán census')
    click('#modal [data-port="32263"]')
    need(text('.point-spec h2')==='Sirius','Clickable parent')
    click('#starDetails [data-do="details"]')
    need(text('#modal').includes('14,578,001'),'Pre/post Sirius census')
    close()
    cmd('pending');need($$('#list .port').length===260,'Commissioned systems')
    cmd('pending')
    field('#country','Neutral yards','change')
    need($$('#list .port').length>0&&$$('#list .port').length<357,'Polity filter')
    field('#country','all','change')
    field('#search','16496');need($$('#list .port').length===1,'HYG ID search')
    field('#search','ran')
    need($$('#list .port').some(a=>a.dataset.port==='16496'),'Accent-insensitive search')
    click('#list [data-port="16496"]')
    mapYear(0)
    need($$('#list .port').length===1&&text('.point-spec h2')==='Sol','Sol only at baseline')
    for(let i=0;i<29;i++){
        mapYear(i)
        const n=$$('#list .port').length
        const summary=$$('.map-summary .stat strong')
        need(Number(summary[0].textContent)+Number(summary[1].textContent)===n,'Census reconciles at row '+i)
    }
    cmd('scenarios')
    need($$('.run-bars>div').length===5&&text('#modal').includes('CC BY-SA 4.0'),'Five controls and license')
    close()
    cmd('focus');await content('#sky')
    click('#mapTools [data-do="reset"]')
    section('Founding links, census, controls and political filters')
    key('1');mode('hull')
    if(checkLoss){
        const supported=$('#model canvas').getContext('webgl2')?.getExtension('WEBGL_lose_context')
        if(supported){
            supported.loseContext()
            for(let i=0;i<30&&$('#model').dataset.renderer!=='Canvas 2D';i++)await frames()
            need($('#model').dataset.renderer==='Canvas 2D','Automatic graphics fallback')
            await content()
            section('WebGL context loss')
        }
    }
    return {total,reports,checks}
}
