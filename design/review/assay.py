"""Independent checks for TARE. Run with Python 3.10 or newer.
No imports from the production model. Regenerate the two CSV exhibits beside
this file. The first-pass kinematics are frozen as counterfactuals for review.
"""
from pathlib import Path
import csv
import math
import datetime
from decimal import Decimal

OUT=Path(__file__).resolve().parent
D=OUT.parent

def table(name,sep=','):
    with (D/name).open(encoding='utf-8',newline='') as f:
        return list(csv.DictReader(f,delimiter=sep))

def write(name,columns,values):
    with (OUT/name).open('w',encoding='utf-8',newline='') as f:
        w=csv.writer(f)
        w.writerow(columns)
        w.writerows(values)

def dotunit(a,b):
    return sum(x*y for x,y in zip(a,b))/(math.hypot(*a)*math.hypot(*b))

hulls={h["key"]:h for h in table('ships.psv','|')}
bays=table('plans/bays.csv')
zones={(x["hull"],int(x["id"])):x for x in bays}
systems=table('log/compartments.psv','|')
history=table('log/changes.csv')
epochs=table('log/designs.csv')
ports={p['system']:p for p in table('log/ports.csv')}
observations=[]

def note(case,question,n,unit,basis):
    observations.append([case,question,round(n,6) if isinstance(n,float) else n,unit,basis])

def tonnes(key):
    return int(hulls[key]['tonnes'])

def qty(key):
    return int(hulls[key]['units'])

def bay_dims(key,id):
    return tuple(float(zones[(key,id)][n]) for n in ('dx_m','dy_m','dz_m'))

def profile(key):
    return tuple(float(hulls[key][n]) for n in ('length','height','beam'))

def coord(name):
    return tuple(float(ports[name][n]) for n in 'xyz')

def rowmass(row):
    return Decimal(row['tonnes'])+Decimal(row.get('payload_t','0'))

# Two independent reconstructions of the same total.
for h in hulls:
    tally=sum(rowmass(x) for x in bays if x['hull']==h)
    assert abs(tally-Decimal(tonnes(h)))<Decimal('.001'),(h,tally)
for e in epochs:
    entries=[x for x in history if x['year']==e['year']]
    assert len({x['id'] for x in entries})==len(entries)==len(systems)
    assert abs(sum(rowmass(x) for x in entries)-Decimal(e['tonnes']))<Decimal('.001')
note('J02','Hull budgets closed',len(hulls),'classes','Independent sum of fixed plus embarked tonnes per class')
note('J02','System histories closed',len(history),'allocations','Sum over all system types per epoch within one kilogram')
required=qty('ark')*tonnes('ark')
carried=qty('pod')*tonnes('pod')+qty('needle')*tonnes('needle')
dry=tonnes('sound')-carried
assert dry==required
note('J01','Mass due',required,'t','Three civil vessels')
note('J01','Mass released',carried,'t','All lighters and interceptors')
note('J01','Surplus at exact match',dry-required,'t','Before trim tolerance or further losses')

# Search by physical mass. Legal use, ownership, schedule, crew and structural
# bonding are intentionally ignored. Any exclusions need a separate reason.
options=[]
nearest=(float('inf'),)
for w in range(qty('tender')+1):
    for s in range(qty('picket')+1):
        debt=required-w*tonnes('tender')-s*tonnes('picket')
        if abs(debt)<nearest[0]:
            nearest=(abs(debt),w,s,debt)
        for p in range(qty('pod')+1):
            g,left=divmod(debt-p*tonnes('pod'),tonnes('needle'))
            if 0<=g<=qty('needle') and not left:
                options.append([w,s,p,g,w+s+p+g,required])
