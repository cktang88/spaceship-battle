#!/usr/bin/env python3
"""Cut the original score and contact recordings to picture. 48 kHz float stereo.

The inputs are original project recordings kept separately from the public tree.
All cue times are seconds on the final screen clock. A camera cut does not imply a
change in radio perspective. Events on local pickups do not travel in the vacuum.
"""
from pathlib import Path
import argparse,subprocess,sys,math,csv,json,re
import numpy as np
from scipy import signal,ndimage
import soundfile as sf

RATE=48000
SAMPLES=384*RATE
FRAMES=384*24
def samples(s):return int(round(RATE*s))
def amp(db):return np.power(10.0,np.asarray(db,dtype=np.float32)*.05)
def gainride(out,points):
    """Fader linear in dB, clipped to the first and last values."""
    if not points:return
    p,g=zip(*points)
    assert all(a<b for a,b in zip(p,p[1:]))
    for a in range(0,len(out),RATE):
        chunk=out[a:a+RATE]
        chunk*=amp(np.interp(np.arange(a,a+len(chunk))/RATE,p,g))[:,None]
def band(x,kind,hz):
    """Two-pole minimum-phase, no pre-echo."""
    if not hz:return x
    return signal.sosfilt(signal.butter(2,hz,btype=kind,output='sos',fs=RATE),x,axis=0).astype('f')
def level(x):return 20*math.log10(max(1e-10,float(abs(x).max())))
def ebb(x,t0,t1):
    for buf,t in ((x,t0),(x[::-1],t1)):
        m=min(samples(t),len(buf))
        if m:
            u=np.linspace(0,1,m,dtype='f')
            buf[:m]*=(.5-.5*np.cos(u*np.pi))[:,None]

