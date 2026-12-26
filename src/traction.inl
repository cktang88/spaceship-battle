#pragma once
// Body-space field buses in km, after the dimensional fit. Deliberately
// buried. The 20 m service pitch has no corresponding relief in the hull
// facing. At normal incidence the live square occupies exactly 90% of a
// cell. Two returns and a ladder of webs carry the cassette bank, with
// shared ribs at the pitch boundaries. These are envelopes, not solids of
// homogeneous material. See design/engineering/drive.
inline void Build::traction(){
    const float pitch=.020f, active=pitch*sqrtf(.9f);
    // The fifth site sits 830 m aft of the centre to retain torque
    // authority with either missing forward mount, above the feeds.
    for(V p:{V(-2.700,-.090,-.680),V(-2.700,-.090,.680),
             V( 2.700, .090,-.680),V( 2.700, .090,.680),
             V(-.830,0,0)}){
        for(int i=0;i<=16;i++)
            box(p+X*(pitch*(i-8)),V(.00046,.012,.180),STEEL);
        for(int j=0;j<=9;j++)
            box(p+Z*(pitch*(j-4.5f)),V(.320,.012,.00046),STEEL);
        for(float side:{-1.f,1.f})
            box(p+Y*(.00622f*side),V(.320,.00044,.180),INK);
        for(int i=0;i<16;i++)for(int j=0;j<9;j++){
            V c=p+X*(pitch*(i-7.5f))+Z*(pitch*(j-4.f));
            box(c,V(active,.002,active),GRILLE);
            for(float side:{-1.f,1.f}){
                // Shared local bus feeds both conversion faces. Crossed
                // braces avoid a long cantilever on reversal of the force.
                box(c+Y*(.00135f*side),V(active,.0007,active),IRON);
                for(float d:{-1.f,1.f})for(float t:{-1.f,1.f})
                    rod(c+V(.0084f*d,.0017f*side,.0084f*t),
                        c+V(.0043f*d,.006f*side,.0043f*t),.00081f,STEEL,12);
            }
        }
    }
    m().limits();
}
