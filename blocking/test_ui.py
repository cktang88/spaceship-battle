"""Inspect the final HTML in one offline Chromium tab, with WebGL disabled."""
import argparse, os, base64
from pathlib import Path
from playwright.sync_api import sync_playwright

BASE=Path(__file__).resolve().parent
OUT=BASE/'.work'
OUT.mkdir(exist_ok=True)
os.environ['TMPDIR']=str(OUT)
os.environ['XDG_CACHE_HOME']=str(OUT)
def tick(p):
    p.evaluate("new Promise(r=>requestAnimationFrame(()=>requestAnimationFrame(()=>r(true))))")
def report(page):
    return page.evaluate("""()=>({
        shot:document.querySelector('#slate').innerText,
        screen:document.querySelector('#tc').innerText,
        size:[innerWidth,innerHeight], body:[document.body.scrollWidth,document.body.scrollHeight],
        rail:document.querySelector('#rail').scrollHeight-document.querySelector('#rail').clientHeight,
        optics:document.querySelector('#mm').innerText})""")
def snapshot(page,name):
    tick(page)
    page.screenshot(path=OUT/(name+'.jpg'),full_page=True,type='jpeg',quality=92,animations='disabled',timeout=450000)
    print(name,report(page),flush=True)
def shots(page,args):
    for target in args:
        for part in target.split(','):
            if part=='desk':continue
            if 'x' in part and part[0].isdigit():
                width,height=map(int,part.split('x'))
                page.set_viewport_size(dict(width=width,height=height))
            elif part.startswith('s-'):
                page.evaluate("s=>{location.hash=s}",part[2:])
                page.evaluate("new Promise(r=>setTimeout(r,0))")
            else:page.evaluate("k=>document.getElementById(k).click()",part)
        snapshot(page,target.replace(':','-').replace(',','_'))
def sheet(page):
    from verify import read
    pages=[[c['slug'],c['start']+min(c['count']-1,round(24*c['cue']-.5))] for c in read()['clips']]
    page.set_viewport_size(dict(width=964,height=706))
    tick(page)
    result=page.evaluate("""async pages=>{
        const pose=()=>new Promise(r=>requestAnimationFrame(()=>requestAnimationFrame(()=>r(true))))
        const $=k=>document.getElementById(k)
        const c=document.createElement('canvas'),ctx=c.getContext('2d')
        c.width=1540
        c.height=11*223
        ctx.fillStyle='#05090f'
        ctx.fillRect(0,0,c.width,c.height)
        ctx.fillStyle='#bde6ed'
        ctx.font='12px monospace'
        const l=document.createElement('canvas'),lens=l.getContext('2d')
        l.width=5*320
        l.height=11*155
        lens.fillStyle='#060b11'
        lens.fillRect(0,0,l.width,l.height)
        lens.fillStyle='#bde6ed'
        lens.font='12px monospace'
        $('orbit').click()
        $('home').click()
        $('lit').click()
        let i=0
        for(const [label,f] of pages){
            $('cut').value=f
            $('cut').dispatchEvent(new Event('input'))
            await pose()
            const x=i%5*308,y=Math.floor(i/5)*223
            ctx.drawImage($('plot'),x+2,y+2,304,198)
            ctx.drawImage($('inset'),x+207,y+158,97,41)
            ctx.fillText(label+'   '+$('name').textContent,x+5,y+216)
            const a=i%5*320,b=Math.floor(i/5)*155
            lens.drawImage($('inset'),a+1,b+1,318,133)
            lens.fillText(label+'   '+$('name').textContent,a+5,b+148)
            i++
        }
        return [c,l].map(canvas=>canvas.toDataURL('image/jpeg',.91).split(',')[1])
    }""",pages)
    for name,pixels in zip(('map','lens'),result):
        (OUT/(name+'-sheet.jpg')).write_bytes(base64.b64decode(pixels))
    print('Captured 51 cues for visual inspection',flush=True)
