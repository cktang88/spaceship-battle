// Inspect the apertures used by Stage::lightdrive on the registered hulls.
// Run from the project root. No movie frames or textures are needed.
#include "../../../src/production.inl"
#ifndef TARE_MOUNTS_ONLY
#include "../../../src/effects.inl"
#include "../../../src/blocking.inl"
#include "../../../src/direction.inl"
#endif
#include "slots.hpp"
namespace {
void mounts(const string &dest){
    checkClipping();
    ofstream a(dest+"/mounts.csv");
    if(!a)throw runtime_error("Missing destination directory");
    a<<setprecision(11)<<"hull,detail,id,colour,x_m,y_m,z_m,r_y_m,r_z_m,r_eq_m,pulse_s,shape,aft_probe_x_m,obstructing_triangles,blocked_sum_m2\n";
    for(int h=SOUND;h<=GATE;++h)for(int lod=0;lod<3;++lod){
        auto hull=loadMesh(h,lod);
        drive::Mounts assembly;
        assembly.measure(hull);
        if(h==GATE&&!assembly.bells.empty())throw runtime_error("Inspect station propulsion");
        int id=0;
        for(auto const &b:assembly.bells){
            // The mesh was stretched separately along Y and Z. The radius
            // held by the tracer is the geometric mean of both semiaxes.
            double factor=sqrt(double(hull.sketchScale.y)/hull.sketchScale.z);
            double radius=1000.*b.radius;
            a<<key(h)<<','<<lod<<','<<++id<<','<<(b.cold?"blue":"ember")<<','
              <<1000.*b.lip.x<<','<<1000.*b.lip.y<<','<<1000.*b.lip.z<<',';
            auto half=halfSpans(b);
            if(half.x>0.&&half.y>0.){
                SlotTest test;
                test.test(hull,dvec3(b.lip)*1000.,half.x,half.y);
                a<<half.x<<','<<half.y<<",,,rectangle,"<<1000.*b.lip.x-.010<<','
                 <<test.triangles<<','<<test.area<<'\n';
                continue;
            }
            a<<radius*factor<<','<<radius/factor<<','<<radius<<',';
            // Stage::lightdrive in production.inl. A light cue only.
            if(h==SOUND)a<<(std::abs(b.lip.z)<.45f?282.78:
                279.24+(b.lip.z<0?.81:0)+(b.lip.y<-.12f?1.612:0.));
            a<<",ellipse,,,\n";
        }
    }
}

#ifdef TARE_MOUNTS_ONLY
}
int main(int argc,char **argv){
    if(argc!=2)throw runtime_error("Need output directory");
    mounts(argv[1]);
}
#else
// Orthogonal projection of the fixed mesh onto the pad plane. For each
// column retain the extreme triangle hits. The union can contain voids.
// A passing column brackets the proposed point without certifying solid fill.
void shoulders(const string &dest){
    ofstream out(dest+"/shoulders.csv");
    if(!out)throw runtime_error("Missing shoulder survey destination");
    out<<setprecision(10)<<"hull,site,x_m,y_m,z_m,length_m,width_m,grid_m,columns,bracketed,min_bracket_m\n";
    const auto hull=loadMesh(SOUND,2);
    const auto &mesh=hull.parts.front();
    for(auto c:{dvec3(2800,200,800),dvec3(2700,90,680),dvec3(830,0,0),dvec3(0.)})
        for(int i:{-1,1})for(int j:{-1,1})for(int d:{2,1}){
            if(c.z==0.&&(i==1||j==1))continue;
            string site=c.x==2800?"outboard":c.x==2700?"inboard":c.x==830?"reserve":"central";
            double x0=i*c.x-160,y0=i*c.y,z0=j*c.z-90;
            int nx=320/d+1,nz=180/d+1;
            vector<double> low(nx*nz,1e6),high(nx*nz,-1e6);
            for(auto tri:mesh.t){
                dvec3 a=dvec3(mesh.p[tri.a])*1000.,b=dvec3(mesh.p[tri.b])*1000.;
                dvec3 e=dvec3(mesh.p[tri.c])*1000.;
                auto start=[d](double u){return std::max(0,int(ceil(u/d)));};
                auto stop =[d](double u,int n){return std::min(n-1,int(floor(u/d)));};
                int u=start(std::min({a.x,b.x,e.x})-x0),v=stop(std::max({a.x,b.x,e.x})-x0,nx);
                if(u>v)continue;
                int w=start(std::min({a.z,b.z,e.z})-z0),q=stop(std::max({a.z,b.z,e.z})-z0,nz);
                if(w>q)continue;
                b-=a;e-=a;
                auto n=cross(b,e);
                if(std::abs(n.y)<1e-12)continue;
                for(int ix=u;ix<=v;ix++)for(int iz=w;iz<=q;iz++){
                    double x=x0+d*ix-a.x,z=z0+d*iz-a.z;
                    double f=(e.x*z-e.z*x)/n.y,g=(b.z*x-b.x*z)/n.y;
                    if(f< -1e-9||g< -1e-9||f+g>1.+1e-9)continue;
                    double y=a.y+f*b.y+g*e.y;
                    int k=ix*nz+iz;
                    low[k]=std::min(low[k],y);
                    high[k]=std::max(high[k],y);
                }
            }
            int count=0;double gap=1e6;
            for(int k=0;k<nx*nz;++k){
                double margin=std::min(y0-low[k],high[k]-y0);
                if(margin<0)continue;
                count++;gap=std::min(gap,margin);
            }
            out<<"sound,"<<site<<','<<i*c.x<<','<<i*c.y<<','<<j*c.z
               <<",320,180,"<<d<<','<<nx*nz<<','<<count<<','<<gap<<'\n';
        }
}

