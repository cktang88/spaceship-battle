"""Local Playwright behavior, display and offline dependency checks for Atlas.html."""
import argparse, csv
from pathlib import Path
from playwright.sync_api import sync_playwright
from preview import HERE, browser, draw, frame, snap

# Measure the authored layout in each mode. Batch DOM work between browser
# renders so a width sweep on a CPU-only build need not spend a frame per test.
LAYOUT=r"""()=>{
    const $=q=>document.querySelector(q),$$=q=>Array.from(document.querySelectorAll(q))
    const go=q=>$(q).dispatchEvent(new MouseEvent('click',{bubbles:true}))
    const data=(attr,value)=>go('button[data-'+attr+'="'+value+'"]')
    const cur=q=>$(q)?.getBoundingClientRect()
    const findings=[]
    const which=el=>el.id||el.getAttribute('aria-label')||el.className||el.textContent.trim().slice(0,16)
    const audit=kind=>{
        const hidden=!!$('#main').inert
        if(hidden)throw Error('Mobile menu remained open')
        const selectors=[
            'header nav button','header .context','#mobile-selector button',
            'section:not([hidden]) .title-row button','section:not([hidden]) .title-row h1',
            'section:not([hidden]) .stage .controls > *','section:not([hidden]) .stage .map-key',
            'section:not([hidden]) #stageopts > *','section:not([hidden]) .ticker button',
            'section:not([hidden]) #spec .stat strong','section:not([hidden]) .stats .stat strong',
            'section:not([hidden]) .map-summary .stat strong','section:not([hidden]) .point-spec .stat strong',
            'section:not([hidden]) .trend-head button','section:not([hidden]) .text-button'
        ]
        const failures=[]
        for(const q of selectors)for(const el of $$(q)){
            const r=el.getBoundingClientRect()
            if(!r.width||!r.height)continue
            if(r.left<-1.5||r.right>innerWidth+1.5)failures.push([which(el),'outside',r.left|0,r.right|0])
            const diff=el.scrollWidth-el.clientWidth
            if(diff>3&&el.id!=='menu')failures.push([which(el),'overflow',diff])
        }
        for(const el of $$('section:not([hidden]) .stat strong')){
            const r=el.getBoundingClientRect()
            if(!r.width)continue
            const parent=el.parentElement.getBoundingClientRect()
            if(r.right>parent.right+4)failures.push([which(el),'stat too wide',Math.round(r.right-parent.right)])
        }
        if(document.body.scrollWidth>innerWidth+2)failures.push(['document','outside',document.body.scrollWidth])
        for(const q of ['.modelbox','.mapbox','#chart']){
            const r=cur(q)
            if(r?.width&&(r.width<200||r.height<88))failures.push([q,'too small',r.width,r.height])
        }
        const region=cur('section:not([hidden]) .title-row')
        if(region?.height>168)failures.push(['header','wrapped',region.height])
        if(failures.length)findings.push([kind,failures])
    }
    data('page','fleet')
    data('mode','hull')
    for(const k of ['sound','ark','gate','judge','dock']){
        data('ship',k);audit('hull '+k)
    }
    data('ship','sound');data('mode','compare');audit('compare')
    data('mode','cut');data('system','25');audit('lighter rail')
    data('system','11');audit('trunk')
    data('mode','launch');audit('release')
    data('page','lineage');audit('engineering')
    data('measure','radiating_km2');audit('radiators')
    for(let pass=0;pass<2;pass++){
        go('#trendlabel button')
        for(const m of ['tonnes','metres','room','radiating_km2','electricMW','idleWasteMW']){
            data('measure',m)
            const r=cur('#chart')
            for(const tick of $$('#chart text')){
                const t=tick.getBoundingClientRect()
                if(t.left<r.left-1||t.right>r.right+1)findings.push(['chart tick '+m,tick.textContent])
            }
        }
    }
    data('page','stars');audit('settlement')
    return findings
}"""
MOBILE=r"""()=>{
    const $=q=>document.querySelector(q)
    $('button[data-page="fleet"]').click()
    $('button[data-mode="hull"]').click()
    $('#menu').click()
    if(!$('#main').inert||$('#rail').inert||!document.body.classList.contains('menu-open'))throw Error('Mobile menu did not open')
    $('#rail [data-ship="needle"]').click()
    if($('#main').inert||!$('#rail').inert||$('#shipname').textContent!=='Gannet')throw Error('Mobile selection failed')
    $('#mobile-selector [data-step="1"]').click()
    if($('#shipname').textContent!=='Pharos')throw Error('Mobile stepping failed')
    $('button[data-page="stars"]').click()
    $('#menu').click()
    $('#search').value='tau ceti';$('#search').dispatchEvent(new Event('input',{bubbles:true}))
    $('#search').dispatchEvent(new KeyboardEvent('keydown',{bubbles:true,key:'Enter'}))
    if($('#main').inert||!$('#rail').inert||$('.point-spec h2').textContent!=='Tau Ceti')throw Error('Mobile search failed')
    return 'mobile controls pass'
}"""

