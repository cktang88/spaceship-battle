#pragma once
// Probe the entire rectangular projection along -X. A thin occluder can lie
// between any two sampled rays. Clip every triangle to the four aperture walls
// and the plane 10 mm aft of the emitting surface, then integrate its projection.
// Overlapping occluders count repeatedly, making a conservative obstruction sum.
struct SlotTest {
    double area=0.;
    int triangles=0;
    void face(dvec3 a,dvec3 b,dvec3 c,double y,double z){
        vector<dvec3> poly{a,b,c};
        auto crop=[&](int axis,double scale,double offset){
            if(poly.empty())return;
            dvec3 prev=poly.back();
            double f=prev[axis]*scale+offset;
            vector<dvec3> clipped;
            for(auto v:poly){
                double g=v[axis]*scale+offset;
                if((f<0)!=(g<0))clipped.push_back(prev+(v-prev)*(f/(f-g)));
                if(g>=0)clipped.push_back(v);
                prev=v;f=g;
            }
            poly.swap(clipped);
        };
        crop(0,-1.,-.010);
        crop(1,1.,y);crop(1,-1.,y);
        crop(2,1.,z);crop(2,-1.,z);
        double block=0.;
        for(size_t i=2;i<poly.size();i++)
            block+=.5*std::abs(cross(poly[i-1]-poly[0],poly[i]-poly[0]).x);
        if(block>1.e-12)++triangles;
        area+=block;
    }
    void test(const HullData &h,dvec3 p,double halfY,double halfZ){
        for(const auto &m:h.parts){
            if(m.drive!=FIXED)throw runtime_error("Moving parts need a slot sweep");
            for(auto f:m.t){
                dvec3 a=dvec3(m.p[f.a])*1000.-p,b=dvec3(m.p[f.b])*1000.-p,c=dvec3(m.p[f.c])*1000.-p;
                if(std::min({a.x,b.x,c.x})>-.010)continue;
                face(a,b,c,halfY,halfZ);
            }
        }
    }
};
template<class Bell>
dvec2 halfSpans(const Bell &b){
    if constexpr(requires {b.halfY;b.halfZ;})return dvec2(b.halfY,b.halfZ)*1000.;
    return dvec2(0.);
}
inline void checkClipping(){
    SlotTest blind,back;
    // One panel covers a quarter of a 2 by 2 metre opening after clipping,
    // despite two corners lying outside the aperture walls.
    blind.face({-1.,0.,0.},{-1.,2.,0.},{-1.,0.,2.},1.,1.);
    back.face({0.,0.,0.},{0.,2.,0.},{0.,0.,2.},1.,1.);
    if(std::abs(blind.area-1.)>1e-10||back.area>0.)throw runtime_error("Aperture clipping");
}
