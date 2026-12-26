"""Visible-light ruler for Weighhouse 4. Read Photometry.md for scope and units.

From the project root: python3 design/physics/photometry.py --fetch
Caches the published observer, spectrum and optical constants in workshop/transport.
Optional --plates also measures existing NASA JPEGs in research/plates.
Optional --stars compares the 8K sky texture to the local HYG star catalog.
"""
from argparse import ArgumentParser
from hashlib import sha256
from pathlib import Path
from urllib.request import urlopen
from math import asin, atan2, cos, degrees, log2, pi, sin, tan
import io
import numpy as np

CIE = 'https://files.cie.co.at/Publications-datasets/CIE_xyz_1931_2deg.csv'
SED = ('https://archive.stsci.edu/hlsps/muscles/v22/v-eps-eri/'
       'hlsp_muscles_multi_multi_v-eps-eri_broadband_v22_const-res-sed.fits')
METALS = {'Al': 'Rakic', 'Fe': 'Johnson', 'Ti': 'Johnson', 'Cu': 'Johnson', 'Au': 'Johnson'}
SOURCE = {'cie.csv': CIE, 'eps.fits': SED}
SOURCE.update({m+'.yml': f'https://refractiveindex.info/database/data/main/{m}/nk/{source}.yml'
               for m,source in METALS.items()})
DIGEST = {
    'cie.csv':'fa663e3535a7e0763a745993a1f0a192eb0275ac46ad2d1befd7626841e713c1',
    'eps.fits':'f3b5cbdb1bf965a70a0e3c723eaef39f3cbbd5bdee1e691661a9861aaccdb73d',
    'Al.yml':'880bdab6eb8e6486832245ad601ae7b7d97db95113125214ae39dd704b901ac2',
    'Fe.yml':'a4ccb12115f0ca96e5e9fc6586daf528f5e7e8490999b195f3e91adf56850b07',
    'Ti.yml':'4a8c220dfa49b26ec430c0a810dc9972e941f2ec621f4d04be2982ed2105a70a',
    'Cu.yml':'f745baa9b2a25dc9f86afbbe310f3c968fccd2a8d19d6b0fa8397f7ca3512d32',
    'Au.yml':'c10a3b8382fab26d03397f489b7d6f312235e6d27303618dd16c7587485e4282'}
XYZ_TO_RGB = np.array([[3.2404542,-1.5371385,-.4985314],
                       [-.9692660,1.8760108,.0415560],
                       [.0556434,-.2040259,1.0572252]])
LUMA = np.array([.2126,.7152,.0722])
KEY = np.array([1.48,1.29,1.103])  # reference plate, scene-linear RGB
SIGMA = 5.670374419e-8
TSTAR, RSTAR, ALPHA = 5020.38, .759106*695700, .00339  # K, km, radians

def read_data(root, fetch):
    data = {}
    for name,url in SOURCE.items():
        path = root/name
        if path.is_file():
            raw = path.read_bytes()
        elif fetch:
            with urlopen(url, timeout=30) as response:
                raw = response.read()
        else:
            raise FileNotFoundError(f'{path} missing, run with --fetch to retrieve {url}')
        # Only the reference version has the FITS layout and data range used here.
        if sha256(raw).hexdigest() != DIGEST[name]:
            raise ValueError(f'{name} differs from the reference version. Check the published file.')
        if not path.is_file():
            root.mkdir(parents=True, exist_ok=True)
            path.write_bytes(raw)
        data[name] = raw
    return data

def blackbody(cie, T):
    h, c, k = 6.62607015e-34, 299792458., 1.380649e-23
    lam = 1.e-9*cie[:,0]
    B = 2*h*c*c / (lam**5*np.expm1(h*c/(k*T*lam)))
    return 683.e-9*(B@cie[:,1:])  # 1 nm bins, Y in cd/m²

