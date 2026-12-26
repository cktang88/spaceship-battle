#pragma once
namespace drive {
struct Bell {
    V lip;
    float radius;
    bool cold;
    // A collimator has a rectangular working face. All dimensions in km.
    float halfY=0,halfZ=0;
};
struct Mounts {
    vector<Bell> bells;
    float largest=0;
    // Build::engine lays one emissive disk and throat ring directly after
    // the dark recess. Measure that pair in the fitted mesh. The iris lamps
    // in an Assize have a different backing and are never exhaust sources.
    void measure(const HullData &hull){
        const auto &m=hull.parts.front();
        for(int i=1;i<int(m.col.size());i++){
            int mat=m.col[i].m;
            if((mat!=BLUE&&mat!=EMBER)||m.col[i-1].m!=SEAM)continue;
            V lo(1e6f),hi(-1e6f);
            do {
                auto f=m.t[i++];
                for(uint k:{f.a,f.b,f.c}){
                    lo=glm::min(lo,m.p[k]);
                    hi=glm::max(hi,m.p[k]);
                }
            }while(i<int(m.col.size())&&m.col[i].m==mat);
            --i;
            // The front of the ring is at (.294-.04) radii, the rear
            // of the disk at (.36+.025). All axes point along the keel.
            V extent=hi-lo;
            if(extent.x<1e-8f&&mat==BLUE&&extent.y>0&&extent.z>0){
                float r=sqrtf(extent.y*extent.z/PI);
                bells.push_back({.5f*(lo+hi),r,true,.5f*extent.y,.5f*extent.z});
                largest=std::max(largest,r);
                continue;
            }
            V size=extent/hull.sketchScale;
            float a=.5f*size.y/.738f;
            if(!(a>0)||std::abs(size.x-.131f*a)>.006f*a)continue;
            V p=.5f*(lo+hi);p.x=lo.x-.254f*a*hull.sketchScale.x;
            float radius=a*sqrtf(hull.sketchScale.y*hull.sketchScale.z);
            bells.push_back({p,radius,mat==BLUE});
            largest=std::max(largest,radius);
        }
    }
};
inline const Mounts &mounts(Trace &tr,int hull,int lod){
    // The class geometry is immutable for a reel. Reuse the mesh the
    // tracer was going to instance. Measure each detail level just once.
    static thread_local array<Mounts,3*GATE> cache;
    int key=hull*3+lod;
    auto &layout=cache[key];
    if(layout.bells.empty()){
        tr.prepare(hull,lod);
        layout.measure(tr.data.at(key));
    }
    return layout;
}

// Spray::expose switches from point coverage to line coverage when the
// squared projected length exceeds 0.29 px². Smooth that step for
// unresolved craft so a small roll cannot make an entire lane blink.
inline void trail(Spray &s,const Camera &cam,V a,V b,V light,float w,float tip,float feather){
    float z=dot(a-cam.p,cam.f);
    if(z>.006f&&w<1.2f*cam.px*z&&dot(b-cam.p,cam.f)>.006f){
        float l2=length2(V2(cam.proj(a))-V2(cam.proj(b)));
        if(l2<1.f){
            float width=w/(cam.px*z);
            float cover=width/sqrtf(width*width+.291f);
            float response=mix(cover,1.f,sqrtf(l2));
            light*=response/(l2>.29f?1.f:cover);
        }
    }
    s.line(a,b,light,w,tip,feather);
}
}
