// Shot P2. Compare the fixed early track to the current scene. See FirstReel.md.
// The camera, gas and bodies come from Stage::preface. No image is drawn.
#include "../../../src/production.inl"
#include "../../../src/effects.inl"
#include "../../../src/blocking.inl"
#include "../../../src/direction.inl"

namespace {
const V tangent=unit(V(.683f,.282f,-.702f));
const V velocity(.836528f,-11.731181f,-4.022750f);
struct Rehearsal {
    Sky sky;
    Textures tex;
    Trace tr{1};
    Bending bend;
    const Shot shot=edit(true).at(49);
    Stage at(float h){
        Stage s(sky,tex,tr,bend,1920,804,shot,shot.start+3.147f+h,2);
        s.preface();
        if(shot.id!=50||s.cast.at(0).h!=SHEPHERD||s.cast.at(1).h!=VISITOR)
            throw runtime_error("Expected preface P2");
        return s;
    }
};

// The source moon is a triangulated, single-valued radial field. Use its
// original centre transformed into fitted coordinates. The nearest outward
// ray intersection then indexes the actual triangle beneath a sample.
struct Surface {
    Trace world{1};
    V centre;
    float bound=0.f;
    Surface(){
        world.begin();
        world.add({SHEPHERD,{O,I}},2);
        world.end();
        const auto& shape=world.data.at(Trace::cache(SHEPHERD,2,0,false));
        centre=shape.at(O);
        for(const auto& part:shape.parts)for(auto p:part.p)
            bound=std::max(bound,length(p-centre));
    }
    float gap(V p)const{
        const V r=p-centre;
        Hit hit;
        if(!world.trace(centre,unit(r),hit))throw runtime_error("Open radial surface");
        return length(r)-hit.t;
    }
};
void require(bool condition,const char* detail){
    if(!condition)throw runtime_error(detail);
}
void run(const Surface& surface,Rehearsal& film,int tier,bool early=false){
    auto visitor=loadMesh(VISITOR,tier);
    int first=9999,last=-9999,when=-9999;
    float smallest=1.e6f;
    const float bound2=sq(surface.bound+.001f);
    int samples=0;
    for(int ms=-350;ms<=600;ms+=5){
        const float h=ms*.001f;
        Pose base{O,ry(.07f+.0044f*h)*rx(.16f)};
        Pose passing{tangent*8.831f+velocity*(h-.13f),rx(.123f*h)*rz(.71f)};
        if(!early){
            const auto scene=film.at(h);
            base=scene.cast[0].pose;
            passing=scene.cast[1].pose;
            require(scene.cast[0].size==1&&scene.cast[1].size==1,"Scaled body");
            if(h<-.001f)require(scene.gas.empty(),"Unexpected light before the strike");
        }
        const M inverseMoon=transpose(base.r);
        const V centre=inverseMoon*(passing.p-base.p);
        const M attitude=inverseMoon*passing.r;
        float lowest=1.e6f;
        for(const auto& part:visitor.parts)for(V p:part.p){
            const V q=centre+attitude*p;
            // Beyond the bounding sphere a vertex is necessarily outside.
            if(length2(q-surface.centre)>bound2)continue;
            lowest=std::min(lowest,surface.gap(q));
        }
        if(lowest<0){first=std::min(first,ms);last=std::max(last,ms);++samples;}
        if(lowest<smallest){smallest=lowest;when=ms;}
    }
    cout<<(early?"early":"current")<<"  visitor tier "<<tier<<", first "<<first<<" ms, last "<<last
        <<" ms, overlap at "<<samples<<" of 191 samples, deepest "<<smallest*1000
        <<" m at "<<when<<" ms\n";
    if(early){
        require(smallest<-1.f,"Early rehearsal no longer exhibits the large overlap");
    }else{
        require(samples>0&&first>=-40&&first<=20&&last<160,"Strike no longer a short graze");
        require(smallest<-.005f&&smallest>-.080f,"Graze depth out of bounds");
    }
}
// Use the production cast before frustum culling. Keep the two measurements
// a second apart and beyond the staggered ejection interval. The shepherd
// frame is the velocity reference throughout. Distances are in kilometres.
double volume(int hull,int tier){
    const auto data=loadMesh(hull,tier);
    double sum=0;
    for(const auto& part:data.parts)for(auto face:part.t){
        const dvec3 a(part.p[face.a]),b(part.p[face.b]),c(part.p[face.c]);
        sum+=dot(a,cross(b,c))/6.;
    }
    return std::abs(sum); // km^3
}
struct Budget {
    int count=0;
    double cubicMetres=0,kinetic=0; // cubic metres, joules
    float maxLength=0;
    void add(double v,float span,V velocity){
        ++count;
        maxLength=std::max(maxLength,span*1000.f);
        cubicMetres+=v*1.e9;
        kinetic+=.5*900.*(v*1.e9)*double(length2(velocity))*1.e6;
    }
    void show(const char* label)const{
        cout<<label<<", "<<count<<" bodies, "<<cubicMetres<<" m^3, "<<maxLength
            <<" m largest, "<<kinetic*1.e-15<<" PJ\n";
    }
};
void ejecta(Rehearsal& film){
    const auto before=film.at(-.1f).cast,a=film.at(1.f).cast,b=film.at(2.f).cast;
    require(a.size()==b.size()&&a.size()>before.size()+627,"Unexpected P2 counts");
    const auto solids=a.size()-before.size();
    const double parent=volume(VISITOR,2);
    cout<<"Visitor volume "<<parent<<" km^3\n";
    const double meanCube=(std::pow(5.1,4)-std::pow(.169,4))/(4.*(5.1-.169));
    const double oldMean=meanCube*(418*volume(SHARD,0)+209*volume(HAIL,0));
    cout<<"Early 627-rock uniform size law, expected volume "<<oldMean<<" km^3\n";
    for(int tier:{0,2}){
        array<double,NHULL> V0={};
        for(int hull:{SHARD,HAIL,SLIVER})V0[hull]=volume(hull,tier);
        Budget small,fan,all;
        for(size_t i=before.size();i<a.size();++i){
            const auto& body=a.at(i);
            const auto& next=b.at(i);
            const int h=body.h;
            require(h==next.h&&body.size==next.size&&V0.at(h)>0,"Solid identity changed");
            const V speed=next.pose.p-body.pose.p;
            const double v=V0[h]*cube(body.size);
            const float span=maxi(bounds[h])*body.size;
            all.add(v,span,speed);
            if(i<a.size()-627){small.add(v,span,speed);continue;}
            fan.add(v,span,speed);
        }
        cout<<"Solid tier "<<tier<<"\n";
        small.show("Short sprays");fan.show("Rock fan");all.show("All ejecta");
        require(all.count==int(solids)&&all.maxLength<90.f,"Oversize clast");
        require(all.cubicMetres<parent*1.e9*.001,"More than 0.1% of visitor volume");
    }
}
}

