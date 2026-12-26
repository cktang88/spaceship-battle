"""Single replacement tests can miss a jointly indispensable pair.
Uses the published chronology, no numerical libraries or downloads.
"""
import itertools,sys
import history as h

def losses(d):
    return {k for k,v in d.items() if h.reference[k]<=h.REPORT<v}

def withdraw(*gates):
    return h.resolve(dict(h.tests['screen'],remove=' '.join(gates)))[0]

def interactions():
    eligible=[k for k,g in h.nodes.items() if g['kind'] not in ('variant','reference','settlement')]
    one={k:losses(withdraw(k)) for k in eligible}
    full=0
    for a,b in itertools.combinations(eligible,2):
        both=withdraw(a,b)
        lost=losses(both)
        assert (one[a]|one[b])<=lost
        extra=lost-one[a]-one[b]
        full+=1
        if not extra:
            continue
        row=h.transport[h.delay_for(both),2300]
        yield h.row(first=a,second=b,additional_missed=len(extra),
                    seed_in_extra=int('seed' in extra),open_ports=row['ports'],
                    additional=' '.join(k for k in h.nodes if k in extra))
    assert full==1275

def timing():
    for a in ('screen','takeoff','narrow','fission'):
        for y in range(0,81,10):
            spec=dict(h.tests[a],postpone=f'yards:{y}')
            d,p=h.resolve(spec)
            lag=h.delay_for(d)
            census=h.transport[lag,2300]
            yield h.row(route=a,additional_yard_years=y,yards=d['yards'],powered_lab=d['laboratory'],
                supplying=p['laboratory'][0],seed=d['seed'],transport_delay=lag,ports=census['ports'],
                ran=census['ran_open'],office=d['district'],accord=d['accord'],fare=d['fare'])

def main():
    a,b=list(interactions()),list(timing())
    assert len(a)==11 and sum(r['seed_in_extra'] for r in a)==7
    assert len(b)==36 and [r['transport_delay'] for r in b[:9]]==['0','10','20','30','30','30','30','30','40']
    for name,rows in [('interactions.csv',a),('timing.csv',b)]:
        file=h.HERE/name
        if '--check' in sys.argv:
            if h.table(rows)!=file.read_text(encoding='utf-8'):
                raise SystemExit(f'{name} differs')
        else:file.write_text(h.table(rows),encoding='utf-8')
    print('PASS 1,275 pairwise omissions, 11 interacting pairs and 36 independent calendar perturbations.')
if __name__=='__main__':
    main()
