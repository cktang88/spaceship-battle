#pragma once
// Conservative screen windows. All bounds are rebuilt at the current shutter
// time, including the actual pivots of each moving mesh. The projection of any
// point of a box entirely in front of the lens lies between its projected
// corners. A box containing the lens plane covers the entire image here.
// The masks only skip impossible primary intersections. The full off-screen
// scene remains available for shadows, indirect light and redirected rays.
struct Projector {
    const Camera &cam;
    int nx,ny;
    vector<uint8_t> groups;
    bool enabled;
    Projector(const Camera &c,bool on):cam(c),nx((c.W+3)/4),ny((c.H+1)/2),groups(nx*ny,0),enabled(on){}
    enum Kind{SOLIDS=1,SHIFTS=2,LENSES=4,SKINS=8,GAS=16};
    void box(V p,V a,V b,V c,int bits){
        V u=p-cam.p;
        float depth=dot(cam.f,u);
        float dz=std::abs(dot(a,cam.f))+std::abs(dot(b,cam.f))+std::abs(dot(c,cam.f));
        if(depth+dz<-.00001f)return;
        int left=0,right=nx,bottom=ny,top=0;
        if(depth-dz>.0001f){
            V2 lo(1.e9f),hi(-1.e9f);
            for(float i:{-1.f,1.f})for(float j:{-1.f,1.f})for(float k:{-1.f,1.f}){
                V2 screen=V2(cam.proj(p+i*a+j*b+k*c));
                lo=glm::min(lo,screen);hi=glm::max(hi,screen);
            }
            // Two-pixel guard for subpixel jitter, near-plane arithmetic
            // and rounded float transforms of very small distant objects.
            auto bucket=[](float value,int n,float scale){
                return int(std::clamp(value*scale,0.f,float(n)));
            };
            left=bucket(lo.x-2.f,nx,.25f);
            top=bucket(lo.y-2.f,ny,.5f);
            right=bucket(hi.x+6.f,nx,.25f);
            bottom=bucket(hi.y+4.f,ny,.5f);
        }
        if(right<=left||bottom<=top)return;
        for(int j=top;j<bottom;j++){
            auto row=groups.data()+j*nx;
            for(int i=left;i<right;i++)row[i]|=bits;
        }
    }
    void sphere(V p,float r,int flag){box(p,r*X,r*Y,r*Z,flag);}
    void build(const Stage &s){
        if(!enabled)return;
        for(auto &it:s.tr.items){
            auto &part=*it.geo->mesh;
            V halfSize=(part.hi-part.lo)*(.5f*it.scale);
            V center=it.pose.at((part.lo+part.hi)*(.5f*it.scale));
            box(center,it.pose.r[0]*halfSize.x,it.pose.r[1]*halfSize.y,it.pose.r[2]*halfSize.z,SOLIDS);
        }
        // In the presence of an upstream distortion, an initially straight
        // path can enter the support of any of the other three phenomena.
        for(auto &t:s.shifts)sphere(t.p,t.radius*1.51f,SHIFTS|LENSES|SKINS|GAS);
        for(auto &h:s.wells)sphere(h.p,h.radius*8.01f,LENSES);
        for(auto &k:s.shields)box(k.p,k.rad.x*k.r[0],k.rad.y*k.r[1],k.rad.z*k.r[2],SKINS);
        for(auto &k:s.gas)sphere(k.center,k.radius*1.01f,GAS);
    }
    int at(int x,int y)const{return enabled?groups[(y/2)*nx+(x/4)]:31;}
};
