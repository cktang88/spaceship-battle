"""Check picture timing, audio, captions and chapter metadata in the delivered MP4."""
from fractions import Fraction
import json, struct, subprocess, sys
from pathlib import Path

FPS=24
RATE=48000
SIDECAR=Path('movie/subtitles/Port-records.en.srt')
def need(value,detail):
    if not value:raise ValueError(detail)
def boxes(f,start,end):
    """Yield validated ISO BMFF boxes with payload position and end offset."""
    p=start
    while p<end:
        f.seek(p)
        size,name=struct.unpack('>I4s',f.read(8))
        if size==1:size=struct.unpack('>Q',f.read(8))[0]
        if not size:size=end-p
        need(f.tell()<=p+size<=end,('MP4 box bounds',name,p,size))
        yield name,f.tell(),p+size
        p+=size
def one(items,kind):
    found=[(a,b) for k,a,b in items if kind==k]
    need(len(found)==1,('MP4 needs one',kind,len(found)))
    return found[0]
def subtitle_switch(f):
    f.seek(0,2)
    root=list(boxes(f,0,f.tell()))
    moov=one(root,b'moov')
    need(moov[1]<=one(root,b'mdat')[0],'Movie index must precede payload')
    candidates=[]
    for name,i,j in boxes(f,*moov):
        if name!=b'trak':continue
        children=list(boxes(f,i,j))
        desc=one(boxes(f,*one(children,b'mdia')),b'hdlr')
        f.seek(desc[0]+8)
        # mov_text is sbtl here. A text handler is the separate chapter track.
        if f.read(4)!=b'sbtl':continue
        tkhd,last=one(children,b'tkhd')
        need(tkhd+4<=last,'Short track header')
        candidates.append(tkhd+3)
    need(len(candidates)==1,'Expected one optional subtitle track')
    return candidates[0]
def opt_in(path):
    """FFmpeg enables a lone subtitle even with -disposition 0. Clear only
    track_enabled before validation, keeping track_in_movie, timing and media.
    The caller passes a staged file, never the published master.
    """
    with Path(path).open('r+b') as f:
        at=subtitle_switch(f)
        f.seek(at)
        value=f.read(1)[0]
        need(value&2,'Missing in-movie flag')
        if value&1:
            f.seek(at)
            f.write(bytes([value&0xfe]))
def captions(path,expected=SIDECAR):
    data=subprocess.check_output(['ffmpeg','-v','error','-threads','1','-i',str(path),
            '-map','0:s:0','-f','srt','-c:s','srt','-']).decode('utf8').replace('\r\n','\n')
    need(data==Path(expected).read_text(),f'Caption round trip {path}')
    need(data.count(' --> ')==31,'Caption count')
def verify_titles(folder):
    import titles, tempfile
    with tempfile.TemporaryDirectory() as d:
        ref=Path(d)/'report.srt'
        rows=titles.records()
        titles.srt(rows,ref)
        need(ref.read_bytes()==SIDECAR.read_bytes(),'Caption text or timing is stale')
        index=(Path(folder)/'index.txt').read_text().splitlines()
        need(len(index)==len(rows),'Missing index entries')
        for row,line in zip(rows,index):
            fields=line.split()
            need(list(map(int,fields[:4]))==[row[k] for k in ('start','end','up','down')],'Title timing')
            need(fields[8]==row['key']+'.rgba','Title order')
            # Rerasterise only at conform time. Detect stale letter shapes
            # even when the new line of type has the same bounding box.
            crop,plate,_=titles.typeset(row)
            need(tuple(map(int,fields[4:8]))==crop,('Title crop',row['key']))
            need((Path(folder)/fields[8]).read_bytes()==plate.tobytes(),('Title artwork',row['key']))
def probe(path,*args):
    return json.loads(subprocess.check_output(['ffprobe','-v','error',*args,'-of','json',str(path)]))
def picture_clock(path,video,count,starts):
    data=probe(path,'-select_streams','v:0','-show_packets','-show_entries','packet=pts,dts,duration,flags')
    packets=data['packets']
    tick=Fraction(1,FPS)/Fraction(video['time_base'])
    need(len(packets)==count and tick.denominator==1,'Image rate or count')
    dt=int(tick)
    need(sorted(int(x['pts']) for x in packets)==list(range(0,dt*count,dt)),'Missing or repeated PTS')
    first=int(packets[0]['dts'])
    need(all(int(x['duration'])==dt and int(x['dts'])==first+i*dt for i,x in enumerate(packets)),'Irregular decode interval')
    keys={int(x['pts'])//dt for x in packets if 'K' in x['flags']}
    need(set(starts)<=keys,'Section begins between sync frames')
    return len(keys)
def validate(path,info,clean,count,starts,marks):
    v,=[s for s in info['streams'] if s['codec_type']=='video']
    a,=[s for s in info['streams'] if s['codec_type']=='audio']
    subs=[s for s in info['streams'] if s['codec_type']=='subtitle']
    need(Fraction(a['time_base'])==Fraction(1,RATE) and int(a['duration_ts'])*FPS==count*RATE,'Sound length')
    need(a['codec_name']=='aac' and int(a['channels'])==2 and int(a['start_pts'])==0,'Sound format')
    need(int(v['start_pts'])==0 and v['sample_aspect_ratio']=='1:1','Picture start / aspect')
    need(len(subs)==int(clean),'Subtitle tracks')
    for s in subs:
        need(s['codec_name']=='mov_text' and s['tags']['language']=='eng','Subtitle format')
        need(all(s['disposition'][key]==0 for key in ('default','forced')),'Subtitle is forced on')
        captions(path)
    need(len(info['chapters'])==len(marks),'Chapter count')
    for q,(start,name),(end,_) in zip(info['chapters'],marks,marks[1:]+[(count//FPS,'')]):
        tb=Fraction(q['time_base'])
        need(int(q['start'])*tb==start and int(q['end'])*tb==end and q['tags']['title']==name,('Chapter',name,q))
    keys=picture_clock(path,v,count,starts)
    digest=subprocess.check_output(['ffmpeg','-nostdin','-v','error','-i',str(path),
                            '-map','0:a:0','-c:a','copy','-f','hash','-hash','sha256','-']).decode().strip()
    return {'keys':keys,'audio_stream':digest,'frames':count,'chapters':len(marks),'subtitle':clean}
def decode(path):
    subprocess.run(['ffmpeg','-nostdin','-xerror','-v','error','-threads','1','-i',str(path),
                    '-map','0:v:0','-map','0:a:0','-threads','1','-f','null','-'],check=True)
if __name__=='__main__':
    for path in sys.argv[1:]:
        decode(path)
        print('Decoded',path,flush=True)
