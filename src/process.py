#!/usr/bin/env python3
"""Develop completed reels, preserve records and conform in screen order.

python3 -B src/process.py --available
python3 -B src/process.py --verify
python3 -B src/process.py --conform --audio workshop/mix/stereo.wav
"""
import argparse,csv,datetime,fcntl,hashlib,json,os,re,shutil,subprocess,sys,time
from pathlib import Path
import reels, release
from layout import timeline

SHOTS=timeline()
N=9216
RATE=24
OUTPUT_NAMES={'print':'TARE','neutral':'TARE-Neutral'}
VERSION=1
ROOT=Path('workshop/reels')
MOVIE=Path('movie')
CHAPTERS={49:'The withdrawal',1:'An empty berth',7:'Quarantine',13:'Borrowed cover',
          16:'High flight, low flight',26:'The heat return',28:'The intake',36:'Empty weight',
          42:'Registration',45:'Sirius',47:'One beacon',48:'Tare'}
def now():return datetime.datetime.now(datetime.timezone.utc).isoformat(timespec='seconds')
def digest(p):
    with Path(p).open('rb') as f:return hashlib.file_digest(f,'sha256').hexdigest()
def atomic(p,data):
    q=p.with_suffix('.new')
    q.write_text(json.dumps(data,ensure_ascii=False,indent=2)+'\n')
    os.replace(q,p)
def load(p):return json.loads(p.read_text())
def read(path):
    with path.open() as f:return list(csv.DictReader(f))
def sequences():
    seq=[]
    for n,shot in SHOTS.items():
        for _,a,length in reels.spans(n):
            seq.append((reels.stem(n,a),n,shot['in']*RATE+a,length))
    assert sum(s[-1] for s in seq)==N
    assert all(a[2]+a[3]==b[2] for a,b in zip(seq,seq[1:]))
    return seq
def probe(file):
    p=subprocess.check_output(['ffprobe','-v','error','-show_streams','-show_chapters',
                               '-show_format','-of','json',str(file)])
    return json.loads(p)
def validate(video,count):
    data=probe(video)
    v=next(s for s in data['streams'] if s['codec_type']=='video')
    assert v['codec_name']=='h264' and v['pix_fmt']=='yuv420p'
    assert v['width']==1920 and v['height']==804
    assert v['r_frame_rate']==v['avg_frame_rate']=='24/1'
    assert all(v[k]=='bt709' for k in ('color_space','color_transfer','color_primaries'))
    assert v['color_range']=='tv' and v['chroma_location']=='center'
    assert int(v['nb_frames'])==count and abs(float(v['duration'])-count/RATE)<1.e-5
    return data
def escape(path):
    return "'"+str(Path(path).resolve()).replace("'","'\\''")+"'"
def titlehash(data,frame,count):
    s=hashlib.sha256()
    for a,b,index,checksum in data:
        if a<frame+count and b>frame:
            s.update(index.encode())
            s.update(checksum.encode())
    return s.hexdigest()
def titles(root):
    result=[]
    for line in (root/'index.txt').read_text().splitlines():
        row=line.split()
        assert len(row)==9
        result.append((int(row[0]),int(row[1]),line,digest(root/row[8])))
    assert len(result)==31
    return result