int main(){
    Surface surface;
    cout<<fixed<<setprecision(3);
    cout<<"Relative speed "<<length(velocity)<<" km/s\n";
    Rehearsal film;
    run(surface,film,2,true);
    run(surface,film,2);
    run(surface,film,1);
    const float buried=surface.gap(transpose(ry(.07f)*rx(.16f))*(tangent*7.52f));
    cout<<"Early light source "<<buried*1000.f<<" m radially from surface\n";
    require(buried<-.2f,"Expected buried early origin");

    // Find each light by emitter ID. Recover its world position at release
    // from two observations of its constant-velocity contact plane.
    const auto probe=[&](float h,int seed){
        const auto origin=[&](float time){
            const auto scene=film.at(time);
            for(const auto& gas:scene.gas)if(gas.seed==seed)return gas.valve;
            throw runtime_error("Missing impact plume");
        };
        const V p=2.f*origin(h+.005f)-origin(h+.010f);
        const auto pose=film.at(h).cast[0].pose;
        const float gap=surface.gap(transpose(pose.r)*(p-pose.p));
        cout<<"Origin at "<<h*1000<<" ms is "<<gap*1000<<" m radially from surface\n";
        require(gap>0&&gap<.012f,"Revised origins should touch the exposed ridges");
    };
    probe(0,22175);
    probe(.070f,314);
    ejecta(film);
}
