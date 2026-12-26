"""Double-precision dynamics vs the camera shader at 1/96 s intervals."""
import csv
from pathlib import Path
import sys
import numpy as np

BASE = Path(__file__).resolve().parents[3]
DRIVE = BASE/'design'/'engineering'/'drive'
sys.path[:0] = [str(DRIVE),str(BASE/'src')]
import dynamics as d

with (DRIVE/'mounts.csv').open() as f:
    hull = d.Layout(list(csv.DictReader(f)))
x = np.loadtxt(sys.argv[1], skiprows=1, delimiter=',')
assert x.shape == (3121, 14) and np.isfinite(x).all()
assert abs(x[0, 0]-278.5)<1e-6 and abs(x[-1, 0]-311)<1e-6
assert np.max(abs(np.diff(x[:,0])-1/96.)) < 4e-5
assert np.max(abs(x[:, 3:9])) == 0
assert np.max(abs(x[x[:,0] > 310.33, 3:])) == 0
x = x[(x[:, 0] >= 279) & (x[:, 0] <= 307)]
t = x[:,0]
force = d.Motion(t).F[:,0].clip(min=0)
effective = d.USABLE * hull.active(t, False, ())
area = effective.sum(axis=1)
local = np.divide(force, area, out=np.zeros_like(area), where=area>0)
local_q = local[:,None]*effective/(hull.A*d.USABLE)
errors = np.max(abs(x[:,1]*1.e6-local)), np.max(abs(x[:,3:]*1.e6-local_q))
print('peak / MPa',x[:,1].max(),'effective area / m²',x[:,2].max())
print('peak error / Pa (common, per station)', *errors)
print('peak area error / m²',abs(x[:,2]-area).max())
assert max(errors)<150 and abs(x[:,2]-area).max()<12
assert x[:,1].max()<5.

