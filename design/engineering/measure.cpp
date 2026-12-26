// Small, deterministic probe of the actual high-detail models and actor transforms.
// Build from the project root. See README.md. No film frames are rendered.
#include "../../src/production.inl"
#include "../../src/effects.inl"
#include "../../src/blocking.inl"
#ifndef TARE_GEOMETRY_ONLY
#include "../../src/direction.inl"
#endif
namespace {
string dest="design/engineering/";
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
    double area=0.,clear=0.,count=0.,hits=0.,err2=0.,backed=0.;
};
void radiators(Trace& tr,ofstream& out,ofstream& damage,int h,float t,int n,int replicate,bool fitted=false){
    Body b{h,{O,I}};
    b.clock=t;
    if(fitted){
        // The nominal survey covers only the parent. Repeat with shutters and
        // every attached or departing lighter in the camera's release sequence.
        // Stage starts a fresh trace scene. Fit the leaves only after that.
        Sky sky;Textures tiles;Bending bend;
        auto cuts=edit();
        Stage stage(sky,tiles,tr,bend,1920,804,cuts.at(20),t,0);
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
        Pose c=stage.carrier(t);
        for(int i=0;i<16;i++){
            Pose p=stage.lifter(t,i);
            tr.add(Body{POD,{transpose(c.r)*(p.p-c.p),transpose(c.r)*p.r}},2);
        }
        if(tr.bodies.size()!=64)throw runtime_error("Fitted survey lost a leaf or lighter.");
    }else tr.begin();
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
        int clear=0,backed=0;int take=p.bank=="aft_grille"?n*10:p.bank=="secondary"?n*4:p.bank=="slat_side"?n/2:n;
        for(int j=0;j<take;j++){
            float u=p.x*(g.u()-.5f),v=p.z*(g.u()-.5f);
            V origin=geo.at(p.center+p.basis*V(u,p.lift(u,v),v));
            // 2 cm just above an infinitesimally thin coating in a km scene.
            origin+=normal*.00002f;
            float r2=g.u(),az=TAU*g.u();
            V direction=normal*sqrtf(1.f-r2)+sqrtf(r2)*(e*cosf(az)+f*sinf(az));
            // Never assign cooling to blank space after a model revision.
            // A reverse ray must find material within 2 cm of the design face.
            if(tr.shadow(origin,-normal,.00004f,.000001f)){
                backed++;
                if(!tr.shadow(origin,direction,20.f,.000001f))clear++;
            }
        }
        double q=double(clear)/take;
        auto &r=summary[p.bank];
        r.area+=area;r.clear+=q*area;r.hits+=clear;r.count+=take;
        r.backed+=backed;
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
           <<long(r.hits)<<','<<r.area<<','<<r.clear<<','<<sqrt(r.err2)<<','<<long(r.backed)<<'\n';
    }
}
// Group consecutive triangles without reordering the production mesh.
// Querying disjoint boxes gives a lower bound on surface separation.
struct Boxes {
    struct Node{ V lo=V(1e4), hi=V(-1e4); int a=0,b=0; };
    vector<Node> tree;
    const Mesh &m;
    int build(int start,int stop){
        int n=tree.size();tree.emplace_back();
        Node k;
        if(stop-start>20){
            int mid=(start+stop)/2;
            k.a=build(start,mid);k.b=build(mid,stop);
            k.lo=glm::min(tree[k.a].lo,tree[k.b].lo);
            k.hi=glm::max(tree[k.a].hi,tree[k.b].hi);
        }else{
            k.a=-start;k.b=stop;
            for(int i=start;i<stop;i++){
                auto t=m.t[i];
                for(auto v:{t.a,t.b,t.c}){
                    k.lo=glm::min(k.lo,m.p[v]);k.hi=glm::max(k.hi,m.p[v]);
                }
            }
        }
        tree[n]=k;
        return n;
    }
    explicit Boxes(const Mesh &mesh):m(mesh){build(0,int(m.t.size()));}
    float near(int n,V lo,V hi,float best)const{
        auto &k=tree[n];
        auto squareGap=[&](V low,V high){return length2(glm::max(O,glm::max(low-hi,lo-high)));};
        if(squareGap(k.lo,k.hi)>=best)return best;
        if(k.a>0)return near(k.a,lo,hi,near(k.b,lo,hi,best));
        for(int i=-k.a;i<k.b;i++){
            auto t=m.t[i];V a=m.p[t.a],b=m.p[t.b],c=m.p[t.c];
            best=std::min(best,squareGap(glm::min(a,glm::min(b,c)),glm::max(a,glm::max(b,c))));
        }
        return best;
    }
};
// Closest surface point. Project into a triangle if possible, otherwise
// take the nearest of its three clamped edge projections.
V nearestSkin(const HullData &obj,V p){
    V best(1e5f);
    auto test=[&](V a){if(length2(p-a)<length2(p-best))best=a;};
    for(auto &m:obj.parts)if(m.drive==FIXED)for(auto t:m.t){
        V a=m.p[t.a],b=m.p[t.b],c=m.p[t.c];
        V low=glm::min(a,glm::min(b,c)),high=glm::max(a,glm::max(b,c));
        if(length2(glm::max(O,glm::max(low-p,p-high)))>=length2(best-p))continue;
        V N=cross(b-a,c-a);float d=dot(N,N);if(d<1e-24f)continue;
        V h=p+N*(dot(N,a-p)/d);
        bool inside=true;
        for(V v:{a,b,c}){
            V u=v==a?b:v==b?c:a;
            V edge=u-v;
            if(dot(N,cross(edge,h-v))<0)inside=false;
            test(v+edge*std::clamp(dot(p-v,edge)/length2(edge),0.f,1.f));
        }
        if(inside)test(h);
    }
    return best;
}
void clearances(Trace &tr,ofstream &out){
    auto emit=[&](string name,double x,string unit){
        out<<name<<','<<x<<','<<unit<<'\n';
    };
    Sky sky;Textures tiles;Bending bend;auto cuts=edit();
    Stage st(sky,tiles,tr,bend,1920,804,cuts.at(20),323.1f,0);
    st.station(1.f);
    double lampGap=1e6,lampRadius=0.,lampDepth=0.;
    if(st.lit.sources.size()<8)throw runtime_error("Missing station lamps.");
    for(int h:{SOUND,ARK,GATE}){
        // Only Sounding's triangles are needed for a later ray survey.
        // Avoid building acceleration trees for meshes only inspected once.
        HullData plain;
        if(h==SOUND)tr.prepare(h,2);else plain=loadMesh(h,2);
        auto &obj=h==SOUND?tr.data.at(h*3+2):plain;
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
                // Find the first tower face from negative X at each of the
                // eight field lights. Spinning rings clear the lamp radius.
                if(h==GATE&&m.drive==FIXED)for(int j=0;j<8;j++){
                    V p=st.lit.sources.at(j).p-st.anchor;
                    lampRadius=std::max(lampRadius,double(length(V2(p.y,p.z))));
                    lampDepth=std::max(lampDepth,-double(p.x));
                    double front=1e6;
                    for(auto t:m.t){
                        V a=m.p[t.a],b=m.p[t.b],c=m.p[t.c];
                        V low=glm::min(a,glm::min(b,c)),high=glm::max(a,glm::max(b,c));
                        if(p.y<low.y||p.y>high.y||p.z<low.z||p.z>high.z)continue;
                        V u=b-a,v=c-a,r=p-a;
                        double det=double(u.y)*v.z-double(u.z)*v.y;
                        if(std::abs(det)<1e-14)continue;
                        double s=(double(r.y)*v.z-double(r.z)*v.y)/det;
                        double w=(double(u.y)*r.z-double(u.z)*r.y)/det;
                        if(s>=0&&w>=0&&s+w<=1)front=std::min(front,a.x+s*u.x+w*v.x);
                    }
                    if(front>1e4)throw runtime_error("Changed tower location.");
                    lampGap=std::min(lampGap,front-p.x);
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
    double inner=1e6,xmax=0.,xmin=1e6,park=1e6;
    double wedge=1e6,pitch=1e6,previous=-1e6;
    int tally=0;
    for(int h=SLAT0;h<=SLAT5;h++){
        auto panel=loadMesh(h,2);
        double rear=-1e6,front=1e6;
        // Only the closed position is critical. Every point moves radially
        // outward in its own sector and stays in one axial layer.
        double start=(h-SLAT0+.5)*1.944;
        for(auto &m:panel.parts)for(V v:m.p){
            double sep=(start+v.y)*sin(PI/24.)-std::abs(v.z)*cos(PI/24.);
            wedge=std::min(wedge,sep);
        }
        for(auto &b:st.cast)if(b.h==h){
            ++tally;
            V c=transpose(b.pose.r)*(b.pose.p-st.anchor);
            park=std::min(park,double(c.y));
            for(auto &m:panel.parts){
                if(m.drive!=FIXED)throw runtime_error("Station leaf articulation changed.");
                for(Tri tri:m.t){
                    V a=m.p[tri.a]+c,d=m.p[tri.b]+c,e=m.p[tri.c]+c;
                    V low=glm::min(a,glm::min(d,e)),high=glm::max(a,glm::max(d,e));
                    V delta=glm::max(O,glm::max(low,-high));
                    inner=std::min(inner,double(length(V2(delta.y,delta.z))));
                    xmax=std::max(xmax,double(std::max(std::abs(low.x),std::abs(high.x))));
                    xmin=std::min(xmin,-double(high.x));
                    front=std::min(front,double(low.x));
                    rear=std::max(rear,double(high.x));
                }
            }
        }
        pitch=std::min(pitch,front-previous);previous=rear;
    }
    if(tally!=144||park<12.7299)throw runtime_error("Check all 144 leaves at parking time.");
    emit("slat_count",tally,"units");
    emit("slat_checked",st.t,"s");
    emit("slat_inner",inner,"km");
    emit("slat_front",xmax,"km");
    emit("slat_rear",xmin,"km");
    emit("slat_layer_gap",pitch*1e3,"m");
    emit("slat_sector_margin",wedge*1e3,"m");
    emit("lamp_depth",lampDepth,"km");
    emit("lamp_radius",lampRadius,"km");
    emit("lamp_front_gap",lampGap*1e3,"m");
    emit("slat_leading_ark_x",st.train(st.t,0).x,"km");
    // Fitted Weir coordinates used by the strike and primary vent in
    // shot 26 of src/direction.inl. The return follows a longer route.
    auto weir=loadMesh(TENDER,2);
    V strike(-.473f,.17106f,.36306f),vent(-.256f,.079f,.493898f);
    V a=nearestSkin(weir,strike),b=nearestSkin(weir,vent);
    emit("strike_surface",length(a-strike)*1e3,"m");
    emit("vent_surface",length(b-vent)*1e3,"m");
    emit("weir_chord",length(strike-vent)*1e3,"m");
    emit("weir_skin_chord",length(a-b)*1e3,"m");
    auto &sound=tr.data.at(SOUND*3+2);
    if(sound.parts.front().drive!=FIXED)throw runtime_error("Changed parent topology.");
    Boxes fixed(sound.parts.front());
    vector<pair<V,V>> extras;
    for(size_t i=1;i<sound.parts.size();i++){
        auto &part=sound.parts[i];
        if(part.drive!=YAW)throw runtime_error("Unexpected carrier articulation.");
        // Full turning circle of each point, even outside the shot's arc.
        V low(1e4f),high(-1e4f),axis=unit(part.axle);
        for(V p:part.p){
            V center=part.pivot+axis*dot(p-part.pivot,axis);
            V reach=length(p-center)*sqrt(glm::max(O,ONE-axis*axis));
            low=glm::min(low,center-reach);high=glm::max(high,center+reach);
        }
        extras.push_back({low,high});
    }
    // Include all intermediate lip positions even though they are shut here.
    for(int j=0;j<24;j++){
        V p=launchOf(1,j).p-Z*(j%2?.067f:-.067f);
        V h=bounds[LIP]*.5f+.066f*Y;
        extras.push_back({p-h,p+h});
    }
    auto pod=loadMesh(POD,2);
    for(int i=0;i<2;i++){
        V point(.00824f,-.00355f,.03192f*(2*i-1));
        emit("pod_flash_"+to_string(i),length(nearestSkin(pod,point)-point)*1000.,"m");
    }
    float rad=0.;
    for(auto &m:pod.parts)for(V p:m.p){
        if(glm::any(glm::greaterThan(glm::abs(p),bounds[POD]*.5f+V(.000005f))))
            throw runtime_error("Lighter outside registered box.");
        rad=std::max(rad,length(p));
    }
    V half=.5f*bounds[POD];
    float pair=1e3f,attached=1e3f,launch=1e3f,after=1e3f;
    for(int j=0;j<16;j++){
        float cue=podCue(j);
        V sample=st.lifter(cue+6.f,j).p;
        for(int axis=0;axis<3;axis++)emit("pod_"+to_string(j)+"_"+string(1,"xyz"[axis]),sample[axis],"km");
        // Faster samples near the shoe. Afterwards retain an interval
        // allowance for up to half a step of relative corner motion.
        for(int k=0;k<2;k++){
            float first=k?cue+2.f:cue,last=k?301.f:cue+2.f,dt=k?1.f/64:1.f/512;
            for(int ix=0;ix<=ceilf((last-first)/dt);ix++){
                float t=std::min(last,first+ix*dt);
                Pose hull=st.carrier(t),p=st.lifter(t,j);
                V center=transpose(hull.r)*(p.p-hull.p);
                M R=transpose(hull.r)*p.r;
                V extent=glm::abs(R[0])*half.x+glm::abs(R[1])*half.y+glm::abs(R[2])*half.z;
                V lo=center-extent,hi=center+extent;
                float limit=fixed.near(0,lo,hi,.25f);
                for(auto &[a,b]:extras)limit=std::min(limit,length2(glm::max(O,glm::max(a-hi,lo-b))));
                if(!k&&!ix)attached=std::min(attached,sqrtf(limit));
                // v0 cancels before t=279. During the later turn, |v|<=0.9
                // for the hull, 0.74 for the pod. Rates 0.08 and 0.54 rad/s.
                float speed=(t+dt<279?.55f:1.64f)+.08f*(length(center)+.04f)+.62f*rad;
                float lower=sqrtf(limit)-.5f*dt*speed-.00005f;
                auto &low=k?after:launch;
                low=std::min(low,lower);
            }
        }
    }
    for(float t=267.f;t<=352.f;t+=1.f/64){
        V center[16];
        for(int j=0;j<16;j++){
            center[j]=st.lifter(t,j).p;
            for(int i=0;i<j;i++)
                pair=std::min(pair,length(center[j]-center[i])-2*rad-.74f/64-.00005f);
        }
    }
    emit("pod_radius",rad*1e3,"m");
    emit("pod_stationary_gap",attached*1e3,"m");
    emit("pod_launch_gap",launch*1e3,"m");
    emit("pod_departure_gap",after*1e3,"m");
    emit("pod_pair_gap",pair*1e3,"m");
#ifndef TARE_GEOMETRY_ONLY
    // Receipt. One exposure centre per frame, with the actual moving eye,
    // all units, and the debris the film places around the witness.
    auto shot=cuts.at(46);
    int frames=roundf(24*(shot.end-shot.start));
    float witness=1e4f,eye=1e4f,extent=1e4f,flashes=1e4f;
    for(int k=0;k<frames;k++){
        float t=shot.start+(k+.5f)/24;
        Stage scene(sky,tiles,tr,bend,1920,804,shot,t,0);
        scene.action();
        Pose p=scene.lifter(t,15);
        auto inset=[&](V x){
            V d=x-scene.cam.p;
            float scale=960.f/(scene.cam.tanHalf*dot(d,scene.cam.f));
            return std::min(960.f-scale*std::abs(dot(d,scene.cam.r)),
                            402.f-scale*std::abs(dot(d,scene.cam.u)));
        };
        for(int h=0;h<8;h++)
            extent=std::min(extent,inset(p.at(half*V(h&1?1:-1,h&2?1:-1,h&4?1:-1))));
        for(float side:{1.f,-1.f})
            flashes=std::min(flashes,inset(p.at(V(.00824f,-.00355f,side*.03192f))));
        int count=0;
        for(auto &b:scene.cast){
            auto distance=[&](V q){
                V v=transpose(b.pose.r)*(q-b.pose.p);
                return length(glm::max(O,glm::abs(v)-bounds[b.h]*(.5f*b.size)));
            };
            eye=std::min(eye,distance(scene.cam.p));
            if(b.h==POD&&b.number==15){count++;continue;}
            witness=std::min(witness,distance(p.p)-rad);
        }
        if(count!=1)throw runtime_error("Missing or duplicated witness.");
    }
    emit("receipt_frames",frames,"frames");
    emit("receipt_witness_gap",witness*1e3,"m");
    emit("receipt_camera_gap",eye*1e3,"m");
    emit("receipt_box_inset",extent,"px_1920");
    emit("receipt_flash_inset",flashes,"px_1920");
#endif
}
#ifndef TARE_GEOMETRY_ONLY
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
       "sum_gain_J_kg,sum_brake_J_kg,sum_dv_m_s,peak_half_second_gain_J_kg_s,"
       "single_parent_gain_J_kg_s,single_parent_abs_J_kg_s,single_parent_abs_dv_m_s2\n";
    struct Survey{
        double top=0.,gain=0.,brake=0.,impulse=0.,maxgain=0.;
        vector<double> bins=vector<double>(720),plus=vector<double>(4*4096),both=plus,dv=plus;
    };
    for(int side:{1,-1}){
        int count=side==1?6400:8192;
        array<Survey,2> rows;
        for(int n=0;n<count;n++){
            auto b=launchOf(side,n);
            V prev[2]={O,O},velocity[2]={O,O};
            double subtotal[2]={0.,0.};
            // The survivor is coasting six seconds beyond the ribbon.
            // Evaluate each sample once and decimate for the coarse replay.
            float end=b.coast+(side==1?25.87f:16.43f)+6.f;
            for(int k=0;k*.0625f<=end;k++){
                stage.t=b.utc+k*.0625f;
                V pos,aim;float thrust,roll;
                stage.fitMotion(n,side,pos,aim,thrust,roll,b);
                if(thrust<0)break;
                for(int m=0;m<(k%2?1:2);m++){
                    auto &r=rows[m];
                    float dt=.0625f*(m+1);
                    V vel=(pos-prev[m])*(1000.f/dt);
                    if(k>0)r.top=std::max(r.top,double(length(vel)));
                    if(k>m+1){
                        double work=.5*(double(length2(vel))-double(length2(velocity[m])));
                        double positive=std::max(0.,work);
                        double impulse=length(vel-velocity[m]);
                        r.bins.at(int(2*(stage.t-dt)))+=2.*positive;
                        int index=b.parent*4096+int((stage.t-dt)/dt);
                        r.plus.at(index)+=positive/dt;
                        r.both.at(index)+=std::abs(work)/dt;
                        r.dv.at(index)+=impulse/dt;
                        subtotal[m]+=positive;r.gain+=positive;r.brake+=positive-work;
                        r.impulse+=impulse;
                    }
                    prev[m]=pos;velocity[m]=vel;
                }
            }
            for(int m:{0,1})rows[m].maxgain=std::max(rows[m].maxgain,subtotal[m]);
        }
        auto first=launchOf(side,0),last=launchOf(side,count-1);
        auto peak=[](const vector<double>& x){return *max_element(x.begin(),x.end());};
        for(int m:{1,0}){
            auto &r=rows[m];
            d<<(side==1?"needle":"razor")<<','<<.0625f*(m+1)<<','<<count<<','<<first.utc<<','<<last.utc<<','
             <<1000.*length(first.v)<<','<<r.top<<','<<r.maxgain<<','<<r.gain<<','<<r.brake<<','<<r.impulse
             <<','<<peak(r.bins)<<','<<peak(r.plus)<<','<<peak(r.both)<<','<<peak(r.dv)<<'\n';
        }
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
#endif
}
int main(int argc,char**argv){
    int n=argc>1?stoi(argv[1]):2048;
    Trace tr(1);
    if(argc>2)dest=string(argv[2])+"/";
    string mode=argc>3?argv[3]:"all";
#ifdef TARE_GEOMETRY_ONLY
    if(mode!="geometry"&&mode!="clearance")throw runtime_error("Built for geometry only.");
#endif
    if(n<4||(mode!="all"&&mode!="geometry"&&mode!="motion"&&mode!="clearance"&&mode!="flight"))
        throw runtime_error("Usage: measure [samples] [existing directory] [all|geometry|motion|clearance|flight]");
    if(mode=="all"||mode=="geometry"||mode=="clearance"){
        ofstream b(dest+"clearance.csv");
        if(!b)throw runtime_error("No clearance output directory.");
        b<<setprecision(10)<<"measurement,value,unit\n";
        clearances(tr,b);
    }
    if(mode=="all"||mode=="geometry"){
        ofstream a(dest+"areas.csv"),e(dest+"spars.csv"),f(dest+"fitted.csv");
        if(!a||!e||!f)throw runtime_error("No radiator output directory.");
        for(auto file:{&a,&f}) *file<<setprecision(10)
            <<"hull,clock_s,replicate,surface,rays,escaped,gross_km2,effective_km2,mc_se_km2,backed\n";
        e<<setprecision(10)<<"clock_s,replicate,spar,rays,gross_km2,effective_km2,mc_se_km2\n";
        for(int rep=0;rep<2;rep++)for(float t:{0.f,109.3f,183.7f,287.f}){
            radiators(tr,a,e,SOUND,t,n,rep);
            radiators(tr,a,e,TENDER,t,n*4,rep);
        }
        for(int rep=0;rep<2;rep++)for(float t:{0.f,109.3f,126.f,183.7f,267.3f,272.f,287.f})
            radiators(tr,f,e,SOUND,t,n,rep,true);
    }
#ifndef TARE_GEOMETRY_ONLY
    if(mode=="all"||mode=="motion"||mode=="flight")tracks(tr);
    if(mode=="all"||mode=="motion"){
        ofstream d(dest+"contacts.csv");
        if(!d)throw runtime_error("No motion output directory.");
        d<<setprecision(9)<<"shot,second,donor_box_gap_km,carrier_box_gap_km,nearest_other,other_box_gap_km,other_min_angle_deg,near_donor,other_gap_to_donor_center_km\n";
        coupling(tr,d);
    }
#endif
    return 0;
}