def job(a,out,seq,script,build,verify=False):
    stem,n,first,count=seq
    meta=ROOT/(stem+'.json')
    record=out/(stem+'.json')
    if not meta.exists():
        if verify:raise RuntimeError('Missing negative '+stem)
        return -1
    source=load(meta)
    movie=ROOT/source['file']
    assert source['transfer']=='TARElog1' and source['shot']==n and source['count']==count
    assert source['first']==first-SHOTS[n]['in']*RATE and source['bytes']==movie.stat().st_size
    key={'v':VERSION,'first':first,'count':count,'shot':n,'negative':source['sha256'],
         'press':build,'type':titlehash(script,first,count),'ev':a.lights.get(str(n),0),
         'crf':a.crf,'monitor_crf':a.monitor_crf,'preset':a.preset}
    if record.exists():
        stats=load(record)
        if key==stats['recipe'] and set(stats['output'])=={'readback',*OUTPUT_NAMES}:
            for k,f in stats['output'].items():
                path=out/f['file']
                if not path.exists() or path.stat().st_size!=f['bytes']:break
                if verify:
                    assert digest(path)==f['sha256'],path
                    if k in OUTPUT_NAMES:validate(path,count)
            else:
                if verify:assert digest(movie)==source['sha256'],stem
                return 0
    if verify:raise RuntimeError('Incomplete or superseded print '+stem)
    if a.status:return 1
    if shutil.disk_usage('.').free<3*1024**3:raise RuntimeError('Check free space')
    with (out/(stem+'.lock')).open('a+') as lock:
        try:fcntl.flock(lock,fcntl.LOCK_EX|fcntl.LOCK_NB)
        except BlockingIOError:return -2
        start=time.monotonic()
        begin=now()
        print('Start',stem,begin,'at',first,'length',count,flush=True)
        if digest(movie)!=source['sha256']:raise RuntimeError('Negative hash mismatch '+stem)
        prefix=out/(stem+'.work')
        args=[a.bin,'--negative',str(movie),'--shot',str(n),'--expect',str(count),
              '--first',str(first),'--threads',str(a.cpu),'--preset',a.preset,
              '--titles',str(a.titles),'--csv',str(prefix)+'.csv','--ev',str(key['ev']),
              '--crf',str(a.crf),'--monitor-crf',str(a.monitor_crf)]
        if not a.no_proof:args+=['--proof',str(out/'proof'/stem)]
        suffixes={'readback':'csv'}
        for kind in OUTPUT_NAMES:
            suffixes[kind]=kind+'.mp4'
            args+=['--'+kind,str(prefix)+'.'+suffixes[kind]]
        log=out/(stem+'.log')
        with log.open('wb') as f:subprocess.run(args,stdout=f,stderr=f,check=True)
        records={}
        for kind,suffix in suffixes.items():
            path=Path(str(prefix)+'.'+suffix)
            rel=stem+'.'+suffix
            if kind in OUTPUT_NAMES:
                validate(path,count)
            else:
                rows=read(path)
                assert len(rows)==count and all(int(r['frame'])==first+i for i,r in enumerate(rows))
            records[kind]=dict(file=rel,bytes=path.stat().st_size,sha256=digest(path))
        if digest(movie)!=source['sha256'] or digest(a.bin)!=build:
            raise RuntimeError('Inputs changed during development')
        if titlehash(titles(a.titles),first,count)!=key['type']:
            raise RuntimeError('Title plate changed during development')
        for k,suffix in suffixes.items():
            os.replace(str(prefix)+'.'+suffix,out/records[k]['file'])
        sec=round(time.monotonic()-start,3)
        atomic(record,{'recipe':key,'output':records,'start':begin,'finish':now(),'seconds':sec})
        print('Developed',stem,now(),sec,flush=True)
        return 2
def roundtrip(a,verify=False):
    build=digest(a.bin)
    script=titles(a.titles)
    tally={key:0 for key in range(-2,3)}
    done=0
    for seq in sequences():
        stem,n,first,count=seq
        if a.only and n not in a.only:continue
        if a.stem and stem not in a.stem:continue
        state=job(a,a.dir,seq,script,build,verify)
        tally[state]+=count
        if state==2:done+=1
        if a.limit and done>=a.limit:break
        if not verify and not a.status and (a.dir/'pause').exists():break
    print('Current',tally[0],'developed',tally[2],'ready',tally[1],
          'other worker',tally[-2],'pending',tally[-1],flush=True)
    return tally
def chapters(p):
    marks=[(s['in']*1000,CHAPTERS[n]) for n,s in SHOTS.items() if n in CHAPTERS]
    with p.open('w') as out:
        print(';FFMETADATA1',file=out)
        for (a,title),(b,_) in zip(marks,marks[1:]+[(384000,None)]):
            print(f'[CHAPTER]\nTIMEBASE=1/1000\nSTART={a}\nEND={b}\ntitle={title}',file=out)
