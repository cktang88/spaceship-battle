// TARE effect review. Test the film's event functions without rendering
// a frame. Run at the project root. See Impacts.md for the optional rays.
#include "production.inl"
#include "effects.inl"
#include "blocking.inl"
#include "direction.inl"

// Trace only the foreground debris and receiver. Sample the contact point
// and an 8.2 m radius around it, the radius of the narrow flash source.
void eclipse(Stage &s,int frame,V move){
    s.action();
    auto &tr=s.tr;
    V eye=s.cam.p+move;
    V site(-.799791,.19088,.160447),normal(-.50506,-.333731,.795951),spot=O;
    for(auto &b:s.cast){
        if(b.h==WRIT&&b.number==0&&b.split<=1&&length(b.pose.p-eye)<4)
            spot=b.at(site)+unit(b.pose.r*normal)*(.003f*.249f);
        if(b.h==THORN||b.h==WRIT||b.h==EYE||b.h==SHARD||b.h==SLIVER){
            if(length(b.pose.p-eye)<5)tr.add(b,b.h==SHARD||b.h==SLIVER?0:2);
        }
    }
    if(spot==O)throw runtime_error("No near Writ");
    tr.end();
    string front="clear";
    float ahead=0;
    int count=0,all=0;
    for(int i=-4;i<=4;i++)for(int j=-4;j<=4;j++){
        if(i*i+j*j>16)continue;
        V to=spot+(.249f*.033f/4.f)*(float(i)*s.cam.u+float(j)*s.cam.r)-eye;
        Hit h;
        h.t=length(to);
        ++all;
        if(!tr.trace(eye,unit(to),h))continue;
        const Body &b=tr.bodies.at(tr.items.at(h.inst).body);
        if(b.h==THORN)++count;
        if(!i&&!j){
            front=key(b.h)+"/"+to_string(b.split);
            ahead=(length(to)-h.t)*1000.f;
        }
    }
    cout<<"24/"<<frame<<" sightline "<<front<<" ahead_m "<<ahead
        <<" Harrow "<<count<<"/"<<all<<endl;
}

