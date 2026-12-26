// Offline blocking data. Launch from the TARE repository root.
// This calls the director on the actual frame centre. Never call Stage::finish,
// trace a ray or synthesize the rendered frames here. The optional Edda
// profile reads the original cloud map and the director's ring opacity.
#include "../src/production.inl"
#include "../src/radiometry.inl"
#include "../src/nozzles.inl"
#include "../src/effects.inl"
#include "../src/blocking.inl"
#include "../src/direction.inl"

namespace play {
enum Auxiliary { INTAKE=100, SKIN=101, PIN=102, FLANK=103, GANNET=104, VANE=105, SURFACE=106 };
struct Actor {
    int h,no,split,occ;
    V p;
    glm::quat q;
    V size;
    float level, clock, thrust, heat, activation;
};
static_assert(sizeof(Actor)==76);
struct Part {uint32_t start,drive; V axle,pivot; float speed;};
struct LocalLight {V p,col;float radius;};
static_assert(sizeof(Part)==36&&sizeof(LocalLight)==28);
template<class T> void put(ostream& f,const T& x) {
    f.write(reinterpret_cast<const char*>(&x),sizeof x);
}
template<class T> void many(ostream& f,const vector<T>& rows) {
    put(f,uint32_t(rows.size()));
    if(rows.size()) f.write(reinterpret_cast<const char*>(rows.data()),sizeof(T)*rows.size());
}
glm::quat qt(M axes){return normalize(quat_cast(axes));}
void meshes(){
    ofstream g("blocking/.work/shapes.bin",ios::binary);
    ofstream photometry("blocking/.work/photometry.bin",ios::binary);
    for(const auto& patch:yard){
        put(photometry,patch.dir);put(photometry,patch.flux);put(photometry,patch.variance);
    }
    for(int i=0;i<NMAT;i++){
        const auto& f=finishes[i];
        Coating c(i,srgb(f.color),f.rough,f.metal);
        put(photometry,c.diffuse);put(photometry,c.f0);put(photometry,c.r);put(photometry,f.glow);
    }
    for(int kelvin=715;kelvin<=1570;kelvin+=5)put(photometry,incandescence(float(kelvin)));
    put(g,uint32_t(0x54415232));
    put(g,uint32_t(NHULL));
    for(int h=0;h<NHULL;h++){
        put(g,bounds[h]);
        bool sections=h==SOUND||h==TENDER||h==PICKET||h==WRIT||h==THORN;
        put(g,uint32_t(sections?6:1));
        for(int sl=0;sl<(sections?6:1);sl++){
            // Moving projectors, rotor assemblies and gate rings start at
            // LOD 1. Broken pieces use the production fracture variant.
            int detail=!sl&&(h<=CRADLE||h==EYE||h==PACK)?1:0;
            HullData model=loadMesh(h,detail);
            if(!sl&&h<GATE){
                drive::Mounts mounts;mounts.measure(model);
                put(photometry,uint32_t(mounts.bells.size()));
                for(const auto& b:mounts.bells){
                    put(photometry,b.lip);put(photometry,b.radius);put(photometry,uint32_t(b.cold));
                }
            }
            if(sl)partialHull(model,sl,bounds[h]);
            vector<V> points;
            vector<Tri> faces;
            vector<uint8_t> paint,tint;
            vector<Part> parts;
            for(auto& p:model.parts) {
                uint32_t base=uint32_t(points.size());
                parts.push_back({base,uint32_t(p.drive),p.axle,p.pivot,p.speed});
                points.insert(points.end(),p.p.begin(),p.p.end());
                for(size_t t=0;t<p.t.size();t++){
                    Tri tri=p.t[t];
                    tri.a+=base;tri.b+=base;tri.c+=base;
                    faces.push_back(tri);paint.push_back(p.col[t].m);
                    tint.push_back(uint8_t(p.col[t].tint>>8));
                }
            }
            assert(faces.size()==paint.size());
            put(g,uint32_t(detail));many(g,parts);
            many(g,points);many(g,faces);many(g,paint);many(g,tint);
        }
    }
    // On Linux the Sky buffers are read-only memory maps. Only the original
    // procedurally generated giant and ring data enter the offline pack.
    bool planet=filesystem::exists("workshop/maps/giant.f")&&
        filesystem::exists("workshop/maps/sky.f")&&filesystem::exists("workshop/maps/moon.f");
    put(photometry,uint32_t(planet));
    if(planet){
        Sky sky;sky.load();
        for(int j=0;j<256;j++)for(int i=0;i<512;i++){
            V sample=O;
            for(int y=2;y<16;y+=4)for(int x=2;x<16;x+=4)sample+=sky.cloud.xy(i*16+x,j*16+y);
            for(int c=0;c<3;c++)put(photometry,uint8_t(.5f+255.f*sat(sample[c]/16.f)));
        }
        for(float tau:sky.ringlod[3])put(photometry,uint8_t(.5f+255.f*sat(tau/2.f)));
    }
    if(!g||!photometry)throw runtime_error("Could not save shapes and light tables");
}
vector<Actor> actors(Stage& s) {
    vector<Actor> rows;
    map<array<int,3>,int> repeat;
    auto item=[&](int h,int i,V p,M r=I,V dimensions=ONE,float level=1.f,int cut=0){
        int occurrence=repeat[{h,i,cut}]++;
        rows.push_back({h,i,cut,occurrence,p,qt(r),dimensions,level,s.t,0,0,0});
    };
    const int shot=s.id;
    float t=s.t;
    // The composition includes deliberately isolated close shots. Keep the
    // props on the actual call sheet, as well as a sample of both screens.
    for(const Body& b:s.cast){
        int h=b.h,i=b.number;
        if(h==HAIL||h==SHARD||h==SLIVER||h==LIP)continue;
        if(h>=SLAT0&&h<=SLAT5)continue;
        if(h==NEEDLE||h==RAZOR){
            bool keep=false;
            if(shot==16&&h==NEEDLE&&i==1837)keep=true;
            if(shot==18&&h==NEEDLE&&(i==0||(i>=114&&i<141)))keep=true;
            if(shot==19&&h==RAZOR&&i>=499&&i<865&&(i-499)%7==0)keep=true;
            if(shot==20&&h==NEEDLE&&i==0)keep=true;
            if(shot==23&&h==NEEDLE&&i<8)keep=true;
            if(shot==33&&h==NEEDLE&&i<43&&i%4==0)keep=true;
            if(shot==41&&h==NEEDLE&&i%21==0)keep=true;
            if(!keep)continue;
            if(shot==20&&h==NEEDLE&&i==0){
                if(repeat[{h,i,b.split}]>=6)continue;
            }else if(repeat.count({h,i,b.split}))continue;
        }
        if(h==PICKET&&i>=20&&i%4!=0&&!b.split)continue;
        if(h==WRIT&&i>=345&&i%3!=0&&!b.split)continue;
        if(h==THORN&&i>=345&&i%6!=0&&!b.split)continue;
        // Reflected images in shot 45 are projection effects, not extra ships.
        if(h==ARK&&i>=10)continue;
        item(h,i,b.pose.p,b.pose.r,V(b.size),b.light,b.split);
        auto& a=rows.back();
        a.clock=b.clock;a.thrust=b.thr;a.heat=b.temp;a.activation=b.act;
    }
    for(const auto& w:s.wells)item(INTAKE,0,w.p,orient(w.axis),V(w.radius),w.charge);
    int k=0;
    for(const auto& wall:s.shields)item(SKIN,k++,wall.p,wall.r,wall.rad,wall.react);
    if(shot==21&&!s.shifts.empty()){
        auto field=s.shifts.front();
        item(SURFACE,0,field.p,orient(field.axis),V(field.radius),field.weight);
    }
    if(shot==42) {
        auto c=s.carrier(t);
        if(t<308.66f)item(PIN,0,c.at(V(4.114f,.121f,.51f)),c.r,V(.78f));
    }
    // Guide rails of Stage::spear. These are Bezier centre lines, not an
    // attempt to identify a specific drone in both the long lens and insert.
    if(shot>=17&&shot<=23) {
        float f=lin(124,165.29f,t);
        V origin=s.carrier(123).p,at=V(10.682f,7.286f,-9.362f);
        for(int b=0;b<2;b++) {
            float up=b?1.f:-1.f;
            V a=origin+V(4.163f,up*14.12f,up*3.7f);
            V c=b?at+V(-2,14,6):at+V(-6.24,-19.51,6.03);
            V end=b?at+V(12,7,-4):at;
            V p=path(origin,a,c,end,f);
            if((b&&t<=163)||(!b&&t<=165.3f))item(FLANK,b,p,orient(path(origin,a,c,end,f+.008f)-p));
        }
    }
    // A deterministic, evenly spread selection of launch numbers. Positions
    // come directly from the director, independent of camera culling.
    if(shot>=15&&shot<=22)for(int side:{1,-1}){
        for(int i=0;i<(side>0?6400:8192);i+=side>0?53:73){
            auto b=launchOf(side,i);
            if(t<b.utc)break;
            float thrust,roll;V p,d;
            s.fitMotion(i,side,p,d,thrust,roll,b);
            if(thrust>=0)item(side>0?GANNET:VANE,i,p,orient(d)*rx(roll),ONE,thrust);
        }
    }
    // Sample all six groups traversing the standing wave in shot 21.
    // Reuse the seeded offset and turn from Stage::crossing. As guide
    // trajectories these include each full turn even past a film impact.
    if(shot==21){
        for(int i=0;i<2651;i+=23){
            Seed r(2324+i*27);
            int sign=i%2?1:-1;
            float q=t-(146.7f+r.u()*11.822f);
            float speed=sign*(1.14f+r.u()*1.07f);
            int row=i%11;
            V drift=r.vec();
            V base=V(.38f,3.f,.18f)+drift*V(.92,.27,.64);
            base+=V(.2f,sign*.043f,sign*-.375f)*float(row-5);
            float course=.085f*r.s();
            V d=V(1,-.014f+course,-.32f+.076f*r.s())*speed;
            float turn=sign*drift.y<0?1:-1;
            int group=(i/3)%6;
            base.y=3.14f+.028f*drift.y+.019f*(group-2.5f);
            base.z=.26f+.219f*drift.z+.216f*(group-2.5f);
            d.y*=.5f;
            V pt=base+q*d;
            float sp=ramp(-.43f,2.18f,t-151.52f)*(.43f+1.91f*r.u());
            float lean=ramp(4.8f,.16f,std::abs(pt.x-.48f));
            V push=V(.131f*sign,1.149f*turn,.031f);
            pt+=push*(sp*lean);
            item(sign>0?GANNET:VANE,10000+i,pt,orient(d));
        }
    }
    return rows;
}
vector<LocalLight> lamps(const Stage& s){
    vector<LocalLight> list;
    for(const auto& l:s.lit.sources)list.push_back({l.p,l.col,l.rad});
    auto score=[&](const LocalLight& l){
        float k=l.radius*l.radius;
        return maxi(l.col)*k/(k+length2(l.p-s.cam.p));
    };
    int m=std::min(6,int(list.size()));
    partial_sort(list.begin(),list.begin()+m,list.end(),
        [&](const auto& a,const auto& b){return score(a)>score(b);});
    list.resize(m);
    return list;
}
}
int main(int argc,char** argv)try{
    using namespace play;
    filesystem::create_directories("blocking/.work");
    int only=argc>1?atoi(argv[1]):0;
    if(only<1)meshes();
    if(only<0)return 0;
    Trace tr(1);Sky sky;Textures tiles;Bending bend;
    auto shots=edit(true);
    for(int ix=0;ix<51;ix++){
        const auto& s=shots[(ix+48)%51];
        if(only>0&&s.id!=only)continue;
        string name="blocking/.work/"+to_string(s.id)+".bin";
        ofstream f(name+".writing",ios::binary);
        int count=roundf((s.end-s.start)*24);
        put(f,uint32_t(0x54415232));
        put(f,int32_t(s.id));put(f,int32_t(roundf(s.start*24)));put(f,int32_t(count));
        int total=0;
        for(int k=0;k<count;k++){
            float at=(roundf(s.start*24)+k+.5f)/24;
            Stage stage(sky,tiles,tr,bend,1920,804,s,at,2);
            stage.action();
            Camera& c=stage.cam;
            put(f,c.p);put(f,qt(M(c.r,c.u,-c.f)));
            put(f,2*atanf(c.tanHalf)/DEG);
            put(f,c.roll);put(f,c.exposure);put(f,stage.t);
            put(f,sky.sun);put(f,sky.solar);put(f,sky.center);put(f,sky.day);put(f,stage.lit.look.glow);
            if(k%3==0||k==count-1){
                auto lights=lamps(stage);many(f,lights);
                auto cast=actors(stage);
                total+=int(cast.size());many(f,cast);
            }
        }
        f.close();
        if(!f)throw runtime_error("Frame output failed");
        filesystem::rename(name+".writing",name);
        cerr<<s.id<<"  "<<s.name<<"  "<<count<<" cameras  "<<total<<" sampled actors\n";
    }
    return 0;
}catch(const exception& err){cerr<<err.what()<<'\n';return 1;}