def lighting(page,opts,soft):
    """Small visual and download regression run after a hull or shader change."""
    def inspect(tag):
        draw(page)
        page.wait_for_selector('#loading',state='hidden')
        draw(page)
        result=page.evaluate("""()=>{
            const canvas=document.querySelector('#model canvas')
            const view=document.createElement('canvas')
            view.width=240;view.height=110
            const ctx=view.getContext('2d')
            ctx.drawImage(canvas,0,0,240,110)
            const v=ctx.getImageData(0,0,240,110).data
            let count=0,sum=0,peak=0
            for(let i=0;i<v.length;i+=4){
                if(v[i+3]<120)continue
                const p=Math.max(v[i],v[i+1],v[i+2])
                sum+=p;peak=Math.max(peak,p);count++
            }
            const ui=document.querySelector('#stageopts').getBoundingClientRect()
            let contacts=0
            for(const node of document.querySelectorAll('#labels button')){
                const b=node.getBoundingClientRect()
                if(Math.min(b.right,ui.right)>Math.max(b.left,ui.left)&&
                   Math.min(b.bottom,ui.bottom)>Math.max(b.top,ui.top))contacts++
            }
            return {count,mean:Math.round(sum/Math.max(count,1)),peak,contacts}
        }""")
        print(tag,result,flush=True)
        # Coasting engines stay dark. A bright dot is not required when a
        # close study covers nothing but carbon-coated surfaces in shadow.
        assert result['count']>100 and result['mean']>8
        assert result['peak']>(38 if 'gannet' in tag or 'ran' in tag or 'stern' in tag or 'director' in tag else 90)
        assert result['contacts']==0
        if opts.images:snap(page,opts.images/(('soft-' if soft else 'webgl-')+tag+'.jpg'))
        return result
    def click(css):
        page.evaluate('q=>document.querySelector(q).click()',css)
    if opts.director:
        # Verify the camera crop and the separate material assignments
        # introduced with the two aft directors and escort throats.
        def select(name):
            page.select_option('#view-axis',label=name)
            draw(page)
            page.wait_for_selector('#loading',state='hidden')
            draw(page)
            assert page.locator('#view-axis option:checked').inner_text()==name
        def fine(key):
            assert page.get_attribute('[data-do="fine"]','aria-pressed')=='true'
            full=page.evaluate('k=>document.getElementById("fine-"+k).dataset',key)
            assert f"{int(full['triangles']):,}" in page.locator('.quality-count').inner_text()
        assert page.locator('#shipname').inner_text()=='Gannet'
        inspect('gannet-open')
        click('#list [data-ship="tender"]')
        inspect('weir-open')
        select('Thermal')
        fine('tender')
        assert page.is_disabled('[data-do="tags"]')
        inspect('weir-thermal')
        select('Stern')
        assert not page.is_disabled('[data-do="tags"]')
        inspect('weir-stern')
        assert all(k in page.locator('#labels').inner_text() for k in ('Alignment','Outer drive'))
        click('#list [data-ship="picket"]')
        select('Stern')
        inspect('shoal-stern')
        labels=page.locator('#labels').inner_text()
        assert 'Scan pupil' not in labels and 'Alignment' in labels and 'Outer drive' in labels
        click('#list [data-ship="sound"]')
        select('Director')
        fine('sound')
        inspect('director')
        if not soft:
            click('#stageopts [data-do="port-light"]')
            inspect('director-ran')
            click('#stageopts [data-do="port-light"]')
        select('Liner')
        inspect('sound-liner')
        select('Oblique')
        click('#stageopts [data-do="fine"]')
        draw(page)
        page.wait_for_selector('#loading',state='hidden')
        assert page.get_attribute('[data-do="fine"]','aria-pressed')=='false'
        click('#list [data-ship="picket"]')
        with page.expect_download() as wait:
            page.locator('#modelTools button[data-do="export"]').click()
        d=wait.value
        actual=(HERE.parent/'design/models/picket.glb').read_bytes()
        assert Path(d.path()).read_bytes()==actual
        print('Exact full-detail GLB download',d.suggested_filename,len(actual),flush=True)
        return
    if opts.gannet:
        click('#list [data-ship="needle"]')
        initial=inspect('gannet')
        models=HERE.parent/'design/models'
        with (models/'Manifest.csv').open(encoding='utf-8',newline='') as f:
            row=next(r for r in csv.DictReader(f) if r['file']=='needle.glb')
        count=f"{int(row['triangles']):,}"
        assert count+' triangles · Full detail' in page.locator('.quality-count').inner_text()
        assert page.locator('#labels [data-system="01"]').count()==1
        assert page.locator('#labels [data-system="31"]').count()==1
        click('#spec [data-do="details"]')
        text=page.locator('#modal').inner_text()
        for k in ['triangles','smooth_triangles','glass_triangles']:
            assert f"{int(row[k]):,}" in text
        assert 'two recessed slots' in text and 'Ventral' in text and '21.75 m²' in text
        click('#close')
        with page.expect_download() as wait:
            page.locator('#modelTools button[data-do="export"]').click()
        d=wait.value
        assert d.suggested_filename=='gannet-atlas.glb'
        assert Path(d.path()).read_bytes()==(models/row['file']).read_bytes()
        print('Exact Gannet download',d.suggested_filename,row['bytes'],flush=True)
        if not soft:
            click('#stageopts [data-do="port-light"]')
            daylight=inspect('gannet-ran')
            assert daylight['count']==initial['count'] and daylight['mean']!=initial['mean']
            click('#stageopts [data-do="port-light"]')
        for axis in ['aft','keel']:
            page.select_option('#view-axis',axis)
            inspect('gannet-'+axis)
            expected=['Drive slot','Septum'] if axis=='aft' else ['Heat vane','Keel optic']
            labels=page.locator('#labels').inner_text()
            assert all(name in labels for name in expected),labels
        for n in [0,1,2,3]:
            page.select_option('#view-axis','study-'+str(n))
            inspect('gannet-detail-'+str(n))
        page.select_option('#view-axis','free')
        page.set_viewport_size(dict(width=390,height=844))
        inspect('gannet-phone')
        click('#labels [data-system="01"]')
        assert page.locator('#fleet').get_attribute('data-mode')=='cut'
        assert page.locator('#spec .bay-head h2').inner_text()=='Main drive'
        return
    click('#list [data-ship="sound"]')
    inspect('sound')
    if not soft:
        click('#stageopts [data-do="port-light"]')
        inspect('sound-ran')
        click('#stageopts [data-do="port-light"]')
    click('#list [data-ship="judge"]')
    inspect('judge')
    click('#list [data-ship="tender"]')
    click('#stageopts [data-do="fine"]')
    inspect('weir-fine')
    assert page.get_attribute('[data-do="fine"]','aria-pressed')=='true'
    click('#spec [data-do="details"]')
    text=page.locator('#modal').inner_text()
    full=page.evaluate('document.getElementById("fine-tender").dataset')
    assert all(f"{int(full[k]):,}" in text for k in ['smooth','triangles','glass'])
    assert 'reflective optical glass' in text
    click('#close')
    with page.expect_download() as wait:
        page.locator('#modelTools button[data-do="export"]').click()
    d=wait.value
    assert d.suggested_filename=='tender.glb'
    actual=(HERE.parent/'design/models/tender.glb').read_bytes()
    assert Path(d.path()).read_bytes()==actual
    print('Exact full-detail GLB download',d.suggested_filename,len(actual),flush=True)

