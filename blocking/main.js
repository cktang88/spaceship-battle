import {Vector3 as V} from 'three'
import {Take} from './scene.js'
import {Display,clamp,distance} from './draw.js'
import {measure,principal} from './tracking.js'
import {flightGroups} from './flights.js'

const $=s=>document.getElementById(s)
const data=JSON.parse($('archive').textContent)
$('archive').remove()
const {clips}=data
const main=new Display($('plot')),small=new Display($('inset'),true)
const fmt=n=>String(Math.floor(n)).padStart(2,'0')
const time=f=>fmt(f/1440)+':'+fmt((f/24)%60)+':'+fmt(f%24)
const pos=f=>fmt(f/24)+':'+fmt(f%24)
const percent=p=>(p*100)+'%'
const end=9215
const atCue=c=>clamp(Math.round(c.cue*24-.5),0,c.count-1)
const state={mode:'orbit',back:'orbit',turn:0,pitch:0,zoom:1,pan:new V(),follow:null,field:false,grid:true,routes:true,fire:true,group:-1,camera:true,tags:true,lit:true}
let playing=false,loop=false,take=null,idx=-1,frame=0,speed=1,base=0,since=0
let raf=0,queue=false,lastDrawn=-1,currentChapter=''
const set=(id,text)=>{if($(id).textContent!==text)$(id).textContent=text}
const pressed=(id,b)=>$(id).setAttribute('aria-pressed',String(b))
const previewOnly=clips.some(c=>c.study)
const blocks=new Map()
let segments=[]
const shotFor=f=>clips.findIndex(c=>c.start<=f&&f<c.start+c.count)
function buildStrip(){
    const tones=['#293842','#213540','#302f38','#352d31','#302f43','#333334','#283841']
    for(const c of clips){
        if(!blocks.has(c.chapter)){
            const item=document.createElement('div')
            item.textContent=c.chapter
            $('chapters').append(item)
            blocks.set(c.chapter,{frames:0,item})
        }
        const s=blocks.get(c.chapter)
        s.frames+=c.count
        s.item.style.width=percent(s.frames/(end+1))
        const div=document.createElement('div')
        div.style.width=percent(c.count/(end+1))
        div.style.setProperty('--swatch',tones[blocks.size-1])
        div.textContent=c.slug
        $('takes').append(div)
        segments.push(div)
    }
}
function dirty(){
    queue=true
    if(!raf)raf=requestAnimationFrame(draw)
}
function readings(){
    const r=state.reading=measure(take,state.follow)
    $('trackInfo').hidden=!r||state.mode==='lens'
    set('trackSubject',r?'Release contact':'Follow subject')
    if(!r)return
    $('trackInfo').style.setProperty('--tone',r.a.colour)
    set('trackName',r.a.label)
    set('trackRange',r.range===undefined?'—':distance(r.range))
    set('trackSpeed',r.speed===undefined?'—':distance(r.speed)+'/s')
    set('trackDrift',r.info)
}
function follow(actor){
    closeLayers()
    state.follow=take.flights.follow(actor)||null
    state.pan.setScalar(0)
    $('readout').hidden=true
    dirty()
}
function choose(){
    if(take.clip.id!==48)follow(state.follow?null:principal(take,state.group))
}
function draw(now){
    raf=0
    if(playing){
        const elapsed=Math.max(0,now-since)*speed*.024
        let next=base+Math.floor(elapsed)
        const c=take.clip
        if(loop)next=c.start+(next-c.start)%c.count
        else if(next>end){next=end;setPlay(false)}
        if(next!==frame)seek(next,false)
    }
    if(queue||lastDrawn!==frame){
        readings()
        main.paint(take,state,playing)
        small.paint(take,state,playing)
        if(state.mode!=='lens')set('coords',state.mode==='plan'?'TOP  /  +Y':('AZ '+Math.round((main.az+720)%360)+'°   EL '+Math.round(main.el)+'°'))
        lastDrawn=frame
        queue=false
    }
    if(playing&&!raf)raf=requestAnimationFrame(draw)
}
function resetClock(){
    since=performance.now()
    base=frame
}
function setPlay(b){
    if(b&&frame===end&&!loop)seek(0)
    playing=b
    $('play').querySelector('use').setAttribute('href',b?'#i-pause':'#i-play')
    $('play').title=(b?'Pause':'Play')+' (Space)'
    $('play').setAttribute('aria-label',b?'Pause':'Play')
    $('readout').hidden=true
    resetClock()
    dirty()
}
function reset(includingField=true){
    take.flights.follow(null)
    state.zoom=1;state.turn=0;state.pitch=0;state.pan.setScalar(0);state.follow=null
    if(includingField)state.field=false
    pressed('field',state.field)
    $('readout').hidden=true
}
function controls(){
    const dark=take.clip.id===48, lens=state.mode==='lens'
    for(const id of ['orbit','plan','lens']){
        pressed(id,state.mode===id)
        $(id).disabled=dark
    }
    $('swap').disabled=dark
    $('block').classList.toggle('through',lens)
    $('block').classList.toggle('dark',dark)
    $('black').hidden=!dark
    $('lightSwitch').hidden=dark||lens
    $('lensTools').hidden=dark||!lens
    pressed('lit',state.lit)
    pressed('fleet',!state.lit)
    pressed('lightSwitch',state.lit)
    $('lightSwitch').querySelector('use').setAttribute('href',state.lit?'#i-sun':'#i-fleet')
    $('lightSwitch').querySelector('span').textContent=state.lit?'Lit':'Fleet'
    $('lightSwitch').title=state.lit?'Switch to fleet colours (K)':'Switch to staged light (K)'
    set('smallTitle',dark?'Title card':lens?'Camera map':'Viewfinder')
    set('gate',dark?'Hold':lens?(state.back==='plan'?'Top':'Orbit'):'2.39 ∶ 1')
    $('plot').setAttribute('aria-label',dark?'End title':lens?'Through the shot camera':'3D blocking map. Drag to orbit, shift and drag to pan, scroll to zoom. Keyboard controls in Guide.')
    $('plot').setAttribute('aria-description',take.clip.action)
    $('readout').hidden=true
}
function updateShot(){
    const c=take.clip
    const dark=c.id===48
    state.group=-1
    const list=$('flightGroup')
    const options=Array.from(take.flights.present).sort((a,b)=>a-b)
    $('formation').hidden=!options.length
    list.replaceChildren(new Option('All drone paths','-1'))
    for(const key of options){
        const title=key===11&&c.id===19?'Vane column':flightGroups[key]
        list.add(new Option(title,String(key)))
    }
    set('slate','SHOT '+c.slug);set('chapter',c.chapter)
    set('duration',(c.count/24)+' s')
    set('name',c.name)
    set('move',c.move)
    set('note',c.note)
    set('subject',c.subject)
    set('eventTime','+'+pos(atCue(c)))
    $('cue').querySelector('span').textContent=c.point
    $('cue').title='Jump to '+time(c.start+atCue(c))+' (C)'
    set('travel',dark?'—':distance(c.km))
    set('inside','Shot '+c.slug)
    $('shotRange').max=c.count-1
    $('mark').style.left=percent(atCue(c)/(c.count-1))
    $('prev').disabled=idx===0
    $('next').disabled=idx===clips.length-1
    const sys=c.id===46?'Sirius':c.id===50?'Shepherd':dark?'End':'Rán'
    set('system',sys)
    $('place').title=c.id>48?'Prologue date in 2300':c.id===16?'Station seconds at 64 fps':'Station seconds from the reserve inspection'
    for(const [i,b] of segments.entries())b.classList.toggle('active',i===idx)
    if(currentChapter!==c.chapter){
        currentChapter=c.chapter
        for(const [title,group] of blocks)group.item.classList.toggle('active',title===c.chapter)
    }
    $('rail').scrollTop=0
    controls()
}
function countFlights(){
    const by=take.flights.byGroup
    const count=state.group<0?by.reduce((a,b)=>a+b,0):by[state.group]
    set('flightCount',count.toLocaleString('en-GB')+(count===1?' path':' paths'))
}
function seek(f,manual=true){
    frame=clamp(Math.round(f),0,end)
    const next=shotFor(frame)
    if(next!==idx){
        idx=next
        take=new Take(idx,data)
        reset(false)
        updateShot()
    }
    const c=take.clip
    const local=frame-c.start
    take.place(local)
    if(!$('formation').hidden)countFlights()
    set('tc',time(frame))
    set('local',pos(local))
    $('begin').disabled=frame===0
    $('back').disabled=$('backSmall').disabled=frame===0&&!loop
    $('nextFrame').disabled=$('forwardSmall').disabled=frame===end&&!loop
    $('shotRange').value=local
    $('shotRange').style.setProperty('--q',percent(local/(c.count-1)))
    $('shotRange').setAttribute('aria-valuetext','Shot '+c.slug+', frame '+(local+1)+' of '+c.count)
    $('cut').value=frame
    $('cut').setAttribute('aria-valuetext',time(frame)+', shot '+c.slug+' '+c.name)
    $('head').style.left=percent(frame/end)
    const dark=c.id===48
    set('mm',dark?'—':take.mm.toFixed(1)+' mm')
    set('fov',dark?'—':take.fov.toFixed(1)+'°')
    set('roll',dark?'—':(take.roll>0?'+':'')+take.roll.toFixed(1).replace('-','−')+'°')
    const t=take.stationTime
    set('clock',c.id===49?'11 Jul':c.id===50?'28 Jul':c.id===51?'03 Aug':dark?'Hold':'T+'+t.toFixed(2)+' s')
    set('tinyClock',$('clock').textContent)
    if(manual){
        resetClock()
        dirty()
    }
}
function jump(f){setPlay(false);seek(f)}
function changeShot(d){seek(clips[clamp(idx+d,0,clips.length-1)].start)}
function view(mode){
    if(take.clip.id===48)return
    if(mode==='lens'&&state.mode!=='lens')state.back=state.mode
    state.mode=mode
    closeLayers()
    controls()
    dirty()
}
function toggleLens(){view(state.mode==='lens'?state.back:'lens')}
function lightMode(lit){
    if(take.clip.id===48||state.lit===lit)return
    state.lit=lit
    controls()
    dirty()
}
function toggleField(){
    if(state.mode==='lens')return
    state.field=!state.field
    reset(false)
    dirty()
}
function resetMap(){if(state.mode!=='lens'){reset();dirty()}}
function zoom(mult){
    if(state.mode==='lens'||take.clip.id===48)return
    const old=state.zoom
    state.zoom=clamp(old*mult,.00012,5000)
    if(main.size<=.04001&&mult<1||main.size>=749.99&&mult>1)state.zoom=old
    $('readout').hidden=true
    dirty()
}
function closeLayers(){
    $('layers').hidden=true
    $('options').setAttribute('aria-expanded','false')
}
function toggleLoop(){
    loop=!loop
    pressed('loop',loop)
    seek(frame)
}
function step(f){
    let at=frame+f
    if(loop){
        const c=take.clip
        at=c.start+(at-c.start+c.count)%c.count
    }
    jump(at)
}
$('play').onclick=()=>setPlay(!playing)
$('prev').onclick=()=>changeShot(-1)
$('next').onclick=()=>changeShot(1)
$('back').onclick=$('backSmall').onclick=()=>step(-1)
$('nextFrame').onclick=$('forwardSmall').onclick=()=>step(1)
$('begin').onclick=()=>jump(0)
$('loop').onclick=toggleLoop
$('rate').onchange=()=>{speed=Number($('rate').value);resetClock()}
$('shotRange').oninput=e=>jump(take.clip.start+Number(e.target.value))
$('cut').oninput=e=>jump(Number(e.target.value))
$('cue').onclick=()=>jump(take.clip.start+atCue(take.clip))
$('orbit').onclick=()=>view('orbit')
$('plan').onclick=()=>view('plan')
$('lens').onclick=()=>view('lens')
$('swap').onclick=toggleLens
$('lit').onclick=()=>lightMode(true)
$('fleet').onclick=()=>lightMode(false)
$('lightSwitch').onclick=()=>lightMode(!state.lit)
$('trackSubject').onclick=choose
$('release').onclick=()=>follow(null)
$('field').onclick=toggleField
$('home').onclick=resetMap
$('zin').onclick=()=>zoom(.72)
$('zout').onclick=()=>zoom(1/.72)
$('options').onclick=()=>{
    const open=$('layers').hidden
    $('layers').hidden=!open
    $('options').setAttribute('aria-expanded',String(open))
}
let pointerChoice=false
$('flightGroup').onpointerdown=()=>{pointerChoice=true}
$('flightGroup').onblur=()=>{pointerChoice=false}
$('flightGroup').onchange=e=>{
    state.group=Number(e.target.value)
    if(state.follow)follow(null)
    countFlights()
    if(pointerChoice)e.target.blur()
    dirty()
}
for(const [layer,key] of [['Camera','camera'],['Routes','routes'],['Fire','fire'],['Tags','tags'],['Grid','grid']]){
    $('show'+layer).onchange=e=>{state[key]=e.target.checked;dirty()}
}
document.addEventListener('pointerdown',e=>{
    if(!$('options').contains(e.target)&&!$('layers').contains(e.target))closeLayers()
})
$('cut').addEventListener('pointermove',e=>{
    if(e.pointerType==='touch')return
    const rect=$('cut').getBoundingClientRect()
    const x=clamp(e.clientX-rect.left,0,rect.width)
    const f=Math.round(end*x/rect.width),c=clips[shotFor(f)]
    const hover=$('hover')
    hover.hidden=false
    hover.textContent=c.slug+'  '+c.name+'  ·  '+time(f)
    hover.style.left=clamp(x-hover.offsetWidth*.5,0,Math.max(0,rect.width-hover.offsetWidth))+'px'
})
$('cut').onpointerleave=()=>$('hover').hidden=true

