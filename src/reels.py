#!/usr/bin/env python3
"""Lease a single independent range, stream 10-bit camera-log RGB, verify and publish atomically.
A stopped worker can be restarted on its command line. Leases end on process exit.
"""
import argparse,csv,sys,os,json,subprocess,datetime,time,fcntl,hashlib,math,re
from pathlib import Path
from layout import timeline
if not __debug__:raise RuntimeError("Keep Python assertions on for camera and print verification")
root=Path('workshop/reels')
root.mkdir(parents=True,exist_ok=True)
shots=timeline()
ORDER=[1,2,3,4,11,14,26,30,5,6,7,8,9,10,12,13,19,20,21,27,34,42,43,16,17,18,22,23,24,25,15,37,38,39,40,41,49,50,51,28,29,31,32,33,35,36,44,45,46,47,48]
assert set(shots)==set(ORDER) and len(ORDER)==len(shots)
FAST={11:134,12:135,15:141,16:155,17:141,18:101,19:136,20:101,21:129,22:126,23:128,24:96,26:145,30:144,31:135,32:140,33:138,35:143,38:152,40:136,41:127,42:129,43:142,45:122,50:129,51:102}
def policy():
    path=Path('src/picture.json')
    x=json.loads(path.read_text()) if path.exists() else {}
    hot=root/'override.json'
    if hot.exists():x.update(json.loads(hot.read_text()))
    return x
