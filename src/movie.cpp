#include "production.inl"
#include "negative.hpp"
#include "effects.inl"
#include "blocking.inl"
#include "direction.inl"
#include "windows.inl"
#include "capture.inl"
// Portable linear, shutter-sampled CPU movie pipeline. One copy of the geometry
// cache covers a whole reel. Each primary ray sees a new shutter position.
struct Options{
    int width=1032,height=0,gate=0,passes=1,quality=0,threads=4;
    int shot=1,first=0,nframes=0,stride=1,end=0,frame=0;
    float fraction=.5f,shutter=.48f;
    bool log10=false,pipe=false,plan=false,packet=true,neutral=false,filter=true;
    string linear;
    float adaptive=0;
    string dir="workshop/checks",list="",csv="";
    Options(int argc,char** argv){
        for(int i=1;i<argc;i++){
            string k=argv[i];
            auto next=[&](){if(i+1>=argc)throw runtime_error("Missing value");return string(argv[++i]);};
            if(k=="--w")width=stoi(next());
            else if(k=="--h")height=stoi(next());
            else if(k=="--gate")gate=stoi(next());
            else if(k=="--quality")quality=stoi(next());
            else if(k=="--spp")passes=stoi(next());
            else if(k=="--cpu")threads=stoi(next());
            else if(k=="--angle")shutter=stof(next())/360.f;
            else if(k=="--shot")shot=stoi(next());
            else if(k=="--to")end=stoi(next());
            else if(k=="--first")first=stoi(next());
            else if(k=="--n")nframes=stoi(next());
            else if(k=="--stride")stride=stoi(next());
            else if(k=="--at")fraction=stof(next());
            else if(k=="--dir")dir=next();
            else if(k=="--list")list=next();
            else if(k=="--csv")csv=next();
            else if(k=="--adaptive")adaptive=stof(next());
            else if(k=="--single")packet=false;
            else if(k=="--pipe")pipe=true;
            else if(k=="--log10"){log10=true;pipe=true;}
            else if(k=="--layout")plan=true;
            else if(k=="--linear")linear=next();
            else if(k=="--neutral")neutral=true;
            else if(k=="--unfiltered")filter=false;
            else throw runtime_error("Unknown "+k);
        }
        if(!height)height=2*int(round(width/2.39/2));
        if(gate&&(gate<64||gate>width||gate%4))throw runtime_error("Invalid film gate");
        if(!end)end=shot;
        if(passes<1||passes>64||width<32||threads<1)throw runtime_error("Render inputs");
    }
};
inline V2 jitterAt(int k,int n){
    if(n<=1)return V2(.5f);
    if(n==2)return V2(.25f+.5f*k,.74f-.48f*k);
    if(n==3)return V2(.16667f+.33333f*k,fract(.456f-.33333f*k));
    if(n==4)return array<V2,4>{V2(.375,.125),V2(.125,.625),V2(.875,.375),V2(.625,.875)}[k];
    if(n==6)return array<V2,6>{V2(.458,.071),V2(.246,.748),V2(.916,.608),V2(.084,.392),V2(.754,.252),V2(.542,.929)}[k];
    if(n==8)return array<V2,8>{V2(.5625,.3125),V2(.4375,.6875),V2(.8125,.5625),V2(.3125,.1875),V2(.1875,.8125),V2(.0625,.4375),V2(.6875,.9375),V2(.9375,.0625)}[k];
    return fract(V2(.5f)+V2(.7548777f,.5698402f)*float(k));
}
// Digitally shift a stratified light sample pair in each aligned 8x8 pixel
// neighbourhood. The joint xor mixes both indices with the next higher bit.
// A separate offset per shutter instant samples the stellar disk even where
// secondary diffuse lighting can be shared on the same moving surface.
inline V2 skyJitter(int i,int w,float u,float v){
    int x=i%w,y=i/w;
    unsigned a=x&7,b=y&7;
    uint t=(a^(a>>1)^(b>>1))&7u;
    uint s=(b^(b>>1)^(a>>1))&7u;
    auto flip=[](uint x){return ((x&1u)<<2)|(x&2u)|(x>>2);};
    uint seed=h32((x>>3)+0xaeda754bu*(y>>3));
    float p=(flip(t)^(seed&7u))+rnd(i+42157);
    float q=(flip(s)^((seed>>3)&7u))+rnd(i+235);
    return fract(V2(u,v)+V2(p,q)*.125f);
}
struct Engine{
    Trace tr;Sky sky;Textures tex;Bending bend;
    Options opt;
    ofstream csv;
    Engine(Options q):tr(q.threads),opt(q){
        omp_set_num_threads(q.threads);
        if(q.csv.size()){
            csv.open(q.csv);
            csv<<"frame,shot,second,eye_x,eye_y,eye_z,forward_x,forward_y,forward_z,up_x,up_y,up_z,hfov,exposure,actors,streaks,lights,fields\n";
        }
        Watch w;
        if(!q.plan){sky.load();tex.load();if(!q.list.empty()||(q.end>=28&&q.shot<=44))bend.create();}
        cerr<<"Resources "<<w.elapsed()<<" s\n";
        if(!q.pipe)filesystem::create_directories(q.dir);
        if(!q.linear.empty())filesystem::create_directories(q.linear);
    }
    // Two complementary stratified samples seed the estimate. More rays are
    // sent where they disagree or a neighbour carries a small hard detail.
    // Particles always sweep all temporal subframes, even over a uniform sky.
    vector<Gather> aov;
    struct Fluence{V radiance;float w;};
    vector<Fluence> gi[2];
    void gather(Image &im,int count,float px,bool adaptive){
        if(aov.empty())return;
        const int w=im.w,h=im.h;
        // Three levels of an undecimated binomial filter. Demodulation
        // happens in the integrator. A shared ray samples irradiance, never
        // the albedo or direct light of a neighbouring patch. Propagate the
        // weight too so that mixed silhouettes count only the samples on
        // the surface, including under adaptive sampling and motion blur.
        for(auto &buf:gi)buf.resize(w*h);
        #pragma omp parallel for schedule(dynamic,16)
        for(int j=0;j<w*h;j++){
            const Gather &q=aov[j];
            if(q.samples)gi[0][j]={q.energy,float(q.samples)};
        }
        for(int pass=0;pass<3;pass++){
            int step=1<<pass;
            const auto &src=gi[pass&1];
            auto &dst=gi[1-(pass&1)];
            #pragma omp parallel for schedule(dynamic,8)
            for(int y=0;y<h;y++)for(int x=0;x<w;x++){
                int i=y*w+x;
                const Gather &q=aov[i];
                if(!q.samples)continue;
                float weight=src[i].w, sum=1;
                V flux=src[i].radiance;
                float scale=1.f/sq(std::max(2.5e-5f,q.t*px*(1.6f+1.72f*step)));
                for(int dy=-1;dy<=1;dy++)for(int dx=-1;dx<=1;dx++){
                    if(!(dy||dx))continue;
                    int u=x+step*dx,v=y+step*dy;
                    if(unsigned(u)>=unsigned(w)||unsigned(v)>=unsigned(h))continue;
                    int j=v*w+u;
                    const Gather &b=aov[j];
                    if(!b.samples)continue;
                    float z=sq(q.t-b.t)*scale;
                    if(z>12.f)continue;
                    float ns=ramp(.814f,.992f,dot(q.guide,b.guide));
                    float tap=dx&&dy?.25f:.5f;
                    float edge=ns/(1+z*(1+.23f*z));
                    float coeff=edge*tap;
                    flux+=src[j].radiance*coeff;
                    weight+=src[j].w*coeff;
                    sum+=coeff;
                }
                if(pass==2){
                    const int budget=adaptive&&!mask[i]?2:count;
                    im.p[i]+=q.rho*flux/(weight*budget);
                }else dst[i]={flux/sum,weight/sum};
            }
        }
    }
    Image pairMean;
    vector<float> contrast;
    vector<uint8_t> mask;
    float fraction=1;
    void sampleMap(const Image &im,float tolerance){
        const int w=im.w,h=im.h;
        int n=w*h;
        pairMean.w=w;pairMean.h=h;
        contrast.resize(n);mask.resize(n);
        #pragma omp parallel for
        for(int i=0;i<n;i++){
            V x=im.p[i],y=pairMean.p[i];
            V m=.5f*(x+y);
            pairMean.p[i]=m;
            float span=maxi(m);
            float diff=maxi(glm::abs(x-y));
            contrast[i]=diff/(.012f+.86f*span+.038f*sqrtf(span));
        }
        int taken=0;
        #pragma omp parallel for reduction(+:taken)
        for(int i=0;i<n;i++){
            int left=i%w>0?i-1:i,right=i%w<w-1?i+1:i;
            int up=i>=w?i-w:i,down=i<n-w?i+w:i;
            float a=std::max(contrast[left],contrast[right]);
            float b=std::max(contrast[up],contrast[down]);
            float v=std::max(contrast[i],.526f*std::max(a,b));
            // Recover thin geometry with similar endpoint brightness.
            if(v<tolerance){
                float y=luma(pairMean.p[i]);
                float high=.25f*(luma(pairMean.p[left]+pairMean.p[right]+pairMean.p[up]+pairMean.p[down]));
                v=std::max(v,std::abs(y-high)*.32f/(.017f+.5f*(y+high)));
            }
            bool take=v>tolerance;
            mask[i]=take;taken+=int(take);
        }
        fraction=float(taken)/float(n);
    }
    void pass(Stage &s,Image &im,vector<float>& depth,int sample,int count,int stage){
        s.finish();
        const bool deferred=!aov.empty();
        V2 j=jitterAt(sample,count);
        float u0=fract(.1f+sample*.754877667f),v0=fract(.33f+sample*.5698403f);
        auto &cam=s.cam;
        int nx=(im.w+31)/32,ny=(im.h+15)/16;
        bool select=stage>1;
        Projector project(cam,!opt.plan&&!std::getenv("TARE_FULL_FRAME"));
        project.build(s);
        #pragma omp parallel for schedule(dynamic,4)
        for(int tile=0;tile<nx*ny;tile++){
            int xb=32*(tile%nx),yb=16*(tile/nx);
            int xe=std::min(xb+32,im.w),ye=std::min(yb+16,im.h);
            if(!opt.plan&&opt.packet){
                for(int y=yb;y<ye;y+=2)for(int x=xb;x<xe;x+=4){
                    alignas(32) int valid[8];
                    alignas(32) V rays[8];Hit hits[8];
                    int num=0;
                    for(int b=0;b<8;b++){
                        int xx=x+(b&3),yy=y+(b>>2);
                        int i=yy*im.w+xx;
                        bool use=yy<ye&&xx<xe;
                        if(select&&use&&!mask[i]){
                            im.p[i]=pairMean.p[i];use=false;
                        }
                        valid[b]=use?-1:0;
                        if(use){rays[b]=cam.ray(xx+j.x,yy+j.y);num++;}
                        else rays[b]=cam.f;
                    }
                    if(!num)continue;
                    int flags=project.at(x,y);
                    if(flags&Projector::SOLIDS)tr.packet(valid,cam.p,rays,hits);
                    for(int b=0;b<8;b++)if(valid[b]){
                        int i=(y+(b>>2))*im.w+x+(b&3);
                        if(!(flags&30)&&hits[b].t>=9999999.f){
                            im.p[i]=s.sky.view(rays[b],cam.px);
                            depth[i]=1.e7f*dot(cam.f,rays[b]);
                        }else{
                            V2 light=skyJitter(i,im.w,u0,v0);
                            im.p[i]=s.pixel(rays[b],light.x,light.y,depth[i],hits[b],deferred?&aov[i]:nullptr,flags);
                        }
                    }
                }
                continue;
            }
            for(int y=yb;y<ye;y++)for(int x=xb;x<xe;x++){
                int k=x+y*im.w;
                if(select&&!mask[k]){im.p[k]=pairMean.p[k];continue;}
                V dir=cam.ray(x+j.x,y+j.y);
                Hit h;
                int flags=project.at(x,y);
                bool solid=(flags&Projector::SOLIDS)&&tr.trace(cam.p,dir,h);
                if(!opt.plan){
                    if(!solid&&!(flags&30)){
                        im.p[k]=s.sky.view(dir,cam.px);
                        depth[k]=1.e7f*dot(cam.f,dir);
                        continue;
                    }
                    V2 j=skyJitter(k,im.w,u0,v0);
                    im.p[k]=s.pixel(dir,j.x,j.y,depth[k],h,deferred?&aov[k]:nullptr,flags);
                }else {
                    V q=V(.003,.005,.007);
                    if(solid){
                        auto &it=tr.items[h.inst];int body=tr.bodies[it.body].h;
                        V n=normal(it,h,dir);
                        V c=body>=JUDGE&&body<GATE?V(.68,.221,.123):body==ARK||body==POD?V(.89,.57,.21):V(.235,.53,.731);
                        if(body==GATE||body==CRADLE)c=V(.46);
                        q=c*(.12f+.68f*sat(dot(n,sky.sun))+.23f*sat(-dot(n,dir)));
                    }else{
                        V n=unit(sky.center);
                        float r=length(cross(n,dir))*length(sky.center);
                        if(dot(n,dir)>0&&r<1)q=V(.019,.031,.045);
                        if(dot(n,dir)>0&&std::abs(r-1)<.004f)q=V(.12,.23,.32);
                        for(auto &hole:s.wells){
                            V p=hole.p-cam.p;float u=length(cross(p,dir))/hole.radius;
                            if(dot(p,dir)>0&&u<1.08f)q=u<1?V(0):V(.91,.32,.15);
                        }
                    }
                    // Minimal surface in the animatic locates the shield at
                    // contact, without incurring production texture work.
                    for(auto &skin:s.shields){
                        V a=transpose(skin.r)*(cam.p-skin.p)/skin.rad,b=transpose(skin.r)*dir/skin.rad;
                        float k=dot(a,b),m=length2(b),d=k*k-m*(length2(a)-1);
                        if(d>0){
                            float z=(-k-sqrtf(d))/m;
                            if(z>0&&z<h.t){
                                float rim=dot(unit(a+z*b),-unit(b));
                                q+=ICE*(.028f+.32f*sq(1-rim))*skin.react;
                            }
                        }
                    }
                    for(auto &gas:s.gas){
                        V m=gas.center-cam.p;
                        float z=dot(m,dir),r=length2(m-z*dir)/sq(gas.radius);
                        if(z>0&&z<h.t&&r<1)q+=FLAME*(1-r)*expf(-gas.age);
                    }
                    depth[k]=h.t*dot(dir,cam.f);im.p[k]=q;
                }
            }
        }
        if(stage==0)pairMean=im;
        if(stage==1)sampleMap(im,opt.adaptive);
        s.spray.expose(im,cam,depth,s.wells,j,s.shifts);
    }
    void render(const Shot &shot,int f){
        int frame=round(shot.start*24)+f;
        int w=opt.gate?opt.gate:opt.width,h=opt.gate?2*int(round(.5*opt.height*w/opt.width)):opt.height;
        int count=shot.id==48?1:opt.passes;
        Image im(w,h),sample(w,h);
        vector<float> depth(w*h);
        Watch watch;auto begin=clock();
        Camera camera;FilmLook look;int total=0,streaks=0;
        double planning=0,trace=0;
        bool adapt=opt.adaptive>0&&!opt.plan&&(count==4||count==6||count==8);
        if(opt.filter&&opt.quality>0&&!opt.plan&&shot.id!=48)aov.assign(size_t(w)*h,Gather{});
        else aov.clear();
        int next[]={0,1,2,3,4,5,6,7};
        if(adapt){int choice=count==4?0:count==8?2:1;std::swap(next[0],next[choice]);std::swap(next[1],next[count-1-choice]);}
        for(int j=0;j<count;j++){
            int k=adapt?next[j]:j;
            Watch sw;
            float at=(frame+.5f+((k+.5f)/count-.5f)*opt.shutter)/24.f;
            Stage s(sky,tex,tr,bend,w,h,shot,at,opt.plan?-1:opt.quality);
            s.action();
            planning+=sw.elapsed();
            if(shot.id!=48)pass(s,sample,depth,k,count,adapt?j:-1);
            trace+=sw.elapsed();
            if(k==count/2){
                camera=s.cam;look=s.lit.look;
                total=tr.items.size();streaks=s.spray.trails.size();
                if(csv){
                    csv<<frame<<","<<shot.id<<","<<(frame+.5)/24;
                    for(V v:{camera.p,camera.f,camera.u})csv<<","<<v.x<<","<<v.y<<","<<v.z;
                    csv<<","<<2*atanf(camera.tanHalf)/DEG<<","<<camera.exposure<<","<<s.cast.size()<<","<<streaks<<","<<s.lit.sources.size()<<","<<s.shields.size()+s.shifts.size()+s.wells.size()<<'\n';
                }
            }
            #pragma omp parallel for
            for(int i=0;i<w*h;i++)im.p[i]+=sample.p[i]*(1.f/count);
        }
        gather(im,count,camera.px,adapt);
        if(opt.gate){
            capture::conform(im,opt.width,opt.height);w=opt.width;h=opt.height;
            camera.W=w;camera.H=h;camera.px=2*camera.tanHalf/w;camera.aspect=float(w)/h;
        }
        if(!opt.linear.empty()){
            ofstream pfm(opt.linear+"/"+pad(shot.id)+"-"+pad(f,4)+".pfm",ios::binary);
            pfm<<"PF\n"<<w<<" "<<h<<"\n-1.0\n";
            for(int j=h-1;j>=0;--j)pfm.write((const char*)&im.p[j*w],w*sizeof(V));
            if(!pfm)throw runtime_error("Error writing scene-linear frame");
        }
        if(opt.log10){
            auto codes=negative::scan(im.p,camera.exposure);
            cout.write((const char*)codes.data(),codes.size()*sizeof(uint16_t));
            if(!cout)throw runtime_error("Writing camera negative");
        }else{
        auto pix=printFrame(im,camera,look,frame,!opt.plan&&!opt.neutral,opt.neutral);
        if(opt.pipe)cout.write((char*)pix.data(),pix.size());
        else{
            string file=opt.dir+"/"+pad(shot.id)+"-"+pad(f,4)+".ppm";
            ofstream output(file,ios::binary);output<<"P6\n"<<w<<" "<<h<<"\n255\n";output.write((char*)pix.data(),pix.size());
        }
        }
        if(f%3==0||!opt.pipe)cerr<<"cut "<<shot.id<<" f "<<f<<" count "<<count<<" active "<<fraction<<" instances "<<total<<" lines "<<streaks<<" layout "<<planning<<" draw "<<trace-planning<<" cpu "<<double(clock()-begin)/CLOCKS_PER_SEC<<" total "<<watch.elapsed()<<endl;
    }
};
int main(int argc,char **argv)try{
    Options opt(argc,argv);
    auto shots=edit(true);
    Engine e(opt);Watch timer;int n=0;
    vector<int> order;
    if(opt.list.empty()){for(int k=opt.shot;k<=opt.end;k++)order.push_back(k);}
    else for(auto &k:split(opt.list,','))order.push_back(stoi(k));
    for(int j:order){
        auto &shot=shots.at(j-1);
        int count=round((shot.end-shot.start)*24);
        if(opt.nframes==0){
            e.render(shot,std::clamp(int(count*opt.fraction),0,count-1));n++;
        }else{
            int end=opt.nframes<0?count:std::min(count,opt.first+opt.nframes);
            for(int k=opt.first;k<end;k+=opt.stride){e.render(shot,k);n++;}
        }
    }
    cerr<<"Done. Frames "<<n<<", seconds "<<timer.elapsed()<<endl;
    return 0;
}catch(std::exception &e){cerr<<e.what()<<endl;return 1;}
