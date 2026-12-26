#!/usr/bin/env python3
"""Estimate cost on this machine across the cut; store review pictures.
Run independently from the production workers. Measurements vary with host load.
"""
import os,subprocess,sys,csv,math,time,argparse
from pathlib import Path
import reels
def ticks():
    return list(map(int,Path('/proc/stat').open().readline().split()[1:9]))
def counters(pid):
    try:
        cpu=Path(f'/proc/{pid}/stat').read_text().split(') ')[1].split()
        return (int(cpu[11])+int(cpu[12]))/os.sysconf('SC_CLK_TCK')
    except FileNotFoundError:return None
def main():
    p=argparse.ArgumentParser()
    p.add_argument('--bin',default='workshop/bin/tare')
    p.add_argument('--w',default=960,type=int)
    p.add_argument('--fraction',default=.50,type=float)
    p.add_argument('--spp',default=6,type=int)
    p.add_argument('--q',default=2,type=int)
    p.add_argument('--out',default=Path('workshop/survey'),type=Path)
    p.add_argument('--ids',default=None)
    p.add_argument('--nice',default=8,type=int)
    opts=p.parse_args()
    ids=list(reels.ORDER) if not opts.ids else list(map(int,opts.ids.split(',')))
    if not opts.ids:
        ids=[3,4,1,2,11,14,26,30,17,22,28,45,46,42,6,29,35,8,16,41]+[i for i in ids if i not in (3,4,1,2,11,14,26,30,17,22,28,45,46,42,6,29,35,8,16,41,48)]
    command=[opts.bin,'--cpu','1','--w',str(opts.w),'--list',','.join(map(str,ids)),'--at',str(opts.fraction),'--spp',str(opts.spp),'--quality',str(opts.q),'--adaptive','.097','--angle','145','--dir',str(opts.out)]
    opts.out.mkdir(exist_ok=True,parents=True)
    os.nice(opts.nice)
    with opts.out.with_suffix('.csv').open('w') as f:
        w=csv.writer(f)
        w.writerow('shot,frame,w,spp,active,instances,trails,wall_s,est_cpu_s,host_steal,ideal_frame_s'.split(','))
        f.flush()
        start=time.monotonic()
        p=subprocess.Popen(command,stderr=subprocess.PIPE,text=True,bufsize=1)
        last=0.
        stat=ticks()
        for r in p.stderr:
            curr=counters(p.pid)
            if curr is None:curr=last
            C=curr-last
            last=curr
            new=ticks()
            x=[u-v for u,v in zip(new,stat)]
            stat=new
            steal=x[-1]/max(1,sum(x))
            if not r.startswith('cut '):print(r.strip());continue
            args=r.split()
            d={key:val for key,val in zip(args[::2],args[1::2])}
            t=float(d['total'])
            C=min(C,t)
            ideal=round(1.2*C*((1920/opts.w)**1.84),2)
            print(d['cut'],round(t,2),round(C,2),round(steal,2),ideal,flush=True)
            w.writerow([d['cut'],d['f'],opts.w,d['count'],d['active'],d['instances'],d['lines'],round(t,3),round(C,3),round(steal,3),ideal])
            f.flush()
        if p.wait():raise RuntimeError('Survey failed')
        print('Elapsed',time.monotonic()-start,flush=True)
if __name__=='__main__':main()
