#pragma once
#include "core.hpp"
#if defined(__unix__) && !defined(TARE_DISABLE_MMAP)
#include <sys/mman.h>
#include <fcntl.h>
#include <unistd.h>
#include <sys/stat.h>
#endif
inline float noise(float x){
    int i=int(floorf(x));return mix(cell(i,0),cell(i+1,0),sc(x-i));
}
inline float n2(float x,float y){
    int i=int(floorf(x)),j=int(floorf(y));float u=sc(x-i),v=sc(y-j);
    return mix(mix(cell(i,j),cell(i+1,j),u),mix(cell(i,j+1),cell(i+1,j+1),u),v);
}
inline float n2(V2 p){return n2(p.x,p.y);}
inline float n3(V p){
    V f=floor(p);V a=p-f;V b=a*a*(3.f-2.f*a);
    int x=int(f.x),y=int(f.y),z=int(f.z);
    float s=mix(mix(cell(x,y,z),cell(x+1,y,z),b.x),mix(cell(x,y+1,z),cell(x+1,y+1,z),b.x),b.y);
    float t=mix(mix(cell(x,y,z+1),cell(x+1,y,z+1),b.x),mix(cell(x,y+1,z+1),cell(x+1,y+1,z+1),b.x),b.y);
    return mix(s,t,b.z);
}
inline float fb(V2 p,int n=5){
    float a=.58f,g=0;
    for(int j=0;j<n;j++){g+=a*(n2(p)-.5f);p=V2(1.742f*p.x+.991f*p.y+183.12f,-.991f*p.x+1.742f*p.y+32.7f);a*=.542f;}
    return g;
}
inline float fb3(V p,int n=5){
    float a=.58f,g=0;for(int i=0;i<n;i++){g+=a*(n3(p)-.5f);p=p*2.13f+V(37.7,71.1,22.1);a*=.52f;}return g;
}
inline uint fastseed(float x){uint a;memcpy(&a,&x,4);return h32(a);}
template<class T> struct Buffer{
 // The static maps all come from immutable files. Four worker processes can
 // share the OS page cache. A computed buffer (e.g. bending) is private.
 shared_ptr<T[]> data;
 int w=0,h=0;
 void allocate(int width,int height){
    w=width;h=height;data.reset(new T[size_t(w)*h]());
 }
 void load(string name,int width,int height){
    w=width;h=height;
    const size_t bytes=size_t(w)*h*sizeof(T);
    auto path="workshop/maps/"+name;
#if defined(__unix__) && !defined(TARE_DISABLE_MMAP)
    int fd=::open(path.c_str(),O_RDONLY);
    if(fd>=0){
        struct stat st;
        if(fstat(fd,&st)==0&&size_t(st.st_size)==bytes){
            void *q=::mmap(nullptr,bytes,PROT_READ,MAP_SHARED,fd,0);
            if(q!=MAP_FAILED){
                ::close(fd);
                data=shared_ptr<T[]>(static_cast<T*>(q),[bytes](T* v){::munmap(v,bytes);});
                return;
            }
        }
        ::close(fd);
    }
#endif
    data.reset(new T[size_t(w)*h]);
    ifstream f(path,ios::binary);
    if(!f.read((char*)data.get(),bytes))throw runtime_error("Missing map "+name);
 }
 T& xy(int i,int j){return data.get()[size_t(w)*j+i];}
 const T& xy(int i,int j)const{return data.get()[size_t(w)*j+i];}
 T get(float x,float y)const{
    // u periodic, v clamped
    int i0=int(floorf(x)),j0=int(floorf(y));
    float u=x-i0,v=y-j0;
    i0=i0>=w?i0-w:i0<0?i0+w:i0;j0=std::clamp(j0,0,h-2);
    int j1=j0+1,i1=i0+1==w?0:i0+1;
    return mix(mix(xy(i0,j0),xy(i1,j0),u),mix(xy(i0,j1),xy(i1,j1),u),v);
 }
 T polar(V d)const{
    float a=atan2f(d.x,-d.z),b=asinf(std::clamp(d.y,-1.f,1.f));
    return get((.5f+a/TAU)*w,(.5f-b/PI)*h);
 }
};