double percentile(vector<double> data,double q){
    std::sort(data.begin(),data.end());
    return data.at(size_t(ceil(q*data.size()))-1);
}
// Shortest rotation between recorded attitudes, in the port frame.
dvec3 rate(dmat3 A,dmat3 B,double dt){
    dvec3 axis(0.);
    double cs=-1.;
    for(int k=0;k<3;k++){
        axis+=cross(A[k],B[k]);
        cs+=dot(A[k],B[k]);
    }
    double sn=length(axis);
    if(sn<1e-14)return dvec3(0.);
    return axis*(atan2(sn,cs)/(sn*dt));
}
// Fit angular rates from either side of each potential corner. Extrapolate
// from adjacent full and half windows, using the same pre-release mount as
// Stage::streams. This is sensitive to a jump without demanding equal jerk.
void corners(const string &dest,Stage &stage){
    ofstream out(dest+"/joins.csv");
    if(!out)throw runtime_error("Missing rotation survey destination");
    out<<setprecision(10)<<"hull,join,h_s,samples,median_rad_s,p99_rad_s,max_rad_s,serial\n";
    const array<string,11> names={"pretilt","release","coast","carry_end","settle_start",
                                 "ribbon_end","pass_start","pass_roll_end","pass_end","lead_begin","lead_end"};
    for(int side:{1,-1})for(float h:{.03125f,.015625f,.0078125f}){
        int count=side==1?6400:8192;
        array<vector<double>,11> deltas;
        array<int,11> worst{};
        array<double,11> high{};
        for(int n=0;n<count;n++){
            auto b=launchOf(side,n);
            auto parent=[&](float t){return side==1?stage.carrier(t):stage.court(t,b.parent);};
            auto body=[&](float age,dmat3 &pose){
                stage.t=b.utc+age;
                if(age<0){
                    float a=lin(-.12f,0.f,age);
                    float h=age*cube(a)*(10.f-15.f*a+6.f*a*a);
                    M R=parent(b.utc+h).r;
                    pose=parent(stage.t).r*transpose(R)*orient(R*b.tangent(h))*rx(R[1].z+.046f*h);
                    return true;
                }
                V p,a;float thrust,roll;
                stage.fitMotion(n,side,p,a,thrust,roll,b);
                pose=orient(a)*rx(roll);
                return thrust>=0;
            };
            Seed r((side==1?28:989)+n*251);
            r.u();r.u();
            float end=b.coast+(side==1?25.87f:16.43f);
            float pass=end-1.24f*r.vec().z;
            array<float,11> at={-.12f,0,b.coast,b.coast+.53f,end-.53f,end,pass,pass+.63f,pass+4.33f,.26f,1.96f};
            for(int j=0;j<(n==1837&&side==1?11:9);j++){
                dmat3 a,b0,c,d,e;
                float t=at[j];
                if(!body(t+2*h,e))continue;
                body(t-2*h,a);body(t-h,b0);body(t,c);body(t+h,d);
                dvec3 left=2.*rate(b0,c,h)-rate(a,c,2*h);
                dvec3 right=2.*rate(c,d,h)-rate(c,e,2*h);
                double gap=length(left-right);
                if(gap>high[j]){worst[j]=n;high[j]=gap;}
                deltas[j].push_back(gap);
            }
        }
        for(int j=0;j<(side==1?11:9);j++)
            out<<(side==1?"needle":"razor")<<','<<names[j]<<','<<h<<','<<deltas[j].size()<<','
               <<percentile(deltas[j],.50)<<','<<percentile(deltas[j],.99)<<','<<high[j]<<','<<worst[j]<<'\n';
    }
}
// Port frame, after release only. Test the tangent handoff independently
// of stencils spanning it. Angular estimates use the same orientation as
// Stage::smallcraft. These are finite sample rates, not continuous peaks.
void lanes(const string &dest){
    Trace tr(1);Sky sky;Textures tiles;Bending bend;
    auto cuts=edit();
    Stage stage(sky,tiles,tr,bend,1920,804,cuts.at(20),120,0);
    corners(dest,stage);
    ofstream out(dest+"/lanes.csv");
    if(!out)throw runtime_error("Missing flight survey destination");
    out<<setprecision(10)<<"hull,dt_s,count,stencils,initial_parent_m_s2,angular_carry_max_m_s,"
        "join_error_max_m_s,median_peak_m_s2,p95_peak_m_s2,p99_peak_m_s2,max_m_s2,serial,age_s,"
        "throttle_at_max,angle_at_max_deg,peak_against_axis_m_s2,impulse_over_30_fraction,"
        "impulse_over_90_fraction,sum_dv_m_s,pass_limit_m_s2,pass_serial,"
        "turn_rad_s,turn_serial,turn_age_s,torque_Nm_kg,torque_serial,torque_age_s,"
        "peak_transport_W_kg,spin_gain_J_kg_sum,spin_brake_J_kg_sum,"
        "peak_pitch_deg,pitch_serial,pitch_age_s\n";
    for(int side:{1,-1})for(float dt:{.125f,.0625f,.03125f}){
        double peak=0,maxBack=0,above30=0,above90=0,total=0;
        double carry=0,residual=0,age=0,peakThr=0,peakAngle=0;
        double turn=0,turnAge=0,torque=0,torqueAge=0,passLimit=0;
        int turnSerial=-1,torqueSerial=-1,passSerial=-1;
        double maxPower=0.,spinGain=0.,spinBrake=0.;
        double polar=0.,polarAge=0.;
        int polarSerial=-1;
        dvec3 dims=dvec3(bounds[side==1?NEEDLE:RAZOR])*1000.;
        dvec3 inertia=(dvec3(dot(dims,dims))-dims*dims)/12.;
        int serial=-1,count=side==1?6400:8192;
        long nsteps=0;
        vector<double> maxima;
        for(int n=0;n<count;n++){
            auto b=launchOf(side,n);
            auto parent=[&](float t){return side==1?stage.carrier(t):stage.court(t,b.parent);};
            // R(t) multiplies the displacement from the parent's origin.
            // At these joins the parent centre still has constant velocity.
            auto dr=parent(b.utc+b.coast+dt).r-parent(b.utc+b.coast-dt).r;
            V spin=dr*b.position(b.coast)*(.5f/dt);
            carry=std::max(carry,1000.*length(spin));
            V drift=side==1?V(.19,0,-.002):V(-.052,0,.041);
            Pose exit=parent(b.utc+b.coast);
            dvec3 joined=exit.r*b.tangent(b.coast)+drift+spin;
            // The next three seconds are cubic. Differentiate independently
            // from four actual positions without a short-baseline subtraction.
            dvec3 samples[4]={exit.at(b.position(b.coast))};
            for(int j=1;j<=3;++j){
                stage.t=b.utc+b.coast+j;
                V p,a;float thrust,roll;
                stage.fitMotion(n,side,p,a,thrust,roll,b);
                samples[j]=p;
            }
            dvec3 deriv=(-11.*samples[0]+18.*samples[1]-9.*samples[2]+2.*samples[3])/6.;
            residual=std::max(residual,1000.*length(deriv-joined));
            // At passed=4.33 s the cubic and random deflection have ended.
            // Evaluate the one-sided peak of .413*pass*t*smoothstep(t/4.33).
            Seed r((side==1?28:989)+n*251);
            r.u();double pass=.47f+1.9f*r.u();
            V offset=r.vec();
            float endpoint=b.utc+b.coast+(side==1?25.87f:16.43f)+4.33f-1.24f*offset.z;
            stage.t=endpoint;
            V p,a;float thrust,roll;
            stage.fitMotion(n,side,p,a,thrust,roll,b);
            double terminal=413.*pass*6./4.33;
            if(thrust>=0&&terminal>passLimit){passLimit=terminal;passSerial=n;}
            float end=b.coast+(side==1?25.87f:16.43f)+6.f;
            dvec3 p0(0.),p1(0.),axis(0.),previous(0.);
            dmat3 pose(1.);
            double high=0;float prior=0;
            for(int k=0;k*dt<=end;++k){
                stage.t=b.utc+k*dt;
                V p,a;float thrust,roll;
                stage.fitMotion(n,side,p,a,thrust,roll,b);
                if(thrust<0)break;
                dvec3 p2(p);
                dmat3 next=orient(a)*rx(roll);
                double pitch=atan2(std::abs(a.y),hypot(a.x,a.z));
                if(pitch>polar){polar=pitch;polarAge=k*dt;polarSerial=n;}
                dvec3 omega=k?rate(pose,next,dt):dvec3(0.);
                if(length(omega)>turn){
                    turn=length(omega);turnSerial=n;turnAge=(k-.5)*dt;
                }
                if(k>=2){
                    dvec3 body=transpose(pose)*(.5*(previous+omega));
                    dvec3 alpha=transpose(pose)*(omega-previous)/double(dt);
                    double demand=length(inertia*alpha+cross(body,inertia*body));
                    if(demand>torque){
                        torque=demand;torqueSerial=n;torqueAge=(k-1)*dt;
                    }
                    dvec3 acc=(p0-2.*p1+p2)*(1000./(dt*dt));
                    double norm=length(acc),parallel=dot(acc,axis);
                    dvec3 vel=(p2-p0)*(500./dt);
                    double spinWork=dot(inertia*body,alpha);
                    spinGain+=dt*std::max(0.,spinWork);
                    spinBrake+=dt*std::max(0.,-spinWork);
                    maxPower=std::max(maxPower,std::abs(dot(acc,vel))+std::abs(spinWork));
                    if(norm>peak){
                        peak=norm;serial=n;age=(k-1)*dt;
                        peakThr=prior;
                        peakAngle=degrees(atan2(length(cross(acc,axis)),parallel));
                    }
                    high=std::max(high,norm);
                    maxBack=std::max(maxBack,-parallel);
                    total+=norm*dt;
                    if(parallel<.8660254037844386*norm)above30+=norm*dt;
                    if(parallel<0)above90+=norm*dt;
                    ++nsteps;
                }
                p0=p1;p1=p2;axis=normalize(dvec3(a));prior=thrust;
                previous=omega;pose=next;
            }
            maxima.push_back(high);
        }
        out<<(side==1?"needle":"razor")<<','<<dt<<','<<count<<','<<nsteps<<','
           <<1000.*length(launchOf(side,0).a)<<','<<carry<<','<<residual<<','
           <<percentile(maxima,.5)<<','<<percentile(maxima,.95)<<','<<percentile(maxima,.99)
           <<','<<peak<<','<<serial<<','<<age<<','<<peakThr<<','<<peakAngle<<','<<maxBack<<','
           <<above30/total<<','<<above90/total<<','<<total<<','
           <<passLimit<<','<<passSerial<<','<<turn<<','<<turnSerial<<','<<turnAge<<','
           <<torque<<','<<torqueSerial<<','<<torqueAge<<','
           <<maxPower<<','<<spinGain<<','<<spinBrake<<','
           <<degrees(polar)<<','<<polarSerial<<','<<polarAge<<'\n';
        out.flush();
    }
}
}
int main(int argc,char **argv){
    if(argc<2||argc>3)throw runtime_error("usage: measure OUTPUT_DIR [geometry|actors]");
    string mode=argc==3?argv[2]:"both";
    if(mode=="geometry"||mode=="both"){
        mounts(argv[1]);
        shoulders(argv[1]);
    }
    if(mode=="actors"||mode=="both")lanes(argv[1]);
    if(mode!="actors"&&mode!="geometry"&&mode!="both")throw runtime_error("Unknown survey");
}
#endif
