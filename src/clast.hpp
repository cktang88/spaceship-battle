#pragma once
#include "noise.hpp"

// P3. A 79 m fragment from the returning sheet. The 4.703 km parent body
// contributes the reference frame only. The broken piece has its own surface.
// A star-shaped intersection of cleavage planes, sampled with a welded cube
// sphere. All layers and discontinuities are stationary in rock coordinates.
namespace regolith {
struct Fabric{
    V seam=unit(V(.345f,-.815f,.49f));
    V trace=unit(cross(seam,Z));
    V bins=cross(seam,trace);
    float bed(V p)const{
        return dot(p,seam)+.112f*fb3(2.6f*p+V(5,9,17),4);
    }
    static float lip(float d,float scale){
        return ramp(scale,0.f,std::abs(d));
    }
    static float crack(float d,float width){
        return -.028f*lip(d,width)-.012f*lip(d,width*2.3f);
    }
    // A cutting plane through a field of irregular clasts. Height varies
    // per neighbouring block. Joints deepen while facets stay intact.
    static float blocks(V x,float size){
        V g=x*size;
        ivec3 base=floor(g);
        float a=9,b=9,f=0;
        for(int i=-1;i<=1;i++)for(int j=-1;j<=1;j++)for(int k=-1;k<=1;k++){
            ivec3 id=base+ivec3(i,j,k);
            V center=V(id)+.135f+.73f*V(cell(id.x,id.y,id.z),cell(id.z+17,id.x,id.y),cell(id.y+44,id.z,id.x));
            V d=g-center;
            float t=dot(d,d);
            if(t<a){b=a;a=t;f=cell(id.x+41,id.y,id.z-19);}
            else b=std::min(b,t);
        }
        float edge=ramp(.013f,.21f,sqrtf(b)-sqrtf(a));
        return ((.18f+.137f*f)*edge-.148f-.118f*a)/size;
    }
    float relief(V x)const{
        float w=bed(x);
        float bed1=w-.113f,bed2=w-.258f;
        float k=dot(x,trace)+.041f*fb3(6.3f*x+113.f,3);
        float z=dot(x,bins);
        float fracture=k+.21f*z+.23f*w-.3f;
        float join=k-.36f*z-.38f*w+.4f;
        float s=-.028f*ramp(.256f,.264f,w)+.042f*ramp(.106f,.119f,w)
              +.021f*ramp(-.45f,-.439f,w)+.028f*ramp(-.18f,-.156f,w);
        s+=crack(bed1,.014f)+.57f*crack(bed2,.009f)+.82f*crack(w+.45f,.012f)
           +crack(fracture,.018f)*ramp(-.61f,-.04f,w)+crack(join,.015f)*ramp(.28f,.08f,w);
        // Break regolith into coherent blocks. Interior rock faces are
        // flatter. The upper crust fragments into a finer distribution.
        float crust=ramp(-.38f,.41f,z+.25f*fb3(3.9f*x,3));
        s+=.127f*fb3(x*3.632f+19.17f,5);
        float rubble=.46f+.54f*ramp(.31f,-.11f,fb3(4.3f*x-27.3f,3));
        V q=x+.014f*V(fb3(22.7f*x,2),fb3(29.2f*x+144.f,2),fb3(x*25.3f-31.f,2));
        s+=rubble*(blocks(q,7.21f)+.713f*blocks(q+1.2f,19.6f));
        s+=(.041f+.041f*crust)*fb3(x*17.9f+2.7f,4);
        s+=.0085f*fb3(x*93.5f,2);
        return s;
    }
    float albedo(V p)const{
        float w=bed(p);
        float x=dot(p,trace),z=dot(p,bins);
        float fissure=.37f+.63f*ramp(.16f,-.14f,z-.71f*x);
        float ice=(lip(w-.141f,.021f)+.73f*lip(w+.411f,.015f)+.37f*lip(w-.278f,.02f))*fissure;
        // Recesses darkened by the actual shadow and bounce rays.
        float dark=.13f*ramp(-.18f,-.166f,w)*ramp(.133f,.091f,w);
        float grain=fb3(26.4f*p+143.f,4);
        return std::clamp(.695f-dark+.28f*fb3(5.83f*p,3)+.59f*grain+
                       ice*std::max(.0f,.91f+1.79f*grain),.28f,1.72f);
    }
};
struct Rock {
    vector<V> cuts;
    Fabric fab;
    Rock(){
        Seed gen(21796);
        cuts={{.92f,.34f,.581f},{-.194f,-1.23f,.396f},{.533f,-.693f,.91f},
             {-1.04f,.59f,-.113f},{-.29f,.236f,-1.05f},{.75f,.95f,-.152f}};
        for(int i=0;i<19;i++){
            // Advance in a fixed order on every compiler.
            float k=gen.range(.87f,1.10f);V d=gen.dir();
            cuts.push_back(d*k);
        }
        for(float s:{-1.f,1.f}){
            cuts.push_back(s*X*.69f);cuts.push_back(s*Y*.69f);cuts.push_back(s*Z*.68f);
        }
    }
    V position(V n)const{
        float k=0;
        // Polar support function of the intersected half spaces.
        for(V plane:cuts)k=std::max(k,dot(n,plane));
        V p=n/k;
        return p*(1.f+fab.relief(p));
    }
    HullData make(int n)const{
        HullData h;
        Mesh &q=h.parts.emplace_back();
        const uint axis=uint(2*n+1);
        unordered_map<uint,int> shared;
        shared.reserve(6*n*n+2);
        auto vertex=[&](ivec3 a){
            uint key=uint(a.x+n)+axis*(uint(a.y+n)+axis*uint(a.z+n));
            auto [it,created]=shared.try_emplace(key,0);
            if(created)it->second=q.push(position(unit(V(a)))*500.f);
            return it->second;
        };
        auto tri=[&](int a,int b,int c){
            V x=q.p[a],y=q.p[b],z=q.p[c];
            if(dot(x,cross(y-x,z-x))<0)std::swap(b,c);
            float value=fab.albedo((x+y+z)/1500.f);
            q.tri(a,b,c,Paint(STONE,value));
        };
        for(int f=0;f<3;f++)for(int side:{-1,1}){
            vector<int> p((n+1)*(n+1));
            for(int i=0;i<=n;i++)for(int j=0;j<=n;j++){
                ivec3 a(0);a[f]=n*side;a[(f+1)%3]=2*i-n;a[(f+2)%3]=2*j-n;
                p[i*(n+1)+j]=vertex(a);
            }
            for(int i=0;i<n;i++)for(int j=0;j<n;j++){
                int k=i*(n+1)+j;
                int a=p[k],b=p[k+1],c=p[k+n+2],d=p[k+n+1];
                if(length2(q.p[b]-q.p[d])<length2(q.p[a]-q.p[c])){
                    tri(a,b,d);tri(b,c,d);
                }else{tri(a,b,c);tri(a,c,d);}
            }
        }
        if(q.p.size()!=6u*n*n+2||q.t.size()!=12u*n*n)throw runtime_error("Broken clast seam");
        h.fit(bounds[VISITOR]);
        return h;
    }
};
}