def exercise(br,opts,soft):
    page=br.new_page(offline=True,reduced_motion='reduce',accept_downloads=True)
    issues=[]
    requests=[]
    page.on('pageerror',lambda e:issues.append(str(e)))
    page.on('console',lambda m:(
        issues.append(m.text[:900]) if m.type=='error' else
        print(m.text,flush=True) if m.text.startswith('Atlas check') else None))
    page.on('request',lambda r:requests.append(r.url) if r.url.startswith(('http:','https:','ftp:')) else None)
    if opts.file:
        page.set_default_timeout(900000)
        page.set_viewport_size(dict(width=1280,height=800))
        page.goto((HERE/'Atlas.html').as_uri(),wait_until='domcontentloaded',timeout=900000)
        page.evaluate('document.fonts.ready')
        draw(page)
    else:
        frame(page,1280,800)
    graphics='Canvas 2D' if soft else 'WebGL 2'
    assert page.locator('#model').get_attribute('data-renderer')==graphics,(graphics,issues)
    if opts.lighting or opts.gannet or opts.director:
        lighting(page,opts,soft)
        assert not requests,requests
        assert not issues,issues
        page.close()
        print('PASS',graphics,'lighting, network isolation and download',flush=True)
        return
    if opts.images:
        snap(page,Path(opts.images)/('start-soft.jpg' if soft else 'start-webgl.jpg'))
    # Physical pointer gesture and GLB download supplement the batch JS controls.
    area=page.locator('#model').bounding_box()
    x=area['x']+.43*area['width'];y=area['y']+.47*area['height']
    page.mouse.move(x,y)
    page.mouse.down()
    page.mouse.move(x+102,y-43,steps=2)
    page.mouse.up()
    draw(page)
    page.locator('#modelTools button[data-do="reset"]').click()
    draw(page)
    with page.expect_download(timeout=480000) as wait:
        page.locator('#modelTools button[data-do="export"]').click()
    d=wait.value
    assert d.suggested_filename=='gannet-atlas.glb'
    b=Path(d.path()).read_bytes()
    assert b[:4]==b'glTF' and int.from_bytes(b[8:12],'little')==len(b)
    print('Download verified',d.suggested_filename,len(b),flush=True)
    results=page.evaluate((HERE/'test.js').read_text(),dict(exhaustive=not opts.quick,graphics=graphics,checkLoss=not soft and not opts.quick))
    print('Interaction checks',results['total'],flush=True)
    findings={}
    if not opts.quick:
        widths=[(320,700),(360,740),(390,844),(480,820),(599,800),(699,820),(700,900),(768,1024),(850,800),
                (851,680),(960,720),(1024,768),(1041,720),(1120,800),(1181,780),(1280,720),(1440,900),(1920,1080)]
        for width,height in widths:
            page.set_viewport_size(dict(width=width,height=height))
            report=page.evaluate(LAYOUT)
            if report:
                findings[width]=report
                print('Layout',width,report,flush=True)
            if width==390:print(page.evaluate(MOBILE),flush=True)
        print('Layouts tested',len(widths)*12,flush=True)
    print('Requests outside document',len(requests),'Uncaught errors',len(issues),flush=True)
    assert not requests,requests
    assert not issues,issues
    assert not findings,'See layout findings'
    page.close()
    print('PASS',graphics,flush=True)

if __name__=='__main__':
    parser=argparse.ArgumentParser()
    parser.add_argument('--director',action='store_true',help='Inspect the aft directors, master liner, escort drives and thermal bank. Verify the Shoal download.')
    parser.add_argument('--gannet',action='store_true',help='Check Gannet labels, stern and ventral views, current mesh metadata, phone selection and download.')
    parser.add_argument('--lighting',action='store_true',help='Check three shaded exteriors, labels, optical counts and a byte-accurate GLB download.')
    parser.add_argument('--software',action='store_true',help='Disable WebGL2 and test the fallback.')
    parser.add_argument('--both',action='store_true',help='Test primary and fallback renderers sequentially.')
    parser.add_argument('--quick',action='store_true',help='Short sampling of interactions, no width sweep.')
    parser.add_argument('--file',action='store_true',help='Use file:// directly where the browser permits it.')
    parser.add_argument('--images',type=Path,help='Optional directory for endpoint captures.')
    args=parser.parse_args()
    if args.images:args.images.mkdir(parents=True,exist_ok=True)
    with sync_playwright() as p:
        for soft in ((False,True) if args.both else (args.software,)):
            b=browser(p,soft)
            try:exercise(b,args,soft)
            finally:b.close()