def photometry(data):
    cie = np.loadtxt(io.BytesIO(data['cie.csv']),delimiter=',')
    # MUSCLES v22 extension 1: header length 4 x 2880 B incl. primary.
    # Columns 1–3 give midpoint and edges in Å. Column 12 is Fλ / Fbol in Å⁻¹.
    sed = np.frombuffer(data['eps.fits'],dtype='>f8,>f8,>f8,>f8,>f8,>f8,>i2,>f8,>f8,>i4,>f8,>f8,>f8',
                        offset=4*2880,count=54996)
    nm = sed['f0']/10
    weight = (sed['f2']-sed['f1'])*sed['f11']
    cmf = np.array([np.interp(nm,cie[:,0],col,left=0,right=0) for col in cie[:,1:].T])
    xyz = 683*(cmf@weight)
    star_rgb = XYZ_TO_RGB@xyz
    distance = RSTAR/sin(ALPHA)/149597870.7
    Ir = SIGMA*TSTAR**4*sin(ALPHA)**2
    Iv = Ir*xyz[1]
    Yunit = Iv/(pi*(KEY@LUMA))
    # Independent scale from the bolometric flux at Earth given in the FITS header.
    alternate = 9.80070641194058e-7*1.e-3 * (3.2026*648000/pi/distance)**2
    print(f'Orbit {distance:.6f} AU, L/Lsun {(RSTAR/695700)**2*(TSTAR/5772)**4:.6f}')
    print(f'Irradiance {Ir:.3f} W/m², independent SED value {alternate:.3f} W/m²')
    print(f'380–780 nm energy fraction {weight[(nm>=380)&(nm<780)].sum():.5f}')
    print(f'Efficacy {xyz[1]:.3f} lm/W, illuminance {Iv:.1f} lx, RGB/Y',star_rgb/xyz[1])
    print(f'White {Iv/pi:.1f} cd/m², scene unit {Yunit:.1f} cd/m²')
    print(f'Star / white {1/sin(ALPHA)**2:.1f}, {log2(1/sin(ALPHA)**2):.2f} stops')
    print(f'Uniform disk diameter {degrees(2*ALPHA):.5f}°, projected filling fraction {1/2.49**2:.8f}')
    for T in [TSTAR-57.69,TSTAR,TSTAR+57.69,5098]:
        lit = blackbody(cie,T)[1]*pi*sin(ALPHA)**2
        print(f'T={T:.2f} K, E={SIGMA*T**4*sin(ALPHA)**2:.2f} W/m², blackbody {lit:.1f} lx')
    print('Gray, ε=0.88. T [K], exitance [kW/m²], luminance [cd/m²], scene Y, unconstrained linear RGB')
    for T in [800,1000,1100,1200,1320,1400,1500,1570,1600,1800]:
        rad = .88*blackbody(cie,T)
        print(f'{T:5} {.88*SIGMA*T**4/1000:9.3f} {rad[1]:11.4f} {rad[1]/Yunit:10.6f}',
              XYZ_TO_RGB@rad/Yunit)
    print('Normal incidence of unpolarized light. Metal, photopic fraction, linear RGB reflected / incident')
    for m in METALS:
        curve = data[m+'.yml'].decode().split('    data: |')[1]
        lam,n,k = np.loadtxt(io.StringIO(curve)).T
        eta = np.interp(nm/1000,lam,n)
        kappa = np.interp(nm/1000,lam,k)
        reflectance = ((eta-1)**2+kappa**2)/((eta+1)**2+kappa**2)
        reflected = 683*(cmf@(weight*reflectance))
        print(f'{m:3} {reflected[1]/xyz[1]:.5f}',(XYZ_TO_RGB@reflected)/star_rgb)
    print('Aperture estimate for 1 m², LAMP at full circuit gain before lens scatter')
    aperture = Yunit*(np.array([23,26,27])@LUMA)*.458*.76
    print(f'L={aperture:.0f} cd/m², flux {pi*aperture:.0f} lm in forward hemisphere')
    for distance in [1,10,100]:
        light = aperture/(distance**2+1/pi)
        print(f'{distance} m, {light:.2f} lx = {100*light/Iv:.4f}% key')
    print('One-pixel upper bound, 40° horizontal angle, 1920 pixels')
    omega = (2*tan(pi/9)/1920)**2
    for mag in [-1.46,0,3,6]:
        y = 2.54e-6*10**(-.4*mag)/omega/Yunit
        print(f'V={mag:+.2f}, scene Y={y:.7f}')
    return Yunit

