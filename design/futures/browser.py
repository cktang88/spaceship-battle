"""Optional offline browser checks. Needs Playwright Python and Chromium."""
import argparse, shutil, pathlib, base64, csv
from playwright.sync_api import sync_playwright

def main():
    ap=argparse.ArgumentParser()
    ap.add_argument('--screens',type=pathlib.Path)
    ap.add_argument('--quick',action='store_true')
    args=ap.parse_args()
    if args.screens:
        args.screens.mkdir(parents=True,exist_ok=True)
    folder=pathlib.Path(__file__).resolve().parent
    document=(folder/'Futures.html').read_text(encoding='utf-8')
    # Source measurements change when a hull is refitted. Validate the
    # interactive calculation against the separately reported fractions.
    with (folder.parent/'engineering/skin_budget.csv').open(encoding='utf-8') as stream:
        coating={r['hull']:r for r in csv.DictReader(stream)}
    def fraction(key,column):
        number=float(coating[key][column])
        return f'{number:.2f}'.rstrip('0').rstrip('.')+'%'
    # Inline exactly the bundled local typefaces for Chromium's isolated
    # content document, where sibling paths have no filesystem base.
    for family in ['Barlow-Medium','IBMPlexMono-Medium']:
        encoded=base64.b64encode((folder.parent/'type'/(family+'.ttf')).read_bytes()).decode()
        document=document.replace('../type/'+family+'.ttf','data:font/ttf;base64,'+encoded)
    with sync_playwright() as driver:
        world=driver.chromium.launch(headless=True,timeout=180000,executable_path=shutil.which('chromium'),
            args=['--disable-gpu','--disable-background-networking'])
        page=world.new_page(viewport={'width':1320, 'height':820},device_scale_factor=1)
        page.set_default_timeout(180000)
        errors=[]
        page.on('pageerror',lambda e:errors.append(str(e)))
        page.on('request',lambda req:errors.append(req.url) if req.url.startswith('http') else None)
        page.set_content(document,wait_until='domcontentloaded')
        assert not errors,errors
        page.evaluate('() => document.fonts.ready')
        def inspect(tag, anchor=None):
            assert not errors, errors
            if anchor:
                page.evaluate('id=>document.getElementById(id).scrollIntoView()',anchor)
            if args.screens:
                page.screenshot(path=args.screens/(tag+'.png'))
            content=page.evaluate("() => [document.documentElement.scrollWidth,window.innerWidth, /NaN|undefined|Infinity/.test(document.body.innerText)]")
            if content[0]>content[1]:
                print(page.evaluate("() => [...document.querySelectorAll('body *')].filter(e=>e.getBoundingClientRect().right>window.innerWidth+1&&!e.closest('#gridWrap')).slice(0,8).map(e=>[e.id,e.className,e.tagName,Math.round(e.getBoundingClientRect().right)])"))
            assert content[0]<=content[1] and not content[2], (tag,content)
        inspect('desktop')
        assert page.locator('#matrix .square').count()==1044
        assert page.locator('#matrix .chosen').count()==1
        assert page.locator('#trial option').count()==26
        assert page.locator('#publication option').count()==95
        assert 'Insufficient in this model' in page.inner_text('#turnCase')
        page.locator('[data-turn="279"]').click()
        assert 'A schedule fits' in page.inner_text('#turnCase')
        page.locator('[data-turn="273.98"]').click()
        page.locator('#jetLoss').press('End')
        assert 'No verdict' in page.inner_text('#turnCase')
        page.locator('#mix summary').click()
        page.locator('[data-omit="fusion fission"]').click()
        assert '22 additional' in page.inner_text('#findings')
        page.locator('[data-omit="planner narrow"]').click()
        assert '37 additional' in page.inner_text('#findings')
        page.locator('[data-omit="stress film"]').click()
        assert '0 additional' in page.inner_text('#findings')
        page.locator('[data-duo="sensor loss"]').click()
        assert page.locator('#trial').input_value()=='custom'
        assert 'fails at least one thermal' in page.inner_text('#endText')
        assert 'enough local thermal' in page.inner_text('#endText')
        page.locator('#left').select_option('free')
        page.locator('#right').select_option('field')
        page.locator('#apply').click()
        assert 'Volume traction' in page.inner_text('#findings')
        page.locator('#clean').click()
        page.locator('#exclude').select_option('project')
        page.locator('#apply').click()
        assert 'another route' in page.inner_text('#endText')
        page.locator('#mix summary').click()
        page.locator('#finishHull').select_option('needle')
        assert fraction('needle','all_faces_100um_pct') in page.inner_text('#coating')
        page.locator('[data-film="1000"]').click()
        assert fraction('needle','all_faces_1mm_pct') in page.inner_text('#coating')
        page.locator('[data-hull="sound"]').click()
        assert fraction('sound','all_faces_1mm_pct') in page.inner_text('#coating')
        page.locator('#trial').select_option('narrow')
        inspect('planner','chain')
        page.locator('#trial').select_option('absent')
        inspect('missing','changes')
        inspect('map','dates')
        inspect('table','effects')
        inspect('turn','takeover')
        inspect('heat','model')
        page.locator('#trial').select_option('screen')
        page.locator('#burn').click()
        assert 'exceeds a limit' in page.inner_text('#liveReading')
        page.locator('#defaults').click()
        page.locator('#relief').click()
        assert '7 GJ of local headroom' in page.inner_text('#liveReading')
        page.locator('#trial').select_option('mismatch')
        page.locator('#department').select_option('24')
        page.locator('#roomDoc [data-source="C82"]').click()
        assert page.locator('#sourceTray').is_visible()
        inspect('publication')
        page.keyboard.press('Escape')
        page.locator('#channel').click()
        assert 'Side view' in page.inner_text('#orientation')
        page.locator('#gridWrap .chosen').click()
        page.keyboard.press('ArrowLeft')
        assert page.inner_text('#when')=='2290'
        page.keyboard.press('ArrowDown')
        assert page.locator('#department').input_value()=='25'
        page.locator('#gate').select_option('film')
        assert 'Matched coating' in page.inner_text('#gateReport')
        page.locator('#trial').select_option('early')
        page.locator('#gate').select_option('seal')
        assert '2220 in this history' in page.inner_text('#gateReport')
        assert 'Short-cycle facing' in page.inner_text('#gateReport')
        page.locator('#trial').select_option('screen')
        page.locator('#trial').select_option('loss')
        page.locator('#compare').click()
        assert page.locator('#trial').input_value()=='screen'
        page.locator('#compare').click()
        assert page.locator('#trial').input_value()=='loss'
        page.set_viewport_size({'width':390,'height':804})
        inspect('phone','top')
        inspect('phoneMatrix','changes')
        page.set_viewport_size({'width':320,'height':658})
        inspect('small','top')
        page.set_viewport_size({'width':820,'height':1060})
        inspect('tablet','top')
        print('PASS primary interactions, film comparison, jet cases, coating model and viewport checks.',flush=True)
        if not args.quick:
            for width in (360,1280):
                page.set_viewport_size({'width':width,'height':900})
                page.locator('#mix summary').click()
                inspect('mix'+str(width),'mix')
                page.locator('#mix summary').click()
                for tag in page.locator('#trial option').evaluate_all('os=>os.map(o=>o.value)'):
                    page.evaluate('key=>selectTrial(key,false)',tag)
                    inspect('t_'+tag+str(width),'top')
                page.evaluate('()=>selectTrial("screen",false)')
                for block in range(0,29,4):
                    page.evaluate('(block)=>{for(let k=block;k<Math.min(block+4,29);k++)dateTo(k)}',block)
                    inspect('period_'+str(block)+str(width),'changes')
                print('PASS all dates and trials at width',width,flush=True)
            for section in ('department','gate'):
                for option in page.locator('#'+section+' option').evaluate_all('os=>os.map(o=>o.value)'):
                    page.evaluate('a=>{let e=document.getElementById(a[0]);e.value=a[1];e.dispatchEvent(new Event("change"))}',[section,option])
                    assert not errors,errors
                print('PASS all visible options in',section,flush=True)
            page.close()
            page=world.new_page()
            page.set_default_timeout(180000)
            page.on('pageerror',lambda e:errors.append(str(e)))
            page.set_content(document.replace('new URLSearchParams(location.search)',"new URLSearchParams('?case=ion&year=2140&room=03&gate=depot')"),wait_until='domcontentloaded')
            assert page.locator('#trial').input_value()=='ion'
            assert page.locator('#department').input_value()=='03'
            assert page.locator('#gate').input_value()=='depot'
            assert page.inner_text('#when')=='2140'
        assert not errors,errors
        print('PASS 36 × 29 keyboard matrix, scenario switching, stored and live calculations, source dialog, desktop, tablet and narrow screen. No network requests.')
        world.close()
if __name__=='__main__':
    main()
