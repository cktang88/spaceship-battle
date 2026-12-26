// Independent shot and clearance probe for TARE. No rendering or media access.
// Compile from the project root after preparing the film's C++ dependencies.
// g++ -std=c++20 -Og -fopenmp -Isrc -Iworkshop/tools/usr/include design/review/sightlines.cpp -o workshop/judge/check -l:libembree4.so.4
// This is a conservative oriented-box test. Overlap requests a visual review.
// It cannot prove contact with a rounded hull or a split bow.
#include "production.inl"
#include "effects.inl"
#include "blocking.inl"
#include "direction.inl"
#include <set>
using namespace std;
float depth(const Body &a,V axis){
    V local=glm::abs(transpose(a.pose.r)*axis);
    return .5f*a.size*dot(local,bounds[a.h]);
}
float overlap(const Body &a,const Body &b){
    V separation=b.pose.p-a.pose.p;
    if(length2(separation)>sq(.5f*(length(bounds[a.h])*a.size+length(bounds[b.h])*b.size)))return -1;
    float best=1e9f;
    auto test=[&](V axis){
        if(length2(axis)<1e-9f)return true;
        axis=unit(axis);
        best=std::min(best,depth(a,axis)+depth(b,axis)-std::abs(dot(axis,separation)));
        return best>0;
    };
    for(int i=0;i<3;i++)if(!test(a.pose.r[i])||!test(b.pose.r[i]))return -1;
    for(int i=0;i<3;i++)for(int j=0;j<3;j++)if(!test(cross(a.pose.r[i],b.pose.r[j])))return -1;
    return best;
}
struct Row {
    float score=-1e9,when=0;
    string detail="";
    void put(float value,float sec,const string &name){
        if(value>score){score=value;when=sec;detail=name;}
    }
};
string label(const Body &b){return key(b.h)+"#"+std::to_string(b.number);}
#include "lens.inl"
int main(int argc,char **argv){
    Trace tracer(1);
    Sky sky; Textures textures; Bending bending;
    const auto shots=edit();
    map<pair<string,int>,Row> results;
    if(argc>1&&string(argv[1])=="lens")return lensTest(tracer,shots,sky,textures,bending);
    if(argc>1&&string(argv[1])=="paths")return pathTest(tracer,shots,sky,textures,bending);
    if(argc>1&&string(argv[1])=="offset")return offsetTest(tracer,shots,sky,textures,bending);
    if(argc>1&&string(argv[1])=="doors")return doorTest(tracer);
    if(argc>1&&string(argv[1])=="launch"){
        cout<<"side,total,banks,min_ready_s,lane_distance_m,protected_s,checked_box_pairs,overlap_pairs,sightings,worst_overlap_m,at_s,actors\n";
        for(int side:{1,-1}){
            int limit=side>0?6400:8192;
            float first=side>0?117.49f:129.f;
            float interval=side>0?.002985f:.0024f;
            int samples=0,checked=0;
            float ready=1e9f;
            float gap=1e9f;
            map<int,float> rails;
            for(int k=0;k<limit;k++){
                Release e=launchOf(side,k);
                ready=std::min(ready,e.utc-doorOpen(side,e.slot));
                auto it=rails.find(e.rail());
                if(it!=rails.end())gap=std::min(gap,length(e.v)*(e.utc-it->second));
                rails[e.rail()]=e.utc;
            }
            float coast=launchOf(side,0).coast;
            set<pair<int,int>> pairs;
            Row pass;
            for(int step=0;step<234;step++){
                float time=first+.1f*step;
                Stage s(sky,textures,tracer,bending,1000000,418000,shots[16],time,0);
                s.camera(V(0,0,180),O,64);
                vector<Body> wave;
                int l=std::max(0,int((time-first-coast)/interval)-2);
                for(int k=l;k<limit;k++){
                    auto release=launchOf(side,k);
                    if(time<release.utc)break;
                    if(time-release.utc>coast)continue;
                    V loc,aim;
                    float thrust,roll;
                    s.fitMotion(k,side,loc,aim,thrust,roll,release);
                    Body body{side==1?NEEDLE:RAZOR,{loc,orient(aim)*rx(roll)}};
                    body.number=k;
                    wave.push_back(body);
                }
                const int axis=side==1?2:0;
                std::sort(wave.begin(),wave.end(),[axis](const Body& a,const Body& b){return a.pose.p[axis]<b.pose.p[axis];});
                for(int i=0;i<int(wave.size());i++)for(int j=i+1;j<int(wave.size());j++){
                    const Body &x=wave[i],&y=wave[j];
                    if(y.pose.p[axis]-x.pose.p[axis]>.11f)break;
                    if(length2(x.pose.p-y.pose.p)>.11f*.11f)continue;
                    checked++;
                    float d=overlap(x,y);
                    if(d>0){
                        samples++;
                        pairs.insert({x.number,y.number});
                        pass.put(d,time,label(x)+" and "+label(y));
                    }
                }
            }
            cout<<(side>0?"Assembly":"Compact")<<','<<limit<<','<<rails.size()<<','<<ready<<','<<1000*gap<<','<<coast<<','<<checked<<','<<pairs.size()<<','<<samples;
            if(samples)cout<<','<<1000*pass.score<<','<<pass.when<<','<<pass.detail;
            else cout<<",,,";
            cout<<"\n";
        }
        return 0;
    }
    cout<<"check,shot,when,value,actors\n";
    for(const Shot &shot:shots){
        if(shot.id==48)continue;
        int stride=shot.id==34||(shot.id>=37&&shot.id<=39)?1:3;
        int count=0;
        long checks=0,podchecks=0;
        for(int n=(stride-1)/2;n<int((shot.end-shot.start)*24);n+=stride){
            float t=shot.start+(n+.5f)/24.f;
            count++;
            Stage s(sky,textures,tracer,bending,1920,804,shot,t,0);
            s.action();
            vector<int> primary,large;
            for(int j=0;j<int(s.cast.size());j++){
                const auto &b=s.cast[j];
                if(b.split||b.h>=GATE||b.h==RAZOR||b.h==NEEDLE||b.h==POD)continue;
                if(b.h==ARK&&b.number>=10)continue;
                large.push_back(j);
                if(b.h==ARK||b.h==SOUND)primary.push_back(j);
                V v=glm::abs(transpose(b.pose.r)*(s.cam.p-b.pose.p));
                if(maxi(v/bounds[b.h])<.5f*b.size)
                    results[{"camera_inside_box",shot.id}].put(.5f-maxi(v/bounds[b.h])/b.size,t,label(b));
                if(!s.wells.empty()){
                    V rel=b.pose.p-s.wells[0].p;
                    float dist=length(rel)-depth(b,unit(rel));
                    string type=(b.h==ARK?"civil":b.h==SOUND?"carrier":b.h==TENDER?"screen":"other");
                    results[{"intake_to_"+type,shot.id}].put(-dist,t,label(b));
                }
            }
            for(int i:primary)for(int j:large){
                if(i==j)continue;
                auto &a=s.cast[i],&b=s.cast[j];
                if((b.h==ARK||b.h==SOUND)&&i>j)continue;
                checks++;
                float q=overlap(a,b);
                if(q>0)results[{"box_overlap_"+label(a)+"_"+label(b),shot.id}].put(q,t,label(a)+" and "+label(b));
            }
            if(shot.id==37||shot.id==38||shot.id==39){
                for(auto &a:s.cast)if(a.h==POD)for(auto &b:s.cast)
                    if(b.h==POD&&a.number<b.number){
                        podchecks++;
                        float q=overlap(a,b);
                        if(q>0)results[{"pod_box_overlap_"+label(a)+"_"+label(b),shot.id}].put(q,t,label(a)+" and "+label(b));
                    }
            }
        }
        cout<<"primary_box_pairs,"<<shot.id<<','<<shot.start<<','<<checks<<','<<count<<" samples at "<<24/stride<<" Hz\n";
        if(podchecks)cout<<"pod_box_pairs,"<<shot.id<<','<<shot.start<<','<<podchecks<<','<<count<<" samples at "<<24/stride<<" Hz\n";
    }
    for(auto &[kind,record]:results)
        cout<<kind.first<<','<<kind.second<<','<<record.when<<','<<(kind.first.starts_with("intake")?-1:1)*record.score<<','<<record.detail<<'\n';
    return 0;
}
