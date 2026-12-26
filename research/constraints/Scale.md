# Scale checks

These are original counterfactual calculations from the [class register](../../design/ships.psv), [department allocations](../../design/plans/bays.csv) and [epoch inputs](../../design/log/epochs.psv). All dimensions and masses in the designs are fictional.

## Replace each hull by a closed rectangular box

Use span L, beam B, height H, mass M and assigned skin mass M₂₄. Compute M/(LBH), A = 2(LB + LH + BH), then M₂₄/A. The last column assigns **all** department 24 mass to a uniform 3,000 kg/m³ solid on that box. It omits backing, supports, joints and protection elsewhere. An open fork, a sparse ring or many separate spars has a different surface area. The box result is a comparable reference, neither a thickness recommendation nor a rigorous bound on the modeled hull.

| Class | L × B × H in m | t per hull | Box kg/m³ | Box m² | Skin kg/box m² | Equivalent mm |
|---|---:|---:|---:|---:|---:|---:|
| Sounding | 8400 × 2620 × 1420 | 48,640,000 | 1.556 | 75,312,800 | 31.352 | 10.451 |
| Weir | 2840 × 1100 × 516 | 7,800,000 | 4.839 | 10,314,080 | 37.504 | 12.501 |
| Shoal | 934 × 304 × 234 | 472,000 | 7.104 | 1,147,256 | 25.971 | 8.657 |
| Gannet | 38 × 26 × 9 | 60 | 6.748 | 3,128 | 1.243 | 0.414 |
| Pharos | 172 × 64 × 62 | 16,000 | 23.443 | 51,280 | 12.474 | 4.158 |
| Cradle | 3280 × 994 × 994 | 16,000,000 | 4.937 | 15,017,352 | 48.172 | 16.057 |
| Assize | 3580 × 1740 × 5460 | 57,200,000 | 1.682 | 70,552,800 | 31.288 | 10.429 |
| Writ | 1990 × 510 × 1560 | 4,060,000 | 2.564 | 9,829,800 | 21.242 | 7.081 |
| Harrow | 535 × 235 × 680 | 339,000 | 3.965 | 1,298,650 | 15.889 | 5.296 |
| Vane | 30 × 15 × 32 | 52 | 3.611 | 3,780 | 1.011 | 0.337 |
| The Weighhouse | 4120 × 33500 × 33500 | 2,200,000,000 | 0.476 | 2,796,580,000 | 38.403 | 12.801 |

## Let the design radiator see only cold sky

Take the standing dissipation in the epoch table as a single hot load. At constant assumed gray emissivity 0.88, q = εσ(T⁴ − 3⁴) and A = P/q. σ = 5.670374419 × 10⁻⁸ W m⁻² K⁻⁴. Sum unobstructed emitting sides. This optimistic calculation ignores colder electronics, stellar and planetary input, mutual occlusion, nonuniform temperature and path losses. The first row is a hypothetical comparison using the production inputs, not a measurement of ISS panels.

| Epoch | Standing MW | Surface K | Net kW/m² | Direct emitting m² |
|---:|---:|---:|---:|---:|
| 2026 | 0.075 | 285 | 0.329 | 227.8 |
| 2030 | 0.11 | 290 | 0.353 | 311.7 |
| 2040 | 0.33 | 305 | 0.432 | 764.2 |
| 2050 | 1.7 | 342 | 0.683 | 2,490.3 |
| 2060 | 6 | 385 | 1.096 | 5,472.9 |
| 2070 | 22 | 425 | 1.628 | 13,513.6 |
| 2080 | 55 | 490 | 2.877 | 19,119.8 |
| 2090 | 136 | 555 | 4.734 | 28,725.8 |
| 2100 | 290 | 626 | 7.663 | 37,844.8 |
| 2110 | 650 | 702 | 12.118 | 53,637.7 |
| 2120 | 1,190 | 760 | 16.647 | 71,482.2 |
| 2130 | 2,100 | 817 | 22.232 | 94,457.5 |
| 2140 | 3,310 | 854 | 26.542 | 124,710.2 |
| 2150 | 5,060 | 901 | 32.885 | 153,871.1 |
| 2160 | 7,400 | 935 | 38.137 | 194,039.8 |
| 2170 | 11,000 | 967 | 43.632 | 252,111.3 |
| 2180 | 15,200 | 1,004 | 50.702 | 299,788.1 |
| 2190 | 22,500 | 1,049 | 60.422 | 372,379.8 |
| 2200 | 30,900 | 1,070 | 65.408 | 472,420.7 |
| 2210 | 39,600 | 1,102 | 73.590 | 538,114.1 |
| 2220 | 51,300 | 1,126 | 80.214 | 639,542.5 |
| 2230 | 67,000 | 1,154 | 88.495 | 757,106.8 |
| 2240 | 85,500 | 1,185 | 98.394 | 868,957.0 |
| 2250 | 105,000 | 1,210 | 106.964 | 981,642.6 |
| 2260 | 123,000 | 1,234 | 115.706 | 1,063,041.1 |
| 2270 | 144,000 | 1,255 | 123.785 | 1,163,303.9 |
| 2280 | 164,000 | 1,280 | 133.947 | 1,224,361.2 |
| 2290 | 182,000 | 1,300 | 142.517 | 1,277,037.3 |
| 2300 | 200,000 | 1,320 | 151.492 | 1,320,200.4 |
