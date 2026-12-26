#include "noise.hpp"
#include <omp.h>
// Bake elongated, differentially sheared storm systems in a rotating sky.
// The seam is kept behind the unphotographed night meridian.
struct Gyre{V2 p;float size,twist;};
vector<Gyre> storms;
V stormSurface(float u,float v){
    V2 p(u*2,v);
    float whorl=0;
    for(const auto &a:storms){
        V2 d=(p-a.p)*V2(.73f,1.27f)/a.size;
        float r=dot(d,d);if(r>10)continue;
        float flow=a.twist*expf(-.75f*r);
        float c=cosf(flow),s=sinf(flow);
        p=a.p+V2(c*d.x+s*d.y,-s*d.x+c*d.y)*a.size/V2(.73f,1.27f);
        whorl+=.76f*expf(-3*r)-.44f*expf(-6*sq(r-.66f));
    }
    float lat=p.y;
    float def=fb(p*V2(6,24)+V2(32.4,0),4);
    p.y+=def*.014f+.00186f*cosf(p.x*35.4f+lat*88);
    float jet=noise(149*p.y)+.37f*noise(453*p.y)+.14f*noise(729*p.y);
    p.x+=jet*.031f+.018f*def;
    V2 q=p*V2(36,97);
    float a=fb(q*1.28f,5),b=fb(q*.917f+V2(37,233),5);
    V2 ripple=V2(a,b);
    float eddy=fb(q*1.84f+ripple*3.1f,6);
    float fog=fb(q*3.7f+ripple*5.2f+V2(eddy)*1.62f,6);
    float cirrus=fb(q*V2(2.67,11.37)+ripple*8.f+V2(eddy)*2.43f,5);
    float y=p.y+.0025f*b+.002f*eddy+.00043f*fog;
    float broad=noise(y*21)+.36f*noise(y*53+.11f);
    float bands=noise(y*112.f+4.9f)+noise(y*247.f)*.51f+noise(y*530.f)*.27f;
    float sub=noise(y*1321.f)+noise(y*2430.f)*.51f;
    float base=.1f+.44f*broad+.28f*bands+.085f*sub;
    float h=sat((base-.55f)*1.3f+.44f+whorl*.35f+.2f*def+.2f*a+.25f*eddy+.26f*fog+.11f*cirrus);
    // Cold silicate cloud and a warmer, thin band of high ice.
    V lo(.064,.102,.129),med(.195,.252,.291),hi(.463,.492,.483);
    V albedo=mix(mix(lo,med,ramp(0,.67,h)),hi,ramp(.61f,.99f,h));
    float high=ramp(.74,1.16,broad+.51f*b-.18f*def);
    albedo=mix(albedo,albedo*V(1.46f,1.07f,.82f),high*.68f);
    return albedo*(.81f+.4f*ramp(-.22f,.2f,cirrus+.55f*fog));
}
int main(int argc,char** argv){
    Seed rng(1681);
    for(float y=.04;y<1;y+=.046f){
        int n=int(2+8*rng.u());
        for(int k=0;k<n;k++)storms.push_back({V2((k+.5f+.41f*rng.s())*2/n,y+rng.s()*.023f),rng.range(.0035,.021),rng.s()*9.f});
    }
    storms.push_back({V2(.854,.427),.038,-6.5f});
    storms.push_back({V2(1.178,.389),.037,4.6f});
    storms.push_back({V2(.967,.586),.029,-4.6f});
    int w=8192,h=4096;
    vector<V> image(w*h);
    #pragma omp parallel for schedule(dynamic,16) num_threads(4)
    for(int j=0;j<h;j++)for(int i=0;i<w;i++)image[i+j*w]=stormSurface((i+.5f)/w,(j+.5f)/h);
    ofstream out("workshop/maps/giant.f",ios::binary);
    out.write((char*)image.data(),image.size()*sizeof(V));
    cerr<<"Cloud atlas "<<w<<" × "<<h<<endl;
}
