// Three-dimensional follow-up to escape.cpp. The cutter is the only
// measured case of a path from outside through the stationary collector
// from an inset corner. Test actual insert faces with rotors and webs.
#include "../../../src/trace.hpp"
static V camera(int f){
    float t=(f+.5f)/24.f/6.f;
    V eye=cube(1-t)*V(1.27,.526,.943)+3.f*t*sq(1-t)*V(.174,.401,.371)
         +3.f*t*t*(1-t)*V(-.103,.029,.085)+cube(t)*V(-1.497,-.869,.384);
    eye+=V(.095f,-.023f,-.100f)*env(t*6.f,1.2f,1.5f,3.68f,1.45f);
    M r=ry(168*DEG)*rz(-4*DEG)*rx(21*DEG);
    return transpose(r)*(eye-V(-1.923,.091,-.416));
}
static bool clear(RTCScene scene,V p,V d,float t=10){
    RTCRay q{};
    q.org_x=p.x;q.org_y=p.y;q.org_z=p.z;
    q.dir_x=d.x;q.dir_y=d.y;q.dir_z=d.z;
    q.tnear=.000002f;q.tfar=t;q.mask=~0u;
    rtcOccluded1(scene,&q);return q.tfar>=0;
}
static void add(RTCDevice dev,RTCScene scene,Mesh &m){
    auto t=rtcNewGeometry(dev,RTC_GEOMETRY_TYPE_TRIANGLE);
    m.p.reserve(m.p.size()+1);
    rtcSetGeometryBuildQuality(t,RTC_BUILD_QUALITY_LOW);
    rtcSetSharedGeometryBuffer(t,RTC_BUFFER_TYPE_VERTEX,0,RTC_FORMAT_FLOAT3,m.p.data(),0,sizeof(V),m.p.size());
    rtcSetSharedGeometryBuffer(t,RTC_BUFFER_TYPE_INDEX,0,RTC_FORMAT_UINT3,m.t.data(),0,sizeof(Tri),m.t.size());
    rtcCommitGeometry(t);rtcAttachGeometry(scene,t);rtcReleaseGeometry(t);
}
int main(){
    const float stop=171.338f;
    auto dev=rtcNewDevice("threads=1");
    if(!dev)return 2;
    puts("tier,side,hot_faces,omni_rays,escapes,eyes_tested,eye_rays,eye_visible");
    int fail=0;
    for(int tier:{2,1,0}){
        auto source=loadMesh(WRIT,tier);
        auto scene=rtcNewScene(dev);
        rtcSetSceneFlags(scene,RTC_SCENE_FLAG_ROBUST);
        rtcSetSceneBuildQuality(scene,RTC_BUILD_QUALITY_LOW);
        for(Mesh &m:source.parts){
            if(m.drive!=FIXED){
                M r=rot(m.axle,m.speed*stop);
                for(V &p:m.p)p=m.pivot+r*(p-m.pivot);
            }
            add(dev,scene,m);
        }
        Mesh insert[2];
        for(int j=0;j<2;j++){
            breach::innards(insert[j],bounds[WRIT],4,j?1:-1);
            add(dev,scene,insert[j]);
        }
        rtcCommitScene(scene);
        if(rtcGetDeviceError(dev)!=RTC_ERROR_NONE)return 3;
        for(int j=0;j<2;j++){
            int hot=0,omni=0,escaped=0,visible=0,eyes=0;
            auto &m=insert[j];
            for(int n=0;n<int(m.t.size());n++){
                int mat=m.col[n].m;
                if(mat!=FURNACE&&mat!=GRILLE)continue;
                hot++;auto t=m.t[n];
                V c=(m.p[t.a]+m.p[t.b]+m.p[t.c])/3.f;
                for(int k=0;k<512;k++){
                    float a=1.f-(2*k+1)/512.f,r=sqrtf(1.f-a*a),phi=(k+.37f*n)*2.39996323f;
                    V d(a,r*cosf(phi),r*sinf(phi));
                    omni++;escaped+=clear(scene,c,d);
                }
                for(auto p:{c,mix(c,m.p[t.a],.93f),mix(c,m.p[t.b],.93f),mix(c,m.p[t.c],.93f)}){
                    for(int frame=80;frame<144;frame++){
                        V path=camera(frame)-p;
                        eyes++;visible+=clear(scene,p,unit(path),length(path));
                    }
                }
            }
            printf("%d,%d,%d,%d,%d,64,%d,%d\n",tier,j?1:-1,hot,omni,escaped,eyes,visible);
            fflush(stdout);
            fail+=visible;
        }
        rtcReleaseScene(scene);
    }
    rtcReleaseDevice(dev);
    return fail>0;
}