function modal(d){
    setPlay(false)
    closeLayers()
    if(!d.open)d.showModal()
}
function guide(){
    $('legal').textContent=data.licenses
    modal($('guide'))
}
function fillLibrary(){
    const cards=$('cards')
    if(cards.childElementCount)return
    for(const [title] of blocks){
        const label=document.createElement('h3')
        label.textContent=title
        cards.append(label)
        const group=document.createElement('section')
        cards.append(group)
        clips.forEach((c,i)=>{
            if(c.chapter!==title)return
            const btn=document.createElement('button')
            const pic=new Image()
            pic.alt=''
            if(c.img)pic.src='data:image/jpeg;base64,'+c.img
            pic.decoding='async'
            const head=document.createElement('small')
            head.textContent=c.slug
            const tc=document.createElement('span')
            tc.textContent=time(c.start)
            head.append(tc)
            const name=document.createElement('b')
            name.textContent=c.name
            btn.append(pic,head,name)
            btn.id='jump'+i
            btn.dataset.match=[c.slug,c.chapter,c.name,c.action,c.subject,c.note,c.point,c.move].join(' ').toLowerCase()
            btn.title='Open '+c.slug+' at '+time(c.start+c.at)+' · '+c.move
            btn.onclick=()=>{
                $('library').close()
                jump(c.start+c.at)
            }
            group.append(btn)
        })
    }
}
function filter(){
    const words=$('query').value.trim().toLowerCase().split(/\s+/)
    const match=n=>n.normalize('NFD').replace(/[\u0300-\u036f]/g,'')
    const active=words.map(match)
    let count=0
    for(const group of $('cards').querySelectorAll('section')){
        let shown=0
        for(const btn of group.children){
            btn.hidden=!active.every(k=>match(btn.dataset.match).includes(k))
            if(!btn.hidden)shown++
        }
        group.hidden=group.previousElementSibling.hidden=!shown
        count+=shown
    }
    set('found',count===0?'No shots found':count+' shot'+(count===1?'':'s'))
}
function showLibrary(){
    fillLibrary()
    $('query').value=''
    filter()
    for(let i=0;i<clips.length;i++)$('jump'+i).setAttribute('aria-current',String(i===idx))
    set('study',previewOnly?'Study frames · opens at the selected frame':'Opens at the selected frame')
    modal($('library'))
    $('jump'+idx).scrollIntoView({block:'center'})
}
$('query').oninput=filter
$('query').onkeydown=e=>{
    if(e.key==='Enter')$('cards').querySelector('section:not([hidden]) button:not([hidden])')?.click()
}
$('index').onclick=showLibrary
$('help').onclick=$('keyHelp').onclick=guide
$('closeList').onclick=()=>$('library').close()
$('closeGuide').onclick=()=>$('guide').close()
for(const d of [$('library'),$('guide')])d.addEventListener('click',e=>{
    const b=d.getBoundingClientRect()
    if(e.target===d&&(e.clientX<b.left||e.clientX>b.right||e.clientY<b.top||e.clientY>b.bottom))d.close()
})
if(!document.fullscreenEnabled)$('full').hidden=true
$('full').onclick=async()=>{
    try{if(document.fullscreenElement)await document.exitFullscreen();else await document.documentElement.requestFullscreen()}
    catch{$('full').hidden=true}
}
document.addEventListener('fullscreenchange',()=>{$('full').title=document.fullscreenElement?'Exit fullscreen':'Fullscreen';dirty()})

