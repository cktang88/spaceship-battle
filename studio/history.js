import {$,state,systems,sysBy,changes,years,families,stat,fmt,mass,power,area,pad,ticker,seg,icon,idxByYear} from './core.js'
const metricText=document.createElement('canvas').getContext('2d')
const measures={
    metres:['Length',v=>fmt(v)+' m'],
    tonnes:['Mass',mass],
    electricMW:['Power',power],
    idleWasteMW:['Heat',power],
    radiating_km2:['Radiators',area],
    room:['Bay mass',mass]
}
const names={metres:'Hull length', tonnes:'Reference mass',electricMW:'Available electricity',
    idleWasteMW:'Idle waste heat',radiating_km2:'Ideal radiating area',room:'Compartment mass'}
export const statesIn=y=>changes.filter(c=>c.year===y)
export function setupHistory(){
    $('#lineage').innerHTML=`
      <div class="history-scroll">
        <div class="title-row">
          <div class="heading"><div class="eyebrow accent"><span class="rule"></span>Flagship lineage · Sounding in 2300</div><h1>Ship evolution</h1></div>
          <button class="word-btn" data-do="history-info">${icon('info',16)}<span>Model notes</span></button>
        </div>
        <div id="era-stats" class="stats"></div>
        <div class="trend">
          <div class="trend-head"><div id="trendlabel" class="eyebrow"></div><div class="seg slim" id="measures"></div></div>
          <div id="chart"></div>
        </div>
        <div id="history-here"></div>
      </div>
      <div class="time-row">${ticker()}</div>`
}
export function plot(){
    const host=$('#chart');if(!host||state.page!=='lineage')return
    const list=changes.filter(x=>x.id===state.bay)
    const w=Math.max(270,host.clientWidth),h=Math.max(110,host.clientHeight)
    const at=idxByYear(state.time),sel=years[at]
    const [unit,fn]=measures[state.measure]
    const get=(d,i)=>state.measure==='room'?list[i].tonnes:d[state.measure]
    const values=years.map(get)
    const max=Math.max(...values)||1
    const positive=values.filter(v=>v>0)
    const useLog=state.logScale&&positive.length
    const floor=Math.floor(Math.log10(Math.min(...positive)))
    const ceiling=Math.max(floor+1,Math.ceil(Math.log10(max)))
    const zeros=values.includes(0)
    const c=state.measure==='room'?families[sysBy[state.bay].family]:'#f0b373'
    const x1=w-21,y0=14,y1=h-26
    const firstY=zeros?y1-17:y1
    const Y=v=>useLog?v>0?firstY-(firstY-y0)*(Math.log10(v)-floor)/(ceiling-floor):y1:y1-(y1-y0)*v/max
    const ytick=v=>v===0?'0':fn(v,1)
    const steps=w<460?[2026,2100,2200,2300]:w<800?[2026,2080,2140,2200,2260,2300]:[2026,2060,2100,2140,2180,2220,2260,2300]
    let ticks=(h<133?[0,.5,1]:[0,.25,.5,.75,1]).map(k=>k*max)
    if(useLog){
        ticks=zeros?[0]:[]
        const range=ceiling-floor
        const count=Math.max(2,Math.floor((firstY-y0)/23))
        const stride=Math.ceil(range/count)
        for(let k=floor;k<=ceiling;k+=stride)ticks.push(10**k)
        if((range%stride)*(firstY-y0)/range>=18)ticks.push(10**ceiling)
    }
    metricText.font='11px Plex, monospace'
    const widest=Math.max(...ticks.map(v=>metricText.measureText(ytick(v)).width))
    const x0=Math.max(w<600?49:65,Math.ceil(widest+13))
    const X=i=>x0+(x1-x0)*(years[i].year-2026)/274
    const pts=years.map((d,i)=>[X(i),Y(get(d,i))])
    const [x,y]=pts[at],path=pts.map(([x,y],i)=>`${i?'L':'M'}${x} ${y}`).join(' ')
    const axis=ticks.map(v=>`<path class="ruler" d="M${x0} ${Y(v)}H${x1}"/><text x="${x0-8}" y="${Y(v)+3}" text-anchor="end">${ytick(v)}</text>`).join('')
    const timeline=steps.map(yy=>{
        let xx=X(idxByYear(yy))
        return `<path class="grid" d="M${xx} ${y0}V${y1}"/><text x="${xx}" y="${h-5}" text-anchor="middle">${yy}</text>`
    }).join('')
    const line=pts.map(([u,v],i)=>`<circle class="datum" cx="${u}" cy="${v}" r="${i===at?4:2.15}" fill="${i===at?c:'#0c1119'}" stroke="${c}" stroke-width="1.2"/>`).join('')
    const target=pts.map(([u,v],i)=>{
        const a=i===0?x0-6:(pts[i-1][0]+u)/2,b=i===pts.length-1?x1+6:(pts[i+1][0]+u)/2
        return `<rect x="${a}" y="0" width="${b-a}" height="${h}" data-year="${years[i].year}"><title>${years[i].year} · ${fn(get(years[i],i))}</title></rect>`
    }).join('')
    const note=`${names[state.measure]} · ${fn(get(sel,at))} in ${state.time} · ${useLog?'logarithmic':'linear'} scale`
    $('#trendlabel').innerHTML=`<span class="spark" style="--tint:${c}"></span>${names[state.measure]} <b>${fn(get(sel,at))}</b><button data-do="log-scale" aria-pressed="${!!useLog}" title="Use a logarithmic vertical scale. Zero means no allocation." aria-label="Logarithmic scale">Log</button>`
    host.innerHTML=`<svg viewBox="0 0 ${w} ${h}" width="${w}" height="${h}" aria-label="${note}" role="img">
      <defs><linearGradient id="fadechart" x1="0" x2="0" y1="0" y2="1">
       <stop offset="0" stop-color="${c}" stop-opacity=".19"/><stop offset="1" stop-color="${c}" stop-opacity=".018"/>
      </linearGradient></defs>
      ${axis}${timeline}
      <path d="${path} L${x1} ${y1} L${x0} ${y1} Z" fill="url(#fadechart)"/>
      <path d="${path}" stroke="${c}" stroke-width="1.84" fill="none"/>
      <path d="M${x} ${y0} V${y1+4}" stroke="${c}" stroke-width="1" opacity=".7" stroke-dasharray="4 4"/>
      <circle cx="${x}" cy="${y}" r="9" fill="${c}" opacity=".23"/>
      ${line}
      <g class="hits">${target}</g>
     </svg>`
}
export function updateHistory(){
    if(!$('#lineage .history-scroll'))setupHistory()
    const d=years[idxByYear(state.time)], system=sysBy[state.bay],c=changes.find(x=>x.year===state.time&&x.id===state.bay)
    $('#era-stats').innerHTML=[
       stat('Length',fmt(d.metres)+' m'),stat('Mass',mass(d.tonnes),fmt(d.tonnes)+' t'),
       stat('Electricity',power(d.electricMW)),stat('Idle waste',power(d.idleWasteMW)),
       stat('Radiators',area(d.radiating_km2),'Ideal emitting area for the stated idle heat'),
       stat('Hot side',fmt(d.hotK)+' K')
    ].join('')
    $('#measures').innerHTML=seg('measure',Object.entries(measures).map(([key,value])=>[key,value[0]]),state.measure)
    const adjacent=changes.filter(y=>y.id===c.id)
    const prev=adjacent[idxByYear(state.time)-1],delta=c.tonnes-(prev?.tonnes||0)
    const trend=prev?`${delta>=0?'+':'−'}${mass(Math.abs(delta),3)} since ${prev.year}`:'Starting allocation'
    const tint=families[system.family],pct=fmt(c.percent,4)+'%'
    const chips=statesIn(state.time).map(x=>`<button class="stack-segment ${x.id===state.bay?'chosen':''}" data-system="${x.id}" title="${x.system} · ${fmt(x.percent,3)}%" aria-label="${x.system} · ${fmt(x.percent,3)}%" style="--tint:${families[x.family]};width:${x.percent}%" ${x.tonnes?'':'disabled'}></button>`).join('')
    $('#history-here').innerHTML=`<div class="chapter-row" style="--tint:${tint}">
       <div class="age-room">
         <div class="eyebrow"><b>${c.id}</b> <span class="spark"></span> ${c.family} / ${d.year}</div>
         <h2>${c.system}</h2>
         <p>${c.tonnes?c.phase:'No dedicated allocation at this date.'}</p>
       </div>
       <div class="age-value">
         <div class="eyebrow">${pct} of the hull</div>
         <h2 title="${fmt(c.tonnes,3)} t">${mass(c.tonnes,3)}</h2>
         <p>${trend}</p>
       </div>
       <div class="age-distribution">
         <div class="eyebrow">${d.activeBays} of ${systems.length} systems fitted</div>
         <div class="stack">${chips}</div>
         <button class="text-button" data-do="reach-hull">Inspect on Sounding ${icon('arrow',15)}</button>
       </div>
      </div>
      <div class="age-notes">
        <article><div class="eyebrow">Technology</div><p>${d.change}</p></article>
        <article><div class="eyebrow">Organization</div><p>${d.organization}</p></article>
        <article><div class="eyebrow">Decision authority</div><p>${d.authority}</p></article>
      </div>`
    plot()
}
