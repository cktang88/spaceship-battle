// All candidate surface area before visibility. Unlike exterior.cpp this
// charges a coating to inside walls and coincident backs as well. One coat
// per triangle, regardless of its authored winding. Output in square metres.
#include "../../src/trace.hpp"
#include <glm/gtx/norm.hpp>
struct Sum{
    uint64_t faces=0;
    array<double,NMAT> m2{};
    void add(const HullData& object,int copies=1){
        for(auto &part:object.parts){
            for(int k=0;k<int(part.t.size());k++){
                Tri t=part.t[k];
                dvec3 p=part.p[t.a],q=part.p[t.b],r=part.p[t.c];
                double a=5e5*length(cross(q-p,r-p));
                if(!isfinite(a)||a<0)throw runtime_error("Bad surface");
                m2.at(part.col[k].m)+=a*copies;
                faces+=copies;
            }
        }
    }
};
int main(){
    cout<<"hull,faces,iron,steel,titanium,white,bone,black,ink,copper,gold,oxide,ochre,grille,radiator,glass,frost,stone,char,seam,cold,blue,ember,red,amber,lamp,furnace,arc,quiet,halo\n";
    cout<<setprecision(12);
    for(int h=SOUND;h<=GATE;h++){
        Sum s;
        s.add(loadMesh(h,2));
        if(h==SOUND)s.add(loadMesh(LIP,2),48);
        cout<<key(h)<<","<<s.faces;
        for(double x:s.m2)cout<<","<<x;
        cout<<"\n";
    }
}
