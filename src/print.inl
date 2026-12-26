#pragma once
// Offline exhibition transform. Source primaries and white are unchanged for
// the technical monitor. Every quantity up to curve() is camera-linear.
namespace printlab {
struct Finishing {
    int w,h;
    float glare=.044f,grain=.83f,saturation=.94f,falloff=.089f,red=.995f,blue=1.011f;
    bool blank=false;
    // The curve uses a short toe, a nearly proportional central interval
    // and a twice differentiable input except at the shoulder break, where
    // the first derivative is continuous. It approaches white asymptotically.
    static float curve(float x){
        float z=x*(1.f+.190f/(1.f+4.5f*x));
        z*=x/(x+.000223f);
        if(z>.326f)z=1.f-.674f/sq(1.f+(z-.326f)/1.348f);
        return z<.0031308f?12.92f*z:1.055f*powf(z,1.f/2.4f)-.055f;
    }
    // 256 subdivisions per stop, linear interpolation in the original
    // argument. Under 32 KiB in the innermost loop. No pow per pixel.
    static constexpr int lo=(127-19)<<23,hi=(127+9)<<23,shift=15;
    static constexpr int nt=(hi-lo)>>shift;
    float table[nt+1]{};
    static int bits(float x){int i;memcpy(&i,&x,sizeof(x));return i;}
    static float number(int i){float x;memcpy(&x,&i,sizeof(i));return x;}
    float code(float x)const{
        if(!(x>0))return 0;
        int t=bits(x)-lo;
        if(t<0)return curve(x);
        int j=t>>shift;
        if(j>=nt)return table[nt];
        float f=(t&32767)*.000030517578125f;
        return table[j]+f*(table[j+1]-table[j]);
    }
    Finishing(int width,int height,int shot):w(width),h(height),blank(shot==48){
        for(int k=0;k<=nt;k++)table[k]=curve(number(lo+k*(1<<shift)));
        if(shot==46){red=1.f;blue=1.005f;falloff=.066f;}
        if(shot==48){glare=grain=0;}
    }
    vector<Image> pyramid;
    Image scratch;
    // Isotropic PSF, no screen-space streaks. Every level integrates to
    // unity, including around sensor boundaries. Light on the broadest
    // skirt is well below 1% per octave. No threshold, clipping or flare
    // centre. The sharp path surrenders the integrated light added back.
    void scatter(const Image &camera) {
        if(!glare||blank)return;
        if(pyramid.empty()){
            int u=w,v=h;
            for(int k=0;k<7&&u>=12&&v>=12;k++){
                u=(u+1)/2;v=(v+1)/2;pyramid.emplace_back(u,v);
            }
            scratch=Image(pyramid.front().w,pyramid.front().h);
        }
        for(int k=0;k<int(pyramid.size());k++){
            auto &in=k?pyramid[k-1]:camera;
            auto &dst=pyramid[k];
            const int dw=dst.w,dh=dst.h;
            #pragma omp parallel for
            for(int j=0;j<dh;j++){
                const V* a=&in.p[(2*j)*in.w];
                const V* b=&in.p[std::min(2*j+1,in.h-1)*in.w];
                V* p=&dst.p[j*dw];
                for(int x=0;x<dw;x++){
                    int l=2*x,r=std::min(l+1,in.w-1);
                    p[x]=(a[l]+b[l]+a[r]+b[r])*.25f;
                }
            }
            #pragma omp parallel for
            for(int j=0;j<dh;j++){
                V* a=&dst.p[j*dw];V* b=&scratch.p[j*dw];
                for(int i=0;i<dw;i++){
                    int l=std::max(0,i-1),r=std::min(dw-1,i+1);
                    b[i]=(a[l]+a[r])*.25f+a[i]*.5f;
                }
            }
            #pragma omp parallel for
            for(int j=0;j<dh;j++){
                const V* a=&scratch.p[std::max(0,j-1)*dw];
                const V* b=&scratch.p[j*dw];
                const V* c=&scratch.p[std::min(dh-1,j+1)*dw];
                V* d=&dst.p[j*dw];
                for(int i=0;i<dw;i++)d[i]=(a[i]+c[i])*.25f+b[i]*.5f;
            }
        }
        for(int k=int(pyramid.size())-1;k>=0;k--){
            auto &dst=pyramid[k];
            constexpr float basis[]={.414f,.232f,.136f,.092f,.067f,.038f,.021f};
            float g=basis[k];
            if(k+1==int(pyramid.size()))for(int j=k+1;j<7;j++)g+=basis[j];
            if(k+1<int(pyramid.size())){
                const auto &q=pyramid[k+1];
                #pragma omp parallel for
                for(int y=0;y<dst.h;y++)for(int x=0;x<dst.w;x++){
                    int p=y*dst.w+x;
                    dst.p[p]=dst.p[p]*g+up(q,x,y);
                }
            }else for(V &p:dst.p)p*=g;
        }
    }
    static inline V up(const Image &q,int x,int y){
        int u=x>>1,v=y>>1;
        int a=std::clamp(u+2*(x&1)-1,0,q.w-1);
        int b=std::clamp(v+2*(y&1)-1,0,q.h-1);
        const V* l=q.p.data()+v*q.w;
        const V* r=q.p.data()+b*q.w;
        return (l[u]*9.f+(l[a]+r[u])*3.f+r[a])*.0625f;
    }
    inline V develop(const Image &im,int i,int x,int y,uint seed)const{
        if(blank)return O;
        V a=im.p[i];
        if(glare>0&&!pyramid.empty())a+=(up(pyramid.front(),x,y)-a)*(glare*V(1.035f,1.f,1.02f));
        float u=(x+.5f-w*.5f)/(.5f*w),v=(y+.5f-h*.5f)/(.5f*w);
        float radius=sq(u)+sq(v);
        float gain=1.f-falloff*(.55f+.45f*radius)*radius;
        float Y=luma(a);
        // No additive colour in black space. Keep hot field returns pale as
        // the emulsion saturates. Only the planet and the emitters set hue.
        float s=saturation+.024f*ramp(.065f,.37f,Y);
        a=(V(Y)*(1.f-s)+a*s)*gain*V(red,1.f,blue);
        V c(code(a.r),code(a.g),code(a.b));
        if(grain){
            float e=luma(c);
            float u=rnd(uint(i)*33871u^seed)+rnd(uint(i)*838927u+seed)-1;
            float energy=(.0062f+.0102f*e*(1.f-e))*ramp(.002f,.078f,e)*ramp(1.f,.94f,e);
            c+=u*(grain*energy);
        }
        return sat(c);
    }
};
struct Record {
    int start,end,rise,fall,left,top,right,base;
    string name;
    vector<uint8_t> rgba;
    float opacity(int frame)const{
        if(frame<start||frame>=end)return 0;
        return sc(sat(std::min((frame+.5f-start)/rise,(end-.5f-frame)/fall)));
    }
};
struct Titles {
    vector<Record> rules;
    void open(string path){
        filesystem::path root(path);
        ifstream index(root/"index.txt");
        Record q;
        int p=0;
        while(index>>q.start>>q.end>>q.rise>>q.fall>>q.left>>q.top>>q.right>>q.base>>q.name){
            if(q.start<p||q.end<=q.start||q.left<0||q.top<0||q.right>1920||q.base>804||q.base<=q.top||q.right<=q.left||q.rise<=0||q.fall<=0)
                throw runtime_error("Bad title bounds in "+path);
            ifstream f(root/q.name,ios::binary);
            q.rgba.resize(size_t(q.right-q.left)*(q.base-q.top)*4);
            f.read((char*)q.rgba.data(),q.rgba.size());
            if(!f||f.peek()!=EOF)throw runtime_error("Incomplete title source "+q.name);
            p=q.end;
            rules.push_back(std::move(q));
        }
        if(!index.eof()||rules.empty())throw runtime_error("Error loading title reel "+path);
    }
    template<class T> void apply(T* output,int frame){
        constexpr float white=sizeof(T)==2?65535.f:255.f;
        for(const auto &r:rules){
            float alpha=r.opacity(frame);
            if(alpha<=0)continue;
            #pragma omp parallel for
            for(int y=r.top;y<r.base;y++){
                int i=(y*1920+r.left)*3;
                int j=(y-r.top)*(r.right-r.left)*4;
                for(int x=r.left;x<r.right;x++,i+=3,j+=4){
                    float a=alpha*(r.rgba[j+3]*(1.f/255.f));
                    if(!a)continue;
                    for(int c=0;c<3;c++){
                        float target=r.rgba[j+c]*(white/255.f);
                        output[i+c]=T(.5f+(output[i+c]*(1.f-a)+target*a));
                    }
                }
            }
        }
    }
};
}
