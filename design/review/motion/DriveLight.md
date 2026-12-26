# How many stations should light?

In the first neutral cut an observer could count eleven powered rings. The pressure controller engages five. A separate layer of luminous material on the other six looked active even with their wakes suppressed.

Sounding has four outer field couplers and a larger central coupler. Their common axial pressure is the positive component of the body force along the keel, divided by the sum of engaged areas with a 90% clear fraction. The [independent solver](../../engineering/drive/) carries negative force, transverse load and the moment balance on four shoulder pads. The six smaller stations remain in reserve. Axial thrust alone cannot correct roll, however far the mouths sit from the axis.

| Event | Port clock | Where to look |
|---|---:|---|
| First return | 279.240 s | Upper positive-Z station |
| Opposite side | 280.050 s | Upper negative-Z station |
| Lower pair | 280.852, 281.662 s | Positive then negative Z |
| Last return | 282.780 s | Centre |
| Peak pressure, latch | 307.000 s | 4.79327 MPa across 498,136 m² |
| Structural split | 308.660 s | Brief residual light on the aft fragment |
| Fade complete | 310.330 s | No station contribution |

A registration signal can precede positive keel force. The 420 ms engagement ramp and positive load govern the thin returns on the recessed insulation. The chosen colour, angular spread, diagnostic glint, ripple and decay are art direction. They do not measure exhaust temperature or establish that an invented field transmits momentum. The front of each outlet remains dark enough to resolve the spokes between returns. After capture, the renderer holds the last pressure sample solely to compute a decaying residue. Its trajectory follows the port.

## Recheck the shader

The [probe](ignition.cpp) reads 11 ellipses from the measured model. It checks 240 locations per mouth at intervals of one sixth of a second and samples the renderer's control law at 96 Hz. The [comparison](ignition.py) uses the separate double precision model at the sampled times. The maximum pressure difference through the intact 28 s drive is 7.37 Pa on common pressure and 22 Pa at an individual outlet. The largest engaged area difference is 3.84 m², including time rounding in the 32-bit path. These are upper roundings of observed errors. The samples do not bound every instant or validate the physics of field coupling.

```sh
source environment.sh
g++ -std=c++20 -Iworkshop/tools/usr/include -O1 -march=native -ffast-math design/review/motion/ignition.cpp -o workshop/bin/qignition
workshop/bin/qignition > workshop/qignition.csv
python3 -B design/review/motion/ignition.py workshop/qignition.csv
```

The old bright photographs in [the first optics review](../Optics.md) describe an earlier exposure. The change affects direct material emission, nearby light, and the separate depth-tested wake. The pressure law does not apply to the pilot lighters leaving the carrier.