options.sort(key=lambda a:a[4])
write('Alternatives.csv',['Weirs','Shoals','Pharos','Gannets','separate_bodies','tonnes'],options)
note('J01','Other exact Rán load combinations',len(options),'combinations','Working stock only. One row per mix. See Alternatives.csv')
note('J01','Smallest winning alternative by body count',options[0][4],'bodies','All bodies are separate. A mass match alone does not prove admissibility')
note('J01','Closest Weir and Shoal group',nearest[3],'t still owed',f'{nearest[1]} Weirs and {nearest[2]} Shoals')
note('J01','All Gannets alone',100*qty('needle')*tonnes('needle')/required,'% of balance','Upper limit before any losses')
note('J02','Cost of one lighter left aboard',1e6*tonnes('pod')/required,'ppm','A trim window above this would undermine the last release')
note('J02','Cost of one drone left aboard',1e6*tonnes('needle')/required,'ppm','Bonded payload status and weighed tolerance must be distinguished')
note('J06','Civil capacity',sum(qty(k)*int(h['crew']) for k,h in hulls.items()),'people','Occupancy manifest')
for k1,k2,id1,pitch in [('sound','needle',13,(42,12,30)),('judge','razor',13,(34,36,19)),('sound','pod',25,(179,70,70))]:
    shell=profile(k2)
    assert all(q<=p for q,p in zip(shell,pitch))
    grid=tuple(int(v//p) for v,p in zip(bay_dims(k1,id1),pitch))
    basis=f'Illustrative cell {pitch} m, grid {grid}. Ignores aisles and support equipment'
    note('J06',f'{k1} bay {id1} for {k2}',math.prod(grid),'cells',basis)
    note('J06',f'{k1} bay {id1} loaded',qty(k2)/qty(k1),'bodies','Equal division between carriers for this test')
note('J06','Arks, wet ward allowance',math.prod(bay_dims('ark',26))/int(hulls['ark']['crew']),'m³/person','Gross volume of zone 26 only')
note('J06','Carrier density by bounding box',1000*tonnes('sound')/math.prod(profile('sound')),'kg/m³','Envelope includes the large empty spaces and the fork')
note('J06','Initial shared-slot separation',.002985*340,'m','First draft, outward motion only, prior to revision')
note('J06','Initial wave average',1/.002985,'departures/s','First draft schedule')
note('J06','Given 24 mouths, one lane per mouth',profile('needle')[0]/(.002985*24),'m/s minimum','One body length of clearance. A second lane changes this bound')

# Radiative limit from an independent source of the equation.
epoch=epochs[-1]
idle=float(epoch['idleWasteMW'])*1e6
hot=float(epoch['hotK'])
eps=.88
sigma=5.670374419e-8
flux=eps*sigma*(hot**4-3**4)
area=idle/flux
assert abs(area/1e6-float(epoch['radiating_km2']))<1e-6
# Plate scales derived from the high-detail model's normalization transform,
# metres per sketch unit. Orientation of each slat is 0.39 rad around the keel.
plate_length=10*8.2012
plate_width=29*math.hypot(7.6864*math.cos(.39),7.2996*math.sin(.39))
gross=48*plate_length*plate_width*2
note('J08','Surface flux at idle temperature',flux/1e3,'kW/m²','Emissivity 0.88. Thermal sink at 3 K')
note('J08','Radiating area at idle',area/1e6,'km²','Both faces count if exposed')
note('J08','Gross slat area',gross/1e6,'km²','48 slats, two faces, no obstruction correction')
note('J08','Minimum view factor at idle',100*area/gross,'%','If these are the only emitters, uniform temperature')
note('J08','Required temperature at twice idle rejection',hot*2**.25,'K','Same effective area and view factor, 3 K term ignored')
for key in ['tender','sound']:
    m=float(zones[(key,9)]['tonnes'])*1000
    note('J08',f'{key} illustrative whole buffer',m*140*500/1e12,'TJ','Adverse test only. Constant 140 J/kg/K, 500 K rise, entire zone active')
note('J08','Upper Weir faces',10*65*2.9476*43*2.7669/1e6,'km²','Ten projected top grilles only, before area blocked by structure')
# Points taken from the shot bible. These are independent scale tests,
# not a second physical simulation of the manufactured field.
sun=(-.38,.90,-.18)
giant=(-.185,-.373,-.906)
pole=(.182,.976,-.12)
angular=math.acos(dotunit(sun,giant))
radius=60000
range_km=2.49*radius
cross=range_km*math.sin(angular)-radius
starward=-range_km*math.cos(angular)
limb=2*math.asin(.00376/2)
# The nearest point of each exterior shadow is now the tangent circle at
# the planet, not a projection onto an infinite cylinder. Use the cosine
# rule on the observer, planet centre and limiting surface point.
assert starward>0 and range_km*math.sin(angular+limb)>radius
point_distance=math.sqrt(range_km**2+radius**2-2*range_km*radius*math.sin(angular))
full_distance=math.sqrt(range_km**2+radius**2-2*range_km*radius*math.sin(angular+limb))
assert math.isclose(point_distance,math.hypot(cross,starward))
# The port travels along a parallel of latitude at the reference instant.
# Project the planet pole onto the plane normal to its position vector.
component=dotunit(pole,giant)
normal=[a/math.hypot(*pole)-component*b/math.hypot(*giant) for a,b in zip(pole,giant)]
elevation=math.asin(abs(dotunit(sun,normal)))
assert elevation>math.asin(radius/range_km)+limb
note('J09','Separation of star and planet centres',math.degrees(angular),'degrees','Sky direction vectors as modeled')
note('J09','Apparent radius of Edda',math.degrees(math.asin(radius/range_km)),'degrees','Model radius 60,000 km')
note('J09','Transverse miss of the infinite shadow cylinder',cross,'km','Also requires displacement to the terminator')
note('J09','Port on illuminated side',starward,'km','Along the stellar axis from the centre plane')
note('J09','Minimum distance to point-source shadow',point_distance,'km','Terminator rim, frozen position, grazing the surface')
note('J09','Shadow time at 840 m/s',point_distance/.84/3600,'hours','Straight path, fixed geometry, no braking')
note('J09','Nearest full shadow',full_distance,'km','Chord 0.00376 at the outer stellar limb')
note('J09','Full-shadow time at 840 m/s',full_distance/.84/3600,'hours','Straight path, fixed geometry, no braking')
note('J09','Star elevation above reference orbit',math.degrees(elevation),'degrees','Greater than the sum of the two apparent radii at fixed stellar direction')
note('J13','Height above local ring plane',abs(range_km*dotunit(giant,pole)),'km','Port is well above the local ring plane')
r=1753.
rs=r/math.sqrt(27/4)
GM_sun=1.3271244e20
c=299792458.
mu=rs*c**2/2
intake=(27.,-7.8,.2)
gate=(38.,1.,-4.)
separation=math.dist(gate,intake)
note('J10','Equivalent local Schwarzschild radius',rs,'m','Counterfactual. The critical photon impact parameter is sqrt(27)/2 times this radius')
note('J10','Equivalent local mass',mu/GM_sun,'solar masses','Counterfactual unmagnified Schwarzschild lens')
note('J10','Gate-centre distance',separation,'km','Measured from the displaced intake in the production coordinates')
note('J10','Local gravitational acceleration estimate',mu/(1000*separation)**2,'m/s²','Counterfactual Newtonian scale at gate centre. Excludes full relativity')
note('J10','Outer edge of optical blend',r*7.89/1000,'km','A rendering taper. Mechanical coupling is a different question')
for i,(y,z) in enumerate([(.94,-1.41),(-1.55,3.57),(3.68,-5.22)]):
    gap=math.dist((y,z),intake[1:])
    note('J04',f'Ark {i+1} transverse miss',gap,'km','Centre track to intake centre at equal X')
    note('J04',f'Ark {i+1} gate clearance proxy',11.653-math.dist((y,z),gate[1:])-.497,'km','To nominal luminous radius. Ignores structure, inclinations and fields')

# Editorial seconds are a camera variable until an event clock is specified.
mass=dry*1000
e0=.5*mass*(190**2+2**2)
e1=.5*mass*840**2
expenditure=e1-e0
p=float(epoch['electricMW'])*1e6
note('J11','Minimum carrier kinetic increase',expenditure/1e15,'PJ','Port frame, if the editorial second is a local second')
note('J11','Independent bus shortfall factor',expenditure/(28*p),'×','Power alone over 28 s, no storage, no losses')
note('J11','All pulse stores needed',expenditure/(float(zones[('sound',8)]['tonnes'])*1000)/1e6,'MJ/kg','If 100% of reservoir mass stores energy at perfect efficiency')
note('J11','Initial ark acceleration in the edit',2*.193*1000/9.80665,'g','Apparent acceleration, if local speeds equal editorial speeds')
note('J11','Time stretch for one Earth gravity',math.sqrt(386/9.80665),'×','At constant spatial scale')
for p2 in ('Sirius','Tau Ceti'):
    distance=math.dist(coord('Rán'),coord(p2))
    note('J12',f'Rán to {p2}',distance,'light-years','Euclidean distance, rounded simulated HYG coordinates')
    note('J12',f'Reply time from {p2}',distance*2,'years','Light propagation in both directions with no processing delay')
note('J12','Additional Rán daughter routes',sum(p['via']=='Rán' for p in ports.values()),'routes','Seeding graph only. It has no schedule of live transfer rights')
day=datetime.date(2300,7,11)
event=datetime.date(2300,8,3)
fracture=day+datetime.timedelta(days=17)
note('J13','Time from withdrawal to crossing',(event-day).days,'days','Calendar subtraction')
note('J13','Time from shepherd failure to crossing',(event-fracture).days,'days','Calendar subtraction')
note('J13','Emergency ice replacement rate',required/((event-fracture).days*86400),'t/s','Assumes immediate access to raw feed and zero test time')
note('J13','Population aboard',required/tonnes('ark')*int(hulls['ark']['crew'])/float(ports['Rán']['people'])*100,'% of Rán','Population projected at reference epoch')

# An embarked body is included once, in its mother's inventory.
nested={'needle':('sound',13),'pod':('sound',25),'razor':('judge',13)}
for child,(parent,zone) in nested.items():
    total=tonnes(child)*qty(child)
    embarked=Decimal(zones[(parent,zone)]['payload_t'])*qty(parent)
    assert total==embarked
    note('J06',f'{parent} zone {zone} holds {child}',total/qty(parent),'t per carrier','Cross-check flight stock against payload column')
note('J06','Double count if all rows were added',sum(tonnes(k)*qty(k) for k in nested),'t','The three child rows are already on parent manifests')
note('J06','Full register, loaded once',sum(tonnes(k)*qty(k) for k in hulls if k not in nested),'t','Includes exchange anchor')
trim=required*1.e-6
note('J02','Signed trim each way',trim,'t','One part per million of booked return')
note('J02','Excess after one retained Gannet at full trim',tonnes('needle')-trim,'t','Intact keel. Occupancy is a separate test')
note('J02','Stored energy equivalent for 24 PJ',24e15/c**2,'kg','A mass-equivalent bound, no propellant or erosion included')
note('J03','Remaining quarantine time at latch',198.02+120-307,'s','Start at T+198.02, deadline after 120 s')
note('J03','Gap before pilot if quarantine succeeded',320-198.02-120,'s','Booked administrative closeout T+320')
note('J05','Wait between first cut and first blue launch',117.49-89.51,'s','Includes transfer and trial repair')
note('J05','First Vane age at first planned intercept',147.53-129,'s','For a one-use clock')
note('J12','Recoverable local gravity signal of ice at one km',6.67430e-11*required*1000/1000**2*1e6,'µm/s²','If no other changing source, no obscuring field')
note('J12','Hypothetical deflection over an hour',.5*6.67430e-11*required*1000/1000**2*3600**2,'m','Constant acceleration approximation, relative free motion')
earliest=354-5
people=int(hulls['ark']['crew'])*qty('ark')
wet=384*qty('sound')+48*qty('tender')+8*qty('pod')
note('J13','Time between earliest forecast and passage',earliest-332,'s','Earliest forecast at T+349')
note('J13','Receiving berths if every emergency ward were empty',wet,'places','384 per carrier, 48 per Weir, 8 per Pharos')
note('J13','Fraction movable to emergency wards',100*wet/people,'%','No allowance for combat losses, ward consumption or denied docking')
note('J13','Minimum parallel transfer time',math.ceil(people/(qty('ark')*12*16))*40,'s','Each transfer unit takes 16 people and 40 seconds per collar, 12 collars per district')
note('J13','Required production rate after test',required/earliest,'t/s','No cold proof duration, feed loss or transit')
note('J13','Unbraked reach after test',.21*earliest+.00035*earliest**2,'km','At initial 210 m/s and 0.7 m/s² across the track')
note('J13','Unbraked tow estimate',.84*earliest,'km','At constant 840 m/s without acceleration')
note('J13','Continuous coast for six days',.21*6*86400,'km','Makes the actual time of breakaway essential to the argument')
note('J13','Passenger metabolism',100*people/1.e6,'MW','Illustrative 100 W per person, no inference on survival time')
note('J13','Entrance debris threat',.5*13.22103313**2,'GJ/t','At the nominal port crossing, full relative kinetic energy per tonne')
debris=4*math.pi/3*5000**3*900*5.e-5
note('J13','Illustrative returning branch',debris/1000,'t','10 km visitor at 900 kg/m³. Return fraction 0.005% assumed')
note('J13','Average incident energy if uniform',debris/1000/(math.pi*2100**2)*.5*13.22103313**2,'GJ/km²','Hypothetical column, no prediction of local cover or losses')

# Cross-check the engineering probe by re-adding only the designated faces.
# Independent arithmetic on the same ray sample is not an independent render.
samples=table('engineering/areas.csv')
frames={(s['clock_s'],s['replicate']) for s in samples}
def surface(t,k,names):
    return sum(float(s['effective_km2']) for s in samples if
        s['clock_s']==t and s['replicate']==k and s['hull']=='sound' and s['surface'] in names)
broad=('slat_in','slat_out')
credited=(*broad,'slat_side','aft_grille')
minimum=min(surface(t,k,credited) for t,k in frames)
note('J08','Broad faces at best sampled instant',max(surface(t,k,broad) for t,k in frames),'km²','More area is needed. Only direct sky counted')
note('J08','Credited surfaces at worst sampled instant',minimum,'km²','Adds hot narrow slat walls and aft grilles, omits secondary ironwork')
note('J08','Worst sampled credited rejection',minimum*flux/1000,'GW','Isothermal 1,320 K, gross to a 3 K sink, before external loads or Monte Carlo allowance')
# Average the two repeats at each clock before applying a three-error
# sampling allowance. The survey with hardware includes separate shutter leaves.
def means(data,selected):
    for t in sorted(set(r['clock_s'] for r in data)):
        here=[r for r in data if r['clock_s']==t and selected(r)]
        n=len({r['replicate'] for r in here})
        assert n==2
        value=sum(float(r['effective_km2']) for r in here)/n
        error=math.hypot(*(float(r['mc_se_km2']) for r in here))/n
        yield value,error
def lower(data):
    return min(v-3*e for v,e in means(data,lambda r:r['surface'] in credited))
bare=lower(samples)
fitted=lower(table('engineering/fitted.csv'))
spars=table('engineering/spars.csv')
worst=max(v+3*e for i in ('1','2','3','4')
          for v,e in means(spars,lambda r:r['spar']==i))
area_limit=min(bare,fitted)
note('J08','Best mean of two broad-face samples',max(v for v,e in means(samples,lambda r:r['surface'] in broad)),'km²','Four clock means')
note('J08','Lowest combined mean for parent alone',min(v for v,e in means(samples,lambda r:r['surface'] in credited)),'km²','Before the sampling allowance')
note('J08','Parent alone with margin',bare,'km²','Lowest clock mean minus three estimated standard errors')
note('J08','With attached shutters and lifters',fitted,'km²','Seven clock means, same sampling allowance')
note('J08','Allowable rejection with fittings',area_limit*flux/1000,'GW','Hot walls and aft grilles included')
note('J08','Rejection after isolating the worst spar',(area_limit-worst)*flux/1000,'GW','Subtract most exposed spar plus three standard errors')
# Only after deriving independent values, compare with the engineering record.
answers={r['key']:float(r['value']) for r in table('engineering/results.csv')}
for key,value in [('sep',math.degrees(angular)),('dark',point_distance),('umbra',full_distance),
                  ('beta',math.degrees(elevation)),('total_low',bare),('fitted_low',fitted),
                  ('missing',worst),('damaged',(area_limit-worst)*flux/1000)]:
    assert math.isclose(value,answers[key],rel_tol=1e-8), key
for watts in (100,91,90):
    note('J08',f'No remaining outlet at {watts} GW',38+4.2*watts,'GJ','4.2 s commitment and 38 GJ initial. Joint limit 420 GJ')
for watts in (20,30):
    # Valve trips at 300 GJ with 1.58 s left on the original commitment.
    end=458-watts*(4.2-(300-38)/100)
    note('J08',f'Surviving outlet at {watts} GW',end,'GJ','Opens when 300 GJ is resident. 420 GJ threshold')
note('J08','Local uprating that would save joint',38.e9/(140*500)/1000,'t active','At 70 kJ/kg usable storage per tonne of active material, before installation allowances')
flights=table('engineering/flights.csv')
for key in ('needle','razor'):
    group=min((s for s in flights if s['hull']==key),key=lambda s:float(s['dt_s']))
    assert int(group['count'])==qty(key)
    lift=.5*qty(key)*tonnes(key)*1000*float(group['release_m_s'])**2
    note('J11',f'{key} launch expenditure',lift/1.e12,'TJ','Kinetic energy in the launcher frame, neglecting recoil and losses')
    note('J11',f'{key} later positive changes',float(group['sum_gain_J_kg'])*tonnes(key)*1.e-9,'TJ','Sum of subsequent positive kinetic increments on sampled tracks')
    note('J11',f'{key} largest sampled speed',float(group['max_m_s']),'m/s','Common tracks only. Excludes shot-specific inserts')
note('J11','Maximum main plant contribution in 28 s',p*28/1.e12,'TJ','Even with no other services or losses')
note('J11','Minimum photon thrust expenditure',mass*(840-190)*c/1.e21,'ZJ','Lower bound at collinear velocities, ideal directed photons')
note('J11','Rim acceleration from ark spin',.021**2*499.275,'m/s²','Independent of the translated guide acceleration')

# Alternative aperture and service calculations. The mass-share assumption
# for the eight heads is a design choice, not a measured materials database.
clear={x['measurement']:float(x['value']) for x in table('engineering/clearance.csv')}
for yaw,swift in [(.85,'aft_sweep'),(.50,'aft_narrow')]:
    swing=clear[swift]*math.sqrt(2)
    note('J07',f'Twice area at {yaw} rad',swing,'m half-width','Constant proportions, one linear square-root scale')
    note('J07',f'Free transverse margin at {yaw} rad',clear['aft_keepout']-swing,'m per side','Positive clears only this one geometric constraint')
area_increment=.60*float(zones[('sound',22)]['tonnes'])*(2**1.5-1)
weights=sum(size**3 for size in (1.72,1.32,1.20,.85))
aft_share=1.72**3/weights
long_share=1-.85**3/weights
forge=float(zones[('sound',17)]['tonnes'])
for group,needed in [('all eight',area_increment),('six long heads',area_increment*long_share),('aft pair',area_increment*aft_share),('second power converter',float(zones[('sound',4)]['tonnes'])),('second pulse store',float(zones[('sound',8)]['tonnes']))]:
    note('J07',f'Foundry allowance after fitting {group}',forge-needed,'t left','Negative exceeds whole foundry. Equal mass need not imply equal volume')
note('J07','Doubled plant for 28 s',2*28*p/1.e12,'TJ','No house load or transmission losses')
note('J11','Ark bounding sphere',math.hypot(clear['ark_outer'],clear['ark_half_length']),'km','Conservative rotation envelope')
note('J11','Combined local differential bound',math.hypot(clear['ark_outer'],clear['ark_half_length'])*1000*.0001+.021**2*499.275,'m/s²','Fictional local gradient and independent spin contribution summed')
note('J11','Allowance above bound',9.80665*.05-(math.hypot(clear['ark_outer'],clear['ark_half_length'])*1000*.0001+.021**2*499.275),'m/s²','Assumed 0.05g ward limit')
write('Exhibits.csv',['case','measurement','value','unit','scope'],observations)
print(f'{len(observations)} measurements recorded, {len(options)} exact alternative loads.')
