// Check whether the independently cut hull sections still account for the
// exterior. Remove added service cassettes from the count. A gap and an
// overlap can cancel in area; test sheet containment separately.
#include "../../../src/trace.hpp"
using D=glm::dvec3;
static double area(const Mesh &m,size_t count){
    double s=0;
    for(size_t j=0;j<count;j++){
        Tri t=m.t[j];D a=m.p[t.a],b=m.p[t.b],c=m.p[t.c];
        s+=.5*length(cross(b-a,c-a));
    }
    return s;
}
int main(){
    cout<<"hull,tier,clock_s,source_faces,cut_faces,interior_faces,error_ppm,max_escape_mm\n";
    int faults=0;
    for(int h:{PICKET,TENDER,SOUND,THORN,WRIT})for(int d:{2,1,0}){
        const auto base=loadMesh(h,d);
        V s=bounds[h];
        double before=0;
        for(const Mesh &m:base.parts)before+=area(m,m.t.size());
        for(bool late:{false,true}){
            if(late&&h!=TENDER)continue;
            double after=0,extra=0;
            size_t outer=0,inner=0;
            for(int k=1;k<=5;k++){
                auto part=base;
                partialHull(part,k,s,late?225.56f:0.f);
                Mesh interior;
                // Shoal has five mesh sections but only two assemblies.
                // Count web geometry only on the opened faces of joint 2.
                if(k>1&&(h!=PICKET||k-1==2))breach::innards(interior,s,k-1,-1);
                if(k<5&&(h!=PICKET||k==2))breach::innards(interior,s,k,1);
                auto &m=part.parts[0];
                if(m.t.size()<=interior.t.size())return 2;
                size_t n=m.t.size()-interior.t.size();
                after+=area(m,n);outer+=n;inner+=interior.t.size();
                for(int b=k-1;b<=k;b++){
                    if(b<1||b>4)continue;
                    breach::Sheet sheet(s,b);
                    auto check=[&](V p){extra=std::max(extra,(b==k?1.:-1.)*(p.x-sheet.at(p)));};
                    for(size_t j=0;j<n;j++){
                        Tri face=m.t[j];
                        V v[3]={m.p[face.a],m.p[face.b],m.p[face.c]};
                        for(int e=0;e<3;e++){
                            V p=v[e],q=v[(e+1)%3];
                            check(p);
                            float u=dot(p,sheet.axis)/breach::stripPitch,w=dot(q,sheet.axis)/breach::stripPitch;
                            if(u>w){swap(p,q);swap(u,w);}
                            for(int z=int(floor(u))+1;z<w;z++)check(p+(q-p)*((z-u)/(w-u)));
                        }
                    }
                }
            }
            float stop=h==PICKET?89.51f:h==TENDER?(late?225.56f:185.12f):h==SOUND?308.66f:h==THORN?165.291f:171.338f;
            double ppm=(after/before-1)*1e6;
            cout<<key(h)<<','<<d<<','<<stop<<','<<base.count()<<','<<outer<<','<<inner<<','<<ppm<<','<<extra*1e6<<endl;
            if(std::abs(ppm)>80||extra>2.e-6||!outer||!inner)faults++;
        }
    }
    return faults?1:0;
}
