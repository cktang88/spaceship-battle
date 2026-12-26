#!/usr/bin/env python3
"""Typeset the seized records on their own screen clock. Produce overlay negatives and SRT."""
import argparse,csv,sys,math,re,json,unicodedata
from functools import lru_cache
from pathlib import Path
from PIL import Image,ImageDraw,ImageFont,ImageFilter
import numpy as np
from layout import timeline

W,H=1920,804
X,Y=104,72
PAPER=(238,239,232)
INK={'compact':(244,184,132),'civil':(218,205,172),'blue':(161,207,222)}
FONTS=Path('design/type')
FPS=24
def records():
    with open('design/Print.psv') as src:items=list(csv.DictReader(src,delimiter='|'))
    shots=timeline()
    for j,q in enumerate(items):
        q['start']=round(float(q['in'])*FPS);q['end']=round(float(q['out'])*FPS)
        q['key']=str(j+1).zfill(2)
        q['title']=q['voice']=='title'
        q['up']=21 if q['title'] else 7
        q['down']=32 if q['title'] else 9
        q['shot']=next(int(n) for n,s in shots.items()
                        if s['in']*FPS<=q['start'] and q['end']<=s['out']*FPS)
        assert q['line1'] and q['end']-q['start']>3*FPS and (not j or items[j-1]['end']<q['start'])
    assert len(items)==31 and items[-1]['end']<FPS*384
    return items
def stamp(frame):
    n=round(frame*1000/FPS)
    return f'{n//3600000:02}:{n//60000%60:02}:{n//1000%60:02},{n%1000:03}'
def srt(items,path):
    path.parent.mkdir(parents=True,exist_ok=True)
    with path.open('w',encoding='utf-8') as f:
        for j,r in enumerate(items,1):
            f.write(f"{j}\n{stamp(r['start'])} --> {stamp(r['end'])}\n")
            for v in ('heading','line1','line2'):
                word=r[v]
                if word:f.write(re.sub(r' +',' ',word).replace(' / ',' • ')+'\n')
            f.write('\n')
def opacity(r,frame):
    u=min(1,max(0,min((frame+.5-r['start'])/r['up'],(r['end']-.5-frame)/r['down'])))
    return u*u*(3-2*u)
@lru_cache(None)
def font(style,size):
    return ImageFont.truetype(str(FONTS/('IBMPlexMono-Medium.ttf' if style=='label' else 'Barlow-Medium.ttf')),size)
def tracked(d,pos,font,word,fill,gap):
    x,y=pos
    for ch in word:
        if d:d.text((round(x),y),ch,anchor='ls',font=font,fill=fill)
        x+=font.getlength(ch)+gap
    return x-pos[0]-gap
