#!/usr/bin/env python3
"""Contact sheets and an edge/tonal report on a selection of film frames."""
import sys
from pathlib import Path
import argparse
from PIL import Image,ImageDraw,ImageFont
import numpy as np
import math
import re
from collections import defaultdict
def main():
    ap=argparse.ArgumentParser()
    ap.add_argument('dirs',nargs='+',type=Path)
    ap.add_argument('-o',default='workshop/views.jpg',type=Path)
    ap.add_argument('-w',type=int,default=442)
    ap.add_argument('-n',type=int,default=3)
    ap.add_argument('-s',default='1-48')
    ap.add_argument('--report',action='store_true')
    ap.add_argument('--rows',action='store_true')
    ap.add_argument('--seq',action='store_true')
    a=ap.parse_args()
    sel=set()
    for g in a.s.split(','):
        s,e=([int(i) for i in g.split('-')]+[int(g.split('-')[0])])[:2]
        sel.update(range(s,e+1))
    paths=defaultdict(list)
    for d in a.dirs:
        for p in sorted(d.iterdir()):
            if p.suffix not in {'.ppm','.jpg','.png','.jpeg'}: continue
            h=re.match(r'(\d+)-(\d+)',p.stem)
            if not h or int(h[1]) not in sel: continue
            paths[int(h[1])].append((int(h[2]),p))
    ls=[]
    for k,q in sorted(paths.items()):
        ls.extend(p for n,p in sorted(q))
        if a.rows:
            ls.extend([None]*(-len(ls)%a.n))
    w=a.w
    h=round(w/2.39)
    font=ImageFont.truetype('/usr/share/fonts/truetype/dejavu/DejaVuSansMono.ttf',12)
    if not ls:raise ValueError('No candidate frames')
    sheet=Image.new('RGB',((w+2)*a.n,(h+3)*math.ceil(len(ls)/a.n)),(48,51,57))
    for i,p in enumerate(ls):
        if p is None: continue
        im=Image.open(p).convert('RGB')
        im=im.resize((w,h),Image.Resampling.LANCZOS)
        if a.report:
            x=np.asarray(im,dtype=float)@np.array([.21,.72,.07])
            print(p.stem, ' '.join('%3d'%q for q in [x.mean(),*np.percentile(x,[25,75,98.5,99.96]),100*(x>128).mean(),100*(x<13).mean()]))
        dr=ImageDraw.Draw(im)
        dr.text((6,h-17),p.stem,font=font,fill='#c2c4c4',stroke_width=1,stroke_fill='#090c0f')
        sheet.paste(im,((i%a.n)*(w+2),(i//a.n)*(h+3)))
    a.o.parent.mkdir(parents=True,exist_ok=True)
    sheet.save(a.o,quality=94)
if __name__=='__main__':main()