// The rig itself remains locked to its recorded camera. All orbit, pan and
// zoom input changes the observer camera only.
const pointers=new Map()
let gesture=null
function panorama(dx,dy){
    const m=take.map.matrixWorld
    state.pan.addScaledVector(new V().setFromMatrixColumn(m,0),-dx/main.scale)
    state.pan.addScaledVector(new V().setFromMatrixColumn(m,1),dy/main.scale)
}
function pinch(){
    const [a,b]=pointers.values()
    return {x:(a.x+b.x)*.5,y:(a.y+b.y)*.5,span:Math.max(1,Math.hypot(a.x-b.x,a.y-b.y))}
}
function moveHover(e){
    const note=$('readout')
    if(playing||e.pointerType==='touch'||state.mode==='lens'||take.clip.id===48){note.hidden=true;return}
    const r=$('plot').getBoundingClientRect()
    const x=e.clientX-r.left,y=e.clientY-r.top
    const hit=main.near(x,y)
    $('plot').style.cursor=hit?'pointer':''
    if(!hit){note.hidden=true;return}
    const a=hit.a,p=a.center
    note.hidden=false
    const span=a.span&&!a.split?'   '+distance(a.span*a.node.scale.x):''
    note.textContent=a.label+span+'\nX '+p.x.toFixed(2)+'  Y '+p.y.toFixed(2)+'  Z '+p.z.toFixed(2)+' km'
    note.style.left=clamp(x+15,4,r.width-note.offsetWidth-4)+'px'
    note.style.top=(y+note.offsetHeight+16<r.height?y+14:y-note.offsetHeight-14)+'px'
}
const plot=$('plot')
plot.onpointerdown=e=>{
    if(state.mode==='lens'||take.clip.id===48||e.button>2)return
    $('readout').hidden=true
    plot.setPointerCapture(e.pointerId)
    pointers.set(e.pointerId,{x:e.clientX,y:e.clientY})
    if(pointers.size===1)gesture={pan:e.button!==0||e.shiftKey||state.mode==='plan',startX:e.clientX,startY:e.clientY,moved:false}
    else if(gesture)gesture.moved=true
}
plot.onpointermove=e=>{
    if(!pointers.has(e.pointerId))return moveHover(e)
    const pair=pointers.size===2?pinch():null
    const old=pointers.get(e.pointerId)
    pointers.set(e.pointerId,{x:e.clientX,y:e.clientY})
    if(!gesture)return
    if(pair){
        const next=pinch()
        panorama(next.x-pair.x,next.y-pair.y)
        zoom(pair.span/next.span)
    }else{
        const dx=e.clientX-old.x,dy=e.clientY-old.y
        if(Math.hypot(e.clientX-gesture.startX,e.clientY-gesture.startY)>3)gesture.moved=true
        if(!gesture.moved)return
        if(gesture.pan)panorama(dx,dy)
        else{
            state.turn=(state.turn-dx*.33)%360
            state.pitch=clamp(state.pitch+dy*.24,-85-take.clip.view[1],85-take.clip.view[1])
        }
    }
    dirty()
}
function up(e){
    if(!pointers.has(e.pointerId))return
    pointers.delete(e.pointerId)
    if(pointers.size===0){
        if(gesture&&!gesture.moved&&e.type==='pointerup'){
            const r=plot.getBoundingClientRect()
            const hit=main.near(e.clientX-r.left,e.clientY-r.top)
            if(hit){
                const same=hit.a===state.follow||hit.a.code!==undefined&&hit.a.code===state.follow?.code
                follow(same?null:hit.a)
            }
        }
        gesture=null
    }
}
plot.onpointerup=plot.onpointercancel=plot.onlostpointercapture=up
plot.onpointerleave=()=>$('readout').hidden=true
plot.ondblclick=resetMap
plot.oncontextmenu=e=>e.preventDefault()
plot.addEventListener('wheel',e=>{
    if(state.mode==='lens'||take.clip.id===48)return
    e.preventDefault()
    zoom(Math.exp(clamp(e.deltaY*(e.deltaMode===1?.043:.0012),-.58,.58)))
},{passive:false})

