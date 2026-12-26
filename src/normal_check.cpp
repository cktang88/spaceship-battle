#include "trace.hpp"
#include "build.hpp"
// Isolate angular smoothing from lighting and overall screen resolution.
int main(){
    Build b(SOUND,2); b.cyl(O,2.f,6.f,IRON,I,48);
    NormalMap map; Mesh& m=b.m();map.init(m);
    int count=0;float err=0.f;
    for(uint i=0;i<m.t.size();++i){
        Tri f=m.t[i];
        for(int j=0;j<3;j++){
            V p=m.p[j==0? f.a : j==1? f.b : f.c];
            V face=unit(cross(m.p[f.b]-m.p[f.a],m.p[f.c]-m.p[f.a]));
            V n=map.sample(i,V2(j==1,j==2),face);
            V expected=i<96?unit(V(0,p.y,p.z)):p.x>0?X:-X;
            float d=length(n-expected);err=std::max(d,err);count++;
            if(!(d<1.e-4))return 1;
        }
    }
    // Rerun the same test at 14 cm diameter. Triangle areas here are
    // below the former cutoff. Degenerate faces still get a finite value.
    for(V &p:m.p)p*=.000035f;
    NormalMap little;little.init(m);
    for(uint i=0;i<m.t.size();++i){
        Tri f=m.t[i];
        V raw=cross(m.p[f.b]-m.p[f.a],m.p[f.c]-m.p[f.a]);
        V face=faceUnit(raw);
        if(std::abs(dot(face,face)-1)>.00002f)return 2;
        for(int j=0;j<3;j++){
            V p=m.p[j==0?f.a:j==1?f.b:f.c];
            V n=little.sample(i,V2(j==1,j==2),face);
            V expected=i<96?unit(V(0,p.y,p.z)):p.x>0?X:-X;
            float d=length(n-expected);err=std::max(d,err);count++;
            if(!(d<1.e-4))return 3;
        }
    }
    if(faceUnit(O)!=X)return 4;
    Build c(SOUND,2);c.box(O,V(3,2,6),IRON);
    NormalMap sharp;sharp.init(c.m());
    if(!sharp.smooth.empty())return 1;
    cout<<count<<" cylinder corners, maximum direction error "<<err<<", sharp cube preserved\n";
}