def conform(a):
    assert not a.limit and not a.stem and not a.only and not a.status
    count=roundtrip(a,True)[0]
    if count!=N:raise RuntimeError(f'Checked only {count} of {N} frames')
    release.verify_titles(a.titles)
    starts=[s[2] for s in sequences()]
    marks=[(s['in'],CHAPTERS[n]) for n,s in SHOTS.items() if n in CHAPTERS]
    history=[load(a.dir/(stem+'.json')) for stem,*_ in sequences()]
    audio=probe(a.audio)['streams'][0]
    assert audio['codec_name']=='pcm_s24le' and int(audio['sample_rate'])==48000
    assert audio['channels']==2 and int(audio['duration_ts'])==384*48000
    chapters(a.dir/'chapters.txt')
    outputs={}
    for k,name in OUTPUT_NAMES.items():
        listing=a.dir/(k+'.ffconcat')
        path=MOVIE/(name+'.mp4')
        with listing.open('w') as f:
            print('ffconcat version 1.0',file=f)
            for row in history:
                src=a.dir/row['output'][k]['file']
                print('file '+escape(src),file=f)
                print('duration %.9f'%(row['recipe']['count']/24),file=f)
        scratch=a.dir/(name+'.mp4')
        clean=k=='neutral'
        inp=['ffmpeg','-nostdin','-y','-v','warning','-threads','1','-f','concat','-safe','0',
             '-i',str(listing),'-i',str(a.audio),'-i',str(a.dir/'chapters.txt')]
        if clean:inp+=['-i',str(release.SIDECAR)]
        options=['-map','0:v:0','-map','1:a:0','-map_chapters','2','-map_metadata','-1',
                 '-c:v','copy','-c:a','aac','-ar','48000','-b:a','320k',
                 '-metadata:s:a:0','title=Original score and contact signals',
                 '-metadata:s:a:0','language=und','-metadata:s:v:0','language='+('und' if clean else 'eng'),
                 '-metadata','title=TARE'+(' — Neutral camera master' if clean else ''),
                 '-metadata','comment=Rán, Edda high orbit. 3 August 2300.']
        if clean:
            options+=['-map','3:s:0','-c:s','mov_text','-metadata:s:s:0','language=eng',
                      '-metadata:s:s:0','handler_name=Port records','-disposition:s:0','0']
        subprocess.run(inp+options+['-movflags','+faststart',str(scratch)],check=True)
        if clean:release.opt_in(scratch)
        info=validate(scratch,N)
        assert len(info['chapters'])==len(CHAPTERS)
        stream=next(r for r in info['streams'] if r['codec_type']=='audio')
        assert int(stream['sample_rate'])==48000 and stream['channels']==2 and abs(float(stream['duration'])-384)<.001
        assert len([r for r in info['streams'] if r['codec_type']=='subtitle'])==int(clean)
        stats=release.validate(scratch,info,clean,N,starts,marks)
        outputs[k]={'file':str(path),'bytes':scratch.stat().st_size,'sha256':digest(scratch),**stats}
        print(outputs[k],flush=True)
    if len({m['audio_stream'] for m in outputs.values()})!=1:raise RuntimeError('Audio differs')
    for name in OUTPUT_NAMES.values():os.replace(a.dir/(name+'.mp4'),MOVIE/(name+'.mp4'))
    atomic(a.dir/'release.json',{'movies':outputs,'audio':digest(a.audio),'created':now(),
           'text':digest('design/Print.psv'),'subtitles':digest(release.SIDECAR)})
def main():
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument('--dir',type=Path,default=Path('workshop/processed'))
    p.add_argument('--titles',type=Path,default=Path('workshop/type'))
    p.add_argument('--audio',type=Path,default=Path('workshop/mix/stereo.wav'))
    p.add_argument('--bin',default='workshop/bin/press')
    p.add_argument('--preset',default='veryfast')
    p.add_argument('--crf',type=float,default=14.35)
    p.add_argument('--monitor-crf',type=float,default=15.5)
    p.add_argument('--cpu',type=int,default=1)
    p.add_argument('--limit',type=int,default=0)
    p.add_argument('--only',type=int,nargs='+')
    p.add_argument('--stem',nargs='+')
    p.add_argument('--no-proof',action='store_true')
    p.add_argument('--lights',type=Path,help='Optional JSON mapping shot IDs to display exposure corrections in stops')
    g=p.add_mutually_exclusive_group(required=True)
    for flag in ('available','verify','status','conform','follow'):g.add_argument('--'+flag,action='store_true')
    a=p.parse_args()
    a.lights=load(a.lights) if a.lights else {}
    (a.dir/'proof').mkdir(exist_ok=True,parents=True)
    if a.conform:conform(a);return
    while True:
        report=roundtrip(a,a.verify)
        if not a.follow or not report[-1] or (a.dir/'pause').exists():return
        if a.only or a.stem or a.limit:p.error('Use --follow only for a whole feature')
        if not report[2]:time.sleep(55)
if __name__=='__main__':main()