class Desk:
    def __init__(self,folder):
        self.folder=Path(folder)
        self.music=np.zeros((SAMPLES,2),dtype='f')
        self.contact=np.zeros_like(self.music)
        self.edits=[]
    def clip(self,stem,at,start,end,db,tag,pan=0,rate=1,fade=(.015,.08),hp=0,lp=0,reverse=False,ride=None):
        score=stem in ('berth','flights','tide','receipt')
        with sf.SoundFile(self.folder/(stem+'.wav')) as f:
            assert f.channels==2 and f.samplerate==RATE
            assert samples(end)<=len(f) and 0<=start<end
            f.seek(samples(start))
            y=f.read(samples(end)-samples(start),dtype='float32')
        if reverse:y=np.ascontiguousarray(y[::-1])
        if rate!=1:
            from fractions import Fraction
            r=Fraction(rate).limit_denominator(240)
            y=signal.resample_poly(y,r.denominator,r.numerator,axis=0)
        y=band(band(y,'highpass',hp),'lowpass',lp)
        if ride:gainride(y,[(s-at,vol) for s,vol in ride])
        ebb(y,*fade)
        y*=amp(db)
        if pan:
            # Keep centre information. Move the near reflections with the source.
            a,b=(pan,pan) if isinstance(pan,(float,int)) else pan
            q=np.linspace(a,b,len(y),dtype='f')
            y[:,0]*=np.sqrt(1-q)
            y[:,1]*=np.sqrt(1+q)
        i=samples(at)
        assert 0<=i and i+len(y)<=SAMPLES,(stem,at,len(y)/RATE)
        out=self.music if score else self.contact
        out[i:i+len(y)]+=y
        self.edits.append((round(at,5),round((i+len(y))/RATE,5),round(at*24),
                            'score' if score else 'signal',tag,stem,start,end,db,
                            rate,(round(float(pan),4) if isinstance(pan,(float,int)) else pan),hp,lp,round(level(y),2)))
    def arrange(self):
        c=self.clip
        # Four movements. The gallery and the convoy are heard from the
        # carrier, then from the gate's records, finally the last lighter.
        c('berth',0,0,114,0,'I   The manifest',fade=(.12,1.85),ride=[
            (0,3),(6,4.1),(10.8,3),(14,10.5),(32,10.3),(50,11.5),(62,10.3),
            (66,6.5),(69,4),(71,5.2),(75,6),(84,7),(88,9),(104,9),(113,2)])
        c('flights',112.85,0,109.5,0,'II   Borrowed cover',fade=(.28,3.2),ride=[
            (112.85,-3.1),(115,1.3),(134,2.4),(140,0),(146,0),(151,1),
            (158,-2.1),(164,-2.6),(170,-.6),(176,-.3),(182,-1.8),(189,-2.2),
            (193,.4),(198,-.3),(202,-1.3),(207,2.3),(215,3)])
        c('tide',213.34,0,65,0,'III   Angle of return',fade=(1.9,2.7),ride=[
            (213,3),(222,3.4),(224,-2.6),(230,-1.3),(235,0),(244,-1),
            (248.5,-2.9),(249.55,-6),(250.6,5),(259,6.2),(267,7.5)])
        c('receipt',286.0,0,98,0,'IV   The weighing',fade=(1.2,3.1),ride=[
            (286,10),(296,12),(304,7),(316,4.5),(326,6.5),(329,3.5),
            (330.82,-4),(330.98,-11.09),(331.42,-11.33),(331.88,-4.59),
            (333.9,-5.7),(335,-1.2),(337,5),(339,5),
            (342.7,-2.4),(348.7,-2),(352,3),(356,6),(361.4,7),(366,11),(381,11)])

        # July 11. A physical pawl, four strains on the register and the
        # same ticking service line later heard when the gauge reads zero.
        c('hull',.03,12.86,31.62,7,'Guide pickup',.12,.74,(.8,2.8),lp=2300)
        c('latch',.12,0,4,-4,'Pawl',.17,.87,hp=30)
        c('latch',2.26,15.87,19.56,-1,'Bond register',(-.46,.14),1.13,lp=3700)
        c('induction',.72,0,4.19,-13,'Tow reference',(.45,-.3),.67,fade=(.52,.95),lp=720)
        # July 28. The impact is silent at distance. It is the returned
        # stress pulse in the shepherd and the readout which cut through.
        c('impact',10.82,0,5.8,0,'Shepherd contact',(-.22,.33),1.04,hp=24)
        c('buckling',10.16,.33,5.66,-4.2,'Splitting shepherd',(.68,.1),1.07,hp=172,lp=5300)
        c('buckling',15.78,24,28.87,-1.7,'Clasts on the forward meter',(.25,-.36),.96,(.018,.8),hp=85)
        c('stream',16.12,.2,2.78,5,'A single crossing',(-.8,.68),1.37,lp=3600)
        # August 3. Stay sparse. Ticks carry more information than bass.
        c('hull',22.64,12.95,37.45,5.2,'Vacant berth',-.12,.95,(1.4,3.2))
        c('beacon',24.06,4.92,9.4,2.8,'Unanswered query',-.29)
        c('latch',31.94,20.84,23.22,-11,'Empty stop',.24,.72,lp=1900)
        c('transit',34.4,23.84,30.2,-14,'Station current',(.4,.1),.57,(1.6,1.1),lp=1350)
        c('latch',46.46,15.86,19.36,-5,'Recall register',.29,.72,lp=2100)
        c('beacon',52.83,10.9,11.91,-6,'Civil acknowledgment',-.17)
        c('hull',51.11,14.4,34.02,6.5,'Pressurized cargo',-.26,1.26,(1.35,2.6),lp=2100)
        c('propulsion',60.03,0,9.18,-13,'Carrier baseband',(-.08,.57),.78,(.81,2.1),lp=590)
        c('latch',69.92,4.91,10.87,-4.8,'Indexing saddle',(.43,-.33),1.14)
        c('latch',74.65,11.1,13.73,-1,'Close stops',(-.14,-.57),1.59,hp=90)

        # Fold seam. The opening is a rise in the carrier array error.
        c('fields',78.9,12,17.05,-4.8,'Inverted clocks',(.72,-.51),.73,(.08,.6),reverse=True)
        c('transit',80.91,.38,1.72,-5.8,'Court arrives',.11,.85,hp=38)
        c('hull',84.56,13.12,37.98,9.3,'Custody carrier',.08,.91,(1.31,2.9),lp=1200)
        c('strain',86.56,.04,4.34,-13,'Two races',-.28,.64,lp=1400)
        c('latch',93.51,4.89,10.84,-10,'Outer index',(.2,.61),.86,lp=3300)
        c('beacon',97.62,4.94,9.4,5,'Cross ranging',-.26,1.48,lp=5000)
        c('fields',103.37,23.8,29.44,-3,'Arc established',(-.55,.58),1.03)
        c('fields',107.91,18.91,21.4,-4.4,'Fault pulse',.17,.9,hp=35)
        c('impact',112.91,18.69,22.4,2.3,'Shoal • first departure',-.42,.82)
        c('strain',113.30,.05,3.36,-3.6,'Shoal • loss of shear path',(.18,.75),1.1)
        c('impact',117.3,6.72,13.95,-1,'Breaking contacts',.41,1.3,lp=2400)
        c('fields',125.65,5.7,9.7,-4.7,'Borrowed shield',(-.58,.46),.68)
        c('fields',131.86,11.78,16.89,-3,'Seal flowing closed',(.61,-.43),.81)
        c('induction',133.4,16,21.48,3.8,'Repair path',.21,1.03,hp=94)


        # Twenty-four physical launch bores. Listen first in the fairing,
        # then on the selected airframe. Its clocks leave the array for a
        # fraction of a second at the end of the roll.
        c('latch',137.16,5.39,10.98,-2.1,'Outer shutter',(.41,.05),1.02)
        c('stream',140.92,21.18,26.83,1.7,'Launch rail 1',(-.6,.26),1.04,hp=87)
        c('induction',140.38,8,13.28,-.2,'Launch rail 2',.6,.83)
        c('propulsion',142.31,.35,10.64,-10.2,'Launch induction',(-.24,.32),1.18,(1.5,1.07),lp=2300)
        c('stream',145.93,0,2.97,8,'Nose crossing',(-.73,.72),1.13)
        c('stream',147.55,7.08,9.42,1.3,'Break coupling',.25,.82)
        c('induction',148.32,24,28.67,-6.1,'Roll through null',(.59,-.72),1.08,(.075,.31))
        c('induction',149.08,16,21.65,7.9,'Array edge',(-.5,.51),1.2,(.19,.35),hp=56)
        c('fields',152.31,23.68,26.62,-4,'Synchronization 4',-.53,.63)
        c('induction',154.07,0,5.47,-8.3,'Pursuit',(.18,-.54),1.,lp=4000)
        c('propulsion',158.86,22.63,27.84,-7.7,'Interlock relay',(.28,-.37),.96,(.52,.2),lp=4300)
        c('latch',159.16,15.82,19.22,0,'Embedded clasts',.48,1.47,hp=660)
        c('stream',160.8,0,2.56,9.3,'Over the optical keel',(-.84,.83),.81,hp=200)
        c('impact',163.43,19,22.25,-3.8,'Under the lip',.42,1.63,hp=100)
        c('fields',165.01,12.02,16.98,-5.7,'Timers in descent',(-.61,.54),.927,lp=2600)
        c('fields',169.97,5.86,9.01,-4.7,'Leading inversion',(.49,-.27),1.39,hp=117)
        c('impact',170.09,6.79,12.96,.1,'Multiple contacts',(-.52,.59),1.19,hp=63)
        c('transit',174.43,23.22,29.12,-2.2,'High path',(-.65,.23),1.1)
        c('stream',178.85,20.98,25.98,-1.5,'Break low',.57,1.2,hp=174)
        c('latch',182.72,20.45,23.44,-1.4,'Skirmish',.19,1.43,hp=95)
        c('fields',184.78,18.96,21.5,-6.7,'Pursuer mark',(-.48,.14),1.17)
        # A different release sound for each of the steering lines.
        c('induction',188.18,8.07,10.41,1.8,'Line 1 • shutter',.22,.97)
        c('buckling',188.63,.97,5.31,-2.8,'Line 1',(-.5,.27),.9)
        c('stream',190.2,.66,2.92,6.5,'Vanishing reference',(.82,-.69),1.15)
        c('impact',194.82,6.75,13.06,-1.4,'Line 2',.33,.77,hp=31)
        c('latch',195.22,11.2,13.7,-2.6,'Line 2 • rotor',(.63,.15),.87)
        c('fields',198.35,0,2.12,-11,'Tow alarm',-.49,.78,lp=2600)
        c('buckling',202.78,7.91,14.91,-9.8,'Rejecting the load',(0,.29),.842,lp=2400)
        c('impact',207.32,19,22.91,-2,'Aft trip',(.54,.29),.68)
        c('strain',208.89,.06,4.06,-4.7,'Weir • heat return',.39,.83,lp=5300)
        c('impact',208.78,0,6.23,.0,'Weir • failure',(-.27,-.04),1.04)
        c('hull',212.27,18.61,36.12,7.8,'Socket clock',.18,1.56,(.4,.7))
        c('latch',215.95,15.45,19.59,.2,'Custody index',-.13,.93,hp=145)
        c('beacon',218.86,9.81,10.53,0,'Discharge warning',-.21,1.19)

        # A remote tide. The whole orchestra stops with the fracture.
        c('latch',219.31,.12,3.84,-7.3,'Black intake',(.24,-.27),.58,lp=530)
        c('transit',221.51,.15,1.87,-4.8,'Dump valve',.04,1.09,hp=33)
        c('transit',220.94,8.12,21.97,-5.7,'Tidal return',(.18,-.13),.899,(.6,.29),lp=3120)
        c('fields',228.45,23.85,29.57,-4.4,'Second path',(-.4,.53),.52,hp=111,reverse=True)
        c('propulsion',235.5,21.18,27.79,-14,'Hot engine',(.08,-.64),.78,(1.37,.3),lp=1800)
        c('hull',240.49,24.49,37.51,6.9,'Captured hull',-.42,1.54,(1,.66),hp=140)
        c('latch',244.48,10.97,13.86,-3,'Stretched mounting',(-.11,.27),.54)
        c('strain',244.25,12.14,17.85,-6.3,'Parting',(.35,-.43),1.056,(.25,.11),lp=4000)
        c('strain',249.399,6.84,10.05,-1.2,'Mechanical break',(-.38,.43),1.1,fade=(.05,.4),hp=51)
        c('impact',249.18,6.81,10.04,-2.1,'Mechanical break • keel',.1,.82,lp=590)
        c('fields',254,12.17,17.45,-11.6,'Last folding light',(.48,-.48),.71,reverse=True)
        c('hull',251.92,13.54,34.18,6,'Remnant',.27,.84,(2.63,3.47),lp=2800)
        c('stream',259.62,.18,2.36,3,'Close fragment',(.79,-.58),.8,lp=2300)
        c('stream',264.33,7.12,8.92,-7,'Core burn',-.45,.75,lp=1340)
        c('beacon',267.44,4.94,8.99,2.25,'Civil receiver',-.11)
        c('transit',262,23.26,30.73,-10.3,'Draining the field',(.13,.28),.515,(1.37,1.53),lp=2100,reverse=True)
        c('fields',274.07,6.02,9.37,-9.2,'Last seal',(-.43,-.12),.7,lp=3940)
        c('beacon',277.9,10.91,11.94,-4.8,'Civil acknowledgment repeated',-.12)
        c('hull',275.32,12.94,21.58,5.6,'Handoff',0,.93,(.57,1.5),lp=940)
        # The unambiguous gap between a decision and an obedience.
        c('latch',286.04,15.91,19.37,1.76,'Release word',-.14,1.21,hp=104)
        c('hull',287.27,12.9,37.62,7.65,'Lighter gallery',.19,1.22,(1.46,2.41))
        c('latch',290.62,0,4,-5.1,'First lighter',(-.44,-.21),1.32)
        c('stream',291.1,21.31,26.55,-1.8,'Bilateral departure',(-.53,.62),.892)
        c('latch',294.83,10.87,13.84,-3.2,'Last lighter',.58,1.06)
        c('stream',295.87,.3,2.52,3.1,'Peel',(.53,-.22),.61)
        c('induction',297.13,16.11,22.44,-1.2,'Control bus idles',(.1,.53),1.2,lp=2200)
        c('latch',301.96,20.63,23.08,1.8,'Dry tag',.08,1.09,lp=3500)
        c('propulsion',302.76,0,28,0,'Last drive',(.16,-.11),1.,(.46,.48),ride=[
            (302,-7),(306.5,-5),(310,-7),(316,-8.7),(319,-11),(323,-7),(326,-6),(330,-1)])
        c('stream',305.9,7.12,9.3,1.1,'Reserve arm',-.48,.73)
        c('fields',317.77,5.86,9.31,-5.5,'Attack on the keel',(-.51,.57),1.26,hp=137)
        c('strain',318.4,.07,3.42,-6.9,'Screen trip',.42,.86,hp=81)
        c('fields',320.6,11.89,17.62,-3.6,'Escort takes the injury',(.69,-.65),1.24,hp=117)
        c('induction',325.38,24,28.5,-10.7,'Rise to register',(-.4,.33),.79,reverse=True)
        c('transit',319.62,8.42,20.96,-6,'Last approach',(.08,-.11),1.115,(2.17,.19),lp=1450)
        # Timestamp from physical registration, peak deliberately 260 ms later.
        c('latch',330.53,0,3.81,-.8,'Registration',.04,1.)
        c('buckling',332.47,16.03,21.91,-5.8,'Separation after weighing',(-.4,.44),.93)
        c('buckling',331.57,.41,5.51,-3.5,'Fractures at the registration plane',(.61,-.54),1.18,hp=72)
        c('buckling',334.6,23.96,28.73,-1.9,'Remaining clips',.47,1.36,hp=201)
        c('transit',333.84,23.11,31.23,-5.9,'Weight consumed',(-.26,.34),1.07,(.13,.64),lp=3300)
        c('latch',340.09,20.75,23.32,-5,'Irrevocable',-.22,.65,lp=1260)
        c('fields',340.68,23.98,29.01,-8.3,'Counterstroke',(-.54,.38),.83,hp=158)
        c('hull',344.37,22.51,35.73,6,'Civil hull',-.18,.84,(1.53,2.81))
        c('transit',347.94,8.96,21.91,-8.7,'Transit record',(.21,-.05),1.679,(.61,.56))
        c('beacon',357.83,10.89,11.85,-4.1,'Third acknowledgment',-.08)
        c('latch',361.55,15.78,19.35,-2.6,'Signed twice',.12,1.14,hp=200)
        c('hull',365.77,15.31,32.41,5.6,'South Arc • remaining line',.15,1.14,(1.75,4.14),lp=2800)
        # Pharos 15. Follow the real fractional clock in src/blocking.inl.
        for k in range(107,114):
            for b,(phase,src,cut,db) in enumerate(((.11,.10,.44,-9.7),(.33,.493,.864,-6.8))):
                at=24+(k+phase-15*.083)/.31
                if not 367<at<376:continue
                c('beacon',at-.022,src,cut,db+.38*(k-108),'Witness • '+str(k)+'AB'[b],
                  .18-(at-367)*.033,1.,(.008,.019),hp=110)
        c('hull',376.12,19.67,25.38,4.2,'Title • flux stops',0,.79,(.77,2.64),lp=170)


    def printsheet(self,path):
        with Path(path).open('w',newline='') as fp:
            w=csv.writer(fp,lineterminator='\n')
            w.writerow(['at_s','out_s','frame','bus','cue','source','in_s','end_s','gain_db','rate','pan','highpass_hz','lowpass_hz','peak_dbfs'])
            w.writerows(sorted(self.edits))

