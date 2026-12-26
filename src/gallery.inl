#pragma once
// Millimetre-accurate clipping of fixed model faces against a convex magazine
// and throat. Flight coordinates and final fit are retained in kilometres.
// Each car stays on the parent frame up to the plane defined in sortie.hpp.
namespace gallery {
struct Plane {
    V n;float offset;
    float operator()(V v)const{return dot(n,v)+offset;}
};
struct Channel{
    V origin; M basis;
    float w,h,wo,ho,bottom,neck,face;
    // The three basis vectors are the transverse, vertical and outgoing axes.
    V world(float u,float v,float s)const{return origin+basis*V(u,v,s);}
    V frame(V p)const{return transpose(basis)*(p-origin);}
    V2 radius(float s)const{return mix(V2(w,h),V2(wo,ho),lin(neck,face,s));}
    array<Plane,9> walls()const{
        // Interior has nonnegative distances to all nine planes. A single
        // convex taper continues to the mouth. A separate parallel return
        // above it is cut with a second volume.
        float a=(wo-w)/(face-neck),b=(ho-h)/(face-neck);
        return {{{Z,-bottom},{X,w},{-X,w},{Y,h},{-Y,h},
                 {X+a*Z,w-a*neck},{-X+a*Z,w-a*neck},
                 {Y+b*Z,h-b*neck},{-Y+b*Z,h-b*neck}}};
    }
};
inline Channel blue(int j,int flank){
    return {V(-2.302f+.278854f*j,-.074872f,0),M(X,Y,float(flank)*Z),
        .073f,.047f,.051f,.0225f,.068f,.700f,1.140f};
}
inline Channel red(int j,int flank){
    return {V(0,(j%2?1.f:-1.f)*(.823f+.199f*(j/2)),flank*.082f),M(Z,Y,X),
        .079f,.071f,.027f,.029f,.496f,1.465f,1.760f};
}
struct Corner {V p;uint id;};
struct Polygon {
    Corner p[24];int count=0;
    void add(Corner c){assert(count<24);p[count++]=c;}
};
template<size_t N>
inline void subtract(Mesh &m,const Channel& channel,const array<Plane,N>&planes){
    // Skip disks and entire blocks outside the transverse window. On faces
    // without a positive-area intersection retain the exact shared indices.
    size_t orig=m.t.size(),dst=0;
    auto point=[&](const Corner& v){return v.id==~0u?uint(m.push(channel.origin+channel.basis*v.p)):v.id;};
    for(size_t i=0;i<orig;i++){
        Tri tri=m.t[i]; Paint col=m.col[i];
        auto keep=[&](){m.t[dst]=tri;m.col[dst++]=col;};
        V a=channel.frame(m.p[tri.a]),b=channel.frame(m.p[tri.b]),c=channel.frame(m.p[tri.c]);
        V lo=glm::min(a,glm::min(b,c)),hi=glm::max(a,glm::max(b,c));
        if(hi.z<channel.bottom||lo.x>channel.w||hi.x< -channel.w||lo.y>channel.h||hi.y< -channel.h){
            keep();continue;
        }
        Polygon in,remain,outside[N];
        in.add({a,tri.a});in.add({b,tri.b});in.add({c,tri.c});
        for(size_t j=0;j<N&&in.count>=3;++j){
            remain.count=0;
            auto &off=outside[j];
            Corner prev=in.p[in.count-1];float f=planes[j](prev.p);
            for(int k=0;k<in.count;k++){
                Corner cur=in.p[k];float g=planes[j](cur.p);
                if((f<0)!=(g<0)){
                    Corner join{prev.p+(cur.p-prev.p)*(f/(f-g)),~0u};
                    remain.add(join);off.add(join);
                }
                (g<0?off:remain).add(cur);
                prev=cur;f=g;
            }
            in.count=remain.count;
            for(int k=0;k<in.count;k++)in.p[k]=remain.p[k];
        }
        if(in.count<3){keep();continue;}
        for(auto& f:outside)if(f.count>=3){
            uint a=point(f.p[0]),b=point(f.p[1]);
            for(int j=2;j<f.count;j++){
                uint c=point(f.p[j]);m.tri(a,b,c,col);b=c;
            }
        }
    }
    // Move only the clipped triangles. Sequential nozzle runs stay together.
    size_t tail=m.t.size()-orig;
    if(tail){
        std::memmove(m.t.data()+dst,m.t.data()+orig,tail*sizeof(Tri));
        std::memmove(m.col.data()+dst,m.col.data()+orig,tail*sizeof(Paint));
    }
    m.t.resize(dst+tail);m.col.resize(dst+tail);
}
inline void clear(Mesh &m,const Channel &q){
    subtract(m,q,q.walls());
    Channel lip=q;lip.bottom=q.face-.00004f;lip.w=q.wo;lip.h=q.ho;
    array<Plane,5> slot={{{Z,-lip.bottom},{X,lip.w},{-X,lip.w},{Y,lip.h},{-Y,lip.h}}};
    subtract(m,lip,slot);
}
inline void line(Build& b,const Channel& q,bool blue,bool rich){
    auto cross=[&](float s,float inset=0.f){
        auto r=q.radius(s)-V2(inset);
        return array<V,4>{q.world(-r.x,-r.y,s),q.world(r.x,-r.y,s),q.world(r.x,r.y,s),q.world(-r.x,r.y,s)};
    };
    auto tube=[&](float a,float c,float in0,float in1,Paint finish){
        auto i=cross(a,in0),j=cross(c,in1);
        for(int k=0;k<4;k++){
            int l=(k+1)%4;b.face(i[k],j[k],j[l],i[l],finish);
        }
    };
    auto cap=cross(q.bottom);
    b.face(cap[0],cap[1],cap[2],cap[3],BLACK);
    tube(q.bottom,q.neck,0,0,SEAM);
    tube(q.neck,q.face,0,0,BLACK);
    float end=blue?1.1665f:1.779f;
    tube(q.face,end,0,0,INK);
    tube(end,end,-.004f,0,IRON);
    if(!rich)return;
    // An independently isolatable field frame every ~32 m. Four continuous
    // optical rulers track the moving cassette. Only the final two are live.
    int steps=blue?15:11;
    for(int i=0;i<steps;i++){
        float u=mix(q.neck+.017f,q.face-.002f,float(i)/(steps-1));
        tube(u-.0013f,u-.0008f,0,.00076f,IRON);
        tube(u-.0008f,u+.0008f,.00076f,.00076f,i+1==steps?TITANIUM:STEEL);
        tube(u+.0008f,u+.0013f,.00076f,0,INK);
        float width=q.radius(u).x;
        for(float s:{-1.f,1.f})for(float d:{-1.f,1.f}){
            V v=q.world(s*(width-.00058f),d*.008f,u);
            b.box(v,V(.00093,.003,.005),i>=steps-2?(blue?QUIET:RUST):GLASS,q.basis);
        }
    }
    for(float d:{-1.f,1.f})for(float s:{-1.f,1.f}){
        V a=q.world(s*(q.wo-.00031f),d*.0097f,end-.01f);
        b.box(a,V(.00065,.00088,.02),TITANIUM,q.basis);
    }
}
} // namespace gallery
inline void Build::corridors(int id){
    stat();
    vector<gallery::Channel> channels;
    for(float s:{-1.f,1.f})for(int j=0;j<(id==SOUND?12:16);j++)
        channels.push_back(id==SOUND?gallery::blue(j,int(s)):gallery::red(j,int(s)));
    for(const auto &c:channels)gallery::clear(m(),c);
    for(const auto &c:channels)gallery::line(*this,c,id==SOUND,rich);
    m().limits();
}
