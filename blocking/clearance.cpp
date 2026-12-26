// Optional geometry-only check for the camera, escort, carrier and arrival.
// No BVH generation, ray traversal, drawing or image files. Run from root.
#include "../src/production.inl"
#include "../src/radiometry.inl"
#include "../src/effects.inl"
#include "../src/blocking.inl"
#include "../src/direction.inl"

namespace inspect {
struct Box {
    Pose pose;
    V half;
    string label;
};
struct Minimum{
    float distance=1.e9f;
    float at=0;
    string label;
    void add(float d,float time,string when){
        if(d<distance){distance=d;at=time;label=when;}
    }
    void show(const char* name) const{
        cout<<name<<"  "<<distance<<" km  "<<label<<" at T+"<<at<<endl;
    }
};
Pose part(const Body& b,const Mesh &m){
    if(m.drive==FIXED)return b.pose;
    float a=m.speed*b.clock;
    if(m.drive==YAW)a=sinf(a+.6f*m.pivot.x)*.85f;
    M d=rot(m.axle,a);
    return b.pose.then({(m.pivot-d*m.pivot)*b.size,d});
}
map<int,HullData> loaded;
const HullData& shape(int h,int lod){
    int id=h*10+lod;
    if(!loaded.count(id))loaded[id]=loadMesh(h,lod);
    return loaded.at(id);
}
// The open Sirius receiver has no interlock plates. Bound its clear bore
// by the most inward corner of every triangle's box in the yz plane.
float aperture(){
    float radius=1.e8f;
    for(int lod=0;lod<3;lod++)for(const auto& m:shape(GATE,lod).parts){
        if(m.drive!=FIXED&&(std::abs(m.axle.x)<.99999f||std::abs(m.axle.y)+std::abs(m.axle.z)>.00001f))
            throw runtime_error("Re-evaluate bore for an off-axis mechanism");
        // The fitted pivot is slightly offset from the axis of passage.
        V pivot=m.drive==FIXED?O:V(0,m.pivot.y,m.pivot.z);
        for(auto f:m.t){
            V a=m.p[f.a],b=m.p[f.b],c=m.p[f.c];
            V lo=glm::min(a,glm::min(b,c)),hi=glm::max(a,glm::max(b,c));
            V near=glm::clamp(pivot,lo,hi)-pivot;
            radius=std::min(radius,glm::length(V(0,near.y,near.z))-length(pivot));
        }
    }
    return radius;
}
// Separating axes for a pair of oriented boxes. Any positive result proves
// separation. A negative result alone cannot prove a mesh intersection.
float gap(const Box& a,const Box& b){
    V delta=b.pose.p-a.pose.p;
    float result=-1.e8f;
    auto measure=[&](V u){
        if(length2(u)<.000001f)return;
        u=unit(u);
        float da=dot(a.half,glm::abs(transpose(a.pose.r)*u));
        float db=dot(b.half,glm::abs(transpose(b.pose.r)*u));
        result=std::max(result,std::abs(dot(delta,u))-da-db);
    };
    for(int i=0;i<3;i++){
        measure(a.pose.r[i]);measure(b.pose.r[i]);
        for(int j=0;j<3;j++)measure(cross(a.pose.r[i],b.pose.r[j]));
    }
    return result;
}
void inspect(const Shot& s,Trace& tr,Sky& sky,Textures& tiles,Bending& bend){
    const int count=int(round((s.end-s.start)*24));
    Minimum camera,transport,other,bore;
    const float apertureRadius=s.id==46?aperture():0;
    int overlaps=0;
    cout<<"Shot "<<s.id<<"  "<<count<<" frames"<<endl;
    for(int k=0;k<=count;k++){
        const bool exact=k==count;
        if(exact&&s.id!=46)break;
        const float t=exact?337.5f:s.start+(k+.5f)/24;
        Stage stage(sky,tiles,tr,bend,1920,804,s,t,2);
        stage.action();
        vector<Box> boxes;
        bool projection=s.id==46&&(exact||k==131||k==132);
        int districts=0;
        for(const auto& b:stage.cast){
            const auto& cam=stage.cam;
            string label=key(b.h)+"."+to_string(b.number);
            V lo(1e9f),hi(-1e9f);
            // Enclose the union of the three possible mesh-detail levels,
            // both for the camera test and ship-to-ship separations.
            V imageLo(1e9f),imageHi(-1e9f);
            bool frame=projection&&b.h==ARK;
            if(b.split)throw runtime_error("Unexpected split in clearance shot");
            for(int lod=0;lod<3;lod++){
                for(const auto& m:shape(b.h,lod).parts){
                    Pose p=part(b,m);
                    V local=transpose(p.r)*(cam.p-p.p);
                    const V min=m.lo*b.size,max=m.hi*b.size;
                    camera.add(length(local-glm::clamp(local,min,max)),t,label);
                    if(m.drive==FIXED){
                        lo=glm::min(lo,min);hi=glm::max(hi,max);
                    }else for(int i=0;i<8;i++){
                        V c(i&1?max.x:min.x,i&2?max.y:min.y,i&4?max.z:min.z);
                        V q=transpose(b.pose.r)*(p.at(c)-b.pose.p);
                        lo=glm::min(lo,q);hi=glm::max(hi,q);
                    }
                    if(frame)for(V v:m.p){
                        V q=cam.proj(p.at(v*b.size));
                        imageLo=glm::min(imageLo,q);imageHi=glm::max(imageHi,q);
                    }
                }
            }
            if(frame){
                ++districts;
                cout<<"  T+"<<t<<"  "<<label<<"  x "<<imageLo.x<<".."<<imageHi.x
                    <<"  y "<<imageLo.y<<".."<<imageHi.y<<"  near "<<imageLo.z<<" km"<<endl;
                if(imageLo.x<0||imageLo.y<0||imageLo.z<=0||imageHi.x>=1920||imageHi.y>=804)
                    throw runtime_error("Sirius hull out of frame");
            }
            if(b.h==HAIL||b.h==SHARD||b.h==SLIVER||b.h==LIP)continue;
            Box box{{b.pose.at((lo+hi)*.5f),b.pose.r},(hi-lo)*.5f,label};
            if(s.id==46&&b.h==ARK){
                for(int i=0;i<8;i++){
                    V edge=b.pose.at(V(i&1?hi.x:lo.x,i&2?hi.y:lo.y,i&4?hi.z:lo.z))-stage.anchor;
                    bore.add(apertureRadius-length(V(0,edge.y,edge.z)),t,label);
                }
            }
            for(auto& a:boxes){
                auto d=gap(a,box);
                string pair=a.label+" / "+label;
                if(s.id==46&&(b.h==GATE||a.label.starts_with("gate.")))continue; // open receiver
                if(b.h==ARK&&a.label.starts_with("ark."))transport.add(d,t,pair);
                if(d<=0&&overlaps++<3)cout<<"  Check envelopes "<<pair<<" at "<<t<<"  gap "<<d<<" km"<<endl;
                other.add(d,t,pair);
            }
            boxes.push_back(box);
        }
        if(projection&&districts!=3)throw runtime_error("Missing district at Sirius");
    }
    camera.show("  Closest camera to articulated envelope");
    transport.show("  Minimum district separation bound");
    other.show("  Minimum non-debris pair bound");
    if(s.id==46){
        cout<<"  Receiver clear bore radius  "<<apertureRadius<<" km"<<endl;
        bore.show("  Receiver passage clearance");
        if(bore.distance<=0)throw runtime_error("Check open bore clearance");
    }
    cout<<"  Pair envelope overlaps "<<overlaps<<endl;
    if(overlaps||camera.distance<=0)throw runtime_error("Investigate overlapping bounds");
}
// Use the unmodified director here. In --poses mode, compare this independent
// evaluation with the instrumented .work capture at all presentation times.
template<class T> T get(ifstream& in){
    T item;
    if(!in.read(reinterpret_cast<char*>(&item),sizeof(item)))throw runtime_error("Missing capture record");
    return item;
}
int checked=0,deviations=0,failures=0;
float deltaEye=0,deltaDirection=0,deltaFov=0,deltaTime=0,deltaExposure=0,deltaVertex=0;
Camera compare(const Stage &stage,int frame,ifstream& in){
    auto packed=get<array<float,11>>(in);
    auto &c=stage.cam;
    V eye(packed[0],packed[1],packed[2]);
    M axes=mat3_cast(normalize(glm::quat(packed[6],packed[3],packed[4],packed[5])));
    float p=length(c.p-eye);
    float d=std::max({length(axes[0]-c.r),length(axes[1]-c.u),length(axes[2]+c.f)});
    float a=std::max(std::abs(atanf(c.tanHalf)*2/DEG-packed[7]),std::abs(c.roll-packed[8]));
    float t=std::abs(stage.t-packed[10]),e=std::abs(c.exposure-packed[9]);
    deltaEye=std::max(deltaEye,p);
    deltaDirection=std::max(deltaDirection,d);
    deltaFov=std::max(deltaFov,a);
    deltaTime=std::max(deltaTime,t);
    deltaExposure=std::max(deltaExposure,e);
    if(p>3.e-6f||d>3.e-5f||a>3.e-5f||t>3.e-6f||e>5.e-6f){
        if(deviations++<40)cout<<scientific<<"  Recheck "<<stage.id<<"/"<<frame<<" eye "
            <<p<<" axes "<<d<<" fov/roll "<<a<<" time "<<t<<" exp "<<e<<endl<<fixed;
        // Investigate every outlier, including a single rounded float
        // step at large coordinates. Permit up to two increments of the
        // stored position only when the other four checks also pass.
        V spacing;
        for(int j=0;j<3;j++)spacing[j]=std::nextafter(eye[j],1e6f)-eye[j];
        if(p>std::max(3.e-6f,2.f*length(spacing))||d>3.e-5f||a>3.e-5f||t>3.e-6f||e>5.e-6f)++failures;
    }
    ++checked;
    in.ignore(44);
    const int count=int(roundf(stage.span*24.f));
    if(frame%3==0||frame+1==count)in.ignore(28*get<unsigned>(in));
    in.ignore(76*get<unsigned>(in));
    in.ignore(40*get<unsigned>(in));
    Camera archived=c;
    archived.p=eye;
    archived.r=axes[0];archived.u=axes[1];archived.f=-axes[2];
    archived.tanHalf=tanf(packed[7]*DEG*.5f);
    archived.px=2*archived.tanHalf/archived.W;
    return archived;
}
// The aft points below the folding wing in 18 belong to a different
// escort from the broad hull crossing the left edge. Resolve them from
// body identifiers, then report the primary phase-front image in the
// small review gate. These coordinates do not establish visibility.
void escorts(const Stage &stage){
    Camera review=stage.cam;
    review.W=896;review.H=374;
    review.px=2*review.tanHalf/review.W;
    review.aspect=float(review.W)/review.H;
    int pairs=0;
    for(const Body &b:stage.cast){
        bool shoal=b.h==PICKET&&b.number==123;
        if(!shoal&&!(b.h==TENDER&&b.number==12))continue;
        V center=review.proj(b.pose.p);
        cout<<"  f138  "<<(shoal?"Shoal 123":"Weir 12")<<" linear centre "<<center.x<<", "<<center.y
            <<" depth "<<center.z<<" km"<<endl;
        float width=maxi(bounds[b.h])*b.size/(length(b.pose.p-review.p)*review.px);
        drive::Mounts mounts;
        mounts.measure(shape(b.h,width>145?2:width>38?1:0));
        int inside=0;
        for(const auto &bell:mounts.bells){
            V source=b.at(bell.lip);
            V bare=review.proj(source);
            auto image=deflection::apparent(review,source,stage.shifts);
            V px=review.proj(image.world);
            cout<<"    lip "<<bare.x<<", "<<bare.y<<" apparent "<<px.x<<", "<<px.y
                <<" weight "<<image.weight<<endl;
            if(bare.z>0&&bare.x>=0&&bare.y>=0&&bare.x<review.W&&bare.y<review.H)++inside;
        }
        if(mounts.bells.size()!=3||inside!=(shoal?3:0))throw runtime_error("Recheck 18 escort identification");
        ++pairs;
    }
    if(pairs!=2)throw runtime_error("Missing 18 escorts");
}
void closeup(const Shot& s,Trace& tr,Sky& sky,Textures& tiles,Bending& bend,bool testCapture){
    bool hero=s.id==16||s.id==18||s.id==20||s.id==47;
    if(!testCapture&&!hero)return;
    const int count=int(roundf((s.end-s.start)*24.f));
    const int hull=s.id==47?POD:NEEDLE,tag=s.id==47?15:s.id==16?1837:0;
    ifstream capture;
    if(testCapture){
        capture.open("blocking/.work/"+to_string(s.id)+".bin",ios::binary);
        auto header=get<array<int,4>>(capture);
        if(header[0]!=0x54415233||header[1]!=s.id||header[2]!=int(roundf(s.start*24))||header[3]!=count)
            throw runtime_error("Capture header mismatch");
    }
    int cuts=0;
    float margin=1e6f,occurs=0,radius=1e6f,widest=0,narrowest=1e6f;
    float nearest=1e6f,shift=0;
    Minimum environs;
    for(int k=0;k<count;k++){
        const float at=(roundf(s.start*24)+k+.5f)/24;
        Stage stage(sky,tiles,tr,bend,1920,804,s,at,2);
        stage.action();
        Camera archived=stage.cam;
        if(testCapture)archived=compare(stage,k,capture);
        if(!hero)continue;
        if(s.id==18&&k==138)escorts(stage);
        // In 20, the close wingmen use the same numeric label as the
        // camera subject. The director instantiates the subject first.
        auto it=find_if(stage.cast.begin(),stage.cast.end(),[&](const Body& b){
            return b.h==hull&&b.number==tag&&!b.split;
        });
        if(it==stage.cast.end())throw runtime_error("Missing close subject");
        const Body &b=*it;
        const auto &camera=stage.cam;
        V centre=camera.proj(b.pose.p);
        if(centre.z<=0||centre.x<0||centre.x>=1920||centre.y<0||centre.y>=804)
            throw runtime_error("Subject centre out of frame");
        radius=std::min(radius,length(camera.p-b.pose.p));
        // Bound nearby other non-debris hulls. A sphere beyond 300 m from
        // the camera cannot provide the closest approach on these inserts.
        for(const Body& other:stage.cast){
            if(&b==&other||other.h==SHARD||other.h==HAIL||other.h==SLIVER)continue;
            if(length2(other.pose.p-camera.p)>sq(.3f+maxi(bounds[other.h])*other.size))continue;
            for(int lod=0;lod<3;lod++)for(const auto& mesh:shape(other.h,lod).parts){
                auto pose=part(other,mesh);
                V local=transpose(pose.r)*(camera.p-pose.p);
                V edge=glm::clamp(local,mesh.lo*other.size,mesh.hi*other.size);
                environs.add(length(local-edge),stage.t,key(other.h)+"."+to_string(other.number));
            }
        }
        V lo(1.e9f),hi(-1.e9f);
        for(int lod=0;lod<3;lod++)for(const auto& mesh:shape(hull,lod).parts){
            auto pose=part(b,mesh);
            V local=transpose(pose.r)*(camera.p-pose.p);
            V edge=glm::clamp(local,mesh.lo*b.size,mesh.hi*b.size);
            nearest=std::min(nearest,length(local-edge));
            for(V v:mesh.p){
                V world=pose.at(v*b.size);
                V pixel=camera.proj(world);
                if(testCapture)shift=std::max(shift,length(V2(pixel-archived.proj(world))));
                lo=glm::min(lo,pixel);hi=glm::max(hi,pixel);
            }
        }
        float free=std::min({lo.x,lo.y,1920-hi.x,804-hi.y});
        if(free<0||lo.z<=0)++cuts;
        if(free<margin){margin=free;occurs=stage.t;}
        widest=std::max(widest,hi.x-lo.x);
        narrowest=std::min(narrowest,hi.x-lo.x);
    }
    if(hero){
        cout<<"Shot "<<s.id<<"  "<<key(hull)<<"."<<tag<<"  "<<count<<" centres"<<endl;
        cout<<"  Minimum camera range "<<radius*1000<<" m, subject envelope clearance "<<nearest*1000<<" m"<<endl;
        cout<<"  Width "<<narrowest<<".."<<widest<<" px, minimum margin "<<margin<<" px at T+"<<occurs<<" s"<<endl;
        cout<<"  Frames with cropped vertices "<<cuts<<endl;
        if(environs.distance<.3f)environs.show("  Closest other non-debris envelope");
        else cout<<"  Other non-debris envelopes beyond 300 m"<<endl;
        if(testCapture)cout<<"  Maximum vertex shift between camera evaluations "<<shift<<" pixels"<<endl;
        deltaVertex=std::max(deltaVertex,shift);
        if(nearest<=0||(s.id==18&&cuts))throw runtime_error("Inspect the close camera");
    }else cout<<"Shot "<<s.id<<"  "<<count<<" poses checked"<<endl;
}
void study(Trace& tr,Sky& sky,Textures& tiles,Bending& bend){
    ifstream file("workshop/survey30/report.csv");
    if(!file)return;
    const auto list=edit(true);
    float eye=0,axes=0,angle=0;
    int count=0;
    string line;
    getline(file,line);
    while(getline(file,line)){
        if(line.size()<4)continue;
        replace(line.begin(),line.end(),',',' ');
        istringstream fields(line);
        int frame,id;V p,f,u;float at,fov,exposure;
        fields>>frame>>id>>at>>p.x>>p.y>>p.z>>f.x>>f.y>>f.z>>u.x>>u.y>>u.z>>fov>>exposure;
        if(!fields||id<1||id>51)throw runtime_error("Malformed study pose");
        // In the four-pass survey movie.cpp logs k=2, 0.06 frames
        // after the nominal centre for the default 0.48 frame shutter.
        Stage stage(sky,tiles,tr,bend,1920,804,list.at(id-1),(frame+.5f+.06f)/24.f,2);
        stage.action();
        eye=std::max(eye,length(stage.cam.p-p));
        axes=std::max({axes,length(stage.cam.f-f),length(stage.cam.u-u)});
        angle=std::max(angle,std::abs(fov-2*atanf(stage.cam.tanHalf)/DEG));
        if(eye>.00015f||axes>.00005f||angle>.0001f||std::abs(stage.cam.exposure-exposure)>.00002f)
            throw runtime_error("Recheck study shutter time in "+to_string(id));
        ++count;
    }
    if(count!=50)throw runtime_error("Study count changed");
    cout<<scientific<<"Re-evaluated "<<count<<" shutter samples. Maximum differences in km, unit direction and degrees "
        <<eye<<" "<<axes<<" "<<angle<<endl<<fixed;
}
}
int main(int argc,char** argv)try{
    bool all=argc>=2&&string_view(argv[1])=="--poses";
    int first=all&&argc>=3?stoi(argv[2]):1;
    if(first<1||first>51)throw runtime_error("Unknown first shot");
    int expected=0;
    Trace tr(1);Sky sky;Textures tiles;Bending bend;
    cout<<fixed<<setprecision(5);
    if(first==1)inspect::study(tr,sky,tiles,bend);
    for(const auto& s:edit(true)){
        if(s.id<first)continue;
        expected+=int(roundf((s.end-s.start)*24));
        if(s.id==3||s.id==5||s.id==46)inspect::inspect(s,tr,sky,tiles,bend);
        inspect::closeup(s,tr,sky,tiles,bend,all);
    }
    if(all){
        cout<<scientific<<"Compared "<<inspect::checked<<" poses. Maximum differences in km, unit direction, degrees, seconds, exposure "
            <<inspect::deltaEye<<" "<<inspect::deltaDirection<<" "<<inspect::deltaFov<<" "<<inspect::deltaTime
            <<" "<<inspect::deltaExposure<<endl;
        cout<<"  Rechecks "<<inspect::deviations<<", failed tolerances "<<inspect::failures<<endl;
        if(inspect::checked!=expected||(first==1&&expected!=9216))throw runtime_error("Frame count");
        if(inspect::failures||inspect::deltaVertex>.14f)throw runtime_error("Inspect camera differences");
    }
    return 0;
}catch(exception& e){cerr<<e.what()<<endl;return 1;}