def loudness(path):
    """R128 with 4x-equivalent peak detection in ffmpeg. Analysis only."""
    run=subprocess.run(['ffmpeg','-nostdin','-hide_banner','-threads','1','-filter_threads','1',
        '-i',str(path),'-vn','-af','loudnorm=I=-18:LRA=17:TP=-2:print_format=json','-f','null','-'],
        stdout=subprocess.DEVNULL,stderr=subprocess.PIPE,text=True,check=True)
    txt=run.stderr
    result=json.loads(txt[txt.rindex('{'):txt.rindex('}')+1])
    stats={k[6:]:float(v) for k,v in result.items() if k.startswith('input_')}
    print(path,stats,flush=True)
    return stats
def tame(x,ceiling):
    """Peak envelope common to L/R. Look ahead 6 ms, release over 95 ms."""
    linked=np.maximum(abs(x[:,0]),abs(x[:,1]))
    # Work on the maxima of 0.5 ms cells, attack ahead of the peak.
    power=linked.reshape(-1,24).max(1)
    limit=np.minimum(0,ceiling-20*np.log10(np.maximum(power,1e-6)))
    # Long falling exponential. Preserve the attack value across a raised
    # cosine smoothing kernel, including interpolation at the cell edges.
    floor=ndimage.minimum_filter1d(limit,29,mode='nearest')
    for j in range(1,len(floor)):
        if floor[j]>floor[j-1]*.9947:floor[j]=floor[j-1]*.9947
    ride=ndimage.gaussian_filter1d(floor,3,truncate=4)
    print('Peak trim',round(float(ride.min()),2),'dB, seconds above 1 dB',np.count_nonzero(ride<-1)/2000,flush=True)
    p=np.arange(len(ride))*24+11.5
    for i in range(0,len(x),RATE):
        x[i:i+RATE]*=amp(np.interp(np.arange(i,i+RATE),p,ride))[:,None]
    return x
