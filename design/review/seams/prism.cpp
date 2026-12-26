// Independent swept fracture volume check. Units throughout are metres.
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstdint>
#include <stdexcept>
#include <string>
#include <vector>
using namespace std;
struct V {
 double x,y,z;
 V operator+(V q)const{return {x+q.x,y+q.y,z+q.z};}
 V operator-(V q)const{return {x-q.x,y-q.y,z-q.z};}
 V operator*(double k)const{return {x*k,y*k,z*k};}
 double dot(V q)const{return x*q.x+y*q.y+z*q.z;}
 V cross(V q)const{return {y*q.z-z*q.y,z*q.x-x*q.z,x*q.y-y*q.x};}
};
struct T {uint32_t a,b,c;};
struct P {float x,y,z;};
struct DSU {
 vector<int> parent;
 DSU(int size):parent(size,-1){}
 int find(int a){return parent[a]<0?a:parent[a]=find(parent[a]);}
 void add(int a,int b){
    a=find(a);b=find(b);if(a==b)return;
    if(parent[a]>parent[b])swap(a,b);parent[a]+=parent[b];parent[b]=a;
 }
};
template<class U> U read(FILE *f){
 U value;
 if(!fread(&value,sizeof(U),1,f))throw runtime_error("short read");
 return value;
}
template<class U> vector<U> arrayOf(FILE *f){
 auto n=read<unsigned>(f);
 if(n>10000000)throw runtime_error("unreasonable array");
 vector<U> buf(n);
 if(fread(buf.data(),sizeof(U),n,f)!=n)throw runtime_error("short array");
 return buf;
}
struct shell {
 vector<V> points;
 vector<T> tris;
 vector<int> roots; // Component indices by vertex
 vector<vector<T>> faces;
 vector<array<double,3>> sweep;
 vector<V> lo,hi;
 void load(const string& path){
   FILE *f=fopen(path.c_str(),"rb");
   if(!f)throw runtime_error(path);
   read<P>(f);read<P>(f);
   unsigned parts=read<unsigned>(f);
   while(parts--){
     int joint=read<int>(f);
     read<P>(f);read<P>(f);read<float>(f);
     auto vertices=arrayOf<P>(f);auto indices=arrayOf<T>(f);
     arrayOf<int>(f);
     if(joint){
       double lo=1e9,hi=-1e9,radius=0;
       for(P p:vertices){
         lo=min(lo,1000.*p.x);hi=max(hi,1000.*p.x);
         radius=max(radius,hypot(1000.*p.y,1000.*p.z));
       }
       if(hi>lo)sweep.push_back({lo,hi,radius});
       continue;
     }
     auto start=unsigned(points.size());
     for(P p:vertices)points.push_back({1000.*p.x,1000.*p.y,1000.*p.z});
     for(T t:indices)tris.push_back({t.a+start,t.b+start,t.c+start});
   }
   fclose(f);
   DSU group(points.size());
   for(T t:tris){group.add(t.a,t.b);group.add(t.a,t.c);}
   roots.resize(points.size(),-1);
   for(T t:tris){
     int a=group.find(t.a);
     if(roots[a]<0){
       roots[a]=faces.size();faces.emplace_back();
       lo.push_back(points[t.a]);hi.push_back(points[t.a]);
     }
     int q=roots[a];faces[q].push_back(t);
     for(unsigned j:{t.a,t.b,t.c}){
       V p=points[j],l=lo[q],h=hi[q];
       lo[q]={min(p.x,l.x),min(p.y,l.y),min(p.z,l.z)};
       hi[q]={max(p.x,h.x),max(p.y,h.y),max(p.z,h.z)};
     }
   }
 }
 bool closed(int i){
   vector<uint64_t> edges;
   for(T t:faces[i]){
     auto edge=[&](uint32_t a,uint32_t b){edges.push_back((uint64_t(min(a,b))<<32)|max(a,b));};
     edge(t.a,t.b);edge(t.b,t.c);edge(t.c,t.a);
   }
   sort(edges.begin(),edges.end());
   if(edges.size()%2)return false;
   for(size_t i=0;i<edges.size();i+=2)
     if(edges[i]!=edges[i+1]||(i&&edges[i-1]==edges[i]))return false;
   return true;
 }
 // Diagonal rays avoid the axes of symmetry. Reject ambiguous hits.
 int parity(int i,V c,V d){
   int n=0;
   for(T t:faces[i]){
     V a=points[t.a]-c,b=points[t.b]-c,e=points[t.c]-c;
     V h=b-a,k=e-a,g=d.cross(k);
     double det=h.dot(g);
     if(fabs(det)<1e-12)continue;
     double u=-a.dot(g)/det,v=-d.dot(a.cross(h))/det,w=-k.dot(a.cross(h))/det;
     if(w<=0||u<-1e-10||v<-1e-10||u+v>1+1e-10)continue;
     if(u<1e-10||v<1e-10||u+v>=1-1e-10)return -1;
     n++;
   }
   return n%2;
 }
 bool inside(int i,V c,V h){
   V u=lo[i],v=hi[i];
   if(u.x>=c.x-h.x||v.x<=c.x+h.x||u.y>=c.y-h.y||v.y<=c.y+h.y||u.z>=c.z-h.z||v.z<=c.z+h.z)return false;
   for(T t:faces[i]){
     V a=points[t.a]-c,b=points[t.b]-c,e=points[t.c]-c;
     auto apart=[&](V axis){
       double r=fabs(axis.x)*h.x+fabs(axis.y)*h.y+fabs(axis.z)*h.z;
       double x=a.dot(axis),y=b.dot(axis),z=e.dot(axis);
       return min({x,y,z})>r+1e-12||max({x,y,z})<-r-1e-12;
     };
     const V X{1,0,0},Y{0,1,0},Z{0,0,1};
     if(apart(X)||apart(Y)||apart(Z)||apart((b-a).cross(e-a)))continue;
     bool clear=false;
     for(V edge:{b-a,e-b,a-e})
       if(apart(edge.cross(X))||apart(edge.cross(Y))||apart(edge.cross(Z))){clear=true;break;}
     if(!clear)return false;
   }
   return true;
 }
};
struct frame {double y,z,h,w;int opposite=0;};
struct craft {string key;double len;frame bays[4];};
const craft fleet[]={
 {"sound",8400,{{-35,0,425,840},{107,0,140,725,2},{107,0,140,725,2},{-65,550,215,315,1}}},
 {"tender",2840,{{-45,0,143,275},{-45,0,143,275},{-45,0,143,275},{-45,0,75,140}}},
 {"picket",934,{{-10,0,58,64},{-10,0,58,64},{-10,0,46,64},{-3,0,19,30}}},
 {"thorn",535,{{0,0,70,70},{86,0,40,112,1},{86,0,40,112,1},{149,0,40,70,1}}},
 {"writ",1990,{{0,0,190,138},{280,0,144,170,1},{280,0,144,170,1},{304,0,120,136,1}}}
};
int main(int argc,char **argv){
 if(argc!=2)return 2;
 const double cut[]={-.326,-.114,.058,.283};
 puts("name,tier,seam,centre_x,centre_y,centre_z,height,beam,closed,component,triangles,margin_m,parity_rays,allowance_m");
 int errors=0;
 for(auto &h:fleet)for(int tier:{2,1,0}){
   shell obj;
   obj.load(string(argv[1])+"/"+h.key+to_string(tier)+".dat");
   for(int i=0;i<4;i++){
     frame g=h.bays[i];
     for(int side:{1,-1}){
       if(side<0&&!g.opposite)continue;
       if(side<0&&g.opposite==2)g={-237,0,110,725};
       V c{cut[i]*h.len,g.y*(g.opposite==1&&g.z==0?side:1),g.z*side};
       V half{.035*h.len,g.h/2,g.w/2};
       int best=-1,hits=0;double gap=-1;bool ok=false;
       for(int j=0;j<int(obj.faces.size());j++){
         if(!obj.inside(j,c,{0,0,0}))continue;
         int success=0;
         for(V d:vector<V>{{1,.134529,-.267148},{-.456947,.417957,1},{.2425,.85648,-.59},{-.1134152,-.569,.852}}){
           success+=obj.parity(j,c,d)==1;
           success+=obj.parity(j,c,d*-1)==1;
         }
         if(success<5)continue;
         bool closed=obj.closed(j);
         double a=-min({half.x,half.y,half.z}),b=h.len;
         for(int step=0;step<30;step++){
           double mid=(a+b)/2;
           if(obj.inside(j,c,half+V{mid,mid,mid}))a=mid;
           else b=mid;
         }
         if((best<0)||(a>0&&gap<=0)||(((closed&&!ok)||(closed==ok&&a>gap))&&(gap<=0||a>0))){
           gap=a;best=j;ok=closed;hits=success;
         }
       }
       // Bound each known excavation separately. For launch and traction
       // corridors use swept outer boxes. For the annular cutter clearance
       // use the largest circumradius plus the finite axial range.
       double allowance=h.len;
       auto avoid=[&](V o,V e){
         V d=c-o;
         allowance=min(allowance,max({abs(d.x)-half.x-e.x,abs(d.y)-half.y-e.y,abs(d.z)-half.z-e.z}));
       };
       if(h.key=="sound"){
         for(int f:{-1,1}){
           for(int b=0;b<12;b++)
             avoid({-2302+278.854*b,-74.872,634.*f},{74.,48.,567.});
           avoid({-2700,-90,680.*f},{161.,7.,91.});
           avoid({2700,90,680.*f},{161.,7.,91.});
         }
         avoid({-830,0,0},{161.,7.,91.});
       }else if(h.key=="thorn"||h.key=="writ"){
         bool writ=h.key=="writ";
         double x=writ?2.9768:.7776,y=writ?1.6525:.6654,origin=writ?6.75:37.;
         double r=130.8*y/cos(3.141592654/16);
         for(auto line:obj.sweep){
           auto [lo,hi,rad]=line;
           avoid({(lo+hi)/2,0,0},{(hi-lo)/2,rad,rad});
         }
         avoid({x*((169.31+245.98)/2-origin),0,0},{x*(245.98-169.31)/2+.1,r+.1,r+.1});
       }
       printf("%s,%d,%d,%.3f,%.3f,%.3f,%.2f,%.2f,%d,%d,%d,%.3f,%d,%.3f\n",h.key.c_str(),tier,i+1,c.x,c.y,c.z,g.h,g.w,ok,best,best<0?0:int(obj.faces[best].size()),gap,hits,allowance);
       bool machined=h.key=="sound"||(tier>=1&&(h.key=="thorn"||h.key=="writ")&&i>=2);
       errors+=!(best>=0&&gap>.1&&allowance>.1&&(ok||machined));fflush(stdout);
     }
   }
 }
 return errors>0;
}