int main(int argc,char **argv){
    Sky sky; Textures textures; Bending bending; Trace tracer(1);
    auto cuts=edit();
    auto stage=[&](int id,float clock){
        return Stage(sky,textures,tracer,bending,696,292,cuts.at(id-1),clock,2);
    };
    cout<<fixed<<setprecision(5);
    if(argc>1&&string(argv[1])=="--eclipse"){
        V move=argc==5?V(stof(argv[2]),stof(argv[3]),stof(argv[4]))*.001f:O;
        for(int i=66;i<=86;i++){
            Stage s=stage(24,cuts.at(23).start+(i+.5f)/24);
            eclipse(s,i,move);
        }
        return 0;
    }
    // The fleet determines positions. The clock, rate and phase determine
    // admission, so retain only the three shields when present.
    struct Cut {int id,count;float rate;};
    for(Cut c:array<Cut,3>{{{22,233,.94f},{25,239,1.21f},{27,98,1.f}}}){
        auto cut=cuts.at(c.id-1);
        int frames=lroundf(24*(cut.end-cut.start)),late=0,shortened=0;
        map<int,float> last;
        int peak=0,wavePeak=0,seen=0;
        array<int,3> wards{};
        for(int frame=0;frame<frames;frame++){
            Stage s=stage(c.id,cut.start+(frame+.5f)/24.f);
            if(c.id!=27)s.arks(c.id==22?.689f:.74f);
            s.duel(c.count,c.id==27?1.f-s.u:c.rate);
            map<int,float> now;
            for(const auto &g:s.gas){
                now[g.seed]=g.age;
                if(!last.count(g.seed)){
                    ++seen;
                    if(frame && g.age>1.f/24+.001f)++late;
                }
            }
            // The fastest allowed cadence reaches the next cycle at age
            // .58/.594 = .976 s. Leave a guard for frame-centre rounding.
            for(auto [seed,age]:last)if(!now.count(seed) && age<.90f)++shortened;
            last=now;
            peak=std::max(peak,int(s.gas.size()));
            wavePeak=std::max(wavePeak,int(s.shifts.size()));
            for(size_t j=3;j<s.shields.size();j++){
                auto &skin=s.shields[j];
                if(skin.age<0 || skin.age>=1.f/24)continue;
                for(int k=0;k<3;k++)if(skin.p==s.shields[k].p)++wards[k];
            }
        }
        cout<<"cut "<<c.id<<" events "<<seen<<" late "<<late<<" short "<<shortened
            <<" peak jets "<<peak<<" peak waves "<<wavePeak
            <<" ward hits "<<wards[0]<<" "<<wards[1]<<" "<<wards[2]<<"\n";
        if(late||shortened)return 1;
    }

    // Each vent axis is defined in local hull coordinates. Independently
    // recover the origin in the moving fragment, before the small stand-off.
    struct Event {int id,h,seed;float time,scale;V q;};
    for(auto e:array<Event,9>{{
        {11,PICKET,871,89.51f,.127f,V(-.0781978,.0625973,.0119285)},
        {11,PICKET,457,90.223f,.076f,V(.195764,-.038643,.0896465)},
        {23,THORN,571,165.291f,.116f,V(-.139075,.158607,-.0971499)},
        {23,THORN,123,165.942f,.065f,V(.190596,.134299,-.026196)},
        {24,WRIT,692,171.338f,.249f,V(-.799791,.19088,.160447)},
        {26,TENDER,1177,183.7f,.093f,V(-.473,.17106,.36306)},
        {26,TENDER,156,185.12f,.268f,V(-.256,.079,.493898)},
        {26,TENDER,7142,185.834f,.139f,V(.842,.02,.314822)},
        {26,TENDER,9178,186.593f,.131f,V(-.82,-.244385,-.05)}
    }}){
        auto s=stage(e.id,e.time+.25f);
        s.action();
        int part=e.seed==1177?0:breach::fragment(bounds[e.h],e.q);
        int found=0;
        for(auto &g:s.gas)if(g.seed==e.seed && g.outward!=O){
            for(auto &b:s.cast)if(b.h==e.h&&b.split==part){
                if(!part && b.number)continue;
                float error=1000*length(g.valve-.003f*e.scale*g.outward-b.at(e.q));
                cout<<"site "<<e.seed<<" part "<<part<<" registration_m "<<error<<"\n";
                if(error>.01f)return 2;
                ++found;
            }
        }
        if(found!=1)return 3;
    }

    auto s=stage(14,109.3f);
    s.action();
    auto &h=s.shields.at(0);
    V d(.309f,.172f,.672f),aim=s.train(s.t)+d/length(d/h.rad);
    V seam=h.p+h.r*(h.rad*h.pole);
    cout<<"14 aim_m "<<1000*length(aim-seam)<<" jets "<<s.gas.size()<<"\n";
    if(length(aim-seam)>1e-5f||!s.gas.empty())return 4;

    // Tangent, reverse, obstructed and clear rays through the same column.
    s.blast(O,X,O,.5f,.268f,156,true,true);
    if(s.gas.size()!=8)return 5;
    auto ray=[&](V o,V d,float depth){
        V light=O;float through=1;
        for(auto &g:s.gas)g.mixInto(o,d,depth,light,through);
        cout<<"valve ray luminance "<<luma(light)<<" transmission "<<through<<"\n";
        return through<1 || light!=O;
    };
    if(ray(-X,X,.90f)||ray(-X,X,1.f)||ray(-Y-X*.01f,Y,2.f)||!ray(X,-X,1.f))return 6;

    // Keep the valve fixed to isolate the assigned velocity from host motion.
    // The offset between 0.5 and 1.5 s is a one-second velocity sample.
    // A filled box is deliberately conservative at the assumed density.
    struct Outlet {int seed; float scale;};
    int pieces=0;
    double kg=0,boxEnergy=0,shapedEnergy=0,momentum=0,longest=0,fastest=0;
    for(auto q:array<Outlet,4>{{{1177,.093f},{156,.268f},{7142,.139f},{9178,.131f}}}){
        auto debris=[&](float age){
            auto frame=stage(26,185.12f+age);
            frame.vent(Body{TENDER,{O,I}},O,X,age,q.scale,q.seed,q.seed==156);
            return frame.cast;
        };
        auto first=debris(.5f),second=debris(1.5f);
        if(first.size()!=second.size())return 8;
        for(size_t j=0;j<first.size();j++){
            const auto &b=first[j];
            V size=1000.f*b.size*bounds[b.h];
            double m=2500.*size.x*size.y*size.z;
            double speed=1000.*length(second[j].pose.p-b.pose.p);
            double kinetic=.5*m*speed*speed;
            kg+=m;momentum+=m*speed;boxEnergy+=kinetic;
            shapedEnergy+=kinetic*(b.h==SHARD?PI/6.:1.);
            longest=std::max(longest,double(maxi(size)));
            fastest=std::max(fastest,speed);
            ++pieces;
        }
    }
    cout<<"debris "<<pieces<<" kg "<<kg<<" max_m "<<longest<<" max_mps "<<fastest
        <<" MNs "<<momentum/1e6<<" box_GJ "<<boxEnergy/1e9<<" shaped_GJ "<<shapedEnergy/1e9<<"\n";
    if(pieces!=86||std::abs(boxEnergy/1e9-1.99904)>.0001)return 9;

    // Uniform mass per metre of the intact Weir. The nominal fracture
    // stations are a sensitivity test. The actual sheets meander.
    Stage w=stage(26,189.f);
    const float elapsed=w.t-weir::release;
    const Pose release=w.donor(weir::release),coast=w.donor(w.t);
    V tangent(.186805498f,-.018396641f,-.032288020f);
    float origin=1000*length(coast.p-release.p-elapsed*tangent);
    w.snap(Body{TENDER,coast},elapsed,7871,V(-.058,.057,.134),.721f);
    double mean=0,energy=0;
    float residual=0;
    for(auto &b:w.cast){
        int j=b.split;
        float lo=std::max(-.5f,breach::station[j-1]),hi=std::min(.5f,breach::station[j]);
        V lever=X*(.5f*(lo+hi)*bounds[TENDER].x);
        V radius=release.r*lever;
        V spin=cross(weir::omega(),radius)*elapsed;
        V opening=1000.f*((b.pose.p-coast.p)+(b.pose.r-release.r)*lever-spin);
        V expected=release.r[0]*(.53f*(j-3-.099f)*(elapsed-.16f));
        residual=std::max(residual,length(opening-expected));
        double speed=dot(opening,release.r[0])/(elapsed-.16f);
        mean+=(hi-lo)*speed;
        energy+=.5*7.8e9*(hi-lo)*speed*speed;
    }
    cout<<"keel mean_mps "<<mean<<" GJ "<<energy/1e9<<" percent "<<100*energy/420e9
        <<" origin_error_m "<<origin<<" section_error_m "<<residual<<"\n";
    // A few tenths of a millimetre are lost in single precision at this range.
    if(std::abs(mean)>.0001 || std::abs(energy/1e9-2.18138)>.001
        || origin>.001 || residual>.001)return 7;
}
