#pragma once
// Read the director's inputs before lens culling turns distant craft into
// luminous points. pack.py routes only the call sites in a scratch copy.
// Each wrapper forwards the original arguments exactly once. The stage,
// its paths, its event clocks and the production checkout stay unchanged.
namespace logbook {
enum Group : uint8_t {
    BLUE_LAUNCH, RED_LAUNCH, BLUE_CROSS, RED_CROSS, LOW, HIGH, INTERCEPT,
    SOCKET, BLUE_SCREEN, RED_SCREEN, SHIELD, GROUPS
};
enum Kind : uint32_t { LINK, BEAM, IMPULSE, FLASH, CLOUD, REPAIR };
struct Effect {
    V start, end;
    float width, energy;
    uint32_t kind, hue;
};
static_assert(sizeof(Effect)==40);
struct Reading { V p; float glow; float tolerance; int frame; };
struct Path { int label; vector<Reading> samples; };
struct Segment { uint16_t tag; uint8_t group,first,last,controls; };
static_assert(sizeof(Segment)==6);
using Knot=array<int32_t,4>;
constexpr int tags=8192;
constexpr int base=100000;
constexpr float precision=100000.f;  // 1 cm

int frame=0;
vector<Effect> effects;
vector<Path> paths;
array<int,tags*GROUPS> index;
vector<int> castLabels;
vector<Segment> segments;
vector<Knot> knots;
int samples=0;
float worst=0;
int observations=0;

void reset(){
    paths.clear();index.fill(-1);
    segments.clear();knots.clear();
    worst=0;samples=0;observations=0;
}
void start(int k){frame=k;effects.clear();castLabels.clear();}

uint32_t hue(V col){
    col/=std::max(.00001f,maxi(col));
    auto code=[](float s){return uint32_t(std::round(255.f*sqrtf(sat(s))));};
    return code(col.x)*65536+code(col.y)*256+code(col.z);
}
void seam(Stage& s,string_view origin,V a,V b,V up,V color,float w,float age,float on,int seed,int type=0){
    s.seam(a,b,up,color,w,age,on,seed,type);
    if(on<=.0001f||length2(b-a)<1.e-8f)return;
    bool weapon=origin=="duel"||origin=="crossing"||origin=="spear"||
        (origin=="inspection"&&s.id>=11)||(origin=="exchange"&&s.id==41&&seed==531);
    if(!type){
        // Stage::seam only illuminates the interval between the two fronts.
        float q=fract(age);
        V from=mix(a,b,lin(.18f,1.f,q)),to=mix(a,b,lin(0,.83f,q));
        effects.push_back({from,to,w,on,IMPULSE,hue(color)});
    }else effects.push_back({a,b,w,on,weapon?BEAM:LINK,hue(color)});
}
void flash(Stage& s,string_view origin,V p,V color,float size,float power){
    s.flash(p,color,size,power);
    // Paired beacons have their own phase-accurate display in draw.js.
    if(power>.012f&&size>.01f&&origin!="evacuation")
        effects.push_back({p,p,size,power,FLASH,hue(color)});
}
void finish(const Stage& s){
    for(const auto& g:s.gas)if(g.age<3.6f)
        effects.push_back({g.center,g.center,g.radius,g.energy*expf(-1.35f*g.age),CLOUD,hue(g.heat)});
    for(const auto& u:s.shields){
        float q=u.age;
        if(q<-.08f||q>5.f)continue;
        V p=u.p+u.r*(u.rad*u.pole);
        float reach=(.09f+.34f*ramp(-.02f,.94f,q))*ramp(4.9f,1.22f,q*u.heal);
        effects.push_back({p,u.p,u.rad.y*reach,u.react*env(q,-.08f,.13f,3.72f,1.14f),REPAIR,hue(ICE)});
    }
    observations+=int(effects.size());
}

Group groupOf(string_view origin,int side,int n){
    if(origin=="streams")return side>0?BLUE_LAUNCH:RED_LAUNCH;
    if(origin=="crossing")return side>0?BLUE_CROSS:RED_CROSS;
    if(origin=="spear")return side<0?INTERCEPT:n<1140?LOW:HIGH;
    if(origin=="clockRaid")return SOCKET;
    if(origin=="conflict")return side>0?BLUE_SCREEN:RED_SCREEN;
    if(origin=="exchange")return SHIELD;
    throw runtime_error("New formation in "+string(origin));
}
void smallcraft(Stage& s,string_view origin,V p,V d,int side,float roll,float power,int n,float light=1){
    const int before=int(s.cast.size());
    s.smallcraft(p,d,side,roll,power,n,light);
    auto group=groupOf(origin,side,n);
    if(n<0||n>=tags||frame>255)throw runtime_error("Unexpected smallcraft index");
    int label=group*tags+n;
    auto& slot=index[label];
    if(slot<0){
        slot=int(paths.size());
        paths.push_back({label,{}});
        paths.back().samples.reserve(int(s.span*24));
    }
    auto& sequence=paths[slot].samples;
    if(!sequence.empty()&&sequence.back().frame==frame)throw runtime_error("Duplicate drone key");
    // Spatial error budget tightens for close formations. Fully resolved
    // craft also keep orientation, clock, power and full mesh tracks.
    const auto& cam=s.cam;
    V offset=p-cam.p;
    float depth=dot(offset,cam.f),width=depth*cam.tanHalf;
    bool framed=depth>.002f&&std::abs(dot(offset,cam.r))<width+.052f&&
        std::abs(dot(offset,cam.u))<width/cam.aspect+.052f;
    const float tol=framed?std::clamp(.14f*depth*cam.px,.000028f,.0018f):.0018f;
    sequence.push_back({p,std::min(3.f,light*(.24f+.75f*power)),tol,frame});
    ++samples;
    if(int(s.cast.size())>before){
        castLabels.resize(s.cast.size());
        float size=maxi(bounds[s.cast.back().h])/(cam.px*std::max(.01f,length(offset)));
        castLabels[before]=(framed&&size>18.f)||(group==SHIELD&&n%21==0)?base+label:-1;
    }
}
// Fit a piecewise polynomial through up to four actual frame centres.
// The same Newton divided differences are evaluated in flights.js. Check
// *every* original sample between knots, splitting if a bound is exceeded.
void fit(int label,const vector<Reading>& f,int begin,int end){
    const int span=end-begin;
    for(int count=span?2:1;count<=std::min(4,span+1);++count){
        int t[4]{};
        dvec4 coeff[4];
        Knot values[4];
        for(int i=0;i<count;i++){
            t[i]=count<2?0:(i*span+(count-1)/2)/(count-1);
            auto& row=f[begin+t[i]];
            for(int k=0;k<4;k++){
                double scale=k==3?80.:precision;
                double value=k==3?row.glow:row.p[k];
                values[i][k]=int32_t(std::round(value*scale));
                coeff[i][k]=values[i][k]/scale;
            }
        }
        for(int r=1;r<count;r++)for(int i=count-1;i>=r;i--)
            coeff[i]=(coeff[i]-coeff[i-1])/double(t[i]-t[i-r]);
        bool good=true;
        double error=0;
        for(int j=0;j<=span;j++){
            dvec4 v=coeff[count-1];
            for(int k=count-2;k>=0;--k)v=coeff[k]+v*double(j-t[k]);
            auto& target=f[begin+j];
            double delta=length2(dvec3(v)-dvec3(target.p));
            if(delta>sq(target.tolerance)||std::abs(v.w-target.glow)>.105){
                good=false;break;
            }
            error=std::max(error,delta);
        }
        if(!good)continue;
        worst=std::max(worst,float(sqrt(error)));
        segments.push_back({uint16_t(label%tags),uint8_t(label/tags),
            uint8_t(f[begin].frame),uint8_t(f[end].frame),uint8_t(count)});
        knots.insert(knots.end(),values,values+count);
        return;
    }
    if(span<4)throw runtime_error("Invalid drone interpolation");
    int mid=(begin+end)/2;
    fit(label,f,begin,mid);fit(label,f,mid+1,end);
}
void compact(){
    // Never interpolate across a disappearance, lens exclusion or impact.
    for(auto& path:paths){
        auto& f=path.samples;
        int begin=0;
        for(int i=1;i<=int(f.size());i++){
            if(i<int(f.size())&&f[i].frame==f[i-1].frame+1)continue;
            fit(path.label,f,begin,i-1);
            begin=i;
        }
    }
}
}