def main():
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument('--source',default='workshop/originals')
    p.add_argument('--dir',default=Path('workshop/mix'),type=Path)
    p.add_argument('--sheet',type=Path)
    p.add_argument('--gain',type=float,default=3.45)
    p.add_argument('--measure-only',type=Path)
    p.add_argument('--stems',action='store_true')
    p.add_argument('--ceiling',type=float,default=-3.4)
    a=p.parse_args()
    if a.measure_only:
        loudness(a.measure_only);return
    a.dir.mkdir(parents=True,exist_ok=True)
    d=Desk(a.source)
    d.arrange();d.printsheet(a.sheet or a.dir/'cues.csv')
    print(len(d.edits),'cues. Score / sensors',level(d.music),level(d.contact),flush=True)
    if a.stems:
        for k,v in [('signal',d.contact),('score',d.music)]:
            sf.write(a.dir/(k+'.wav'),v,RATE,subtype='FLOAT')
    # Clear sub-audible DC. The meter and safety ceiling see the same signal.
    x=band(d.music+d.contact,'highpass',21)
    del d
    x*=amp(a.gain)
    print('Pre-dynamics',level(x),flush=True)
    tame(x,a.ceiling)
    assert np.isfinite(x).all() and level(x)<=a.ceiling+.1
    # Reproducible TPDF dither at 24-bit, leave end silence bit-exact.
    rng=np.random.default_rng(903)
    for i in range(0,len(x),RATE):
        b=x[i:i+RATE]
        if np.any(abs(b)>1e-6):
            b+=(rng.random(b.shape,dtype='f')-rng.random(b.shape,dtype='f'))/8388608
    out=a.dir/'stereo.wav'
    sf.write(out,x,RATE,subtype='PCM_24')
    assert sf.info(out).frames==SAMPLES
    loudness(out)
if __name__=='__main__':main()