def stem(n,first):return f'{n:02}-{first:04}'
def target(name,ext):return root/(name+'.'+ext)
def spans(n):
    length=shots[n]['frames']
    # Deterministic boundaries at whole seconds
    chunks=(length+95)//96 if n!=48 else 1
    for i in range(chunks):
        a=(length//24*i//chunks)*24
        b=(length//24*(i+1)//chunks)*24
        yield n,a,b-a
def jobs(x):
    ordering=x.get('queue',ORDER)
    blocked=x.get('blocked',[])
    for index in range(0,len(ordering),4):
        options=[list(spans(n)) for n in ordering[index:index+4] if n not in blocked]
        for step in range(3):
            for group in options:
                if step<len(group): yield group[step]
def settings(x,n):
    opt={'spp':6,'quality':2,'tol':.097,'angle':FAST.get(n,165)}
    opt.update(x.get('default',{}))
    opt.update(x.get(str(n),{}))
    if n==48:opt.update({'spp':1,'quality':0})
    return opt
def utc():return datetime.datetime.now(datetime.timezone.utc).isoformat(timespec='seconds')
def codec(output,width=1920,height=804):
    # Give x264 the three full-range planes untouched, flag identity matrix
    # on the bitstream. FFmpeg decodes these directly as gbrp10le.
    return ['ffmpeg','-nostdin','-hide_banner','-loglevel','error','-y','-filter_threads','1',
        '-f','rawvideo','-pix_fmt','yuv444p10le','-r','24','-s',f'{width}x{height}','-color_range','pc','-i','-','-an',
        '-pix_fmt','yuv444p10le','-c:v','libx264','-qp','0','-preset','veryfast','-threads','1',
        '-colorspace','rgb','-color_range','pc','-color_primaries','bt709','-g','24',
        '-x264-params','colorprim=bt709:colormatrix=GBR:chroma-qp-offset=-2',
        '-metadata','comment=TARElog1 RGB. Use src/negative.hpp to develop.', '-movflags','+faststart',str(output)]
def work(args,x,n,a,z):
    name=stem(n,a)
    tmp=root/(name+f'.writing-{os.getpid()}')
    opt=settings(x,n)
    exe=opt.get('bin',x.get('bin',args.bin))
    md={'transfer':'TARElog1', 'worker':args.worker,'utc':utc(),'count':z,'shot':n,'first':a,'file':name+'.mp4','settings':opt,
        'bin':exe,'build':hashlib.sha256(Path(exe).read_bytes()).hexdigest()[:12]}
    print(md,flush=True)
    start=time.monotonic()
    stream=[exe,'--w','1920','--cpu',str(args.cpus),'--shot',str(n),'--first',str(a),'--n',str(z),'--quality',str(opt['quality']),'--spp',str(opt['spp']),'--adaptive',str(opt['tol']),'--angle',str(opt['angle']),'--csv',str(tmp)+'.csv','--log10']
    if 'gate' in opt:stream+=['--gate',str(opt['gate'])]
    encode=codec(str(tmp)+'.mp4')
    with target(name,'log').open('wb') as log:
        log.write((json.dumps(md)+'\n').encode())
        log.flush()
        p=subprocess.Popen(stream,stdout=subprocess.PIPE,stderr=log)
        code=subprocess.call(encode,stdin=p.stdout,stderr=log)
        p.stdout.close()
        status=p.wait()
    if code or status:
        raise RuntimeError(f'{name} render={status} codec={code}')
    md['seconds']=round(time.monotonic()-start,3)
    result=json.loads(subprocess.check_output(['ffprobe','-loglevel','error','-show_streams','-of','json',str(tmp)+'.mp4']))
    assert len(result['streams'])==1
    h=result['streams'][0]
    assert int(h['nb_frames'])==z and h['width']==1920 and h['height']==804 and h['r_frame_rate']=='24/1' and h['pix_fmt']=='gbrp10le' and h['color_range']=='pc' and h['color_space']=='gbr'
    with open(str(tmp)+'.csv') as f:
        rows=list(csv.DictReader(f))
        assert len(rows)==z and all(int(row['frame'])==24*int(shots[n]['start'])+a+i and int(row['shot'])==n for i,row in enumerate(rows))
        assert all(math.isfinite(float(v)) for row in rows for v in row.values())
    for ext in ('csv','mp4'):os.replace(str(tmp)+'.'+ext,target(name,ext))
    md['bytes']=target(name,'mp4').stat().st_size
    md['finish']=utc()
    md['sha256']=hashlib.file_digest(target(name,'mp4').open('rb'),'sha256').hexdigest()
    tmp.write_text(json.dumps(md,indent=2))
    os.replace(tmp,target(name,'json'))
    print('Published '+name,md['finish'],md['seconds'],md['bytes'],flush=True)
def run(args):
    completed=0
    while not args.limit or completed<args.limit:
        x=policy()
        if x.get('pause') or args.worker in x.get('stop',[]):return
        for n,a,z in jobs(x):
            name=stem(n,a)
            if target(name,'json').exists():continue
            if args.only and n not in args.only:continue
            with open(target(name,'lock'),'a+') as lock:
                try:fcntl.flock(lock,fcntl.LOCK_EX|fcntl.LOCK_NB)
                except BlockingIOError:continue
                if target(name,'json').exists():continue
                if (lambda d:d.f_bavail*d.f_frsize)(os.statvfs('.'))<3*1024**3:raise RuntimeError('Preserve free space')
                work(args,x,n,a,z)
                completed+=1
            break
        else:return
def progress():
    published=[];current=[];queued=0
    now=datetime.datetime.now(datetime.timezone.utc)
    for n in shots:
        for _,a,z in spans(n):
            name=stem(n,a)
            if target(name,'json').exists():
                published.append(json.loads(target(name,'json').read_text()))
                continue
            log=target(name,'log')
            if not log.exists():queued+=z;continue
            with open(target(name,'lock'),'a+') as lock:
                try:
                    fcntl.flock(lock,fcntl.LOCK_EX|fcntl.LOCK_NB)
                    print('Pending retry',name)
                    queued+=z
                    continue
                except BlockingIOError:pass
            lines=log.read_text().splitlines()
            if not lines:continue
            md=json.loads(lines[0])
            elapsed=(now-datetime.datetime.fromisoformat(md['utc'])).total_seconds()
            recent=[r for r in lines if r.startswith('cut ')]
            done=int(recent[-1].split()[3])-a+1 if recent else 0
            current.append((md['worker'],name,done,z,round(elapsed),recent[-1].split()[-1] if recent else '-'))
    total=sum(a['count'] for a in published)
    task=sum(y[2] for y in current)
    print(utc(),f'Published {total} in {len(published)} sections. Observed {task} in flight, {queued} queued, {(total+task)/92.16:.2f}%')
    for d in sorted(current):print('worker %s   %s    %3d / %3d    %5d s   last %s'%d)
    if total:
        cost=sum(a['seconds'] for a in published)/total
        print(f'Running mean per frame {cost:.3f} worker s    remaining at this rate with 4 workers {(9216-total-task)*cost/14400:.2f} h')
        print('Latest  ',[y['file'] for y in sorted(published,key=lambda y:y['finish'])[-5:]])
if __name__=='__main__':
    p=argparse.ArgumentParser(__doc__)
    p.add_argument('--worker',type=int,default=0)
    p.add_argument('--bin',default='workshop/bin/tare')
    p.add_argument('--cpus',type=int,default=1)
    p.add_argument('--limit',type=int,default=0)
    p.add_argument('--only',type=int,nargs='+')
    p.add_argument('--status',action='store_true')
    args=p.parse_args()
    if args.status:progress()
    else:run(args)