def typeset(r):
    # Fourfold supersampling preserves the thin shoulders and tracked numerals.
    # Content bounds are measured before choosing which short side to hang from.
    S=4
    if r['title']:
        face=font('title',109*S)
        gap=79*S
        label=r['line1']
        width=tracked(None,(0,0),face,label,(0,0,0),gap)
        canvas=Image.new('RGBA',(int(math.ceil(width/S)+18)*S,144*S))
        d=ImageDraw.Draw(canvas)
        tracked(d,(9*S,110*S),face,label,(229,227,216),gap)
        left=(W-round(canvas.width/S))//2
        top=(H-round(canvas.height/S))//2
    else:
        face=font('heading',44*S)
        small=font('label',23*S)
        gap=round(S*1.66)
        header=re.sub(' +/ +','  /  ',r['heading'])
        lines=[r['line1']]+([r['line2']] if r['line2'] else [])
        # Only the audit is a two-column report. Values on both lines end at
        # the same right tab. Ordinary messages retain their sentence spacing.
        audit=('PORT AUDIT' in header)
        if audit:
            groups=[re.split('  +',line) for line in lines]
            assert len(groups)==2 and all(len(x)==2 for x in groups)
            valueWidth=max(face.getlength(x[1]) for x in groups)
            dataWidth=max(face.getlength(x[0]) for x in groups)+48*S+valueWidth
        else:
            lines=[re.sub('  +','   ',line) for line in lines]
            dataWidth=max(face.getlength(s) for s in lines)
        hWidth=tracked(None,(0,0),small,header,INK[r['voice']],gap)
        width=math.ceil(max(dataWidth,hWidth)/S)
        assert width<866, (r['key'],width,r['line1'])
        hh=108+53*(len(lines)-1)
        canvas=Image.new('RGBA',((width+26)*S,(hh+26)*S))
        d=ImageDraw.Draw(canvas)
        tracked(d,(12*S,33*S),small,header,INK[r['voice']],gap)
        for k,line in enumerate(lines):
            y=(94+53*k)*S
            if audit:
                label,value=groups[k]
                d.text((12*S,y),label,anchor='ls',font=face,fill=PAPER)
                d.text((12*S+dataWidth,y),value,anchor='rs',font=face,fill=PAPER)
            else:d.text((12*S,y),line,anchor='ls',font=face,fill=PAPER)
        left=(X-12 if r['pos'][1]=='l' else W-X-12-width)
        top=(Y-12 if r['pos'][0]=='t' else H-Y-12-hh)
    # Filter alpha in premultiplied space. RGB on the soft edge is undiluted.
    art=canvas.resize((canvas.width//S,canvas.height//S),Image.Resampling.LANCZOS)
    lay=Image.new('RGBA',(W,H));lay.alpha_composite(art,(left,top))
    a=lay.getchannel('A')
    bounds=a.getbbox()
    l,t,p,b=bounds
    assert l>W*.04 and p<W*.96 and t>H*.055 and b<H*.945
    if not r['title']:
        # Two soft reductions of local exposure under letters. Avoid a solid
        # matte across the shot even if the background is the sunlit planet.
        env=a.filter(ImageFilter.MaxFilter(11)).filter(ImageFilter.GaussianBlur(11))
        near=a.filter(ImageFilter.GaussianBlur(2.4))
        local=np.array(env,dtype='f')/255
        rim=np.array(near,dtype='f')/255
        yy,xx=np.ogrid[:H,:W]
        distance=np.maximum(0,np.maximum(l-xx,xx-p))**2/(161**2)+np.maximum(0,np.maximum(t-yy,yy-b))**2/(96**2)
        heel=.229*np.exp(-distance*1.68)
        opacity=1-(1-heel)*(1-.77*np.minimum(local*1.25,1))*(1-.77*rim)
        veil=Image.new('RGBA',(W,H),(0,2,4,0));veil.putalpha(Image.fromarray(np.rint(opacity*255).astype('uint8')))
        lay=Image.alpha_composite(veil,lay)
    crop=lay.getbbox()
    return crop,lay.crop(crop),bounds
def preview(r,picture,layer):
    box,plate,bounds=layer
    width,height=picture.size
    out=picture.resize((W,H),Image.Resampling.LANCZOS).convert('RGBA')
    out.alpha_composite(plate,(box[0],box[1]))
    return out.convert('RGB').resize((width,height),Image.Resampling.LANCZOS)
def main():
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument('--out',default=Path('workshop/type'),type=Path)
    p.add_argument('--srt',default=Path('movie/subtitles/Port-records.en.srt'),type=Path)
    p.add_argument('--study',nargs='*',type=Path,help='Still directories, newest versions first')
    p.add_argument('--only',type=str,default='')
    a=p.parse_args()
    items=records();srt(items,a.srt)
    a.out.mkdir(exist_ok=True,parents=True)
    with (a.out/'index.txt').open('w') as f:
        for r in items:
            if a.only and r['key'] not in a.only.split(','):continue
            layer=typeset(r)
            crop,image,bounds=layer
            filename=r['key']+'.rgba'
            (a.out/filename).write_bytes(image.tobytes())
            print(r['start'],r['end'],r['up'],r['down'],*crop,filename,file=f)
            if a.study:
                sn=r['shot']
                still=next((match for folder in a.study for match in sorted(folder.glob(f'{sn:02}-*.ppm'))),None)
                pic=Image.new('RGB',(960,402)) if sn==48 else Image.open(still)
                preview(r,pic,layer).save(a.out/(r['key']+'.jpg'),quality=94,subsampling=0)
            print(r['key'],r['shot'],*bounds,len(image.tobytes()),flush=True)
if __name__=='__main__':main()
