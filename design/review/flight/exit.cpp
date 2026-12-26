// Per-vehicle work and the last one-sided acceleration of the film's guided exits.
// The companion qualification script applies the actual mass and aperture data.
#include "../../../src/production.inl"
#include "../../../src/effects.inl"
#include "../../../src/blocking.inl"
#include "../../../src/direction.inl"

struct Work {
    double previous=0, trough=0, rise=0, plus=0, minus=0;
    double variation=0, atTrough=0, throughRise=0, power=0;
    V prior=O, lastVelocity=O;
    int index=0;
    void sample(V p,float dt){
        if(index){
            V v=(p-prior)*(1000.f/dt);
            double k=.5*double(length2(v)); // J/kg in the port frame
            if(index==1)trough=k;
            else{
                plus+=std::max(0.,k-previous);
                minus+=std::max(0.,previous-k);
                power=std::max(power,abs(k-previous)/dt);
                variation+=length(v-lastVelocity);
                if(k<trough){trough=k;atTrough=variation;}
                if(k-trough>rise){rise=k-trough;throughRise=variation-atTrough;}
            }
            previous=k;
            lastVelocity=v;
        }
        prior=p;
        ++index;
    }
};

struct Limit {
    bool live=false;
    dvec3 acc=dvec3(0.);
    double alpha=0, error=0;
};

// The cubic and drift terms have settled by passed=4.33. The remaining
// displacement is 413 k t smoothstep(t/4.33) metres along unit vector n.
// The rate of the nose direction is then zero. The bank still rolls.
Limit terminal(Stage &stage,Release b,float run){
    int side=b.side,serial=b.n;
    Seed seed((side==1?28:989)+serial*251);
    float phi=seed.u(),k=.47f+1.9f*seed.u();
    V drift=seed.vec();
    float up=(b.branch&1)?1.f:-1.f,flank=(b.branch&2)?1.f:-1.f;
    float sign=side==1?1.f:-1.f;
    float lane=side==1?(float(11-b.slot/2)-5.5f)*.182f:(float(b.slot/2)-3.5f)*.2857f;
    dvec3 u=unit(V(1.48f*sign+.12f*lane,-up*.425f-.101f*lane,-.637f*sign-.38f*flank));
    dvec3 n=unit(V(-.47f*sign,up*(.43f+.621f*phi),flank*.85f));
    float end=b.utc+b.coast+run+4.33f-1.24f*drift.z;
    dvec3 p[5];
    dmat3 pose;
    constexpr double h=.25;
    for(int i=0;i<=4;i++){
        stage.t=end-i*h;
        V loc,aim;
        float throttle,roll;
        stage.fitMotion(serial,side,loc,aim,throttle,roll,b);
        if(throttle<0){
            if(i)throw runtime_error("Unexpected gap before final pass");
            return {};
        }
        if(i==0)pose=orient(aim)*rx(roll);
        p[i]=dvec3(loc)*1000.;
    }
    // The one-sided backward difference is exact for a quartic in real
    // arithmetic. Check the actual float poses well inside the last segment.
    dvec3 measured=(35.*p[0]-104.*p[1]+114.*p[2]-56.*p[3]+11.*p[4])/(12.*h*h);
    dvec3 x=u+double(k)*n;
    if(length(normalize(x)-pose[0])>1.e-5)throw runtime_error("Nose law changed");
    dvec3 a=(-413.*k*6./4.33)*n;
    double proj=hypot(x.x,x.z)/length(x);
    // |x''| for the normalized nose is at most 6 k / (L² |u+k n|).
    // Upright yaw and pitch add at most |x''|/proj, sinusoidal roll 1.44.
    // At this endpoint ω is axial and ω × Iω vanishes for the uniform box.
    double alpha=6.*k/(4.33*4.33*length(x)*proj)+1.44;
    return {true,transpose(pose)*a,alpha,length(measured-a)};
}

int main(){
    Trace trace(1);
    Sky sky;Textures tiles;Bending bending;
    auto cuts=edit();
    Stage stage(sky,tiles,trace,bending,1920,804,cuts.at(20),120,0);
    cout<<setprecision(12)<<"hull,serial,dt_s,rise_J_kg,gain_J_kg,brake_J_kg,at_limit,"
          "ax_m_s2,ay_m_s2,az_m_s2,alpha_bound_rad_s2,check_error_m_s2,"
          "rise_dv_m_s,peak_abs_W_kg,tail_gain_J_kg,tail_brake_J_kg,tail_rise_J_kg\n";
    for(int side:{1,-1}){
        float run=side==1?25.87f:16.43f;
        for(int j=0;j<(side==1?6400:8192);j++){
            Release b=launchOf(side,j);
            Limit z=terminal(stage,b,run);
            Work fine,coarse,lateFine,lateCoarse;
            for(int i=0;i*.0625f<=b.coast+run+6.f;i++){
                stage.t=b.utc+i*.0625f;
                V p,aim;
                float throttle,roll;
                stage.fitMotion(j,side,p,aim,throttle,roll,b);
                if(throttle<0)break;
                bool tail=i*.0625f>=b.coast+run;
                fine.sample(p,.0625f);
                if(tail)lateFine.sample(p,.0625f);
                if(i%2==0){
                    coarse.sample(p,.125f);
                    if(tail)lateCoarse.sample(p,.125f);
                }
            }
            auto print=[&](Work w,Work late,double dt){
                if(late.index<2)throw runtime_error("No ribbon crossing");
                cout<<key(side==1?NEEDLE:RAZOR)<<','<<j<<','<<dt<<','<<w.rise<<','
                    <<w.plus<<','<<w.minus<<','<<z.live<<','<<z.acc.x<<','<<z.acc.y
                    <<','<<z.acc.z<<','<<z.alpha<<','<<z.error<<','<<w.throughRise<<','
                    <<w.power<<','<<late.plus<<','<<late.minus<<','<<late.rise<<'\n';
            };
            print(fine,lateFine,.0625);print(coarse,lateCoarse,.125);
        }
    }
}
