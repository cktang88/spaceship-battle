#pragma once
// Invert the same direction change as camera rays for a finite emitter.
// World-space lines carry their own depth, so a nearer spark remains fixed.
// A fold can have several images. Keep the branch reached from the direct
// sightline and fade unresolved roots instead of showing a detached light.
namespace deflection {
struct Projection {
    V world;
    float weight;
};
inline Projection apparent(const Camera &cam,V emitter,const vector<Distortion> &fronts){
    if(fronts.empty())return {emitter,1};
    V p=emitter-cam.p;
    float dist=length(p);
    if(dist<.0001f)return {emitter,1};
    V target=p/dist;
    V ex=unit(cross(target,cam.u),cam.r),ey=cross(ex,target);
    auto error=[&](V2 slope){
        V ray=unit(target+slope.x*ex+slope.y*ey);
        V q=ray,flux=O;
        for(auto &f:fronts)f.apply(cam.p,q,dist,flux,cam.px);
        V gap=q-target;
        return V2(dot(gap,ex),dot(gap,ey));
    };
    V2 x(0),e=error(x);
    float tol=sq(.123f*cam.px);
    if(length2(e)<tol)return {emitter,1};
    float h=std::max(.000009f,cam.px*.31f);
    for(int k=0;k<6 && length2(e)>tol;k++){
        V2 u=(error(x+V2(h,0))-e)/h,v=(error(x+V2(0,h))-e)/h;
        float det=u.x*v.y-v.x*u.y;
        V2 step=abs(det)>.017f?V2(v.y*e.x-v.x*e.y,u.x*e.y-u.y*e.x)/det:e;
        float size=length(step);
        if(size>.112f)step*=.112f/size;
        V2 a=x-step,b=error(a);
        if(length2(b)>=length2(e)){
            a=x-.36f*step;b=error(a);
            if(length2(b)>=length2(e))break;
        }
        x=a;e=b;
    }
    V ray=unit(target+x.x*ex+x.y*ey);
    float w=ramp(1.39f,.24f,length(e)/cam.px);
    if(dot(ray,cam.f)<.001f)w=0;
    return {cam.p+ray*dist,w};
}
}
