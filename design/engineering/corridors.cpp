// Verify the complete fixed mesh against the swept protected volume. This
// catches sloping facets whose vertices all lie outside the aperture. Repeat
// the end test with each moving shutter leaf fitted at its open position.
#include "../../src/trace.hpp"
#include "../../src/fleet.hpp"
#include "../../src/sortie.hpp"
using gallery::Channel;
struct Check{
    int obstructions=0;
    double margin=1e30;
    unsigned inside=0;
    template<size_t N>void clip(const array<gallery::Plane,N>& set,V a,V b,V c){
        V in[24]={a,b,c};int count=3;
        for(auto h:set){
            float dist=-1e9f;
            for(int i=0;i<count;i++)dist=std::max(dist,h(in[i]));
            if(dist<0)return;
            V out[24];int m=0;
            auto p=in[count-1];float f=h(p);
            for(int i=0;i<count;i++){
                V q=in[i];float g=h(q);
                if((g>=0)!=(f>=0))out[m++]=p+(q-p)*(f/(f-g));
                if(g>=0)out[m++]=q;
                p=q;f=g;
            }
            if(m<3)return;
            count=m;std::copy_n(out,m,in);
        }
        if(++obstructions==1)cerr<<"First intrusion at offsets [m] "<<a.x*1000<<","<<a.y*1000<<","<<a.z*1000<<"\n";
    }
    void test(const Mesh &m,Channel ch,Pose pose={O,I}){
        auto planes=ch.walls();
        const array<gallery::Plane,5> end={{{Z,-ch.face},{X,ch.wo},{-X,ch.wo},{Y,ch.ho},{-Y,ch.ho}}};
        vector<V> local(m.p.size());
        for(uint i=0;i<m.p.size();i++)local[i]=ch.frame(pose.at(m.p[i]));
        for(auto f:m.t){
            V a=local[f.a],b=local[f.b],c=local[f.c];
            V lo=glm::min(a,glm::min(b,c)),hi=glm::max(a,glm::max(b,c));
            if(hi.z<ch.bottom||lo.x>ch.w||hi.x< -ch.w||lo.y>ch.h||hi.y< -ch.h)continue;
            clip(planes,a,b,c);clip(end,a,b,c);inside++;
        }
    }
};
int main(int argc,char**argv){
    cout<<"hull,lod,mouth,side,clipped_candidates,obstructions\n";
    uint total=0;
    for(int id:{SOUND,JUDGE})for(int tier=0;tier<3;tier++){
        auto m=loadMesh(id,tier),leaf=loadMesh(LIP,tier);
        for(int s:{-1,1})for(int j=0;j<(id==SOUND?12:16);j++){
            Channel q=id==SOUND?gallery::blue(j,s):gallery::red(j,s);
            q.w=id==SOUND?.07f:.077f;q.h=id==SOUND?.045f:.069f;
            q.bottom=id==SOUND?.070f:.50f;
            q.wo=id==SOUND?.048f:.025f;q.ho=id==SOUND?.020f:.027f;
            Check check;
            check.test(m.parts[0],q);
            if(id==SOUND){
                for(float a:{-.066f,.066f})check.test(leaf.parts[0],q,{q.world(0,a,1.184f),s<0?rx(PI):I});
            }
            cout<<key(id)<<","<<tier<<","<<j<<","<<s<<","<<check.inside<<","<<check.obstructions<<"\n";
            total+=check.obstructions;
        }
    }
    cerr<<"Intrusions "<<total<<endl;
    return !!total;
}
