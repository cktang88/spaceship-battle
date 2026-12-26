// Small, deterministic probe of the actual high-detail models and actor transforms.
// Build from the project root. See README.md. No film frames are rendered.
#include "../../src/production.inl"
#include "../../src/effects.inl"
#include "../../src/blocking.inl"
#include "../../src/direction.inl"
namespace {
const string dest="design/engineering/";
struct Plate {
    V center; M basis;
    float x,z;  // sketch extents, normal along local Y
    int bars=0;
    float gx=0,gz=0,height=0;
    string bank;
    int sector=0;
    // Count each plane once. Where the bars are proud of a backing,
    // the ray leaves the top of the bar or the exposed backing, never both.
    float lift(float u,float v) const {
        if(!bars||std::abs(u)>.5f*gx||std::abs(v)>.5f*gz)return 0.f;
        float f=fract((u/gx+.5f)*bars);
        return height*(std::abs(v)<=.475f*gz&&std::abs(f-.5f)<=.26f?.69f:.315f);
    }
};
vector<Plate> panels(int h){
    vector<Plate> z;
    for(float s:{-1.f,1.f}){
        if(h==SOUND){
            // src/fleet.hpp, Build::sounding. Both faces, four banks of twelve.
            for(int i=0;i<2;i++)for(int k=0;k<12;k++){
                M b=rx(.39f*s);
                V c=V(-275+198*i,-58,150*s)+b*V((k-5.5f)*12,-3,8*s);
                z.push_back({c+b[1]*2.f,b,10,29,6,9,23,.65f,"slat_in"});
                z.push_back({c-b[1]*2.f,b*rx(PI),10,29,0,0,0,0,"slat_out"});
                // The narrow walls of each hot slat. The outboard end cap
                // carries a separate mechanism, so credit it no cooling.
                for(float side:{-1.f,1.f})
                    z.push_back({c+b[0]*(side*5.f),b*rz(-side*.5f*PI),4,29,0,0,0,0,"slat_side"});
                z.push_back({c-b[2]*(s*14.5f),b*rx(-s*.5f*PI),10,4,0,0,0,0,"slat_side"});
                for(auto k=1;k<=5;k++)z[z.size()-k].sector=1+i+(s>0?2:0);
            }
            M b=s>0?I:rx(PI);
            z.push_back({V(-379,67*s,0),b,116,60,20,116,60,6,"aft_grille"});
            for(float dir:{-1.f,1.f})
                z.push_back({V(-215,61*s,105*dir),b,65,26,14,65,26,4,"secondary"});
        }
        if(h==TENDER){
            // Build::support. Only the upper radiator rectangles.
            for(int i=0;i<5;i++)
                z.push_back({V(-338+102*i,75,147*s),I,65,43,11,65,43,3,"shoulder"});
        }
    }
    return z;
}
struct Bank{
    double area=0.,clear=0.,count=0.,hits=0.,err2=0.;
};
void radiators(Trace& tr,ofstream& out,ofstream& damage,int h,float t,int n,int replicate,bool fitted=false){
    Body b{h,{O,I}};
    b.clock=t;
    tr.begin();
    if(fitted){
        // The nominal survey covers only the parent. Repeat with shutters and
        // every attached or departing lighter in the camera's release sequence.
        if(t>254)b.clock-=2.37f*ramp(255,263,t);
        for(int slot=0;slot<24;slot++){
            int s=slot%2?1:-1;
            float on=env(t,doorOpen(1,slot)-.29f,.29f,136.84f,1.23f);
            V q=launchOf(1,slot).p-Z*(.067f*s);
            for(float a:{1.f,-1.f}){
                V pt=q+Y*(a*(.018f+.048f*on));
                tr.add(Body{LIP,{pt,s==1?I:rx(PI)}},2);
            }
        }
        Sky sky;Textures tiles;Bending bend;
        auto cuts=edit();
        // Compute the pod transforms without using the active scene.
        Trace probe(1);
        Stage stage(sky,tiles,probe,bend,1920,804,cuts.at(20),t,0);
        Pose c=stage.carrier(t);
        for(int i=0;i<16;i++){
            Pose p=stage.lifter(t,i);
            tr.add(Body{POD,{transpose(c.r)*(p.p-c.p),transpose(c.r)*p.r}},2);
        }
    }
    tr.add(b,2);tr.end();
    auto &geo=tr.data.at(h*3+2);
    V scale=geo.sketchScale;
    map<string,Bank> summary;
    map<int,Bank> spars;
    Seed g(872153+h*513+replicate*28721+int(t*70));
    for(auto &p:panels(h)){
        V x=scale*p.basis[0],z=scale*p.basis[2];
        double area=double(length(cross(z,x)))*p.x*p.z;
        V normal=unit(cross(z,x)),e=unit(x),f=unit(cross(normal,e));
        int clear=0;int take=p.bank=="aft_grille"?n*10:p.bank=="secondary"?n*4:p.bank=="slat_side"?n/2:n;
        for(int j=0;j<take;j++){
            float u=p.x*(g.u()-.5f),v=p.z*(g.u()-.5f);
            V origin=geo.at(p.center+p.basis*V(u,p.lift(u,v),v));
            // 2 cm just above an infinitesimally thin coating in a km scene.
            origin+=normal*.00002f;
            float r2=g.u(),az=TAU*g.u();
            V direction=normal*sqrtf(1.f-r2)+sqrtf(r2)*(e*cosf(az)+f*sinf(az));
            if(!tr.shadow(origin,direction,20.f,.000001f))clear++;
        }
        double q=double(clear)/take;
        auto &r=summary[p.bank];
        r.area+=area;r.clear+=q*area;r.hits+=clear;r.count+=take;
        r.err2+=area*area*q*(1.-q)/(take-1.);
        if(p.sector){
            auto &d=spars[p.sector];
            d.area+=area;d.clear+=q*area;d.count+=take;
            d.err2+=area*area*q*(1.-q)/(take-1.);
        }
    }
    for(auto &[i,r]:spars)if(!fitted){
        damage<<t<<','<<replicate<<','<<i<<','<<long(r.count)<<','<<r.area<<','
              <<r.clear<<','<<sqrt(r.err2)<<'\n';
    }
    for(auto &[name,r]:summary){
        out<<key(h)<<','<<t<<','<<replicate<<','<<name<<','<<long(r.count)<<','
           <<long(r.hits)<<','<<r.area<<','<<r.clear<<','<<sqrt(r.err2)<<'\n';
    }
}
void clearances(Trace &tr,ofstream &out){
    auto emit=[&](string name,double x,string unit){
        out<<name<<','<<x<<','<<unit<<'\n';
    };
    for(int h:{SOUND,TENDER,ARK,GATE}){
        tr.prepare(h,2);
        auto &obj=tr.data.at(h*3+2);
        double outer=0.,inner=1e8,xabs=0.,gateVertex=1e8;
        if(h==SOUND){
            emit("aft_keepout",41*obj.sketchScale.z*1000,"m");
            emit("aft_collar",2*8.1*1.72*obj.sketchScale.x*1000,"m");
        }
        for(auto &m:obj.parts){
            // Rotation about an off-centre X axis can shift the swept radius.
            V center=m.drive==FIXED?O:m.pivot;
            float dr=length(V2(center.y,center.z));
            if(h==ARK||h==GATE){
                if(m.drive!=FIXED&&std::abs(m.axle.x)<.999f)
                    throw runtime_error("Changed spin axes require new clearance test.");
                for(V v:m.p){
                    outer=std::max(outer,double(length(V2(v.y-center.y,v.z-center.z))+dr));
                    xabs=std::max(xabs,double(std::abs(v.x)));
                    if(h==GATE&&m.drive==FIXED)
                        gateVertex=std::min(gateVertex,double(length(v+V(38,1,-4)-V(27,-7.8f,.2f))));
                }
                // Triangle boxes give a conservative axis-to-material bound.
                for(Tri tri:m.t){
                    V a=m.p[tri.a]-center,b=m.p[tri.b]-center,c=m.p[tri.c]-center;
                    V low=glm::min(a,glm::min(b,c)),high=glm::max(a,glm::max(b,c));
                    V delta=glm::max(O,glm::max(low,-high));
                    inner=std::min(inner,double(length(V2(delta.y,delta.z))-dr));
                }
            }
            if(h==SOUND&&m.drive==YAW&&length(m.pivot-obj.at(V(-202,68,0)))<.0005f){
                // The projection of a rotating point is sinusoidal. The maximum
                // of its absolute value is at an endpoint or a stationary point.
                auto swing=[&](double yaw){
                    double limit=0.;
                    for(V v:m.p){
                        V d=v-m.pivot;
                        double x=std::abs(d.x),z=std::abs(d.z);
                        double a=std::min(yaw,atan2(x,z));
                        limit=std::max(limit,x*sin(a)+z*cos(a));
                    }
                    return 1000.*limit;
                };
                emit("aft_sweep",swing(.85),"m");
                emit("aft_narrow",swing(.50),"m");
                emit("aft_radius",swing(PI*.5f),"m");
            }
        }
        if(h==GATE){
            emit("gate_inner",inner,"km");
            emit("fixed_gate_vertex_from_mouth",gateVertex,"km");
        }
        if(h==ARK)emit("ark_outer",outer,"km");
        if(h==GATE||h==ARK)emit(key(h)+"_half_length",xabs,"km");
    }
}
void tracks(Trace &tr){
    Sky sky;Textures tiles;Bending bend;
    auto cuts=edit();
    Stage stage(sky,tiles,tr,bend,1920,804,cuts.at(20),120,0);
    ofstream p(dest+"positions.csv");
    p<<setprecision(10)<<"second,x_km,y_km,z_km,forward_x,forward_y,forward_z,up_x,up_y,up_z,"
       "ark0_km,ark1_km,ark2_km,weir_x_km,weir_y_km,weir_z_km\n";
    for(int k=0;k<=264;++k){
        float t=200+k*.5f;
        Pose s=stage.carrier(t);
        p<<t;
        auto vec=[&p](V a){p<<','<<a.x<<','<<a.y<<','<<a.z;};
        vec(s.p);vec(s.r[0]);vec(s.r[1]);
        for(int j=0;j<3;j++)p<<','<<stage.train(t,j).x;
        vec(stage.drop(t));p<<'\n';
    }
    ofstream d(dest+"flights.csv");
    d<<setprecision(11)<<"hull,dt_s,count,first_s,last_s,release_m_s,max_m_s,max_gain_J_kg,"
       "sum_gain_J_kg,sum_brake_J_kg,sum_dv_m_s,peak_half_second_gain_J_kg_s\n";
    for(int side:{1,-1})for(float dt:{.125f,.0625f}){
        int count=side==1?6400:8192;
        double top=0.,gain=0.,brake=0.,impulse=0.,maxgain=0.;
        vector<double> bins(720,0.);
        for(int n=0;n<count;n++){
            auto b=launchOf(side,n);
            V prev=O,velocity=O;
            double subtotal=0.;
            // At >6 seconds after the furthest ribbon endpoint all survivors
            // are coasting, and the direction of the departed ones is immaterial.
            float end=b.coast+(side==1?25.87f:16.43f)+6.f;
            for(int k=0;k*dt<=end;k++){
                stage.t=b.utc+k*dt;
                V pos,aim;float thrust,roll;
                stage.fitMotion(n,side,pos,aim,thrust,roll,b);
                if(thrust<0)break;
                V vel=(pos-prev)*(1000.f/dt);
                if(k>0)top=std::max(top,double(length(vel)));
                if(k>1){
                    double work=.5*(double(length2(vel))-double(length2(velocity)));
                    double positive=std::max(0.,work);
                    bins.at(int(2*(stage.t-dt)))+=2.*positive;
                    subtotal+=positive;gain+=positive;brake+=positive-work;
                    impulse+=length(vel-velocity);
                }
                prev=pos;velocity=vel;
            }
            maxgain=std::max(maxgain,subtotal);
        }
        auto first=launchOf(side,0),last=launchOf(side,count-1);
        d<<(side==1?"needle":"razor")<<','<<dt<<','<<count<<','<<first.utc<<','<<last.utc<<','
         <<1000.*length(first.v)<<','<<top<<','<<maxgain<<','<<gain<<','<<brake<<','<<impulse
         <<','<<*max_element(bins.begin(),bins.end())<<'\n';
    }
}
float gap(const Body &b,V p){
    V a=transpose(b.pose.r)*(p-b.pose.p);
    return length(glm::max(O,glm::abs(a)-bounds[b.h]*(.5f*b.size)));
}
void coupling(Trace& tr,ofstream& out){
    // Handover and separation, including scenery. No stochastic geometry
    // is guessed, all the poses come from the same Stage::action as the film.
    auto cuts=edit();
    Bending bend;Sky sky;Textures tiles;
    for(int j=30;j<=45;j++){
        auto cut=cuts.at(j-1);
        for(int i=0;i<12*int(cut.end-cut.start);i++){
            float t=cut.start+(i+.5f)/12.f;
            Stage s(sky,tiles,tr,bend,1920,804,cut,t,0);
            s.action();
            float nearest=1e5f,tether=1e5f,carrier=1e5f;
            float angular=1e5f,patch=1e5f;
            string close="-",side="-";
            V held=s.drop(t);
            V axis=unit(held-s.mouth);
            for(auto &b:s.cast){
                if(b.h>THORN||b.h==NEEDLE||b.h==POD||b.split)continue;
                float d=gap(b,s.mouth);
                if(b.h==TENDER&&length(b.pose.p-held)<.00002f){
                    tether=d;continue;
                }
                if(b.h==SOUND)carrier=d;
                string k=key(b.h)+"-"+to_string(b.number);
                if(d<nearest){nearest=d;close=k;}
                if(t>=225.56f)continue;
                V v=b.pose.p-s.mouth;
                float alpha=degrees(acosf(std::clamp(dot(axis,unit(v)),-1.f,1.f)));
                angular=std::min(alpha,angular);
                if(gap(b,held)<patch){patch=gap(b,held);side=k;}
            }
            auto f=[](float x){return x>=1e4f?-1.f:x;};
            out<<j<<','<<t<<','<<f(tether)<<','<<f(carrier)<<','<<close<<','<<f(nearest)
               <<','<<f(angular)<<','<<side<<','<<f(patch)<<'\n';
        }
    }
}
}
int main(int argc,char**argv){
    int n=argc>1?stoi(argv[1]):2048;
    Trace tr(1);
    ofstream a(dest+"areas.csv"),b(dest+"clearance.csv"),d(dest+"contacts.csv");
    ofstream e(dest+"spars.csv"),f(dest+"fitted.csv");
    if(!a||!b||!d)throw runtime_error("Run in the project root.");
    a<<setprecision(10)<<"hull,clock_s,replicate,surface,rays,escaped,gross_km2,effective_km2,mc_se_km2\n";
    f<<setprecision(10)<<"hull,clock_s,replicate,surface,rays,escaped,gross_km2,effective_km2,mc_se_km2\n";
    b<<setprecision(10)<<"measurement,value,unit\n";
    d<<setprecision(9)<<"shot,second,donor_box_gap_km,carrier_box_gap_km,nearest_other,other_box_gap_km,other_min_angle_deg,near_donor,other_gap_to_donor_center_km\n";
    e<<setprecision(10)<<"clock_s,replicate,spar,rays,gross_km2,effective_km2,mc_se_km2\n";
    clearances(tr,b);
    tracks(tr);
    for(int rep=0;rep<2;rep++)for(float t:{0.f,109.3f,183.7f,287.f}){
        radiators(tr,a,e,SOUND,t,n,rep);
        radiators(tr,a,e,TENDER,t,n*4,rep);
    }
    for(int rep=0;rep<2;rep++)for(float t:{0.f,109.3f,126.f,183.7f,267.3f,272.f,287.f})
        radiators(tr,f,e,SOUND,t,n,rep,true);
    coupling(tr,d);
    return 0;
}
