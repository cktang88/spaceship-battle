"""Check every plate for readable labels, accurate scale and pan behaviour."""
from pathlib import Path
from playwright.sync_api import sync_playwright
import shutil,sys

def check(page,width,html):
    failed=[]
    page.on('pageerror',lambda e: failed.append(str(e)))
    page.set_viewport_size({'width':width,'height':840})
    page.set_content(html,wait_until='domcontentloaded',timeout=120000)
    assert page.locator('#menu option').count()==45
    n=page.evaluate("""async ()=>{
      let largest=0;
      for(let j=0;j<45;j++){
        show(j);
        await img.decode();
        if(img.naturalWidth!=slides[j].pixels || img.naturalHeight!=slides[j].height)
          throw Error('Incorrect plate dimensions');
        if(rail.querySelectorAll('[aria-current=true]').length!=1 || !img.alt || !el('desc').textContent)
          throw Error('Plate label missing');
        if(!Number.isFinite(parseFloat(el('units').textContent)))throw Error('Nonfinite ruler');
        largest=Math.max(largest,document.documentElement.scrollWidth-innerWidth);
        el('native').click();
        if(Math.abs(z*size()-1)>.001)throw Error('Native resolution');
        el('zoomin').click();
        if(Math.abs(z*size()-1.6)>.001)throw Error('Zoom');
      }
      show(0);
      return largest;
    }""")
    assert n<=1, (width,n)
    page.keyboard.press('ArrowLeft')
    assert page.locator('#menu').input_value()=='44'
    page.keyboard.press('ArrowRight')
    assert page.locator('#menu').input_value()=='0'
    page.evaluate("el('grid').click()")
    assert page.locator('#index').is_visible()
    page.evaluate("rail.children[14].click()")
    assert page.locator('#menu').input_value()=='14'
    assert not page.locator('#index').is_visible()
    assert not failed,failed
    print(width,'px, all 45 plates, index and actual pixels passed')
def run(path):
    html=Path(path).read_text()
    with sync_playwright() as p:
        browser=p.chromium.launch(executable_path=shutil.which('chromium'),args=['--no-sandbox','--disable-dev-shm-usage'])
        for w in (1440,960,768,390,320):
            page=browser.new_page()
            check(page,w,html)
            if w in (1440,390):page.screenshot(path='workshop/exterior-%s.png'%w)
            page.close()
        browser.close()
if __name__=='__main__':run(sys.argv[1] if len(sys.argv)>1 else 'delivery/Exterior.html')
