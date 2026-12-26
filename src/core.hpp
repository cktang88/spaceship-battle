#pragma once
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/quaternion.hpp>
#include <glm/gtx/norm.hpp>
#include <glm/gtx/component_wise.hpp>
#include <array>
#include <algorithm>
#include <chrono>
#include <numeric>
#include <functional>
#include <cstdint>
#include <cmath>
#include <vector>
#include <deque>
#include <string>
#include <random>
#include <iostream>
#include <sstream>
#include <iomanip>
#include <fstream>
#include <map>
#include <unordered_map>
#include <memory>
#include <string_view>
#include <cassert>
#include <cstdlib>
#include <cstring>
#include <filesystem>
using namespace std;
using namespace glm;
using glm::min,glm::max,glm::abs,glm::clamp;
using V=vec3; using V2=vec2; using M=mat3;
constexpr float PI=3.14159265f, TAU=2*PI, DEG=PI/180.f;
const V X(1,0,0),Y(0,1,0),Z(0,0,1),O(0),ONE(1);
inline V v(float x){return V(x);}
inline float sat(float a){return std::clamp(a,0.f,1.f);}
inline V sat(V a){return glm::clamp(a,O,ONE);}
inline float lin(float a,float b,float x){return sat((x-a)/(b-a));}
inline float sc(float x){return x*x*(3-2*x);}
inline float ramp(float a,float b,float x){return sc(lin(a,b,x));}
inline float env(float t,float on,float attack,float end,float tail){return ramp(on,on+attack,t)*ramp(end+tail,end,t);}
inline float sq(float a){return a*a;}
inline float cube(float a){return a*a*a;}
inline float fifth(float a){float b=a*a;return b*b*a;}
inline float maxi(V v){return std::max({v.x,v.y,v.z});}
inline float luma(V c){return dot(c,V(.2126,.7152,.0722));}
inline V unit(V d,V fallback=X){float l=dot(d,d);return l>1e-16f?d*(1.f/sqrtf(l)):fallback;}
inline V2 unit(V2 d){float l=dot(d,d);return l>1e-16f?d*(1.f/sqrtf(l)):V2(0);}
inline M rot(V a,float r){return mat3_cast(angleAxis(r,a));}
inline M rx(float a){return M(X,V(0,cosf(a),sinf(a)),V(0,-sinf(a),cosf(a)));}
inline M ry(float a){return M(V(cosf(a),0,-sinf(a)),Y,V(sinf(a),0,cosf(a)));}
inline M rz(float a){return M(V(cosf(a),sinf(a),0),V(-sinf(a),cosf(a),0),Z);}
inline M orient(V f,V up=Y){
 f=unit(f); V w=unit(cross(f,up),unit(cross(f,Z),X));return M(f,cross(w,f),w);
}
const M I(1);
inline uint h32(uint x){x^=x>>16;x*=0x7feb352du;x^=x>>15;x*=0x846ca68bu;return x^(x>>16);}
inline float rnd(uint id){return (h32(id)>>8)*(1.f/16777216.f);}
inline float cell(int x,int y,int z=0){return rnd(x*132517u+y*7191773u+z*195328593u);}
struct Seed{
 uint state;
 Seed(uint s=558931):state(s){}
 float u(){return rnd((state+=0x9e3779b9u));}
 float s(){return 2*u()-1;}
 float range(float lo,float hi){return mix(lo,hi,u());}
 int n(int count){return std::min(int(u()*count),count-1);}
 V vec(){float a=s(),b=s(),c=s();return V(a,b,c);}
 V dir(){float a=TAU*u(),z=s(),r=sqrtf(1.f-z*z);return V(cosf(a)*r,sinf(a)*r,z);}
};
struct Watch{
 using T=chrono::steady_clock;
 T::time_point a=T::now();
 double elapsed(){return chrono::duration<double>(T::now()-a).count();}
};
inline V hex(unsigned c){return V((c>>16)&255,(c>>8)&255,c&255)/255.f;}
inline V srgb(unsigned c){return pow(hex(c),V(2.2f));}
struct Pose{
 V p=O;M r=I;
 V at(V v) const{return p+r*v;}
 Pose then(const Pose &t)const{return {p+r*t.p,r*t.r};}
 Pose pivot(V axis,float angle,V o=O)const{M m=rot(axis,angle);return then({o-m*o,m});}
};
inline array<string,11> hullKeys={"sound","tender","picket","needle","pod","ark","judge","writ","thorn","razor","gate"};
enum Hull{SOUND,TENDER,PICKET,NEEDLE,POD,ARK,JUDGE,WRIT,THORN,RAZOR,GATE,CRADLE,SHARD,HAIL,SLIVER,RELAY,SHUTTER,LIP,EYE,SLAT0,SLAT1,SLAT2,SLAT3,SLAT4,SLAT5,PACK,SHEPHERD,VISITOR,NHULL};
inline string key(int h){if(h<11)return hullKeys[h];return array<string,17>{"dock","rock","hail","sliver","buoy","shutter","lip","eye","shut-0","shut-1","shut-2","shut-3","shut-4","shut-5","cage","shepherd","visitor"}[h-11];}
inline int hullid(string name){for(int j=0;j<NHULL;++j)if(key(j)==name)return j;throw runtime_error("No such hull "+name);}
inline const V bounds[NHULL]={
 {8.4,1.42,2.62},{2.84,.516,1.1},{.934,.234,.304},{.038,.009,.026},{.172,.062,.064},{3.28,.994,.994},
 {3.58,5.46,1.74},{1.99,1.56,.51},{.535,.68,.235},{.03,.032,.015},{4.12,33.5,33.5},
 {5.1,3.5,6.3},{.145,.086,.097},{.048,.1,.054},{.117,.021,.031},{.49,.45,.42},
 {.185,2.911,5.81},{.19,.036,.013},{.265,.387,.387},
 {.162,1.969,.508},{.162,1.969,1.02},{.162,1.969,1.528},{.162,1.969,2.031},{.162,1.969,2.541},{.162,1.969,3.049},
 {2.916,.379,.379},{17.936,13.063,16.216},{4.703,3.715,3.884}
};
enum Material{IRON,STEEL,TITANIUM,WHITE,BONE,BLACK,INK,COPPER,GOLD,ORANGE,RUST,GRILLE,RADIATOR,GLASS,FROST,STONE,CHAR,SEAM,
    COLD,BLUE,EMBER,RED,AMBER,LAMP,FURNACE,ARC,QUIET,HALO,NMAT};