def inspected_moves(page):
    from verify import read
    clips=[c for c in read()['clips'] if c['id'] in (3,5,46)]
    samples={3:[0,24,48,72,96,120,144,168,191],
             5:[0,27,54,81,108,135,162,189,215],
             46:[0,53,95,131,132,145,180,222,263]}
    picks=[[c['slug'],f,c['start']+f] for c in clips for f in samples[c['id']]]
    page.set_viewport_size(dict(width=1024,height=706))
    tick(page)
    result=page.evaluate("""async picks=>{
        const next=()=>new Promise(r=>requestAnimationFrame(()=>requestAnimationFrame(r)))
        const $=k=>document.getElementById(k)
        const board=document.createElement('canvas'),ctx=board.getContext('2d')
        board.width=3*404
        board.height=9*187
        ctx.fillStyle='#071019'
        ctx.fillRect(0,0,board.width,board.height)
        ctx.fillStyle='#bde6ed'
        ctx.font='12px monospace'
        $('cut').value=picks[0][2]
        $('cut').dispatchEvent(new Event('input'))
        $('lens').click()
        $('lit').click()
        if($('lens').getAttribute('aria-pressed')!=='true')throw Error('Lens inactive')
        let i=0
        for(const [label,local,f] of picks){
            $('cut').value=f
            $('cut').dispatchEvent(new Event('input'))
            await next()
            const plot=$('plot'),w=plot.width,h=w*804/1920
            const x=Math.floor(i/9)*404,y=i%9*187
            ctx.drawImage(plot,0,(plot.height-h)/2,w,h,x+2,y+1,400,167.5)
            ctx.fillText(label+'   frame '+local+'   '+$('clock').textContent,x+5,y+181)
            i++
        }
        return board.toDataURL('image/jpeg',.91).split(',')[1]
    }""",picks)
    (OUT/'moves.jpg').write_bytes(base64.b64decode(result))
    print('Captured the revised rack, carrier and receiver moves',flush=True)
def main():
    parser=argparse.ArgumentParser()
    parser.add_argument('steps',nargs='*',default=['desk','390x844'])
    parser.add_argument('--verify',action='store_true')
    parser.add_argument('--sheet',action='store_true')
    parser.add_argument('--moves',action='store_true')
    opts=parser.parse_args()
    errors=[]
    def js_error(e):
        print('JS',e,flush=True)
        errors.append(str(e))
    def console(m):
        if m.type in ('error','warning'):print(m.type,m.text[:660],flush=True)
        if m.type=='error':errors.append(m.text[:120])
    print('Launching offline',flush=True)
    with sync_playwright() as runner:
        br=runner.chromium.launch(headless=True,executable_path='/usr/bin/chromium',timeout=600000,
            args=['--no-sandbox','--disable-webgl','--disable-gpu','--disable-dev-shm-usage','--disable-background-networking',
              '--no-first-run','--disable-component-update','--disable-default-apps','--renderer-process-limit=1','--num-raster-threads=1',
              '--js-flags=--single-threaded --no-concurrent-recompilation'])
        page=br.new_page(offline=True,viewport={'width':1440,'height':900},reduced_motion='reduce')
        page.set_default_timeout(360000)
        page.on('pageerror',js_error)
        page.on('console',console)
        page.on('request',lambda r:errors.append('Network '+r.url[:140]) if not r.url.startswith('data:') else None)
        print('Reading HTML',flush=True)
        page.set_content((BASE/'Blocking.html').read_text(encoding='utf-8'),wait_until='domcontentloaded',timeout=600000)
        page.evaluate('document.fonts.ready')
        tick(page)
        print('Loaded',report(page),flush=True)
        assert not errors,errors
        if opts.verify:
            from verify_browser import test
            test(page,tick)
        shots(page,opts.steps)
        if opts.sheet:sheet(page)
        if opts.moves:inspected_moves(page)
        br.close()
    assert not errors,errors
    print('Pass',flush=True)
if __name__=='__main__':main()
