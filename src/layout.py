#!/usr/bin/env python3
"""Build the camera pass at 8 exposures/s and a 24 fps editorial map."""
import csv,subprocess,sys,os
from pathlib import Path
from contextlib import ExitStack

def timeline():
    rows=[]
    for p in ['Opening','Edit']:
        with open('design/'+p+'.psv') as f:
            rows.extend(list(csv.DictReader(f,delimiter='|')))
    shots={}
    for r,b in zip(rows,rows[1:]):
        n=int(r['slate'])
        t=int(r['start'])+24
        shots[n]={**r,'in':t,'out':int(b['start'])+24,
                  'frames':24*(int(b['start'])+24-t),
                  'slug':f'P{n-48}' if n>=49 else f'{n:02}'}
    assert sum(s['frames'] for s in shots.values())==9216 and len(shots)==51
    return shots
def label(time):
    return f'{time//60:02}:{time%60:02}'
def ass(time):
    return f'0:{label(time)}.00'
def animatic():
    Path('movie').mkdir(exist_ok=True)
    Path('workshop').mkdir(exist_ok=True)
    shots=timeline()
    subtitle=Path('workshop/layout.ass')
    with open('design/Timeline.csv','w') as e,subtitle.open('w') as q:
        dst=csv.writer(e)
        dst.writerow(['screen_in','screen_out','edit_in','render_id','slate','pass','title','duration_frames','camera','beat'])
        q.write("""[Script Info]
ScriptType: v4.00+
PlayResX: 960
PlayResY: 472
YCbCr Matrix: TV.709
[V4+ Styles]
Format: Name, Fontname, Fontsize, PrimaryColour, SecondaryColour, OutlineColour, BackColour, Bold, Italic, Underline, StrikeOut, ScaleX, ScaleY, Spacing, Angle, BorderStyle, Outline, Shadow, Alignment, MarginL, MarginR, MarginV, Encoding
Style: type,Noto Sans Mono,18,&H00EAE3D9,&HFFFFFF,&H00151C21,&H00151C21,0,0,0,0,100,100,1,0,1,0,0,7,0,0,0,1
Style: beat,Noto Sans,20,&H00DEE3E4,&HFFFFFF,&H00222222,&H00000000,0,0,0,0,100,100,0,0,1,0,0,7,0,0,0,1
[Events]
Format: Layer, Start, End, Style, Name, MarginL, MarginR, MarginV, Effect, Text
""")
        for n,s in shots.items():
            t=s['in']
            dst.writerow([label(t),label(s['out']),s['start'],n,s['slug'],s['pass'],s['shot'],s['frames'],s['move'],s['action']])
            def line(x,y,tx,style='type',fmt=''):
                q.write('Dialogue: 0,'+ass(t)+','+ass(s['out'])+','+style+',,0,0,0,,{\\pos('+str(x)+','+str(y)+')'+fmt+'}'+tx+'\n')
            line(21,414,'T A R E    /   '+s['slug']+'    '+label(t)+'   –   '+label(s['out'])+'     '+s['pass'].upper(),fmt=r'\c&H99C9F6&\fs16')
            line(21,437,s['shot'],style='beat',fmt=r'\b1\fs23')
            line(323,438,s['move'],style='beat',fmt=r'\c&HBFBCB1&\fs18')
            line(937,414,'RÁN     /     CAMERA STUDY     /     8 FPS',fmt=r'\an9\fs15\c&HAE9D83&')
    run=sys.argv[1] if len(sys.argv)>1 else 'workshop/bin/tare'
    cpu=sys.argv[2] if len(sys.argv)>2 else '4'
    tmp='workshop/layout.mp4'
    with open('workshop/layout.log','wb') as f:
        p=subprocess.Popen([run,'--w','960','--cpu',cpu,'--layout','--list',','.join(str(n) for n in shots),'--stride','3','--n','-1','--csv','workshop/poses.csv','--pipe'],stdout=subprocess.PIPE,stderr=f)
        code=subprocess.call(['ffmpeg','-nostdin','-v','error','-filter_threads','1','-y','-f','rawvideo','-s','960x402','-pix_fmt','rgb24','-r','8','-i','-','-an','-vf',f'pad=960:472:0:0:color=0x0e141b,scale=out_color_matrix=bt709:out_range=tv,format=yuv420p,ass={subtitle}','-c:v','libx264','-crf','17','-preset','veryfast','-colorspace','bt709','-color_trc','bt709','-color_primaries','bt709','-threads','1','-movflags','+faststart',tmp],stdin=p.stdout)
        p.stdout.close()
        if p.wait() or code:
            raise RuntimeError('Blocking failed')
    n=subprocess.check_output(['ffprobe','-v','error','-show_entries','stream=nb_frames','-of','csv=p=0',tmp]).decode().strip()
    assert int(n)==3072
    os.replace(tmp,'movie/TARE-Layout.mp4')
    os.replace('workshop/poses.csv','design/Blockout.csv')
if __name__=='__main__':animatic()
