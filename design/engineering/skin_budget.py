#!/usr/bin/env python3
"""Compare isotropic projected exposure, surface stock and department 24.

Use the baked ledgers from exterior.cpp and stock.cpp. The constant-density
coating examples intentionally charge every face to the same department.
They do not claim that a working drive, window and protective skin share a
finish. Both the 3000 kg/m³ trial density and the thicknesses are assumptions.
"""
import csv,io,math,sys
from pathlib import Path
D=Path(__file__).resolve().parent
def table(file):
    with (D/file).open() as f:return list(csv.DictReader(f))
def main():
    stock={r['hull']:r for r in table('stock.csv')}
    inventory={r['hull']:float(r['tonnes'])*1000 for r in table('../plans/bays.csv') if r['id']=='24'}
    exposure=table('first_hit.csv')
    fleet=table('../plans/fleet.csv')
    fields=list(exposure[0])[6:]
    assert set(stock)==set(inventory) and len(fields)==28 and len(stock)==11
    rho=3000.0
    results=[]
    for ship in fleet:
        key=ship['key']
        active=[r for r in exposure if r['hull']==key]
        assert {r['run'] for r in active}=={'0','1'} and len(active)==2
        mass=inventory[key]
        stats=stock[key]
        area=sum(float(stats[k]) for k in fields)
        for r in active:
            assert math.isclose(sum(float(r[k]) for k in fields),float(r['exposure_m2']),rel_tol=1.e-8)
            assert int(r['lines'])>=196608
        hits=sum(float(r['exposure_m2']) for r in active)/2
        se=math.hypot(*(float(r['se_m2']) for r in active))/2
        assert 0<hits<area
        z=abs(float(active[0]['exposure_m2'])-float(active[1]['exposure_m2']))/(2*se)
        assert z<4
        def visible(names):
            return 100*sum(float(r[k]) for k in names.split() for r in active)/(2*hits)
        L,W,H=[float(ship[k]) for k in ('length','beam','height')]
        box=2*(L*W+W*H+H*L)
        pct=lambda um:100.*(um*1e-6)*area*rho/mass
        row=dict(hull=key,skin_kg=mass,box_m2=box,stock_m2=area,exposure_m2=hits,combined_se_m2=se,run_gap_sigma=z,
                 kg_per_box_m2=mass/box,kg_per_stock_m2=mass/area,kg_per_exposed_m2=mass/hits,
                 budget_stock_mm=mass*1000/(rho*area),budget_exposure_mm=mass*1000/(rho*hits),
                 all_faces_25um_pct=pct(25),all_faces_100um_pct=pct(100),all_faces_1mm_pct=pct(1000),
                 gray_white_black_pct=visible('iron steel titanium white bone black ink'),
                 copper_gold_zones_pct=visible('copper gold'),
                 thermal_slots_pct=visible('grille radiator furnace'),visible_lights_pct=visible('cold blue ember red amber lamp arc quiet halo'),
                 other_pct=visible('oxide ochre glass frost stone char seam'))
        assert abs(sum(list(row.values())[-5:])-100)<.00001
        results.append(row)
    output=io.StringIO()
    w=csv.DictWriter(output,fieldnames=list(results[0]),lineterminator='\n')
    w.writeheader()
    for r in results:w.writerow({k:("%.10g"%v if type(v)==float else v) for k,v in r.items()})
    file=D/'skin_budget.csv'
    if '--check' in sys.argv:assert file.read_text()==output.getvalue()
    else:file.write_text(output.getvalue())
    print('Verified two independent line samples on each of 11 hulls, all 28 channels and 11 skin ledgers.')
if __name__=='__main__':main()
