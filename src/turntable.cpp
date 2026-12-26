#include "trace.hpp"
#include "shading.inl"
#include "develop.inl"
struct Frame {
    Sky &sky;
    Textures &tex;
    Trace &tr;
    Camera cam;
    Lighting lit;
    float t;
    int quality;
    Frame(Sky &s,Textures &x,Trace &r,int w,int h,float at,int q):sky(s),tex(x),tr(r),lit{s,x,r},t(at),quality(q){
        tr.begin();
        cam.W=w;cam.H=h;lit.quality=q;lit.now=t;
    }
    void add(int id,V p,M r=I,float size=1,int lod=2){
        Body body{id,{p,r},size};body.clock=t;tr.add(body,lod);
    }
    void showroom(int id,float angle){
        float l=maxi(bounds[id]);
        V axis=unit(V(angle,.344,1));
        if(id>=JUDGE&&id<=RAZOR)axis=unit(V(1.5,.15,1));
        if(id==GATE)axis=unit(V(-1.45,.176,1));
        float d=id< JUDGE?1.22f:2.825f;
        if(id==NEEDLE)d=1.43f;
        if(id==GATE)d=2.42f;
        if(id==ARK)d=1.56f;
        if(id==CRADLE)d=2.18f;
        cam.lens(l*d*axis,O,49.f,-5.f);
        add(id,O);
    }
    void finish(){tr.end();lit.px=cam.px;lit.setSun();}
    V pixel(V dir,float u,float v,float &dist)const{
        Hit h;
        V color(0);
        if(tr.trace(cam.p,dir,h))color=lit.shade(cam.p,dir,h,u,v);
        else color=sky.view(dir,cam.px);
        dist=h.t;
        return color;
    }
};
void raster(Frame &layer,Image &im,int samples){
    auto &cam=layer.cam;
    const V2 taps[8]={{.375f,.125f},{.875f,.375f},{.125f,.625f},{.625f,.875f},{.35,.72},{.12,.25},{.64,.28},{.88,.8}};
    int nx=(im.w+31)/32,ny=(im.h+15)/16;
    #pragma omp parallel for schedule(dynamic,2)
    for(int tile=0;tile<nx*ny;tile++){
        int x0=32*(tile%nx),y0=16*(tile/nx);
        for(int y=y0;y<std::min(y0+16,im.h);y++)for(int x=x0;x<std::min(x0+32,im.w);x++){
            int k=x+y*im.w;
            V a(0);
            float z;
            for(int i=0;i<samples;i++){
                V2 offset=samples==1?V2(.5f):samples==2?V2(.25f+i*.5f,.67f-i*.34f):taps[i%8];
                V dir=cam.ray(x+offset.x,y+offset.y);
                a+=layer.pixel(dir,fract(rnd(k)+.7548777f*i),fract(rnd(k+33975)+.5698402f*i),z);
            }
            im.p[k]=a/float(samples);
        }
    }
}
int main(int argc,char** argv){
    int width=argc>1?atoi(argv[1]):1008;
    int height=round(width/2.39/2)*2;
    int spp=argc>2?atoi(argv[2]):1,quality=argc>3?atoi(argv[3]):1;
    string objects=argc>4?argv[4]:"sky,sound,judge,gate,ark,needle";
    float a=argc>5?atof(argv[5]):-0.66f;
    int n=getenv("CORES")?atoi(getenv("CORES")):4;
    omp_set_num_threads(n);
    Watch w;
    Trace tr(n);Sky sky;sky.load();Textures tex;tex.load();
    cerr<<"buffers "<<w.elapsed()<<endl;
    for(auto name:split(objects,',')){
        Watch stopwatch;
        Frame s(sky,tex,tr,width,height,2.13f,quality);
        if(name=="sky")s.cam.lens(O,V(0,-.10,-1),78.f);
        else s.showroom(hullid(name),a);
        s.finish();
        double setup=stopwatch.elapsed();
        Image im(width,height);
        raster(s,im,spp);
        double rt=stopwatch.elapsed();
        auto image=printFrame(im,s.cam,s.lit.look,0);
        double post=stopwatch.elapsed()-rt;
        ofstream f("workshop/tests/"+name+".ppm",ios::binary);f<<"P6\n"<<width<<" "<<height<<"\n255\n";
        f.write((char*)image.data(),image.size());
        cerr<<name<<" setup "<<setup<<" trace "<<rt-setup<<" post "<<post<<endl;
    }
}
