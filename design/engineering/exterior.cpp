// Measure exposure from the flight meshes. Build and run as described in
// Exterior.md. Every incident line is sampled in the perpendicular disk
// enclosing the projected ship. Only its first hit is a directly exposed face.
#include "../../src/trace.hpp"
#include <numbers>
struct Estimate {
    uint64_t rays=0,hits=0;
    double x=0,q=0;
    array<double,NMAT> mat{};
};
int main(int argc,char**argv){
    int rays=argc>1?stoi(argv[1]):196608,first=argc>2?stoi(argv[2]):0,last=argc>3?stoi(argv[3]):GATE;
    if(rays<4096||first<0||last<first||last>CRADLE)return 1;
    Trace scene(1);
    vector<string> colors={"iron","steel","titanium","white","bone","black","ink","copper","gold","oxide","ochre","grille","radiator","glass","frost","stone","char","seam","cold","blue","ember","red","amber","lamp","furnace","arc","quiet","halo"};
    cout<<setprecision(10)<<"hull,run,lines,hits,exposure_m2,se_m2";
    for(auto &c:colors)cout<<","<<c;
    cout<<"\n";
    for(int h=first;h<=last;h++){
        scene.begin();Body b{h,{O,I}};b.clock=0;scene.add(b,2);
        if(h==SOUND){
            // Dry approach. The 48 shutters are closed.
            for(int j=0;j<12;j++)for(float s:{-1.f,1.f})for(float a:{-1.f,1.f}){
                V p(-2.302f+.278854f*j,-.074872f+.018f*a,1.184f*s);
                scene.add({LIP,{p,s<0?rx(PI):I}},2);
            }
        }
        scene.end();
        float radius=.50001f*length(bounds[h]);
        double m2=4*std::numbers::pi*radius*radius*1.e6;
        for(int run=0;run<2;run++){
            Estimate e;
            Seed rng(29701+7079*h+run*805);
            for(int k=0;k<rays;++k){
                float z=2.f*rng.u()-1.f,theta=TAU*rng.u();
                float r=sqrtf(std::max(0.f,1.f-z*z));
                V n=V(z,r*cosf(theta),r*sinf(theta));
                V a=unit(cross(n,std::abs(z)<.87f?X:Y)),b=cross(a,n);
                float s=sqrtf(rng.u()),az=TAU*rng.u();
                V o=(n*1.02f+s*(a*cosf(az)+b*sinf(az)))*radius;
                Hit hit;e.rays++;
                if(!scene.trace(o,-n,hit))continue;
                const auto& inst=scene.items[hit.inst];
                int m=inst.geo->mesh->col[hit.prim].m;
                e.mat.at(m)++;e.hits++;
            }
            double p=double(e.hits)/e.rays;
            cout<<key(h)<<","<<run<<","<<e.rays<<","<<e.hits<<","<<m2*p<<","<<m2*sqrt(p*(1-p)/(e.rays-1.));
            for(auto a:e.mat)cout<<","<<m2*a/e.rays;
            cout<<endl;
        }
    }
}
