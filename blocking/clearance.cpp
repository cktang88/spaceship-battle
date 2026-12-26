// Optional geometry-only check for the revised roll, carrier and arrival.
// No BVH generation, ray traversal, drawing or image files. Run from root.
#include "../src/production.inl"
#include "../src/radiometry.inl"
#include "../src/effects.inl"
#include "../src/blocking.inl"
#include "../src/direction.inl"

namespace inspect {
struct Box {
    Pose pose;
    V half;
    string label;
};
struct Minimum{
    float distance=1.e9f;
    float at=0;
    string label;
    void add(float d,float time,string when){
        if(d<distance){distance=d;at=time;label=when;}
    }
    void show(const char* name) const{
        cout<<name<<"  "<<distance<<" km  "<<label<<" at T+"<<at<<endl;
    }
};
Pose part(const Body& b,const Mesh &m){
    if(m.drive==FIXED)return b.pose;
    float a=m.speed*b.clock;
    if(m.drive==YAW)a=sinf(a+.6f*m.pivot.x)*.85f;
    M d=rot(m.axle,a);
    return b.pose.then({(m.pivot-d*m.pivot)*b.size,d});
}
map<int,HullData> loaded;
const HullData& shape(int h,int lod){
    int id=h*10+lod;
    if(!loaded.count(id))loaded[id]=loadMesh(h,lod);
    return loaded.at(id);
}
// The open Sirius receiver has no interlock plates. Bound its clear bore
// by the most inward corner of every triangle's box in the yz plane.
float aperture(){
    float radius=1.e8f;
    for(int lod=0;lod<3;lod++)for(const auto& m:shape(GATE,lod).parts){
        if(m.drive!=FIXED&&(std::abs(m.axle.x)<.99999f||std::abs(m.axle.y)+std::abs(m.axle.z)>.00001f))
            throw runtime_error("Re-evaluate bore for an off-axis mechanism");
        // The fitted pivot is slightly offset from the axis of passage.
        V pivot=m.drive==FIXED?O:V(0,m.pivot.y,m.pivot.z);
        for(auto f:m.t){
            V a=m.p[f.a],b=m.p[f.b],c=m.p[f.c];
            V lo=glm::min(a,glm::min(b,c)),hi=glm::max(a,glm::max(b,c));
            V near=glm::clamp(pivot,lo,hi)-pivot;
            radius=std::min(radius,glm::length(V(0,near.y,near.z))-length(pivot));
        }
    }
    return radius;
}
// Separating axes for a pair of oriented boxes. Any positive result proves
// separation. A negative result alone cannot prove a mesh intersection.
float gap(const Box& a,const Box& b){
    V delta=b.pose.p-a.pose.p;
    float result=-1.e8f;
    auto measure=[&](V u){
        if(length2(u)<.000001f)return;
        u=unit(u);
        float da=dot(a.half,glm::abs(transpose(a.pose.r)*u));
        float db=dot(b.half,glm::abs(transpose(b.pose.r)*u));
        result=std::max(result,std::abs(dot(delta,u))-da-db);
    };
    for(int i=0;i<3;i++){
        measure(a.pose.r[i]);measure(b.pose.r[i]);
        for(int j=0;j<3;j++)measure(cross(a.pose.r[i],b.pose.r[j]));
    }
    return result;
}
void inspect(const Shot& s,Trace& tr,Sky& sky,Textures& tiles,Bending& bend){
    const int count=int(round((s.end-s.start)*24));
    Minimum camera,transport,other,bore;
    const float apertureRadius=s.id==46?aperture():0;
    int overlaps=0;
    cout<<"Shot "<<s.id<<"  "<<count<<" frames"<<endl;
    for(int k=0;k<=count;k++){
        const bool exact=k==count;
        if(exact&&s.id!=46)break;
        const float t=exact?337.5f:s.start+(k+.5f)/24;
        Stage stage(sky,tiles,tr,bend,1920,804,s,t,2);
        stage.action();
        vector<Box> boxes;
        bool projection=s.id==46&&(exact||k==131||k==132);
        int districts=0;
        for(const auto& b:stage.cast){
            const auto& cam=stage.cam;
            string label=key(b.h)+"."+to_string(b.number);
            V lo(1e9f),hi(-1e9f);
            // Enclose the union of the three possible mesh-detail levels,
            // both for the camera test and ship-to-ship separations.
            V imageLo(1e9f),imageHi(-1e9f);
            bool frame=projection&&b.h==ARK;
            if(b.split)throw runtime_error("Unexpected split in clearance shot");
            for(int lod=0;lod<3;lod++){
                for(const auto& m:shape(b.h,lod).parts){
                    Pose p=part(b,m);
                    V local=transpose(p.r)*(cam.p-p.p);
                    const V min=m.lo*b.size,max=m.hi*b.size;
                    camera.add(length(local-glm::clamp(local,min,max)),t,label);
                    if(m.drive==FIXED){
                        lo=glm::min(lo,min);hi=glm::max(hi,max);
                    }else for(int i=0;i<8;i++){
                        V c(i&1?max.x:min.x,i&2?max.y:min.y,i&4?max.z:min.z);
                        V q=transpose(b.pose.r)*(p.at(c)-b.pose.p);
                        lo=glm::min(lo,q);hi=glm::max(hi,q);
                    }
                    if(frame)for(V v:m.p){
                        V q=cam.proj(p.at(v*b.size));
                        imageLo=glm::min(imageLo,q);imageHi=glm::max(imageHi,q);
                    }
                }
            }
            if(frame){
                ++districts;
                cout<<"  T+"<<t<<"  "<<label<<"  x "<<imageLo.x<<".."<<imageHi.x
                    <<"  y "<<imageLo.y<<".."<<imageHi.y<<"  near "<<imageLo.z<<" km"<<endl;
                if(imageLo.x<0||imageLo.y<0||imageLo.z<=0||imageHi.x>=1920||imageHi.y>=804)
                    throw runtime_error("Sirius hull out of frame");
            }
            if(b.h==HAIL||b.h==SHARD||b.h==SLIVER||b.h==LIP)continue;
            Box box{{b.pose.at((lo+hi)*.5f),b.pose.r},(hi-lo)*.5f,label};
            if(s.id==46&&b.h==ARK){
                for(int i=0;i<8;i++){
                    V edge=b.pose.at(V(i&1?hi.x:lo.x,i&2?hi.y:lo.y,i&4?hi.z:lo.z))-stage.anchor;
                    bore.add(apertureRadius-length(V(0,edge.y,edge.z)),t,label);
                }
            }
            for(auto& a:boxes){
                auto d=gap(a,box);
                string pair=a.label+" / "+label;
                if(s.id==46&&(b.h==GATE||a.label.starts_with("gate.")))continue; // open receiver
                if(b.h==ARK&&a.label.starts_with("ark."))transport.add(d,t,pair);
                if(d<=0&&overlaps++<3)cout<<"  Check envelopes "<<pair<<" at "<<t<<"  gap "<<d<<" km"<<endl;
                other.add(d,t,pair);
            }
            boxes.push_back(box);
        }
        if(projection&&districts!=3)throw runtime_error("Missing district at Sirius");
    }
    camera.show("  Closest camera to articulated envelope");
    transport.show("  Minimum district separation bound");
    other.show("  Minimum non-debris pair bound");
    if(s.id==46){
        cout<<"  Receiver clear bore radius  "<<apertureRadius<<" km"<<endl;
        bore.show("  Receiver passage clearance");
        if(bore.distance<=0)throw runtime_error("Check open bore clearance");
    }
    cout<<"  Pair envelope overlaps "<<overlaps<<endl;
    if(overlaps||camera.distance<=0)throw runtime_error("Investigate overlapping bounds");
}
}
int main()try{
    Trace tr(1);Sky sky;Textures tiles;Bending bend;
    cout<<fixed<<setprecision(5);
    for(const auto& s:edit(true))if(s.id==3||s.id==5||s.id==46)
        inspect::inspect(s,tr,sky,tiles,bend);
    return 0;
}catch(exception& e){cerr<<e.what()<<endl;return 1;}
