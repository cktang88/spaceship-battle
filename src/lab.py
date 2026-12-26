#!/usr/bin/env python3
"""Read a camera negative as linear RGB or verify the codec against raw plates.

The log file records light after camera exposure, before print development.
Subtract the exposure in stops (divide the linear array by the CSV multiplier)
to return to the approximate scene-referred scale. For exact values use PFM.
"""
from pathlib import Path
from contextlib import contextmanager
import argparse,csv,json,math,os,subprocess,sys,tempfile
import numpy as np
from layout import timeline

MAX=256.
STEP=1023/np.log1p(256*MAX)
LINEAR=(np.expm1(np.arange(1024)/STEP)/256).astype(np.float32)
def encode(x):
    return np.rint(np.log1p(np.clip(x,0.,MAX)*256.)*STEP).astype('<u2')
def display(x):
    q=np.where(x>.52,.52+.48*(-np.expm1((.52-x)/.48)),x)
    return np.clip(np.where(q<=.0031308,12.92*q,1.055*q**(1/2.4)-.055),0.,1.)
def logdata(p,idx=0):
    """Read one frame without a color-space transform. idx is range-local."""
    md=json.loads(p.with_suffix('.json').read_text())
    assert md['transfer']=='TARElog1' and 0<=idx<md['count']
    result=subprocess.check_output(['ffmpeg','-nostdin','-loglevel','error','-threads','1','-ss',f'{idx/24:.9f}',
        '-i',str(p),'-frames:v','1','-f','rawvideo','-threads','1','-pix_fmt','gbrp10le','pipe:1'])
    y=np.frombuffer(result,'<u2').reshape(3,804,1920)
    return y[[2,0,1]].transpose(1,2,0)
def negative(shot,local,root=Path('workshop/reels')):
    from reels import spans,stem
    n,a,z=next(x for x in spans(shot) if x[1]<=local<x[1]+x[2])
    idx=local-a
    p=root/(stem(n,a)+'.mp4')
    with p.with_suffix('.csv').open() as f:row=list(csv.DictReader(f))[idx]
    assert int(row['frame'])==24*int(timeline()[shot]['start'])+local
    return LINEAR[logdata(p,idx)],row
def save(shot,local,output):
    c,row=negative(shot,local)
    output=Path(output)
    output.parent.mkdir(exist_ok=True,parents=True)
    if output.suffix.lower()=='.exr':
        import OpenEXR
        x=float(row['exposure'])
        data=np.ascontiguousarray(c/x,dtype=np.float32)
        md={'chromaticities':(.64,.33,.30,.60,.15,.06,.3127,.3290),
            'whiteLuminance':8625.,'cameraMultiplier':x,
            'comments':f'TARE / {shot:02}-{local:04} / scene-linear estimate from 10-bit compressed camera log'}
        OpenEXR.File(md,{'RGB':data}).write(str(output))
    else:
        from PIL import Image
        Image.fromarray(np.rint(255*display(c)).astype('u1')).save(output,quality=96,subsampling=0)

def verify(paths):
    """Run a short representative codec cycle. Size comes from the first plate."""
    from linear import read
    from reels import codec
    c=read(paths[0])
    h,w,_=c.shape
    # Include the three channels and a 16-stop smooth test pattern.
    y,x=np.ogrid[:h,:w]
    scale=2.**(16*x/(w-1)-8.)
    ramp=(1.+np.sin(y*.5)*.06)*scale
    test=np.dstack((ramp*.125,ramp*.25,ramp)).astype('f4')
    swatch=np.zeros_like(c)
    for k in range(3):swatch[:,k*w//3:(k+1)*w//3,k]=.18
    def plates():
        yield 'primaries',swatch
        yield 'ramp',test
        for p in paths:
            a=read(p)
            assert a.shape==c.shape
            yield p.stem,a
    with tempfile.TemporaryDirectory() as tmp:
        out=Path(tmp)/'verify.mp4'
        with subprocess.Popen(codec(out,w,h),stdin=subprocess.PIPE) as p:
            for _,a in plates():
                p.stdin.write(encode(a).transpose(2,0,1)[[1,2,0]].tobytes())
            p.stdin.close()
            assert p.wait()==0
        print(f'Bytes per pixel {out.stat().st_size/((len(paths)+2)*w*h):.4f}',file=sys.stderr)
        cmd=['ffmpeg','-v','error','-threads','1','-i',str(out),'-threads','1','-pix_fmt','gbrp10le','-f','rawvideo','-']
        with subprocess.Popen(cmd,stdout=subprocess.PIPE) as p:
            report=csv.writer(sys.stdout,lineterminator='\n')
            report.writerow('plate source_overrange mean_abs_code p99_abs_code p99_abs_display_8 peak_abs_display_8 psnr_display'.split())
            for name,a in plates():
                raw=p.stdout.read(w*h*6)
                scan=np.frombuffer(raw,'<u2').reshape(3,h,w)[[2,0,1]].transpose(1,2,0)
                assert scan.max()<=1023
                diff=np.abs(scan.astype('f4')-encode(a))
                assert diff.max()==0,'Codec changed log RGB'
                if name=='primaries':
                    bars=scan[h//2,[w//6,w//2,5*w//6]]
                    print('Primary sample codes',bars.tolist(),file=sys.stderr)
                    assert np.max(abs(bars.astype('i4')-np.diag([int(encode(.18))]*3)))<=2
                delta=np.abs(display(a)-display(LINEAR[scan]))
                psnr=-10*np.log10(max(1e-12,float((delta**2).mean())))
                report.writerow([name,np.sum(a>MAX),*[f'{r:.4f}' for r in (diff.mean(),np.quantile(diff,.99),
                    255*np.quantile(delta,.99),255*delta.max(),psnr)]])
                if name!='primaries':assert psnr>42 and np.quantile(delta,.99)<.017
            assert not p.stdout.read(1) and p.wait()==0
def main():
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument('--test',type=Path,nargs='+',help='PFM stills of equal size')
    p.add_argument('--frame',nargs=2,type=int,metavar=('SHOT','LOCAL'))
    p.add_argument('-o','--output',type=Path,help='PNG, JPG or EXR')
    a=p.parse_args()
    if a.test:verify(a.test)
    elif a.frame and a.output:save(*a.frame,a.output)
    else:p.error('Specify --test or --frame with --output')
if __name__=='__main__':main()
