// Sample the exact carrier light controller at every 4-sample shutter phase.
// The drive solver uses double precision and computes attitude derivatives.
// This independent probe includes the finite-precision renderer and LOD-2
// ellipses measured on its geometry.
#include "../../../src/core.hpp"
#include "../../../src/ignition.inl"
int main(){
    struct Nozzle {int id;V p;float a,b;};
    ifstream f("design/engineering/drive/mounts.csv");
    vector<Nozzle> outlets;
    string q;
    while(getline(f,q)){
        if(q.rfind("sound,2,",0))continue;
        replace(q.begin(),q.end(),',',' ');
        istringstream row(q);
        string name,glow;
        int tier,id;float x,y,z,a,b;
        row>>name>>tier>>id>>glow>>x>>y>>z>>a>>b;
        outlets.push_back({id,V(x,y,z)*.001f,a*.001f,b*.001f});
    }
    if(outlets.size()!=11)return 1;
    cout<<setprecision(10)<<"time,pressure_MPa,usable_m2";
    for(auto& o:outlets)cout<<",p"<<o.id;
    cout<<"\n";
    for(int k=-48;k<=32*96;++k){
        DryBank bank;
        float t=279.f+k/96.f;
        bank.frame(t);
        cout<<t<<","<<bank.axial*5<<","<<bank.effective;
        for(auto& o:outlets){
            int i=DryBank::station(o.p);
            if((i<0)!=(o.id<=6))return 2;
            cout<<","<<(i<0?0:bank.load[i])*5.f;
            if(k%16!=0)continue;
            float flux=0;
            for(int j=0;j<48;j++){
                float a=TAU*j/48;
                for(float r:{.245f,.74f,.75f,.867f,.989f}){
                    V p=o.p+r*V(0,o.a*cosf(a),o.b*sinf(a));
                    if(DryBank::station(p)!=i)return 3;
                    auto c=bank.leak(p,.002f);
                    if(std::min(c.x,std::min(c.y,c.z))<0.f||std::max(c.x,std::max(c.y,c.z))>1.76f)return 4;
                    flux+=c.g;
                }
            }
            if((i<0||t<279.f||t>310.34f)&&flux!=0)return 5;
            if(i>=0&&t>283.f&&t<=307.f&&flux<=0)return 6;
        }
        cout<<"\n";
    }
}
