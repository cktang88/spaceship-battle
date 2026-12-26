// Construct normalized CAD contours straight from the production ray queries.
// One cell = longest dimension / n. The contours themselves carry physical units.
#include "../../src/trace.hpp"
int main(int argc,char**argv){
    if(argc<2)return 1;
    int resolution=argc>2?atoi(argv[2]):1080;
    Trace scene(1);
    for(int id=SOUND;id<=GATE;id++){
        scene.begin();scene.add({id,{O,I}});scene.end();
        for(int v=0;v<3;++v){
            V u=v==1?-Z:Y,r=v==2?-Z:X,ray=cross(u,r);
            V size=bounds[id];
            float L=maxi(size),w=fabs(dot(r,size)),h=fabs(dot(u,size));
            float step=std::max(w,h)/resolution;
            int nx=std::ceil(w/step)+6,ny=std::ceil(h/step)+6;
            std::ofstream file(string(argv[1])+"/"+key(id)+"-"+to_string(v)+".grid",std::ios::binary);
            file<<nx<<" "<<ny<<" "<<std::setprecision(10)<<step*1000<<"\n";
            for(int j=0;j<ny;++j)for(int i=0;i<nx;++i){
                const V s=step*((i+.5f-nx*.5f)*r-(j+.5f-ny*.5f)*u);
                Hit t;
                file.put(scene.trace(s-1.8f*L*ray,ray,t)?1:0);
            }
            if(!file.good())return 2;
        }
    }
}
