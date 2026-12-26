// No picture output. Exercise the production mesh cuts, movement and both cameras.
#include "../../../src/production.inl"
#include "../../../src/effects.inl"
#include "../../../src/blocking.inl"
#include "../../../src/direction.inl"

namespace {
void require(bool ok,const char *reason){
    if(!ok)throw runtime_error(reason);
}
constexpr double m=1000.; // metres per kilometre
const auto size0=bounds[PICKET];
const breach::Sheet line(size0,2);
const M orientation=flight(-3.4f,14.71f,-6.f);
const auto cuts=edit();
struct Assembly {
    rupture::State state;
    vector<V> printMesh;
    double radius=0,zmax=0,escape=0,rate=0;
    V lo=V(1.e8f),hi=V(-1.e8f);
    explicit Assembly(int section):state(rupture::shoal(section,size0.x,1)){}
    void include(V p){
        radius=std::max(radius,hypot(double(p.x)-state.pivot,double(p.y)));
        zmax=std::max(zmax,fabs(double(p.z)));
        lo=glm::min(lo,p);hi=glm::max(hi,p);
    }
    void checkFace(V p,bool front){
        // Positive signed error means this triangle straddles the other side.
        escape=std::max(escape,(front?-1.:1.)*(double(p.x)-line.at(p)));
    }
    void checkEdge(V a,V b,bool front){
        checkFace(a,front);
        double u=dot(a,line.axis)/breach::stripPitch,v=dot(b,line.axis)/breach::stripPitch;
        if(u>v){std::swap(u,v);std::swap(a,b);}
        for(int j=int(floor(u))+1;j<v;j++)
            checkFace(a+(b-a)*float((j-u)/(v-u)),front);
    }
    double clearance(){
        // A rotation about Z preserves the XY distance from the pivot.
        // Bound the shear slope over every strip the assembly could reach.
        double n=(radius*fabs(line.axis.y)+zmax*fabs(line.axis.z))/breach::stripPitch;
        double slope=0;
        for(int j=-int(ceil(n))-1;j<=int(ceil(n));j++){
            double dy=(double(line.knot(j+1))-line.knot(j))*line.axis.y/breach::stripPitch;
            slope=std::max(slope,fabs(dy));
        }
        rate=fabs(state.velocity)-fabs(state.omega)*radius*hypot(1.,slope);
        return slope;
    }
};
array<Assembly,2> sides={Assembly(1),Assembly(3)};
void checkMesh(){
    for(int level=0;level<=2;level++){
        const auto original=loadMesh(PICKET,level);
        for(int section=1;section<=5;section++){
            HullData h=original;
            partialHull(h,section,size0);
            const auto &part=h.parts.at(0);
            auto &group=sides[section>2];
            for(V p:part.p)group.include(p);
            if(level==2)group.printMesh.insert(group.printMesh.end(),part.p.begin(),part.p.end());
            for(Tri tri:part.t){
                V ring[]={part.p[tri.a],part.p[tri.b],part.p[tri.c]};
                for(int i=0;i<3;i++)group.checkEdge(ring[i],ring[(i+1)%3],section>2);
            }
        }
    }
    for(auto &side:sides){
        double slope=side.clearance();
        cerr<<"radius_m "<<m*side.radius<<" |df/dy| "<<slope
            <<" axial_lower_bound_m_per_s "<<m*side.rate<<" initial_excursion_mm "<<1.e6*side.escape<<'\n';
        require(side.escape<.000002,"A face protrudes through the closed joint by more than 2 mm");
        require(side.rate>0,"No continuous separation certificate for this slope, spin and shape");
    }
}
double massKg(){
    ifstream manifest("design/ships.psv");
    for(string row;getline(manifest,row);){
        auto cols=split(row);
        if(cols.empty()||cols[0]!="picket")continue;
        require(abs(stod(cols.at(4))-m*size0.x)<.001,"Manifest length differs from film hull");
        return 1000.*stod(cols.at(7));
    }
    throw runtime_error("Missing Shoal manifest");
}
void checkBalance(){
    const double M0=massKg();
    double balance=0,angular=0,kinetic=0,spin=0;
    for(int i=0;i<2;i++){
        auto &x=sides[i].state;
        double w=.5+(i?-1:1)*double(breach::station[2]);
        double mass=w*M0,length=w*m*size0.x,depth=m*rupture::depth;
        double Izz=mass*(length*length+depth*depth)/12.;
        double v=m*x.velocity,P=mass*v,H=Izz*x.omega;
        require(abs(x.mass-w)<1.e-6,"Mass proxy disconnected from joint");
        require(abs(m*x.pivot-(i?1:-1)*(.5*m*size0.x-.5*length))<.001,"Wrong pivot");
        require(abs(H+m*rupture::offset*P)<1.e-6*abs(H),"Torque arm mismatch");
        balance+=P;angular+=H;
        kinetic+=.5*mass*v*v;spin+=.5*Izz*x.omega*x.omega;
        cerr<<"kg "<<mass<<" pivot_m "<<m*x.pivot<<" v_m_s "<<v<<" omega_rad_s "<<x.omega
            <<" impulse_GNs "<<P/1.e9<<" spin_GNms "<<H/1.e9<<'\n';
    }
    require(abs(balance)<1.e-6*M0*m*rupture::opening,"Unbalanced pair momentum");
    require(abs(angular)<1.e-6*M0*m*rupture::opening*m*rupture::offset,"Unbalanced pair angular momentum");
    cerr<<"relative_translation_GJ "<<kinetic/1.e9<<" rotation_GJ "<<spin/1.e9
        <<" momentum_residual_Ns "<<balance<<" angular_residual_Nms "<<angular<<'\n';
}
double integral(double t){
    double duration=rupture::duration;
    double u=std::clamp(t/duration,0.,1.);
    return t>=duration?t-duration*.5:duration*(u*u*u-.5*u*u*u*u);
}
double support(const M &r,V axis,V half){
    return dot(glm::abs(transpose(r)*axis),half);
}
// A positive value separates two boxes along the line joining their centres.
double gap(const Assembly &a,const Body &broken,const Body &other){
    V offset=other.pose.p-broken.at(.5f*(a.lo+a.hi));
    V axis=unit(offset);
    return length(offset)-support(broken.pose.r,axis,.5f*(a.hi-a.lo))
        -support(other.pose.r,axis,.5f*other.size*bounds[other.h]);
}
// Project all full-detail vertices on nine candidate axes. A positive gap
// on any one axis certifies a visible separation of the projected meshes.
// A nonpositive result alone does not prove overlap. Materials and bloom
// are irrelevant here. The stage can still put another object in the gap.
float supportGap(const Camera &camera,const Body &aft,const Body &fore){
    constexpr int N=9;
    float hi[N],lo[N],dx[N],dy[N];
    for(int n=0;n<N;n++){
        hi[n]=-1.e8f;lo[n]=1.e8f;
        float angle=(-48.f+n*12.f)*DEG;
        dx[n]=cosf(angle);dy[n]=sinf(angle);
    }
    for(int side=0;side<2;side++){
        const auto &body=side?fore:aft;
        for(V p:sides[side].printMesh){
            V q=camera.proj(body.at(p));
            if(q.z<=0)throw runtime_error("Projection crossed the eye");
            for(int n=0;n<N;n++){
                float x=q.x*dx[n]+q.y*dy[n];
                if(side)lo[n]=std::min(lo[n],x);
                else hi[n]=std::max(hi[n],x);
            }
        }
    }
    float answer=-1.e9f;
    for(int n=0;n<N;n++)answer=std::max(answer,lo[n]-hi[n]);
    return answer;
}


void checkCameras(){
    Sky sky;Textures textures;Trace tracer(1);Bending bending;
    array<Pose,5> join;
    double drift=0.,clear=1.e9,maxerror=0.,least=1.e9;
    int frames=0,post=0,comparisons=0;
    float minWide=1.e8f;
    cout<<"shot,frame,t_s,age_s,axial_travel_m,opening_bound_m,centre_separation_px,nearest_other_picket_bound_m,silhouette_gap_px\n";
    for(int id:{11,12}){
        auto cut=cuts.at(id-1);
        int count=int(lround(24*(cut.end-cut.start)));
        for(int f=0;f<=count;f++){
            // The extra instant samples both sides of the cut at exactly 93 s.
            bool seam=f==count;
            float t=seam?cuts.at(11).start:cut.start+float((f+.5)/24.);
            Stage s(sky,textures,tracer,bending,1920,804,cut,t,2);
            s.action();
            V p=s.cutmark(t);
            float age=t-shoal::release;
            array<const Body *,5> parts{};
            int live=0,broke=0;
            for(auto &b:s.cast)if(b.h==PICKET){
                if(b.split){
                    auto &slot=parts.at(b.split-1);
                    require(!slot,"Duplicate broken section");
                    slot=&b;broke++;
                }else if(length(b.pose.p-p)<.001f)live++;
            }
            if(!seam)frames++;
            if(age<0){
                require(live==1&&!broke,"Ship missing before rupture");
                continue;
            }
            require(broke==5&&!live,"Unexpected part count after rupture");
            if(!seam)post++;
            double tau=integral(age);
            require(abs(rupture::elapsed(age)-tau)<.000002,"Release integral mismatch");
            V centre=O;
            double nearest=1.e9;
            V middle=V(line.at(O),0,0);
            V joint[2];
            for(int k=0;k<5;k++){
                auto &piece=*parts[k];auto &a=sides[k>=2];
                float pivot=a.state.pivot;
                V here=piece.at(X*pivot)-p;
                V expected=orientation[0]*float(pivot+tau*a.state.velocity);
                maxerror=std::max(maxerror,double(length(here-expected)));
                require(length(here-expected)<.000002f,"Incorrect centre path");
                auto r=orientation*rz(float(tau*a.state.omega));
                for(int j=0;j<3;j++)
                    require(length(piece.pose.r[j]-r[j])<.000002f,"Incorrect attitude");
                if(seam){
                    if(id==11)join[k]=piece.pose;
                    else require(join[k].r==piece.pose.r&&join[k].p==piece.pose.p,"Camera cut changes transform");
                }
                if(k!=0&&k!=2){
                    const Body &leader=*parts[k<2?0:2];
                    require(piece.pose.r==leader.pose.r&&piece.pose.p==leader.pose.p,"Joint drift within assembly");
                    continue;
                }
                centre+=a.state.mass*here;
                joint[k/2]=s.cam.proj(piece.at(middle));
                for(auto &b:s.cast)if(b.h==PICKET&&!b.split){
                    nearest=std::min(nearest,gap(a,piece,b));
                    comparisons++;
                }
            }
            if(seam)continue;
            drift=std::max(drift,double(length(centre)));
            clear=std::min(clear,nearest);
            double bound=tau*(sides[0].rate+sides[1].rate)-sides[0].escape-sides[1].escape;
            least=std::min(least,bound);
            bool example=(id==11&&(f==60||f==61||f==66||f==77||f==105||f==143))||
                         (id==12&&(f==0||f==24||f==48||f==96||f==167));
            if(!(example||id==12))continue;
            float image=supportGap(s.cam,*parts[0],*parts[2]);
            if(id==12)minWide=std::min(minWide,image);
            if(example)
                cout<<id<<','<<f<<','<<t<<','<<age<<','<<m*tau*rupture::opening<<','<<m*bound<<','
                    <<length(V2(joint[0]-joint[1]))<<','<<m*nearest<<','<<image<<'\n';
        }
    }
    cerr<<"frames "<<frames<<" after_release "<<post<<" other_picket_checks "<<comparisons
        <<" centre_drift_mm "<<1.e6*drift<<" max_pose_error_mm "<<1.e6*maxerror
        <<" min_signed_bound_m "<<m*least<<" min_escort_bound_m "<<m*clear<<'\n';
    cerr<<"min_wide_gap_px "<<minWide<<'\n';
    require(post>0&&comparisons>0&&drift<.000002&&clear>0,"Continuity or neighbouring picket check failed");
    require(minWide>0,"The two broken hulls lack a clear gap on the wide camera");
}
}
int main(){
    cerr<<setprecision(10);cout<<fixed<<setprecision(5);
    checkBalance();
    checkMesh();
    checkCameras();
}