struct Finish{
 unsigned color;float metal,rough;V glow=O;
};
inline const Finish finishes[NMAT]={
 // Historical shop names identify optical finish slots. For example the
 // STEEL slot is a medium-grey ceramic, not a patch of exposed steel.
 {0x383f47,0,.448},{0x616b74,0,.402},{0x91989c,0,.341},{0xdfded5,0,.464},{0xbbb9ad,0,.428},{0x191c22,0,.484},
 {0x222934,0,.389},{0x9b6241,.78,.338},{0xe9ab55,.80,.329},{0xc65529,0,.518},{0x773826,0,.49},{0x29282d,0,.56},
 {0x372e2c,0,.53},{0x0f2026,0,.11},{0xb7c5c6,0,.49},{0x4a4748,0,.89},{0x211d1b,0,.78},{0x090b10,0,.65},
 {0x7395ac,.63,.38,V(10,22,38)},{0xaccadd,.63,.35,V(72,139,202)},
 {0xd76a27,.54,.4,V(125,33,5)},{0xe13112,.32,.33,V(38,2.8,.42)},{0xf7882f,.32,.37,V(22,7.5,.86)},
 {0xd3d4d6,.21,.45,V(23,26,27)},{0x802820,.48,.44,V(2.35,.295,.032)},
 {0xadcacc,.38,.38,V(63,90,92)},{0x394748,.4,.32,V(.22,.41,.44)},{0x93a7a9,.3,.27,V(3.2,6,6.4)}
};
enum Motion{FIXED,COIL,COUNTER,YAW,TILT,FLAP,REEL};
struct Tri{uint a,b,c;};
struct Paint{
 uint16_t m; uint16_t tint; 
 float v() const{return tint/32768.f;}
 Paint(int mat=0,float t=1):m(mat),tint(uint16_t(std::clamp(int(t*32768.f),0,65535))){}
};
struct Mesh{
 Motion drive=FIXED;V axle=X,pivot=O;
 float speed=0;
 vector<V> p;
 vector<Tri> t;
 vector<Paint> col;
 V lo=V(1e10),hi=V(-1e10);
 int push(V a){p.push_back(a);return int(p.size())-1;}
 void tri(int a,int b,int c,Paint d){
    if(length2(cross(p[b]-p[a],p[c]-p[a]))<1e-17f)return;
    t.push_back({uint(a),uint(b),uint(c)});col.push_back(d);
 }
 void quad(int a,int b,int c,int d,Paint m){tri(a,b,c,m);tri(c,d,a,m);}
 void limits(){lo=V(1e10);hi=-lo;for(V q:p){lo=glm::min(lo,q);hi=glm::max(hi,q);}}
};
struct HullData{
 vector<Mesh> parts;
 V sketchScale=ONE,sketchOrigin=O;
 V at(V q)const{return (q-sketchOrigin)*sketchScale;}
 size_t count()const{size_t c=0;for(auto &p:parts)c+=p.t.size();return c;}
 void fit(V dims){
   V lo(1e10),hi(-1e10);
   for(auto &m:parts){m.limits();lo=glm::min(lo,m.lo);hi=glm::max(hi,m.hi);}
   sketchOrigin=(lo+hi)*.5f;sketchScale=dims/(hi-lo);
   for(auto &m:parts){for(V &q:m.p)q=at(q);m.pivot=at(m.pivot);m.limits();}
 }
};
inline string strip(const string &s){int i=s.find_first_not_of(" \t\r\n");return (i<0)?"":s.substr(i,s.find_last_not_of(" \t\r\n")-i+1);}
inline vector<string> split(const string &s,char d='|'){stringstream ss(s);string word;vector<string> a;while(getline(ss,word,d))a.push_back(strip(word));return a;}
inline string pad(int n,int width=2){stringstream ss;ss<<setfill('0')<<setw(width)<<n;return ss.str();}
