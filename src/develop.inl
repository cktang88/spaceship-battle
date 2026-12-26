#pragma once
struct Image{
 int w,h;
 vector<V> p;
 Image(int w=0,int h=0):w(w),h(h),p(size_t(w)*h,O){}
 void clear(){std::fill(p.begin(),p.end(),O);}
 V& at(int i,int j){return p[j*w+i];}
 V sample(float x,float y)const{
    x=std::clamp(x,0.f,w-1.00001f);y=std::clamp(y,0.f,h-1.00001f);
    int i=std::min(w-2,int(x)),j=std::min(h-2,int(y));
    float a=x-i,b=y-j;
    int k=j*w+i;
    return mix(mix(p[k],p[k+1],a),mix(p[k+w],p[k+w+1],a),b);
 }
 Image shrink(bool start)const{
    Image q((w+1)/2,(h+1)/2);
    #pragma omp parallel for
    for(int j=0;j<q.h;++j)for(int i=0;i<q.w;++i){
        int x=i*2,y=j*2,x1=std::min(w-1,x+1),y1=std::min(h-1,y+1);
        V a=p[y*w+x],b=p[y*w+x1],c=p[y1*w+x],d=p[y1*w+x1];
        V col=(a+b+c+d)*.25f;
        if(start){
            float m=maxi(col);float gain=(.091f+.909f*ramp(.174f,2.7f,m))/(1.f+.007f*m);
            col*=gain;
        }
        q.at(i,j)=col;
    }
    return q;
 }
 void addBlur(Image &next,float gain=1){
    float u=float(next.w)/w,v=float(next.h)/h;
    #pragma omp parallel for
    for(int j=0;j<h;j++)for(int i=0;i<w;i++)at(i,j)+=gain*next.sample((i+.5f)*u-.5f,(j+.5f)*v-.5f);
 }
 void gauss(int count){
    Image tmp(w,h);
    for(int pass=0;pass<count;pass++){
        for(int stride:{1,w}){
            #pragma omp parallel for
            for(int y=0;y<h;y++)for(int x=0;x<w;x++){
                int q=y*w+x;
                int a=stride==w?y:x,b=stride==w?h-1-y:w-1-x;
                tmp.p[q]=p[q]*.375f+.25f*(p[q-(a?stride:0)]+p[q+(b?stride:0)])+.0625f*(p[q-(std::min(a,2)*stride)]+p[q+(std::min(b,2)*stride)]);
            }
            p.swap(tmp.p);
        }
    }
 }
 void lineBlur(int n){
    #pragma omp parallel for
    for(int y=0;y<h;y++){
        vector<V> acc(w+1,V(0));
        for(int x=0;x<w;x++)acc[x+1]=acc[x]+at(x,y);
        for(int x=0;x<w;x++){
            int a=std::max(0,x-n),b=std::min(w,x+n+1);
            at(x,y)=(acc[b]-acc[a])/float(b-a);
        }
    }
 }
 void bloom(float glow,float flare){
    vector<Image> levels;
    levels.reserve(9);
    for(int j=0;j<7;j++){
        const Image &a=j==0?*this:levels.back();
        if(a.h<10||a.w<10)break;
        levels.push_back(a.shrink(j==0));levels.back().gauss(1);
    }
    if(levels.empty())return;
    Image streak=levels[0];
    for(V &c:streak.p)c*=ramp(1.1f,12.f,maxi(c));
    for(int j=int(levels.size())-1;j>=0;j--){
        auto &q=levels[j];
        float w[]={.091f,.073f,.062f,.057f,.048f,.047f,.045f};
        for(V &c:q.p)c*=w[j]*glow;
        if(j+1<(int)levels.size())q.addBlur(levels[j+1]);
    }
    if(flare>0){
        for(V &c:streak.p)c*=V(.63f,.84f,1.08f)*.023f*flare;
        for(float k:{.012f,.033f,.082f}){
            streak.lineBlur(std::max(1,int(k*streak.w)));streak.lineBlur(std::max(1,int(.68f*k*streak.w)));levels[0].addBlur(streak,.5f);
        }
    }
    addBlur(levels[0]);
 }
};
inline float transfer(float x){
    // A continuous toe/shoulder fitted to the local viewing gamma.
    x=std::max(x,0.f);
    float a=(x*(2.24f*x+.245f))/(x*(2.12f*x+.814f)+.183f);
    return sqrtf(std::max(a,0.f));
}
inline V grade(V c,float intensity=1){
    c=glm::max(c,O);
    float l=luma(c);
    float e=.92f*intensity;
    c=mix(V(l),c,e);
    V u=V(transfer(c.x),transfer(c.y),transfer(c.z));
    float L=transfer(l);
    u=mix(u,c*(L/(l+.0000001f)),.175f*ramp(4.,.07,l));
    // A cool toe and a nearly neutral high end.
    u+=V(.002f,.007f,.014f)*(1-sat(L))*ramp(.0,.065,L);
    return sat(u);
}
inline float monitor(float x){
    // Neutral sRGB monitor, linear to middle gray, smooth exposure roll-off.
    x=std::max(0.f,x);
    if(x>.52f)x=.52f+.48f*(1.f-expf((.52f-x)/.48f));
    return x<=.0031308f?12.92f*x:1.055f*powf(x,1/2.4f)-.055f;
}
inline V neutral(V a){return V(monitor(a.r),monitor(a.g),monitor(a.b));}
inline vector<uint8_t> printFrame(Image &im,const Camera &cam,const FilmLook &look,int frame,bool post=true,bool clean=false){
    int w=im.w,h=im.h;
    #pragma omp parallel for
    for(V &c:im.p)c*=cam.exposure;
    if(post)im.bloom(.18f*look.glow,.15f*look.flare);
    vector<uint8_t> pixels(w*h*3);
    uint seed=h32(frame+31911);
    #pragma omp parallel for schedule(static)
    for(int y=0;y<h;y++)for(int x=0;x<w;x++){
        int i=y*w+x;
        V color=im.p[i];
        if(post){
            V2 q((x-w*.5f)/w,(y-h*.5f)/h);
            float r2=dot(q,V2(q.x,.59f*q.y));
            float shift=r2*w*.00119f;
            if(shift>.025f){
                color.r=im.sample(x+q.x*shift,y+q.y*shift*.65f).r;
                color.b=im.sample(x-q.x*shift*.62f,y-q.y*shift*.39f).b;
            }
            color*=1.f-r2*.83f;
            color=grade(color,look.sat);
            float grain=(rnd(i+seed)+rnd(seed-uint(i)*39233u)-1.f)*(.0074f+.011f*sqrtf(luma(color)));
            color+=grain*look.grain;
        }else color=clean?neutral(color):grade(color,1);
        for(int j=0;j<3;j++)pixels[i*3+j]=uint8_t(sat(color[j])*255+.5f);
    }
    return pixels;
}
