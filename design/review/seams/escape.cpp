// Independent leakage probes. Load only the fitted, stationary skins so
// that a passing gimbal cannot accidentally seal a hole during this test.
#include <embree4/rtcore.h>
#include <cmath>
#include <initializer_list>
#include <cstdio>
#include <cstdlib>
#include <cstring>
static unsigned readu(FILE *f){
    unsigned n;
    if(!fread(&n,4,1,f))std::abort();
    return n;
}
static RTCScene assemble(RTCDevice device,const char *root,const char *name,int tier){
    char p[1024];
    std::snprintf(p,sizeof(p),"%s/%s%d.dat",root,name,tier);
    FILE *in=std::fopen(p,"rb");
    if(!in)std::abort();
    std::fseek(in,24,SEEK_SET);
    auto scene=rtcNewScene(device);
    rtcSetSceneFlags(scene,RTC_SCENE_FLAG_ROBUST);
    rtcSetSceneBuildQuality(scene,RTC_BUILD_QUALITY_LOW);
    for(unsigned parts=readu(in);parts>0;parts--){
        unsigned moving=readu(in);
        std::fseek(in,28,SEEK_CUR);
        auto g=rtcNewGeometry(device,RTC_GEOMETRY_TYPE_TRIANGLE);
        rtcSetGeometryBuildQuality(g,RTC_BUILD_QUALITY_LOW);
        auto load=[&](RTCBufferType type,RTCFormat format){
            unsigned n=readu(in);
            if(moving){std::fseek(in,12*n,SEEK_CUR);return;}
            void *b=rtcSetNewGeometryBuffer(g,type,0,format,12,n);
            if(std::fread(b,12,n,in)!=n)std::abort();
        };
        load(RTC_BUFFER_TYPE_VERTEX,RTC_FORMAT_FLOAT3);
        load(RTC_BUFFER_TYPE_INDEX,RTC_FORMAT_UINT3);
        std::fseek(in,4*readu(in),SEEK_CUR);
        if(!moving){rtcCommitGeometry(g);rtcAttachGeometry(scene,g);}
        rtcReleaseGeometry(g);
    }
    std::fclose(in);
    rtcCommitScene(scene);
    if(rtcGetDeviceError(device)!=RTC_ERROR_NONE)std::abort();
    return scene;
}
int main(int argc,char **argv){
    if(argc!=3)return 2;
    auto device=rtcNewDevice("threads=1");
    if(!device)return 3;
    FILE *in=std::fopen(argv[2],"r");
    char line[512],name[48],previous[48]={};
    int last=-1,failures=0,rows=0;
    RTCScene scene=nullptr;
    if(!in||!std::fgets(line,sizeof(line),in))return 4;
    puts("hull,tier,seam,centre_y,centre_z,probes,rays,escaped");
    while(std::fgets(line,sizeof(line),in)){
        int tier,i;double x,y,z,h,w;
        if(std::sscanf(line,"%47[^,],%d,%d,%lf,%lf,%lf,%lf,%lf",name,&tier,&i,&x,&y,&z,&h,&w)!=8)return 5;
        if(std::strcmp(name,previous)||tier!=last){
            if(scene)rtcReleaseScene(scene);
            scene=assemble(device,argv[1],name,tier);
            std::strcpy(previous,name);last=tier;
        }
        const double stations[]={0,-.326,-.114,.058,.283};
        double L=x/stations[i];
        int escaped=0,rays=0;
        // Each point is inset by one percent of the box half-extent.
        for(int j=0;j<9;j++){
            RTCRay ray{};
            ray.org_x=.001*(x+(j<8?(j&1?1:-1)*.99*.035*L:0));
            ray.org_y=.001*(y+(j<8?(j&2?1:-1)*.99*.5*h:0));
            ray.org_z=.001*(z+(j<8?(j&4?1:-1)*.99*.5*w:0));
            ray.tnear=1e-7f;
            ray.mask=~0u;
            auto probe=[&](double a,double b,double c){
                ray.dir_x=a;ray.dir_y=b;ray.dir_z=c;
                ray.tfar=100.f;
                rtcOccluded1(scene,&ray);
                rays++;
                if(ray.tfar>=0){
                    if(!escaped)std::fprintf(stderr,"%s tier %d seam %d point %d escape %.6g %.6g %.6g\n",name,tier,i,j,a,b,c);
                    escaped++;
                }
            };
            for(double d:{-1.,1.}){probe(d,0,0);probe(0,d,0);probe(0,0,d);}
            const int count=2048;
            for(int k=0;k<count;k++){
                double a=1.-2.*(k+.5)/count,b=std::sqrt(1.-a*a),p=(k+.18*j)*2.39996322972865;
                probe(a,b*std::cos(p),b*std::sin(p));
            }
        }
        std::printf("%s,%d,%d,%.2f,%.2f,9,%d,%d\n",name,tier,i,y,z,rays,escaped);
        std::fflush(stdout);
        failures+=escaped;rows++;
    }
    if(scene)rtcReleaseScene(scene);
    rtcReleaseDevice(device);
    std::fclose(in);
    return failures>0||rows!=87;
}
