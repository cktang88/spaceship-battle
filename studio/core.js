import {unzlibSync,strFromU8} from 'fflate'
import {restoreGLB} from './packing.js'
export const $=s=>document.querySelector(s), $$=s=>Array.from(document.querySelectorAll(s))
const node=$('#payload'), packed=JSON.parse(node.textContent)
node.remove()
export function unpack(k){
    const b=atob(packed[k]??document.getElementById(k).textContent), ar=new Uint8Array(b.length)
    for(let j=0;j<b.length;j++)ar[j]=b.charCodeAt(j)
    const bytes=unzlibSync(ar)
    return ['atlas','plate','marks'].includes(k)?bytes:restoreGLB(bytes)
}
export const db=JSON.parse(strFromU8(unpack('atlas')))
delete packed.atlas
export const {ships,systems,bays,years,changes,census,populations,ports,sensitivity,launches}=db
export const shipBy=Object.fromEntries(ships.map(s=>[s.key,s]))
export const sysBy=Object.fromEntries(systems.map(s=>[s.id,s]))
export const portBy=Object.fromEntries(ports.map(s=>[s.id,s]))
export const families={Motion:'#89ccf0',Frame:'#b9c2d4',Power:'#fac078',Heat:'#f88978',Field:'#bc9ff2',Flight:'#96e3d0',Life:'#afd68a',Mind:'#e399c9',Sense:'#679deb'}
export const polities={'Solar Compact':'#ec8a6f','Rán Assembly':'#7fc8f9','Neutral yards':'#bfcf8d'}
export const emblems={'Rán Assembly':'ran','Solar Compact':'compact','Joint trust':'trust','Civil reserve':'civil','Neutral yards':'trust'}
export const hullColor={'Rán Assembly':'#84bee5','Solar Compact':'#df9175','Joint trust':'#c4c8cc','Civil reserve':'#f2ba75'}
export const idxByYear=y=>years.findIndex(d=>d.year===y)
const numbers=[]
export const fmt=(value,dp=0)=>{
    if(!numbers[dp])numbers[dp]=new Intl.NumberFormat('en-US',{maximumFractionDigits:dp})
    return numbers[dp].format(Number(value))
}
export const metric=(n,u='')=>Math.abs(n)>=1e9?fmt(n/1e9,2)+'B'+u:Math.abs(n)>=1e6?fmt(n/1e6,2)+'M'+u:Math.abs(n)>=1e4?fmt(n/1e3,1)+'k'+u:fmt(n,2)+u
export const mass=(t,dp=2)=>t===null?'Unlisted':t>=1e9?fmt(t/1e9,dp)+' Gt':t>=1e6?fmt(t/1e6,dp)+' Mt':t>=1e4?fmt(t/1e3,dp)+' kt':fmt(t,Math.max(dp,1))+' t'
export const length=m=>m>=1000?fmt(m/1000,3)+' km':fmt(m,3)+' m'
export const power=mw=>mw>=1e6?fmt(mw/1e6,3)+' TW':mw>=1e3?fmt(mw/1e3,3)+' GW':mw>=1?fmt(mw,2)+' MW':fmt(mw*1000)+' kW'
export const area=km=>km>=.01?fmt(km,km<1?4:3)+' km²':fmt(km*1e6,1)+' m²'
export const clamp=(x,lo,hi)=>Math.max(lo,Math.min(hi,x))
export const escape=s=>String(s).replaceAll('&','&amp;').replaceAll('<','&lt;').replaceAll('>','&gt;').replaceAll('"','&quot;')
export const pad=n=>String(n).padStart(2,'0')
export const normalize=s=>String(s).normalize('NFD').replace(/[\u0300-\u036f]/g,'').toLowerCase()
const paths={
    daylight:'M12 7a5 5 0 1 0 0 10 5 5 0 0 0 0-10ZM12 2v2m0 16v2M2 12h2m16 0h2M5 5l1.5 1.5m11 11L19 19M5 19l1.5-1.5m11-11L19 5',
    fleet:'M2 12 11 9l3-5h2l-1 4 6-2-5 5 6 3-5 1-4 5h-2l1-5-10-1zM4 5h4M2 8h4M4 18h3',
    lineage:'m12 3 10 5-10 5L2 8zM2 12l10 5 10-5M2 16l10 5 10-5',
    stars:'M5 9a2.5 2.5 0 1 0 0 5 2.5 2.5 0 0 0 0-5ZM15 3a2.5 2.5 0 1 0 0 5 2.5 2.5 0 0 0 0-5ZM18 15a3 3 0 1 0 0 6 3 3 0 0 0 0-6ZM7 10l6-3M7 13l8 4M16 8l1.7 7',
    info:'M12 3a9 9 0 1 0 0 18 9 9 0 0 0 0-18ZM12 10v6M12 7h.01',
    plus:'M12 5v14M5 12h14',minus:'M5 12h14',close:'M6 6l12 12M6 18 18 6',left:'m14.5 5-7 7 7 7',right:'m9.5 5 7 7-7 7',down:'m5 9 7 7 7-7',arrow:'M4 12h15m-6-6 6 6-6 6',
    list:'M3 5h2M3 12h2M3 19h2M9 5h12M9 12h12M9 19h12',
    cube:'m12 2 9 5v10l-9 5-9-5V7zM3 7l9 5 9-5M12 12v10',
    cut:'m5 9 11-6 5 3v10l-11 6-5-3zM5 9l5 3 11-6M10 12v10M2 5l10-4M1 9v8M13 19V9',
    scale:'M4 3v17h17M8 8h12v4H8zM8 15h8v2H8zM8 4h6',
    download:'M12 3v12M7 10l5 5 5-5M4 15v5h16v-5',
    reset:'M3 10a9 9 0 1 1 .5 6M3 4v6h6',focus:'M3 9V3h6M15 3h6v6M21 15v6h-6M9 21H3v-6M9 12h6M12 9v6',
    play:'M7 4v16l13-8z',pause:'M7 4h3v16H7zM14 4h3v16h-3z',
    eye:'M2 12Q12 -3 22 12Q12 27 2 12ZM12 9a3 3 0 1 0 0 6 3 3 0 0 0 0-6Z',
    orbit:'M12 7a5 5 0 1 0 0 10 5 5 0 0 0 0-10ZM2 16Q1 11 12 8Q26 4 21 11Q15 17 4 17ZM2 20v-4h4',
    name:'M3 18h9l5-9M17 4a2.5 2.5 0 1 0 0 5 2.5 2.5 0 0 0 0-5ZM3 14h6',
    globe:'M12 3a9 9 0 1 0 0 18 9 9 0 0 0 0-18ZM12 3c-6 5-6 13 0 18M12 3c6 5 6 13 0 18M3 12h18',
    search:'M10 3a7 7 0 1 0 0 14 7 7 0 0 0 0-14ZM15 15l6 6',
    diagonal:'M5 19 19 5m-12 0h12v12',
    clock:'M12 3a9 9 0 1 0 0 18 9 9 0 0 0 0-18ZM12 7v5l4 2',
    ran:'M12 2 2 20l10-6 10 6zM12 9l-2 4 2-1 2 1z',
    compact:'M12 2 4 9v7l8 6 8-6V9zM12 2v20M4 9l8 6 8-6',
    trust:'M12 3a9 9 0 1 0 0 18 9 9 0 0 0 0-18ZM1 16l22-8M12 7v10',
    civil:'m4 7 5-4h6l5 4v10l-5 4H9l-5-4zM4 10h16M4 14h16',
    expand:'M5 13V5h8M19 11v8h-8M5 5l6 6M19 19l-6-6',
    check:'m4 12 5 5L20 6'
}
export function icon(k,size=18){return `<svg aria-hidden="true" focusable="false" width="${size}" height="${size}" viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="1.6" stroke-linecap="round" stroke-linejoin="round"><path d="${paths[k]||paths.info}"/></svg>`}
export function button(action,key,label,txt='',state=undefined){
    return `<button data-do="${action}" class="${txt?'word-btn':'icon-btn'}" title="${escape(label)}" aria-label="${escape(label)}"${state!==undefined?` aria-pressed="${state}"`:''}>${icon(key)}${txt?`<span>${txt}</span>`:''}</button>`
}
export function stat(label,value,hint='',extra=''){
    return `<div class="stat" ${hint?`title="${escape(hint)}"`:''}><span class="eyebrow">${label}</span><strong>${value}</strong>${extra?`<small>${extra}</small>`:''}</div>`
}
export function seg(id,options,active){
    return options.map(([k,label,ico])=>`<button data-${id}="${k}" aria-pressed="${active===k}">${ico?icon(ico,16):''}${label}</button>`).join('')
}
export const state={
    page:'fleet',ship:'needle',fine:'',bay:'01',mode:'hull',compare:'razor',expanded:.37,
    time:2300, measure:'tonnes', logScale:false,port:16496, pending:true, nlabels:true, task:'', query:'',
    annotations:true, portLight:false, axis:'free', spin:false, auto:false, country:'all', mapAuto:false
}
export const fineNode=k=>document.getElementById('fine-'+k)
export const isFine=k=>state.mode==='hull'&&state.fine===k&&!!fineNode(k)
export const meshKey=k=>isFine(k)?'fine-'+k:k
export const meshStats=k=>isFine(k)?Object.fromEntries(Object.entries(fineNode(k).dataset).map(([name,n])=>[name,Number(n)])):{...shipBy[k],smooth:shipBy[k].smooth_triangles,glass:shipBy[k].glass_triangles}
export function ticker(year=state.time){
    const i=idxByYear(year)
    return `<div class="ticker">
      <div class="date-step">
       <button class="icon-btn" data-year-step="-1" aria-label="Earlier period" ${i<=0?'disabled':''}>${icon('left',16)}</button>
       <output>${year}</output>
       <button class="icon-btn" data-year-step="1" aria-label="Later period" ${i>=years.length-1?'disabled':''}>${icon('right',16)}</button>
      </div>
      <div class="track">
       <input class="year-input" type="range" min="0" max="${years.length-1}" step="1" value="${i}" aria-label="Year" aria-valuetext="${year}" style="--val:${100*i/(years.length-1)}%">
       <div class="periods">${[2026,2060,2100,2140,2180,2220,2260,2300].map(y=>`<button tabindex="-1" data-year="${y}" style="--at:${100*idxByYear(y)/(years.length-1)}%" class="${y===year?'on':''}">${y}</button>`).join('')}</div>
      </div>
      ${button('run-years',state.auto?'pause':'play',state.auto?'Pause timeline':'Play timeline','',state.auto)}
    </div>`
}
export function niceScale(pxPerUnit,maxPx=127){
    const v=maxPx/pxPerUnit, n=10**Math.floor(Math.log10(v))
    const dist=n*[5,2,1].find(k=>v/n>=k)
    return {dist, pixels:dist*pxPerUnit}
}
export function drawGrid(el){
    let seed=9461
    const rnd=()=>{seed=seed*16807%2147483647;return seed/2147483647}
    const canvas=document.createElement('canvas')
    canvas.width=1740;canvas.height=988
    const ctx=canvas.getContext('2d')
    for(let x=0;x<4000;x++){
        const r=rnd()**5, a=rnd(), y=rnd()
        const c=rnd()<.83?'197,222,254':'250,217,173'
        ctx.fillStyle=`rgba(${c},${.08+.49*r})`
        ctx.beginPath()
        ctx.arc(a*1740,y*988,.39+.71*r,0,Math.PI*2);ctx.fill()
        if(r>.87){
            const g=ctx.createRadialGradient(a*1740,y*988,0,a*1740,y*988,7)
            g.addColorStop(0,`rgba(${c},.18)`);g.addColorStop(1,`rgba(${c},0)`)
            ctx.fillStyle=g;ctx.fillRect(a*1740-7,y*988-7,14,14)
        }
    }
    el.append(canvas)
}
export function download(file,content,mime='application/octet-stream'){
    const url=URL.createObjectURL(new Blob([content],{type:mime}))
    const a=document.createElement('a')
    a.href=url;a.download=file;document.body.append(a);a.click();a.remove()
    setTimeout(()=>URL.revokeObjectURL(url),2000)
}
export function showDialog(title,body){
    $('#modal-label').textContent=title;$('#modal').innerHTML=body
    if(!$('#info').open)$('#info').showModal()
    $('#modal').scrollTop=0
}
export function closeDialog(){$('#info').close()}
export function notify(text){
    const n=$('#status')
    n.textContent=text
    n.classList.add('visible')
    clearTimeout(notify.end);notify.end=setTimeout(()=>n.classList.remove('visible'),2500)
}
