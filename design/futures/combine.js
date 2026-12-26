/* Independent interactive model for combined cases.
 * The core quantities are checked against history.py over all preset pairs.
 * Inputs are approved trial keys, up to two removed gates, a projection
 * delay floor in decades and an independent industrial-acceptance delay.
 */
function combine(DB,left='screen',right='screen',omit='',projectionDelay=0,yardDelay=0,second='') {
  const words=s=>s.split(' ').filter(Boolean);
  const tests=[DB.tests[left],DB.tests[right]];
  const G=DB.gates,N=Object.keys(G),R=Object.keys(DB.rooms).sort();
  const base=DB.runs.screen,B=DB.bench;
  const remove=new Set(tests.flatMap(t=>words(t.remove)));
  if(omit) remove.add(omit);
  if(second) remove.add(second);
  const grant=new Set(tests.flatMap(t=>words(t.grant)));
  const delay={project:projectionDelay,yards:yardDelay};
  for(const spec of tests){
    for(const next of words(spec.postpone)){
      const [key,v]=next.split(':');
      delay[key]=Math.max(delay[key]||0,Number(v));
    }
  }
  const d={},route={};
  function lag(){
    const late=Math.max(d.pressure-2140,d.seed-2130,0);
    return late>170?'off':String(10*Math.ceil(late/10));
  }
  for(const key of N){
    const g=G[key],p=words(g.needs).map(chunk=>chunk.split('/'));
    const choice=p.map(group=>group.reduce((a,b)=>d[a]<=d[b]?a:b));
    const input=Math.max(0,...choice.map(c=>d[c]));
    d[key]=Math.max(+g.earliest,input+Number(g.years))+(delay[key]||0);
    route[key]=choice.map((k,i)=>isFinite(d[k])?k:p[i].join('/')).join(' ');
    if(key==='ran'){
      const final=DB.transport[lag()][28];
      d[key]=Math.max(d[key],final[5]||Infinity,final[6]||Infinity);
    }
    if(remove.has(key)||(g.kind==='variant'&&!grant.has(key)))d[key]=Infinity;
  }
  const method=lag(),stream=DB.transport[method];
  const d0=g=>base.dates[g]||Infinity;
  const rows=DB.years.map((y,index)=>{
    const have=g=>d[g]<=y,frame=DB.epochs[y],standard=base.rows[index];
    const more=have('dense')?20:1,speed=have('rapid')?20:1;
    let kg=0,codes='';
    const substitutions=N.filter(g=>G[g].extra&&have(g));
    for(const id of R){
      const r=DB.rooms[id],m=Math.round(1000*r.steps[index][1]);
      const missing=words(r.gates).some(k=>d0(k)<=y&&!have(k));
      const substituted=substitutions.some(k=>words(G[k].extra).includes(id));
      if(m&&missing)kg+=m;
      codes+=m?(missing?'X':substituted?'V':'B'):'A';
    }
    const [ports,underway,offworld,ran,sirius]=stream[index];
    const T=y>=d0('highT')&&!have('highT')?Math.min(1000,+frame.hotK):+frame.hotK;
    return {trial:'custom',year:y,delay:method,
      qualified:N.filter(g=>G[g].kind!=='variant'&&have(g)).length,
      waiting:N.filter(g=>d0(g)<=y&&!have(g)).length,
      rooms:codes,unqualified_t:kg/1000,reference_t:standard.reference_t,
      ion_accel:standard.ion_accel/speed,ion_density_x:speed**2*more,
      ion_area_m2:standard.ion_area_m2/(speed**2*more),
      ion_speed_km_s:standard.ion_speed_km_s*speed,
      face_K:T,direct_km2:+frame.idleWasteMW/(.88*5.670374419e-8*(T**4-81)),
      coupon_stress_MPa:have('film')?4.8:144,ports,underway,offworld,ran,sirius};
  });
  const q=rows[28],at=k=>d[k]<=2300,year=k=>isFinite(d[k])?d[k]:'';
  const loss=at('loss')?.0045:.0035,scale=at('vault')?20:1;
  const grid=at('charger')?2000:100,eta=at('charger')?.999:.93;
  const cool=.88*5.670374419e-8*(q.face_K**4-81)*B.fitted_low/1000;
  const spare=307*Math.max(0,206-cool)/1000;
  const debit=B.installed_gross/(1-loss)-B.installed_brake*(1-loss);
  const peak=B.analytic*.9965/(1-loss);
  const heat=B.cover+spare+1000*loss*(B.installed_gross/(1-loss)+B.installed_brake);
  const date=stream[28],jets=at('rapid')?DB.runs.speed.end:base.end;
  const end={...jets,trial:'custom',ran_open:date[5]||'',sirius_open:date[6]||'',
    assembly:year('district'),accord:year('accord'),fare:year('fare'),
    loss_pct:loss*100,capacity_PJ:24*scale,rate_PW:3*scale,
    charged_PJ:Math.min(24*scale,72*3600*grid*eta/1e6),
    full_h:24*scale*1e6/(3600*grid*eta),dock_load_GW:206+grid*(1-eta),
    cool_GW:cool,deficit_TJ:spare,carrier_debit_PJ:debit,
    no_return_credit_PJ:B.installed_gross/(1-loss),carrier_heat_TJ:heat,
    carrier_peak_PW:peak,peak_heat_TW:peak*loss*1000,bank_margin_TJ:B.sound_bank-heat,
    pulse_margin_TW:9-peak*loss*1000,
    donor_over_GJ:B.hot+B.left-(at('parallel')?45:0)-B.limit,
    saddle_GN:base.end.saddle_GN*(at('volume')?.01:1),
    plasma_load_MPa:base.end.plasma_load_MPa/(at('spread')?2.5:1),
    plasma_area_m2:base.end.plasma_area_m2*(at('spread')?2.5:1)};
  // Keep unmet conditions visible even when an earlier one has already
  // changed the ending. Timings stand for requirements, never predictions.
  const findings=[];
  if(!at('stress')||!at('pair'))findings.push('No paired exchange is available.');
  else if(!at('project'))findings.push('A remote receiver must arrive by another route.');
  else if(!at('pressure')||!at('seed'))findings.push('The passenger network never starts.');
  else if(!at('ran'))findings.push('The two inhabited endpoints do not coexist by 2300.');
  else if(!at('district')||d.district>2250||!at('accord')||d.accord>2260)findings.push('The district or treaty misses its recorded date.');
  if(at('dual'))findings.push('The assumed second signer blocks the draw. The civil reserve is intact.');
  if(!at('reaction'))findings.push('The original carrier and terminal cannot exchange momentum with Edda.');
  if(at('plasma')){
    if(end.charged_PJ<end.plasma_input_PJ) findings.push('The alternative jet store cannot charge in 72 hours.');
    if(end.plasma_load_MPa>5) findings.push('The exposed plasma design fails the 5 MPa shoulder test.');
    else findings.push('Larger jet faces fit the load rule. Tankage and inertia remain open.');
  }
  if(!at('sight')||!at('shear'))findings.push('The paired gradient bearings lose a trusted reference.');
  if(!at('swarm'))findings.push('The moving launch feed lacks approval.');
  if(!at('loan')||!at('migrate'))findings.push('The borrowed cover cannot be maintained as filmed.');
  if(!at('horizon'))findings.push('The disposal sequence needs another sink.');
  if(!at('seal'))findings.push('The continuous facing lacks a qualification route.');
  if(!at('fare'))findings.push('The dry-fare approval misses the 2300 deadline.');
  if(end.carrier_heat_TJ>B.sound_bank||end.peak_heat_TW>9||cool<end.dock_load_GW)
    findings.push('The unchanged carrier fails at least one thermal limit.');
  if(end.donor_over_GJ<=0)findings.push('The injured Weir now has enough local thermal headroom.');
  if(!at('fusion'))findings.push('The mobile plant lacks its nominal fusion source.');
  if(at('volume'))findings.push('Direct volume traction changes the attachment load calculation.');
  if(!findings.length&&q.rooms.includes('X'))findings.push('The altered departments require a replacement design.');
  end.title=findings.length?'Reconsider the recorded sequence':'The critical dates can still fit';
  end.detail=findings.length?findings.slice(0,2).join(' '):'The changes have not removed a required date or crossed a tested threshold. Check local changes and the remaining assumptions before accepting the same sequence.';
  const present=N.filter(g=>G[g].kind!=='variant'||grant.has(g));
  const dates=Object.fromEntries(present.map(g=>[g,year(g)]));
  const path=Object.fromEntries(present.map(g=>[g,route[g]]));
  const focus=omit||second||(projectionDelay?'project':yardDelay?'yards':right!=='screen'?tests[1].focus:tests[0].focus);
  const extra=N.filter(g=>grant.has(g)&&!at(g));
  const title='Combined assumptions';
  const names=[...new Set(tests.filter(t=>t!==DB.tests.screen).map(t=>t.title))];
  for(const item of new Set([omit,second].filter(Boolean)))names.push('Remove '+G[item].name);
  if(projectionDelay)names.push('Projection delay ≥ '+projectionDelay+' y');
  if(yardDelay)names.push('Yard delay ≥ '+yardDelay+' y');
  const selected=R.find(i=>words(DB.rooms[i].gates).includes(focus)||words(G[focus].extra).includes(i));
  const spec={key:'custom',group:'Your trial',title,remove:[...remove].join(' '),
    postpone:Object.keys(delay).filter(k=>delay[k]).map(k=>k+':'+delay[k]).join(' '),
    grant:[...grant].join(' '),focus,room:selected||tests[0].room,
    question:'Can the same fleet still meet the deadline?',
    change:names.join(' · ')||'No changes to the production chronology.'};
  // Compare joint failure against single omissions, only when nothing
  // else changes. A baseline delay is also an intervention.
  let interaction=null;
  if(omit&&second&&omit!==second&&left==='screen'&&right==='screen'&&!projectionDelay&&!yardDelay){
    const ordinary=new Set([omit,second,...words(DB.sensitivity[omit].missing),...words(DB.sensitivity[second].missing)]);
    interaction=N.filter(g=>d0(g)<=2300&&!at(g)&&!ordinary.has(g));
  }
  return {dates,path,rows,end,spec,findings,extra,interaction};
}
if(typeof module!=='undefined'&&module.exports)module.exports=combine;
