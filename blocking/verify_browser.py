"""Behavior tests kept separate so ordinary image checks stay cheap."""
from verify import read
def test(p,tick):
    d=read()
    table=[[c['start'],c['count'],c['slug']] for c in d['clips']]
    # All pose payloads decode. Batch DOM checks at one size to avoid making
    # one full-screen raster pass per key press.
    p.set_viewport_size(dict(width=640,height=675))
    info=p.evaluate("""table=>{
        const $=k=>document.getElementById(k), eq=(v,w,k)=>{if(v!==w)throw Error(k+' '+v+' expected '+w)}
        const go=f=>{$('cut').value=f;$('cut').dispatchEvent(new Event('input'))}
        const press=k=>$(k).click()
        const check=(e,v)=>eq($(e).getAttribute('aria-pressed'),String(v),e)
        eq(!!document.createElement('canvas').getContext('webgl'),false,'webgl')
        eq($('slate').textContent,'SHOT 22','Opening')
        const bad=[]
        for(const [index,[start,count,slug]] of table.entries()){
            go(start)
            eq($('slate').textContent,'SHOT '+slug,'Slug')
            eq(Number($('shotRange').value),0,'First frame')
            eq(Number($('shotRange').max),count-1,'Last frame')
            if(slug!=='48'&&!Number.parseFloat($('mm').textContent))throw Error('Focal length missing '+slug)
            press('cue')
            const frame=Number($('cut').value)
            if(frame<=start||frame>=start+count)throw Error('Cue outside '+slug)
            go(start+count-1)
            eq(+$('shotRange').value,count-1,'Final frame')
            if(document.body.scrollWidth>innerWidth+1)bad.push(slug)
        }
        press('begin')
        eq($('slate').textContent,'SHOT P1','Prologue')
        press('prev');press('next')
        eq($('slate').textContent,'SHOT P2','Shot stepping')
        press('loop');check('loop',true)
        press('back')
        eq(+$('shotRange').value,191,'Loop previous frame')
        press('nextFrame')
        eq(+$('shotRange').value,0,'Loop next frame')
        press('loop');check('loop',false)
        press('plan');check('plan',true)
        press('field');check('field',true)
        press('home');check('field',false)
        check('lightSwitch',true)
        press('lightSwitch');check('lightSwitch',false)
        press('lens');check('lens',true)
        eq($('lensTools').hidden,false,'Shading modes')
        check('fleet',true)
        press('lit');check('lit',true)
        press('fleet');check('lit',false)
        press('swap');check('plan',true)
        eq($('lensTools').hidden,true,'Shading modes closed')
        press('lightSwitch');check('lightSwitch',true)
        press('orbit');check('orbit',true)
        press('options')
        eq($('layers').hidden,false,'Layer menu')
        for(const id of ['showCamera','showTags','showGrid','showRoutes','showFire']){
            press(id);eq($(id).checked,false,id)
            press(id);eq($(id).checked,true,id)
        }
        press('options')
        press('index')
        eq(document.querySelectorAll('#cards button').length,51,'Index tiles')
        $('query').value='Blind side'
        $('query').dispatchEvent(new Event('input'))
        eq(document.querySelectorAll('#cards button:not([hidden])').length,1,'Search')
        document.querySelector('#cards button:not([hidden])').click()
        eq($('slate').textContent,'SHOT 23','Shot selection')
        eq($('library').open,false,'Index closed')
        press('help');eq($('guide').open,true,'Guide')
        press('closeGuide')
        eq($('guide').open,false,'Guide closed')
        press('begin')
        return {bad}
    }""",table)
    assert not info['bad'],info
    print('Verified shot decoding, stepping, loop, layers, lighting controls, search and guide',flush=True)
    flight_check=p.evaluate("""async table=>{
        const $=k=>document.getElementById(k), eq=(v,w,k)=>{if(v!==w)throw Error(k+' '+v+' expected '+w)}
        const next=()=>new Promise(r=>requestAnimationFrame(()=>requestAnimationFrame(()=>r(true))))
        const go=slug=>{
            $('cut').value=table.find(([,n,id])=>id===slug)[0]
            $('cut').dispatchEvent(new Event('input'))
            $('cue').click()
            eq($('flightGroup').value,'-1','Cleared formation')
        }
        const change=(id,n)=>{
            const select=$('flightGroup')
            select.value=String(id)
            select.dispatchEvent(new Event('change'))
            eq(select.value,String(id),'Formation exists')
            if(n)eq($('flightCount').textContent,n+' paths','Count '+id)
        }
        const key=k=>document.dispatchEvent(new KeyboardEvent('keydown',{key:k,bubbles:true,cancelable:true}))
        const readback=document.createElement('canvas')
        const pixels=readback.getContext('2d',{willReadFrequently:true})
        const fingerprint=()=>{
            const c=$('plot')
            if(readback.width!==c.width||readback.height!==c.height){
                readback.width=c.width
                readback.height=c.height
            }
            pixels.drawImage(c,0,0)
            const a=pixels.getImageData(0,0,c.width,c.height).data
            let h=0
            for(let i=0;i<a.length;i+=4)h=(h+a[i]*5+a[i+1]*3+a[i+2]*7)
            return h
        }
        go('19');change(11,366)
        go('23');change(7,93)
        go('41');change(10,516)
        go('22');await next()
        const count=$('flightCount').textContent, f=$('cut').value
        if(parseInt(count.replaceAll(',',''))<10000)throw Error('Expected both launches at the flank')
        const all=fingerprint()
        change(6,149);change(5,395);change(4,395);await next()
        const low=fingerprint()
        if(low===all)throw Error('Isolated formation invisible')
        key('b');await next()
        eq($('showFire').checked,false,'Firing layer shortcut')
        if(fingerprint()===low)throw Error('No fire on the flank')
        key('b');await next()
        eq(fingerprint(),low,'Firing layer restored')
        eq($('cut').value,f,'Formation filter altered clock')
        key('d');await next()
        if(!$('trackName').textContent.startsWith('Low flight ')||!$('trackSpeed').textContent.includes('/s'))throw Error('Follow flight')
        const actor=$('trackName').textContent
        key('ArrowRight');await next()
        eq($('trackName').textContent,actor,'Flight continuity')
        change(-1);await next()
        eq($('trackInfo').hidden,true,'Release flight')
        go('P1')
        eq($('formation').hidden,true,'No flights at the rack')
        return {count,actor}
    }""",table)
    print('Checked formation counts, isolation, weapons and contact tracking',flight_check,flush=True)
    result=p.evaluate("""async()=>{
        const $=k=>document.getElementById(k)
        const go=(id)=>$(id).click()
        const next=()=>new Promise(r=>requestAnimationFrame(r))
        const fire=k=>document.dispatchEvent(new KeyboardEvent('keydown',{key:k,bubbles:true,cancelable:true}))
        const f=()=>Number($('cut').value)
        fire('End');if(f()!==9215)throw Error('End key')
        fire('Home')
        go('cue')
        await next();await next()
        const preview=document.createElement('canvas')
        const pixels=preview.getContext('2d',{willReadFrequently:true})
        const image=()=>{
            const c=$('inset')
            preview.width=c.width
            preview.height=c.height
            pixels.drawImage(c,0,0)
            return pixels.getImageData(0,0,c.width,c.height).data
        }
        const lit=image(),t=f()
        const diff=()=>{
            const other=image()
            if(other.length!==lit.length)throw Error('Viewfinder size changed')
            let delta=0
            for(let k=0;k<other.length;k++)delta+=Math.abs(lit[k]-other[k])
            return delta/other.length
        }
        fire('k');await next()
        if(f()!==t||diff()<3||$('lightSwitch').getAttribute('aria-pressed')!=='false')throw Error('Fleet shading')
        fire('k');await next()
        if(f()!==t||diff()>.005)throw Error('Staged lighting was not restored. Mean channel change '+diff())
        fire('d');await next()
        if($('trackInfo').hidden||!$('trackName').textContent||!$('trackRange').textContent.includes('m'))throw Error('Tracker')
        if(!$('trackSpeed').textContent.includes('/s')||!$('trackDrift').textContent)throw Error('Tracker readings')
        fire('l');await next()
        if(!$('trackInfo').hidden||f()!==t)throw Error('Tracker moved camera')
        fire('l');await next()
        go('release');await next()
        if(!$('trackInfo').hidden)throw Error('Tracker release')
        fire('Home')
        fire('ArrowRight');if(f()!==1)throw Error('Next frame')
        fire('ArrowLeft');if(f()!==0)throw Error('Previous frame')
        fire(' ');await next();await next();await new Promise(r=>setTimeout(r,120));await next()
        fire(' ')
        if(f()<=0||$('play').getAttribute('aria-label')!=='Play')throw Error('Playback')
        return f()
    }""")
    print('Verified playback and keyboard. Advanced',result,'frames',flush=True)
    p.evaluate("""f=>{const c=document.getElementById('cut');c.value=f;c.dispatchEvent(new Event('input'));document.getElementById('cue').click()}""",
               next(start for start,n,id in table if id=='22'))
    viewport=[(320,685),(390,844),(700,375),(768,1024),(1024,768),(1280,720),(1440,900)]
    for w,h in viewport:
        p.set_viewport_size(dict(width=w,height=h))
        issues=p.evaluate("""()=>{
            const items=[]
            if(document.body.scrollWidth>innerWidth+2)items.push(['body',document.body.scrollWidth])
            for(const el of document.querySelectorAll('#mast button,#deck button,#mapTools button,#name,#drama,.values dd,#cue,#options,.tools button,#time,#inside,#tc,#finder .eyebrow,#lightSwitch,#formation,#flightCount')){
                const rect=el.getBoundingClientRect()
                if(!rect.width||!rect.height)continue
                if(rect.left<0||rect.right>innerWidth+1)items.push([el.id,rect.left,rect.right])
                if(el.scrollWidth>el.clientWidth+3)items.push([el.id||el.textContent,'overflow',el.scrollWidth-el.clientWidth])
            }
            return items
        }""")
        assert not issues,(w,h,issues)
    print('Validated controls between 320 and 1440 CSS pixels',flush=True)