def stars(Yunit):
    import csv
    import gzip
    sk = np.memmap('workshop/maps/sky.f',mode='r',shape=(4096,8192,3),dtype=np.float32)
    # Standard Hipparcos/Gaia ICRS to Galactic rotation. Longitude increases to the left.
    matrix = np.array([[-.0548755604162154,-.8734370902348850,-.4838350155487132],
                       [ .4941094278755837,-.4448296299600112, .7469822444972189],
                       [-.8676661490190047,-.1980763734312015, .4559837761750669]])
    scale = pi/4096
    stats = []
    with gzip.open('research/data/stars.csv.gz','rt') as f:
        for row in csv.DictReader(f):
            m = float(row['mag'])
            if not -2<m<4.5:
                continue
            ra,dec = float(row['rarad']),float(row['decrad'])
            x,y,z = matrix@np.array([cos(ra)*cos(dec),sin(ra)*cos(dec),sin(dec)])
            b = asin(z)
            i,j = int((pi-atan2(y,x))/scale),int((pi/2-b)/scale)
            if abs(b)>pi/3 or i<15 or i>=8192-15:
                continue
            box = sk[j-12:j+13,i-12:i+13]@LUMA
            floor = np.median(np.r_[box[:4].ravel(),box[-4:].ravel()])
            star = box[7:-7,7:-7]-floor
            if star.sum()<1.e-4:
                continue
            multiplier = 2.54e-6*10**(-.4*m)/(cos(b)*scale**2*star.sum()*Yunit)
            stats.append([m,multiplier,star.max()])
    stats = np.array(stats)
    print('Earth-view map diagnostic. Magnitude bin, N, median exposure multiplier and peak')
    for lo,hi in [(-2,1),(1,2),(2,3),(3,4),(4,4.5)]:
        group = stats[(stats[:,0]>=lo)&(stats[:,0]<hi)]
        print(f'{lo:2} to {hi:3}, {len(group):3}, {np.median(group[:,1]):.3g}, {np.median(group[:,2]):.3f}')

def plates():
    from PIL import Image
    # Upper-left origin. Right and bottom pixel coordinates are excluded.
    windows = {
        'docking': {'sky':(590,330,929,395),'foil':(368,944,417,1025),
                    'skirt shadow':(416,1141,448,1168),'skirt sun':(567,1124,578,1149)},
        'station': {'sky':(2020,400,3800,1120),'panel L':(811,1550,924,1676),
                    'panel R':(4435,1070,4515,1290),'radiator':(2352,2224,2450,2398)}}
    for name,rois in windows.items():
        with Image.open(Path('research/plates')/(name+'.jpg')) as im:
            tags = im.getexif()
            exif = tags.get_ifd(34665)
            t, f, iso, mm = [float(exif[n]) for n in [33434,33437,34855,37386]]
            print(f'{name}, {tags[272]}, {mm:g} mm, f/{f:g}, 1/{1/t:g} s, ISO {iso:g}, EV100={log2(f*f/t*100/iso):.3f}')
            print('region, Y-prime percentiles (5, 50, 95), median display-linear Y')
            for label,box in rois.items():
                rgb = np.asarray(im.crop(box),dtype=float)/255
                linear = np.where(rgb<=.04045,rgb/12.92,((rgb+.055)/1.055)**2.4)
                print(f'{label:14s}',np.percentile((rgb@LUMA)*255,[5,50,95]),f'{np.median(linear@LUMA):.6f}')

if __name__ == '__main__':
    p=ArgumentParser(description=__doc__)
    p.add_argument('--fetch',action='store_true',help='retrieve missing publications into the cache')
    p.add_argument('--plates',action='store_true',help='include local NASA photo comparisons')
    p.add_argument('--stars',action='store_true',help='compare local NASA star map to HYG')
    args=p.parse_args()
    np.set_printoptions(precision=6,suppress=True)
    Yunit = photometry(read_data(Path('workshop/transport'),args.fetch))
    if args.plates:
        plates()
    if args.stars:
        stars(Yunit)