document.addEventListener('keydown',e=>{
    if($('library').open||$('guide').open||e.metaKey||e.ctrlKey||e.altKey)return
    const key=e.key.toLowerCase()
    if(e.target instanceof HTMLSelectElement&&!(e.target===$('flightGroup')&&key==='d'))return
    if(e.target.type==='range'&&!e.shiftKey&&(key==='arrowleft'||key==='arrowright'))return
    if(e.target.type==='checkbox'&&key===' ')return
    if(key==='escape')closeLayers()
    else if(key===' ')setPlay(!playing)
    else if(key==='arrowleft')e.shiftKey?changeShot(-1):step(-1)
    else if(key==='arrowright')e.shiftKey?changeShot(1):step(1)
    else if(key==='home')jump(0)
    else if(key==='end')jump(end)
    else if(key==='i')toggleLoop()
    else if(key==='o')view('orbit')
    else if(key==='t')view('plan')
    else if(key==='l')toggleLens()
    else if(key==='k')lightMode(!state.lit)
    else if(key==='b')$('showFire').click()
    else if(key==='d')choose()
    else if(key==='r')resetMap()
    else if(key==='f')toggleField()
    else if(key==='+'||key==='=')zoom(.75)
    else if(key==='-')zoom(4/3)
    else if(key==='c')$('cue').click()
    else if(key==='g')showLibrary()
    else if(key==='?')guide()
    else return
    e.preventDefault()
})
function visit(){
    // Optional launch bookmark such as #40 or #P3:72. Local frames are
    // zero-based at 24 fps. Opening without a hash selects the flank.
    const [key,local]=location.hash.slice(1).split(':')
    const c=clips.find(c=>c.slug===key.toUpperCase()||c.id===Number(key))||clips.find(c=>c.id===22)
    jump(c.start+(local!=null&&Number.isFinite(+local)?clamp(+local,0,c.count-1):atCue(c)))
}
buildStrip()
visit()
addEventListener('hashchange',visit)
const observer=new ResizeObserver(dirty)
observer.observe(plot)
observer.observe($('inset'))
document.fonts.ready.then(dirty)
addEventListener('resize',dirty)
document.addEventListener('visibilitychange',()=>{if(document.hidden&&playing)setPlay(false)})

