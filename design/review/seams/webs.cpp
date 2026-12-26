// Verify exact innards geometry, including points interior to edges.
#include "../../../src/core.hpp"
#include "../../../src/fracture.hpp"
int main(int argc,char **argv){
 ofstream actual;
 if(argc==2)actual.open(argv[1]);
 puts("hull,seam,side,bays,faces,bounds_error_m,min_recess_m,escapes,worst_material");
 int bad=0;
 for(int h:{SOUND,TENDER,PICKET,THORN,WRIT})for(int i=1;i<=4;i++)for(int sign:{1,-1}){
   V size=bounds[h];breach::Sheet sheet(size,i);
   Mesh m;breach::innards(m,size,i,sign);
   auto bays=breach::bays(size,i);
   if(sign==1&&actual)for(auto b:bays)
     actual<<key(h)<<','<<i<<','<<b.y<<','<<b.z<<','<<b.h<<','<<b.w<<'\n';
   double excursion=-1e9,minDepth=1e9;int failed=0,worst=-1;
   for(int q=0;q<int(m.t.size());q++){
     auto t=m.t[q];double best=1e9;
     V v[3]={m.p[t.a],m.p[t.b],m.p[t.c]};
     for(auto b:bays){
       double distance=-1e9;
       for(V p:v)distance=std::max({distance,
         std::abs(1000.*p.x-1000.*size.x*breach::station[i])-35.*size.x,
         std::abs(1000.*p.y-b.y)-.5*b.h,std::abs(1000.*p.z-b.z)-.5*b.w});
       best=std::min(best,distance);
     }
     excursion=std::max(excursion,best);
     double minimum=1e9;
     auto inspect=[&](V p){
       minimum=std::min(minimum,sign*1000.*(sheet.at(p)-p.x));
     };
     for(int j=0;j<3;j++){
       V a=v[j],b=v[(j+1)%3];inspect(a);
       double u=dot(a,sheet.axis)/breach::stripPitch,w=dot(b,sheet.axis)/breach::stripPitch;
       if(u>w){swap(u,w);swap(a,b);}
       for(int k=int(floor(u))+1;k<w;++k)inspect(a+(b-a)*float((k-u)/(w-u)));
     }
     if(minimum<minDepth)worst=m.col[q].m;
     minDepth=std::min(minDepth,minimum);
     failed+=minimum<-.001;
   }
   printf("%s,%d,%d,%zu,%zu,%.4f,%.4f,%d,%d\n",key(h).c_str(),i,sign,bays.size(),m.t.size(),excursion,minDepth,failed,worst);
   bad+=failed+(excursion>0);
 }
 return !!bad;
}
