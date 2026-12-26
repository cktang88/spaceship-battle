#pragma once
#include "core.hpp"
#include "clast.hpp"
#include <embree4/rtcore.h>
#include <omp.h>
template<class T> void readv(istream &f,T &t){f.read((char*)&t,sizeof(T));}
template<class T> void reada(istream &f,vector<T>& ar){
 uint size=0;readv(f,size);assert(size<10000000);
 ar.resize(size);f.read((char*)ar.data(),size*sizeof(T));
}
inline HullData loadMesh(int id,int level){
 const char *path=std::getenv("TARE_MESH_DIR");
 string file=string(path?path:"workshop/meshes")+"/"+key(id)+to_string(level)+".dat";
 ifstream f(file,ios::binary);
 if(!f)throw runtime_error("Missing mesh "+file);
 HullData h;
 readv(f,h.sketchScale);readv(f,h.sketchOrigin);
 uint n=0;readv(f,n);assert(n<=32&&n>0);h.parts.resize(n);
 for(Mesh &m:h.parts){
    readv(f,m.drive);readv(f,m.axle);readv(f,m.pivot);readv(f,m.speed);
    reada(f,m.p);reada(f,m.t);reada(f,m.col);m.limits();
 }
 if(!f)throw runtime_error("Truncated mesh "+file);
 return h;
}
#include "fracture.hpp"
struct Camera {
 V p=V(0,0,10),f=-Z,u=Y,r=X;
 float tanHalf=.5f,aspect=2.39f,px=1e-3,roll=0,exposure=1.f;
 int W=960,H=402;
 void lens(V eye,V point,float fov,float bank=0,V up=Y){
    p=eye;f=unit(point-p,-Z);roll=bank;
    u=rot(f,bank*DEG)*up;
    r=unit(cross(f,u),X);u=unit(cross(r,f));
    tanHalf=tanf(fov*DEG*.5f);px=2*tanHalf/W;aspect=float(W)/H;
 }
 V ray(float x,float y)const{return unit(f+r*((x-W*.5f)*px)-u*((y-H*.5f)*px));}
 V proj(V q)const{
    V d=q-p;float dist=dot(d,f);float k=1.f/(dist*px);
    return V(W*.5f+k*dot(d,r),H*.5f-k*dot(d,u),dist);
 }
};
struct Body{
 int h;
 Pose pose;
 float size=1,thr=1,temp=0,light=1,act=1,clock=0;
 int number=0;
 int split=0;
 V vel=O;
 V at(V local)const{return pose.p+pose.r*(size*local);}
};
#include "normals.hpp"
#include "edge-optics.hpp"
struct Solid{
 RTCScene scene=nullptr;
 Mesh *mesh=nullptr;
 NormalMap corners;
 FoldOptics folds;
};
struct Instance{
 Solid *geo;
 int body;
 Pose pose;
 float scale;
};
struct Hit{float t=1e7f;uint prim,inst;V ng;V2 bary;};
inline void err(void*,RTCError code,const char* m){cerr<<"Tracing error "<<int(code)<<" "<<m<<endl;abort();}
struct Trace{
 RTCDevice dev;
 RTCScene scene=nullptr;
 map<int,HullData> data;
 map<int,vector<Solid>> geo;
 vector<Instance> items;
 vector<Body> bodies;
 bool optimize=!std::getenv("TARE_QUICK_BVH");
 Trace(int n=4){
    dev=rtcNewDevice(("threads="+to_string(n)).c_str());if(!dev)throw runtime_error("Embree initialization failed");
    rtcSetDeviceErrorFunction(dev,err,nullptr);
 }
 ~Trace(){
    if(scene)rtcReleaseScene(scene);
    for(auto& [_,v]:geo)for(Solid &g:v)rtcReleaseScene(g.scene);
    rtcReleaseDevice(dev);
 }
 // The P3 return is a separate fracture surface. Its parent remains
 // available to the collision sequence and to off-camera checks.
 static int cache(int h,int detail,int split,bool piece){
    return piece?(-1-detail):h*3+detail+100*split;
 }
 void prepare(int h,int detail,int split=0,bool piece=false,bool late=false){
    int k=cache(h,detail,split,piece)+(late?600:0);
    if(data.count(k))return;
    HullData& obj=data[k]=piece?regolith::Rock().make(detail==2?259:detail==1?62:16):loadMesh(h,detail);
    if(split)partialHull(obj,split,bounds[h],late?225.56f:0.f);
    for(Mesh &m:obj.parts){
        RTCScene s=rtcNewScene(dev);
        rtcSetSceneBuildQuality(s,optimize && detail>0 && m.t.size()>1500 ?
            RTC_BUILD_QUALITY_HIGH:RTC_BUILD_QUALITY_MEDIUM);
        rtcSetSceneFlags(s,RTC_SCENE_FLAG_ROBUST);
        RTCGeometry t=rtcNewGeometry(dev,RTC_GEOMETRY_TYPE_TRIANGLE);
        static_assert(sizeof(V)==12&&sizeof(Tri)==12);
        // Extra vector capacity provides padding for vectorized BVH construction.
        m.p.reserve(m.p.size()+1);
        rtcSetSharedGeometryBuffer(t,RTC_BUFFER_TYPE_VERTEX,0,RTC_FORMAT_FLOAT3,m.p.data(),0,sizeof(V),m.p.size());
        rtcSetSharedGeometryBuffer(t,RTC_BUFFER_TYPE_INDEX,0,RTC_FORMAT_UINT3,m.t.data(),0,sizeof(Tri),m.t.size());
        rtcCommitGeometry(t);rtcAttachGeometry(s,t);rtcReleaseGeometry(t);
        rtcCommitScene(s);geo[k].push_back({s,&m});
        if(detail>0)geo[k].back().corners.init(m);
        if(h==NEEDLE&&detail==2)geo[k].back().folds.init(m);
    }
 }
 void begin(){
    if(scene)rtcReleaseScene(scene);
    scene=rtcNewScene(dev);
    rtcSetSceneFlags(scene,RTC_SCENE_FLAG_ROBUST);rtcSetSceneBuildQuality(scene,optimize?RTC_BUILD_QUALITY_MEDIUM:RTC_BUILD_QUALITY_LOW);
    items.clear();bodies.clear();
 }
 void add(Body obj,int detail=2){
    bool piece=obj.h==VISITOR&&obj.size<.02f;
    bool late=obj.split&&obj.h==TENDER&&obj.clock>=225.56f;
    int k=cache(obj.h,detail,obj.split,piece)+(late?600:0);
    prepare(obj.h,detail,obj.split,piece,late);
    int id=bodies.size();bodies.push_back(obj);
    for(auto &s:geo[k]){
        auto &m=*s.mesh;
        Pose p=obj.pose;
        if(m.drive!=FIXED){
            float a=m.speed*obj.clock;
            if(m.drive==YAW)a=sinf(a+.6f*m.pivot.x)*.85f;
            M d=rot(m.axle,a);
            p=p.then({(m.pivot-d*m.pivot)*obj.size,d});
        }
        RTCGeometry g=rtcNewGeometry(dev,RTC_GEOMETRY_TYPE_INSTANCE);
        rtcSetGeometryInstancedScene(g,s.scene);
        M r=p.r*obj.size;
        V a[4]={r[0],r[1],r[2],p.p};
        rtcSetGeometryTransform(g,0,RTC_FORMAT_FLOAT3X4_COLUMN_MAJOR,a);
        rtcCommitGeometry(g);auto j=rtcAttachGeometry(scene,g);rtcReleaseGeometry(g);
        if(j!=items.size())throw runtime_error("instance identity");
        items.push_back({&s,id,p,obj.size});
    }
 }
 void end(){rtcCommitScene(scene);}
 // Four across, two high. Adjacent primary rays share upper BVH work.
 void packet(const int *valid,V eye,V *d,Hit *h)const{
    RTCRayHit8 rh;
    auto &a=rh.ray;
    for(int k=0;k<8;++k){
        a.org_x[k]=eye.x;a.org_y[k]=eye.y;a.org_z[k]=eye.z;a.tnear[k]=.00001f;
        a.dir_x[k]=d[k].x;a.dir_y[k]=d[k].y;a.dir_z[k]=d[k].z;a.time[k]=0;
        a.tfar[k]=1e7f;a.mask[k]=0xffffffff;a.id[k]=k;a.flags[k]=0;
        rh.hit.geomID[k]=RTC_INVALID_GEOMETRY_ID;
    }
    RTCIntersectArguments arg;
    rtcInitIntersectArguments(&arg);arg.flags=RTC_RAY_QUERY_FLAG_COHERENT;
    rtcIntersect8(valid,scene,&rh,&arg);
    for(int j=0;j<8;j++)if(valid[j]&&rh.hit.geomID[j]!=RTC_INVALID_GEOMETRY_ID){
        h[j].prim=rh.hit.primID[j];h[j].t=a.tfar[j];h[j].inst=rh.hit.instID[0][j];
        h[j].bary=V2(rh.hit.u[j],rh.hit.v[j]);
        h[j].ng=faceUnit(V(rh.hit.Ng_x[j],rh.hit.Ng_y[j],rh.hit.Ng_z[j]));
    }
 }
 bool trace(V o,V d,Hit &h,float start=.00001f)const{
    RTCRayHit rh;
    rh.ray.org_x=o.x;rh.ray.org_y=o.y;rh.ray.org_z=o.z;rh.ray.tnear=start;
    rh.ray.dir_x=d.x;rh.ray.dir_y=d.y;rh.ray.dir_z=d.z;rh.ray.time=0.f;
    rh.ray.tfar=h.t;rh.ray.mask=0xffffffff;rh.ray.id=0;rh.ray.flags=0;
    rh.hit.geomID=RTC_INVALID_GEOMETRY_ID;
    rtcIntersect1(scene,&rh);
    if(rh.hit.geomID==RTC_INVALID_GEOMETRY_ID)return false;
    h.prim=rh.hit.primID;h.t=rh.ray.tfar;h.inst=rh.hit.instID[0];
    h.bary=V2(rh.hit.u,rh.hit.v);
    h.ng=faceUnit(V(rh.hit.Ng_x,rh.hit.Ng_y,rh.hit.Ng_z));
    return true;
 }
 bool shadow(V o,V d,float t=500.f,float start=.000018f)const{
    RTCRay q;
    q.org_x=o.x;q.org_y=o.y;q.org_z=o.z;q.tnear=start;
    q.dir_x=d.x;q.dir_y=d.y;q.dir_z=d.z;q.time=0.f;
    q.tfar=t;q.mask=0xffffffff;q.id=0;q.flags=0;
    rtcOccluded1(scene,&q);
    return q.tfar<0;
 }
};
inline V normal(const Instance &it,Hit &h,V d){
 V n=it.pose.r*h.ng;return dot(n,d)>0?-n:n;
}
inline V opticalNormal(const Instance &it,const Hit &h,V ng,V d){
    V f=it.geo->corners.sample(h.prim,h.bary,h.ng);
    V n=it.pose.r*f;
    if(dot(n,ng)<0.f)n=-n;
    // Prevent a turned normal from looking behind its silhouette.
    if(dot(n,d)>-.0003f)n=unit(n-d*(dot(n,d)+.0003f),ng);
    return n;
}
