"""Exercise the local file in Chromium with Playwright. Optional folder for screenshots."""
import sys,shutil
from pathlib import Path
from playwright.sync_api import sync_playwright
root=Path(__file__).resolve().parent
with sync_playwright() as p:
    browser=p.chromium.launch(executable_path=shutil.which('chromium'),headless=True,args=['--disable-dev-shm-usage'])
    page=browser.new_page(viewport={'width':1280,'height':820})
    page.set_default_timeout(120000)
    errors=[]
    page.on('pageerror',lambda e:errors.append(str(e)))
    page.set_content((root/'Propulsion.html').read_text(),wait_until='domcontentloaded')
    def grab(label):
        if len(sys.argv)<2:return
        folder=Path(sys.argv[1])
        folder.mkdir(exist_ok=True,parents=True)
        page.locator('#'+label).screenshot(path=str(folder/(label+'.png')))
    def value(id):return page.locator('#'+id).text_content()
    def change(id,v):
        page.locator('#'+id).evaluate("(input,value)=>{input.value=value;input.dispatchEvent(new Event('input',{bubbles:true}))}",v)
    assert not errors,errors
    assert '17.61 s' in value('course') and '102.53°' in value('course'),value('course')
    assert '459.4 PJ' in value('headline'),value('headline')
    grab('turn')
    change('time',256)
    assert 'inside' in value('aimMessage') and '49.84 m/s²' in value('course')
    change('cone',11)
    assert '0.00 s' in value('course')
    change('schedule','peak')
    assert '530.5 PJ' in value('headline')
    for k,title in enumerate(['4 of 4','2 of 4','Inside these four','Inside these four']):
        page.locator('[data-preset="%d"]'%k).click()
        assert title in value('limitsTitle'),(k,value('limitsTitle'),value('limits'))
    page.locator('[data-preset="1"]').click()
    grab('jet')
    assert page.locator('#shipA option').count()==11
    page.locator('[data-cam="1"]').click()
    grab('fleet')
    page.locator('#smallFit').click()
    assert 'cropped' in value('scaleView')
    change('shipA','gate');change('shipB','razor')
    for cam in range(3):page.locator('[data-cam="%d"]'%cam).click()
    assert '33,500' in value('scaleView') and 'VANE' in value('scaleView')
    assert '8.863' in value('growthStats'),value('growthStats')
    grab('growth')
    for year in (0,1,14,26,28):
        change('year',year)
        ref=None
        for j in range(4):
            page.locator('#rate').select_option(index=j)
            text=value('growthStats').split('806 m/s at fixed mass')[-1]
            if ref is None:ref=text
            assert ref==text
    for width in (360,390,768,860,1024,1500):
        page.set_viewport_size({'width':width,'height':760})
        assert page.evaluate('document.documentElement.scrollWidth')<=width,width
    assert not page.evaluate("/(undefined|NaN|Infinity)/.test(document.body.innerText)")
    assert not errors,errors
    print("Course, angle, both schedules, four presets, all axes, density-only invariant and responsive widths passed.")
    browser.close()
