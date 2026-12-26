// The plates are added after dimensional fitting. Build only those parts
// and compare them to the same 24 channel planes as Build::corridors.
#include "../../../src/build.hpp"
#include "../../../src/gallery.inl"
#include "../../../src/traction.inl"
int main(){
    Build b(SOUND,2);
    b.traction();
    const auto &m=b.out.parts.front();
    cout<<setprecision(11)<<"site,x_m,y_m,z_m,size_x_m,size_y_m,size_z_m,active_m2,"
        "closest_channel,lower_gap_m,upper_gap_m\n";
    int id=0;
    for(V centre:{V(-2.7,-.09,-.68),V(-2.7,-.09,.68),V(2.7,.09,-.68),
                  V(2.7,.09,.68),V(-.83,0,0)}){
        V lo(1e9),hi(-1e9);
        vector<V> points;
        for(V p:m.p)if(length(p-centre)<.2f){
            points.push_back(p);lo=glm::min(lo,p);hi=glm::max(hi,p);
        }
        if(points.empty())throw runtime_error("Missing frame");
        double area=0.;
        for(size_t k=0;k<m.t.size();k++)if(m.col[k].m==GRILLE){
            auto face=m.t[k];
            V p=m.p[face.a];
            if(length(p-centre)>.2f)continue;
            V n=cross(m.p[face.b]-p,m.p[face.c]-p);
            area+=std::max(0.,.5e6*n.y);
        }
        double lower=1e9,upper=1e9;string nearest;
        for(int d:{-1,1})for(int j=0;j<12;j++){
            auto q=gallery::blue(j,d);
            dvec3 o(q.origin);
            dvec3 rlo=o+dvec3(-q.w,-q.h,d<0?-1.1665:q.bottom);
            dvec3 rhi=o+dvec3(q.w,q.h,d<0?-q.bottom:1.1665);
            double g=length(glm::max(dvec3(0),glm::max(dvec3(lo)-rhi,rlo-dvec3(hi))));
            if(g<lower){lower=g;nearest=to_string(j)+(d==1?"+":"-");}
            for(V p:points){
                // Closest witness on a straight, finite piece of the actual
                // channel. The untapered portion ends at q.neck.
                dvec3 local=transpose(dmat3(q.basis))*(dvec3(p)-o);
                dvec3 contact=glm::clamp(local,dvec3(-q.w,-q.h,q.bottom),dvec3(q.w,q.h,q.neck));
                upper=std::min(upper,double(length(local-contact)));
            }
        }
        cout<<++id;
        for(V x:{centre,hi-lo})cout<<','<<1.e3*x.x<<','<<1.e3*x.y<<','<<1.e3*x.z;
        cout<<','<<area<<','<<nearest<<','<<1.e3*lower<<','<<1.e3*upper<<'\n';
    }
}
