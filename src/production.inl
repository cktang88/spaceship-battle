#pragma once
#include "trace.hpp"
#include "sortie.hpp"
#include "shading.inl"
#include "develop.inl"
#include "gravity.inl"
#include "plasma.inl"
struct Shot{
    int id;float start,end;string name;
};
inline vector<Shot> edit(bool prologue=false){
    ifstream f("design/Edit.psv");string line;getline(f,line);
    vector<Shot> all;
    while(getline(f,line)){
        if(line.size()<3)continue;
        auto a=split(line);
        float t=stof(a[0]);
        if(all.size())all.back().end=t;
        if(a[1]=="END")break;
        all.push_back({stoi(a[1]),t,0,a[3]});
    }
    if(all.size()!=48)throw runtime_error("Invalid edit");
    if(prologue){
        ifstream front("design/Opening.psv");getline(front,line);
        while(getline(front,line)){
            if(line.size()<3)continue;
            auto e=split(line);
            int n=stoi(e[1]);
            all.push_back({n,stof(e[0]),stof(e[0])+8.f,e[3]});
        }
        if(all.size()!=51)throw runtime_error("Invalid preface");
    }
    return all;
}
inline M flight(float pitch,float yaw,float roll=0){return ry(yaw*DEG)*rz(pitch*DEG)*rx(roll*DEG);}
inline V path(V a,V b,V c,V d,float t){
    return cube(1-t)*a+3.f*t*sq(1-t)*b+3.f*t*t*(1-t)*c+cube(t)*d;
}
// First Weir.  Differentiate Ry(yaw) Rz(pitch) Rx(roll) at the instant
// control is lost.  The three rates have different world-space axes.
namespace weir {
constexpr float release=185.12f;
inline V omega(){
    float t=release;
    M y=ry((-6+2.21f*sinf(.043f*t))*DEG);
    M yz=y*rz((-3+3.8f*sinf(.037f*t))*DEG);
    return DEG*(Y*(2.21f*.043f*cosf(.043f*t))+
            y[2]*(3.8f*.037f*cosf(.037f*t))-
            yz[0]*(8.f*.027f*sinf(.027f*t)));
}
inline M turn(float dt){
    V w=omega(); return rot(unit(w),length(w)*dt);
}
}
struct Stage {
    Sky &sky;Textures &tex;Trace &tr;Bending &bending;
    Camera cam;
    Lighting lit;
    int id;float t,a,u,span;
    int quality;
    bool wire=false;
    V2 jitter=V2(0);
    vector<Body> cast;
    Spray spray;
    vector<Singularity> wells;
    vector<Distortion> shifts;
    vector<Skin> shields;
    vector<Plasma> gas;
    V captionPos=O;
    float bounce=0;
    Stage(Sky &s,Textures &x,Trace &r,Bending &b,int w,int h,const Shot &shot,float at,int q):
      sky(s),tex(x),tr(r),bending(b),lit{s,x,r},id(shot.id),t(at),a(at-shot.start),u(a/(shot.end-shot.start)),span(shot.end-shot.start),quality(q){
        tr.begin();cam.W=w;cam.H=h;lit.quality=q;lit.now=t;
        cast.reserve(2600);spray.trails.reserve(12500);
        sky.center=unit(V(-.185,-.373,-.906))*2.49f;
        sky.rock=unit(V(-.429,.077,-.88));sky.other=unit(V(.913,-.072,-.389));
        sky.clock=t;sky.sun=unit(V(-.38,.90,-.18));sky.solar=V(1.48f,1.29f,1.103f);
        sky.starlight=.00059f;sky.giant=1;sky.arrival=false;sky.day=.74f;
        sky.band=rz(.38f)*rx(-.057f)*ry(.307f);sky.spin=ry(PI+.31f+t*.000142f)*rz(.2f)*rx(.16f);
    }
    void camera(V p,V aim,float fov,float roll=0,float exposure=1,V up=Y,float noiseLevel=.021f){
        // The target moves in angular units, not arbitrary pixels.
        cam.lens(p,aim,fov,roll,up);cam.exposure=exposure;
        if(noiseLevel>.0001){
            float x=noise(t*2.37f)*.32f+noise(t*11.4f)*.16f+.075f*noise(t*33.1f)-.277f;
            float y=noise(875.3f+t*2.03f)*.34f+noise(t*13.4f+201)*.16f+.07f*noise(t*37.1f)-.286f;
            cam.lens(p,aim+(cam.r*x+cam.u*y)*(DEG*noiseLevel*length(p-aim)),fov,roll+noiseLevel*.44f*x,up);
        }
    }
    Body& ship(int h,V pos,M r=I,float throttle=1,float scale=1,int number=0){
        Body b{h,{pos,r},scale};b.clock=t;b.thr=throttle;b.number=number;
        cast.push_back(b);return cast.back();
    }
    void lamp(V p,V val,float radius,bool shadow=true){
        if(maxi(val)>.003f&&radius>.00012f)lit.sources.push_back({p,val,radius,shadow});
    }
    void flash(V p,V hue,float size,float power){
        if(power<.0001f)return;
        spray.point(p,hue*power*90.f,size*.13f);
        spray.point(p,hue*power*5.f,size*.32f);
        spray.point(p,hue*power*.39f,size*.95f);
        spray.point(p,hue*power*.029f,size*2.38f);
    }
    void nudge(float at,float strength){
        float diff=a-at;
        if(diff<0)return;
        float b=strength*expf(-diff*4.65f);
        cam.f=unit(cam.f+DEG*b*(cam.r*sinf(diff*51)+cam.u*sinf(diff*39)*.46f));
        cam.u=unit(cross(cam.r,cam.f));cam.r=cross(cam.f,cam.u);
    }
    void finish();
    V shadeBehind(V o,V d,float u,float v,Gather *g=nullptr)const{
        Hit h;
        if(tr.trace(o,d,h))return lit.shade(o,d,h,u,v,g);
        return sky.view(d,cam.px);
    }
    V pixel(V dir,float u,float v,float &dist,Hit h,Gather *gather=nullptr,int flags=31)const{
        bool solid=h.t<9999999.f;
        V original=dir,add(0),col;
        if((flags&2)&&!shifts.empty()){
            float nearField=1e7f;
            for(auto &x:shifts)
                nearField=std::min(nearField,x.redirect(cam.p,dir,h.t,add,cam.px));
            if(nearField<1e7f&&length2(dir-original)>1.e-14f){
                h.t=1e7f;solid=tr.trace(cam.p,dir,h,nearField);
            }
        }
        V prior=gather?gather->rho:O;
        bool bent=false;
        if(flags&4)for(auto &hole:wells){
            if(!hole.sees(cam.p,dir,h.t))continue;
            auto trace=[&](V o,V d,float x,float y){return shadeBehind(o,d,x,y,gather);};
            col=hole.trace(lit,bending,cam.p,dir,h.t,trace,u,v);
            bent=true;break;
        }
        if(!bent)col=solid?lit.shade(cam.p,dir,h,u,v,gather):sky.view(dir,cam.px);
        if(flags&8)for(auto &f:shields)f.composite(cam.p,dir,h.t,col,cam.px);
        float through=1;
        if(flags&16)for(auto &p:gas)p.mixInto(cam.p,dir,h.t,col,through);
        if(gather&&through<1)gather->rho=mix(prior,gather->rho,through);
        dist=h.t*dot(cam.f,original);
        return col+add;
    }
    void rockfall(V center,V velocity,int count,float radius,int key,float scale=1);
    void chips(V p,V push,V v,float age,float amount,int seed,int count=122,float pull=0,float fragmentScale=1);
    void blast(V p,V normal,V vel,float age,float scale,int seed,bool large=true,bool attached=false,float fragmentScale=1);
    void vent(Body host,V site,V normal,float age,float scale,int seed,bool large=false);
    void seam(V a,V b,V up,V color,float w,float age,float on,int seed,int type=0);
    void burstRing(V p,V normal,float size,float age,V color,int seed,float level=1);
    void snap(Body b,float age,int seed,V tide,float factor=1);
    void bubbles(V p,V extent,M axes,V impact,float age,float power,float base=.1);
    void aperture(V p,float size,float at,float light=1);
    void assembly();
    void inspection();
    void crossfire();
    void intake();
    void exchange();
    void receipt();
    void action();
    void afterimage();
    void evacuation(int selected=-1);
    Pose lifter(float time,int j)const;
    V drop(float time)const;
    V throat(float time)const;
    V cutmark(float time)const;
    V running(float time,int side=1)const;
    void intakeField(float gain=1);
    void haul(bool hull);
    void rubble(float scale=1);
    void smallcraft(V pos,V dir,int side,float roll,float thrust,int number,float gain=1);
    void crossing(int n,float weight=1);
    void conflict(int n,float weight=1);
    // Reference positions shared by the camera plot, the actors and effects.
    V anchor=V(38,1,-4);
    V cradle=V(-25,-8.7,6);
    V mouth=V(27,-7.8f,.2f);
    V train(float time,int j=0)const;
    Pose carrier(float time)const;
    Pose court(float time,int j=0)const;
    Pose donor(float time)const;
    void arks(float strength=0);
    void station(float level=0);
    void captain(float power=1);
    void blockade(int count=4);
    void wings(int side=0,float extent=1,int seed=737);
    void duel(int count,float ferocity=1);
    void streams(int count,int blue=1,int variant=0);
    void spear(float gain=1);
    void preface();
    void fallingArc(float weight=1);
    void lockArms(float weight=1);
    void clockRaid(float age);
    void iceShutter();
    void leadLine();
    void fitMotion(int i,int side,V &pos,V &dir,float &thrust,float &roll,Release b)const;
    void drift(int n,float radius,float power=1,int seed=24);
    void lightdrive(Body &body,float pixels);
};
inline void Stage::finish(){
    lit.px=cam.px;lit.setSun();
    for(auto &b:cast){
        auto &pos=b.pose.p;
        float radius=maxi(bounds[b.h])*b.size;
        V p=pos-cam.p;
        float t=dot(p,cam.f),dist=length(p);
        // Preserve near off-screen casters. A lens may show a ship that is
        // outside the unperturbed frustum, so the acceptance cone is enlarged.
        float ext=!wells.empty()?1.75f:1.13f;
        float margin=radius*1.55f+.019f*dist;
        if(dist>radius*2.65f&&
           (t<-margin||std::abs(dot(p,cam.r))>margin+ext*t*cam.tanHalf||std::abs(dot(p,cam.u))>margin+ext*t*cam.tanHalf/cam.aspect)){
            if(b.h>=SHARD||radius<.1f||dist>37.f)continue;
        }
        float screen=radius/(std::max(.001f,dist)*cam.px);
        if(screen<.31f&&b.h!=NEEDLE&&b.h!=RAZOR)continue;
        int lod=screen>145?2:screen>38?1:0;
        if(b.split&&screen>128.f)lod=2;
        if(b.h==SHARD||b.h==HAIL||b.h==SLIVER)lod=screen>48?2:0;
        if(quality<0)lod=0;
        if(b.h<=GATE&&(b.split==0||b.split==1))lightdrive(b,screen);
        if(screen<1.31f&&(b.h==NEEDLE||b.h==RAZOR))continue;
        tr.add(b,lod);
    }
    tr.end();
}
#include "nozzles.inl"
inline void Stage::lightdrive(Body &b,float pixels){
    if(b.h>=GATE||b.thr<.004f||b.light<.005f)return;
    V d=b.pose.r[0];
    bool drone=b.h==NEEDLE||b.h==RAZOR;
    float resolved=drone?ramp(3.f,11.f,pixels):1.f;
    // The distant proxy combines all mouths at their area centroid. Its
    // radius is the root of the sum of their squared radii (LOD 0, in km).
    // A single exhaust replaces the individual wakes as they merge.
    if(resolved<1.f){
        bool blue=b.h==NEEDLE;
        V p=b.at(blue?V(-.01666f,-.00036f,0):V(-.014893f,0,0));
        float r=(blue?.002631f:.003097f)*b.size;
        float face=sat(dot(unit(p-cam.p),d));
        float gain=(1-resolved)*b.thr*b.light*(4.38f+5.82f*sq(face));
        V hue=blue?mix(ICE,V(.31f,.38f,.445f),.41f):FLAME;
        if(blue)gain*=.38f;
        drive::trail(spray,cam,p,p-d*r*(3.2f+8.4f*b.thr),hue*gain,r*.69f,.023f,.83f);
        if(resolved<=0)return;
    }
    int detail=quality<0?0:pixels>145?2:pixels>38?1:0;
    const auto &layout=drive::mounts(tr,b.h,detail);
    float flick=.984f+.032f*noise(t*8.1f+b.number*.126f);
    for(auto &bell:layout.bells){
        V p=b.at(bell.lip),v=p-cam.p;
        float r=bell.radius*b.size;
        float power=b.thr;
        if(b.h==SOUND){
            int id=DryBank::station(bell.lip);
            if(id<0)continue;
            power=lit.bank.load[id]+.214f*lit.bank.start[id];
            if(power<.0001f)continue;
        }
        float range=std::max(.0001f,length(v)),facing=dot(v,d)/range;
        float px=r/(range*cam.px);
        float beam=drone?3.4f+8.2f*power:2.1f+4.55f*power;
        float gain=power*b.light*resolved*flick;
        if(b.h==SOUND){
            gain*=.074f;beam=.51f+.77f*power;
        }
        if(b.h>=JUDGE&&b.h<=THORN)gain*=.286f;
        if(b.h==WRIT){
            // The sixteen 34 m steering mouths transfer transverse load.
            // Hot material escaping the two larger axial throats can be
            // observed briefly until the field trips on isolation.
            if(bell.radius<.05f)continue;
            gain*=.21f;beam=.51f+.94f*power;
        }
        if(b.h==PICKET||b.h==TENDER){
            // Transverse stations vector without a visible plume. The same
            // pair can carry load without adding two lamps to the stern.
            if(std::abs(bell.lip.z)>.062f)continue;
            gain*=.096f;
            beam=1.01f+1.73f*power;
        }
        if(bell.halfZ>0){
            // The two cassettes present long dark throats. The diffuse
            // secondary emission follows the slit instead of a round jet.
            float level=gain*ramp(.081f,.574f,power);
            V icy=V(.17f,.271f,.383f);
            if(level>.001f){
                int count=px<.76f?1:px<3.f?3:9;
                float step=2*bell.halfZ*b.size/count;
                float w=std::max(bell.halfY*b.size*.51f,step*.4f);
                V coat=icy*level*((.29f+.56f*sat(facing))/std::max(1.f,float(count)*w/r));
                for(int j=0;j<count;j++){
                    V row=p+b.pose.r[2]*((j+.5f-count*.5f)*step);
                    drive::trail(spray,cam,row-d*(.74f*r),row-d*r*(1.68f+power*2.5f),coat,w,.086f,.41f);
                }
                if(px>12.f&&facing>-.41f)
                    lamp(p-d*(.81f*r),icy*(.13f*level*ramp(12,20,px)),.76f*r,true);
            }
            continue;
        }
        V hue=bell.cold?V(.174f,.493f,1.f):V(1.f,.206f,.041f);
        if(b.h==SOUND)hue=V(.44f,.669f,.821f);
        V core=mix(hue,ONE,bell.cold?.28f:.13f);
        V axis=-d*r;
        float detailed=ramp(1.74f,3.92f,px);
        if(detailed<1.f){
            // Keep an unresolved jet aligned with its own engine axis.
            float radiance=gain*(1-detailed)*(drone?1.99f:1.08f)*(1.f+1.04f*sq(sat(facing)));
            drive::trail(spray,cam,p,p+axis*beam,mix(hue,core,.46f)*radiance,.62f*r,.036f,.72f);
        }
        if(detailed<=0.f)continue;
        // Integrate an optically thin, expanding column. The projected
        // Gaussian samples get wider downrange. Dilution follows area and
        // the emitting fraction falls off as the exhaust cools. The same
        // samples project into a short bright core when viewed from aft.
        float energy=gain*detailed*(drone?2.63f:.87f);
        for(float x=.165f;x<beam;){
            float u=x/beam;
            float w=.51f+.119f*x;
            float step=1.03f*w;
            float cool=expf(-2.43f*u)*ramp(1.f,.71f,u);
            float emission=.689f*energy*sq(.51f/w)*cool;
            spray.point(p+axis*x,mix(core,hue,ramp(0,.41f,u))*emission,w*r);
            x+=step;
        }
        // Only large, resolved mouths cast appreciable local light. Keep
        // the source near the throat so the lip and neighbouring struts
        // can shadow it without bathing the whole stern in blue.
        if(bell.radius>=.61f*layout.largest&&px>12.f&&facing>-.67f){
            float spill=.48f*gain*ramp(12,20,px);
            lamp(p+axis*.43f,core*spill,.91f*r,true);
        }
    }
}
