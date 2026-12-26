#pragma once
// Slot transforms are measured from the hull model. During ejection a drone
// is carried with the rail, then follows its own tangent. Units km, seconds.
struct Release {
    int side=1,n=0,parent=0,slot=0,branch=0;
    float utc=0;
    V p=O,v=O,a=O;
    float coast=0;
    V position(float age)const{return p+v*age+.5f*a*age*age;}
    V tangent(float age)const{return v+age*a;}
    // Last 350 ms within the departure field. Acceleration is uniform
    // over each craft. See research/constraints for the deeper feeds.
    V merged(float age)const{
        bool blue=side>0;
        int i=blue?(n/24)%20:(n/64)%8;
        float u=(blue?1251.f:1879.f)+(blue?900.f:628.f)*age;
        float s=blue?lin(850,1102,u):lin(1440,1710,u);
        float f=.001f*(1.f-cube(s)*(10.f-15.f*s+6.f*s*s));
        V lane=blue?V(29.f*((i%4)-1.5f),12.f*((i/4)-2),0):
                    V(0,40.f*((i/4)-.5f),36.f*((i%4)-1.5f));
        // The tip acquires its flight acceleration before release.
        float q=lin(-.12f,0.f,age);
        return p+v*age+lane*f+.5f*a*sq(age)*cube(q)*(10.f-15.f*q+6.f*q*q);
    }
    int rail()const{return side==1?slot:parent*16+slot;}
};
inline Release launchOf(int side,int n){
    Release b;
    b.side=side;b.n=n;
    if(side==1){
        b.utc=117.49f+.002985f*n;
        b.slot=n%24;
        int index=11-b.slot/2;
        float flank=n%2?1.f:-1.f;
        float up=index%2?1.f:-1.f;
        b.branch=(index%2)+2*(n%2);
        b.p=V(-2.302f+.278854f*index,-.074872f,flank*1.251f);
        b.v=Z*(flank*.9f);
        b.a=V(.084f,.123f*up,0);
        b.coast=3.2f;
    }else{
        b.utc=129.f+.0024f*n;
        b.parent=n%4;b.slot=(n/4)%16;
        int i=b.slot/2;
        float up=b.slot%2?1.f:-1.f;
        float flank=b.parent%2?1.f:-1.f;
        b.branch=b.slot%2+2*(b.parent%2);
        b.p=V(1.879f,up*(.823f+.199f*i),.082f*flank);
        b.v=X*.628f;
        b.a=V(.087f,.036f*up,.092f*flank);
        b.coast=2.1f;
    }
    return b;
}
inline float doorOpen(int side,int slot){
    return side==1?116.26f+.040f*slot:127.3f+.052f*slot;
}
inline V podSlot(int i){return V(-1.589f+.303425f*(i/2),-.555f,(i%2?1.f:-1.f)*.507f);}
inline float podCue(int i){return 267.29f+.748f*(i/2)+.254f*(i%2?1.f:-1.f);}
