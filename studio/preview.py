"""Local-only development contact sheets. See README for full interaction tests."""
import argparse
from pathlib import Path
from playwright.sync_api import sync_playwright

HERE=Path(__file__).resolve().parent

def browser(p,software=False):
    args=['--no-sandbox','--disable-dev-shm-usage','--disable-background-networking','--no-first-run',
          '--disable-gpu-sandbox','--disable-component-update','--disable-default-apps','--enable-unsafe-swiftshader',
          '--renderer-process-limit=1']
    if software:args.append('--disable-webgl')
    return p.chromium.launch(headless=True,executable_path='/usr/bin/chromium',args=args,timeout=900000)

def frame(page,width,height):
    page.set_default_timeout(900000)
    page.set_viewport_size(dict(width=width,height=height))
    page.on('console',lambda m:print('CONSOLE',m.type,m.text[:750],flush=True) if m.type in ('error','warning') else None)
    page.on('pageerror',lambda e:print('JS ERROR',e,flush=True))
    print('Opening local HTML in an offline browser',flush=True)
    markup=(HERE/'Atlas.html').read_text(encoding='utf-8')
    # Avoid quadratic IPC buffering in some driver versions when a single
    # JSON command carries many megabytes. Concatenate before document.write
    # so parsing, CSP, inline scripts and the delivered file remain unchanged.
    chunk=512*1024
    page.evaluate('window.__atlasParts=[]')
    for start in range(0,len(markup),chunk):
        page.evaluate('part=>{window.__atlasParts.push(part)}',markup[start:start+chunk])
    page.evaluate("""()=>{
        const source=window.__atlasParts.join('')
        delete window.__atlasParts
        document.open();document.write(source);document.close()
    }""")
    page.wait_for_load_state('domcontentloaded')
    page.evaluate("document.fonts.ready")
    draw(page)
    print('Loaded',page.title(),page.locator('#model').get_attribute('data-renderer'),flush=True)

def draw(page):
    page.evaluate("new Promise(r=>requestAnimationFrame(()=>requestAnimationFrame(r)))")

def snap(page,path):
    draw(page)
    page.wait_for_selector('#loading',state='hidden')
    draw(page)
    page.screenshot(path=path,full_page=True,type='jpeg',quality=91,animations='disabled',timeout=600000)
    print(path.name,page.evaluate('({w:document.body.scrollWidth,h:document.body.scrollHeight})'),flush=True)

def take(opts):
    with sync_playwright() as p:
        br=browser(p,opts.software)
        page=br.new_page(offline=True,reduced_motion="reduce")
        frame(page,opts.width,opts.height)
        for index,t in enumerate(opts.targets):
            for step in t.split(','):
                if step=='home':continue
                if step.startswith('js-'):page.evaluate(step[3:]);continue
                if step.startswith('modal-'):
                    page.evaluate('document.querySelector('+"'[data-do=\""+step[6:]+"\"]'"+').click()')
                    continue
                if '=' in step:
                    name,val=step.split('=',1)
                    if name=='size':
                        w,h=map(int,val.split('x'))
                        page.set_viewport_size(dict(width=w,height=h));continue
                    if name=='axis':page.select_option('#view-axis',val);continue
                    if name=='other':page.select_option('#other',val);continue
                    q='button[data-'+name+'="'+val+'"]'
                else:q='#'+step
                page.evaluate('(q)=>{const a=document.querySelector(q);if(!a)throw Error(q);a.click()}',q)
            snap(page,Path(opts.output)/(opts.name+str(index).zfill(2)+'-'+t.replace('=','-').split(',')[-1]+'.jpg'))
        br.close()

if __name__=='__main__':
    args=argparse.ArgumentParser()
    args.add_argument('--software',action='store_true')
    args.add_argument('--width',type=int,default=1440)
    args.add_argument('--height',type=int,default=900)
    args.add_argument('--output',default='/tmp/tare-atlas')
    args.add_argument('--name',default='')
    args.add_argument('targets',nargs='*',default=['home'])
    opt=args.parse_args()
    Path(opt.output).mkdir(exist_ok=True,parents=True)
    take(opt)

