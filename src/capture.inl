#pragma once
// Optional film-gate matching before digital density encoding. Sample centres
// coincide at 1:1. Negative lobes are clamped to the two bracketing samples
// in each channel, so an unresolved sun cannot generate dark or bright copies.
// Never filter a quantised transfer curve or a composited title here.
namespace capture {
struct Poly {
    int x[6];
    float c[6];
    V sample(const V *origin, int stride) const {
        V r=origin[x[0]*stride]*c[0];
        for(int k=1;k<6;k++)r+=origin[x[k]*stride]*c[k];
        V a=origin[x[2]*stride],b=origin[x[3]*stride];
        return glm::clamp(r,glm::min(a,b),glm::max(a,b));
    }
};
inline vector<Poly> taps(int from,int to) {
    vector<Poly> table(to);
    for(int j=0;j<to;j++){
        auto &p=table[j];
        double u=(j+.5)*from/to-.5;
        int i=int(floor(u))-2;
        double total=0;
        for(int k=0;k<6;k++){
            double a=3.141592653589793*(i+k-u);
            double w=abs(a)<1.e-8?1.0:3.*sin(a)*sin(a/3.)/(a*a);
            total+=w;p.c[k]=float(w);p.x[k]=std::clamp(i+k,0,from-1);
        }
        for(auto &v:p.c)v/=float(total);
    }
    return table;
}
inline void conform(Image &a,int w,int h) {
    if(w==a.w && h==a.h)return;
    if(a.w>w||a.h>h)throw runtime_error("Capture dimensions");
    const auto horizontal=taps(a.w,w),vertical=taps(a.h,h);
    Image partial(w,a.h),target(w,h);
    #pragma omp parallel for
    for(int y=0;y<a.h;y++)
        for(int x=0;x<w;x++)partial.p[y*w+x]=horizontal[x].sample(a.p.data()+y*a.w,1);
    #pragma omp parallel for
    for(int y=0;y<h;y++)
        for(int x=0;x<w;x++)target.p[y*w+x]=vertical[y].sample(partial.p.data()+x,w);
    a=std::move(target);
}
}
