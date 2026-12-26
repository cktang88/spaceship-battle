#pragma once
#include "noise.hpp"
// Camera-relative celestial intersection shader. Angular separations are stable
// over the deliberately small (~200 km) battle volume. Radius 1 is 60,000 km.
struct Sky{
    Buffer<V> stars,moon,cloud;
    V sun=unit(V(-.38,.90,-.18));
    V solar=V(1.48f,1.29f,1.103f);
    V center=unit(V(-.185,-.373,-.906))*2.49f;
    V pole=unit(V(.182,.976,-.12));
    V rock=unit(V(-.429,.077,-.88));
    V other=unit(V(.913,-.072,-.389));
    V warmth=V(1);
    M band=rz(.38f)*rx(-.057f)*ry(.307f),spin=ry(PI+.31f)*rz(.2f)*rx(.16f);
    float clock=0,starlight=.00059f,giant=1,day=1;
    bool arrival=false;
    float starRadius()const{return arrival?.00120f:.00339f;}
    vector<float> rings;
    vector<vector<float>> ringlod;
    void load(){
        stars.load("sky.f",8192,4096);moon.load("moon.f",5760,2880);cloud.load("giant.f",8192,4096);
        // Physical radial optical depth, subsequently viewed at arbitrary incidence.
        int N=32768;
        rings.resize(N);
        for(int i=0;i<N;i++){
            float r=float(i)/N, x=1+r*1.83f;
            float g=noise(x*85)*.29f+noise(x*240)*.31f+noise(431*x)*.32f+noise(990*x)*.22f+noise(3467*x)*.16f+noise(x*11870)*.29f;
            float w=.018f*ramp(1.16,1.25,x)*ramp(1.41,1.35,x)
               +.106f*ramp(1.316,1.317,x)*ramp(1.597,1.595,x)
               +.517f*ramp(1.612,1.613,x)*ramp(1.876,1.875,x)
               +.249f*ramp(1.937,1.938,x)*ramp(2.226,2.225,x)
               +.038f*ramp(2.24,2.259,x)*ramp(2.307,2.299,x)
               +.025f*ramp(2.38,2.412,x)*ramp(2.786,2.45,x);
            for(float at:{1.465f,1.502f,1.628f,1.818f,1.87f,1.996f,2.214f,2.247f}){
                w*=1-.93f*ramp(.0055f,.0008f,std::abs(at-x));
            }
            for(float at:{1.303f,1.424f,1.548f,1.616f,1.889f,1.912f,2.021f,2.342f,2.41f}){
                w+=.21f*expf(-sq((at-x)*573.f));
            }
            // The maintenance patrol clears both nodes of the inclined port orbit.
            w*=ramp(.002f,.003f,std::abs(x-2.49f));
            rings[i]=w*(.18f+g*g*1.07f);
        }
        ringlod.clear();ringlod.push_back(rings);
        while(ringlod.back().size()>2){
            auto &v=ringlod.back();vector<float> next(v.size()/2);
            for(int i=0;i<(int)next.size();i++)next[i]=(v[2*i]+v[2*i+1])*.5f;
            ringlod.push_back(std::move(next));
        }
    }
    float density(float x,float footprint)const{
        if(x<=1||x>=2.8299f)return 0;
        float a=(x-1)*(32768/1.83f),k=footprint*(32768/1.83f);
        int l=std::clamp(ilogbf(std::max(1.f,k)),0,12);
        float q=a/(1<<l);
        auto &s=ringlod[l];
        int j=std::min(int(q),int(s.size())-2);
        return mix(s[j],s[j+1],sat(q-j));
    }
    V smallPlanet(V d,V c,float radius)const{
        V v=d*dot(d,c)-c;
        float f=dot(v,v);
        if(f>radius*radius||dot(d,c)<=0)return V(-1);
        V n=(v-d*sqrtf(std::max(0.f,radius*radius-f)))/radius;
        M q=ry(1.414f)*rx(-.51f);
        V sample=moon.polar(q*n);
        V e=unit(cross(n,transpose(q)*Y));
        V b=unit(cross(n,e));
        V N=unit(n-1.04f*(e*sample.x+b*sample.y));
        float dl=dot(n,sun),a=std::max(.0f,dot(N,sun))*ramp(-.055f,.037f,dl);
        float base=.031f*powf(std::max(.05f,sample.z)*1.45f,2.08f);
        float back=sat(dot(n,unit(center)));
        V glow=.014f*back*V(.51,.76,1);
        return base*(solar*V(.95f,.98f,1.02f)*a+.0005f+glow);
    }
    V night(V d)const{
        V st=stars.polar(band*d);
        float a=dot(st,V(.27,.65,.08));
        // Daylight exposure. Retain only the bright cores of the HDR sky.
        float w=.235f+.58f*ramp(.012f,.135f,a);
        V out=st*V(.88f,.966f,1.04f)*w*starlight;
        float sunang=length(d-sun);
        if(sunang<.45f){
            float r=sunang;
            float corona=.0000032f/(r*r+.000012f)*ramp(.39,.048,r);
            float diffuse=.000046f*expf(-r*19.f);
            float edge=starRadius();
            float disc=1950*ramp(edge+.00037f,edge-.00037f,r);
            out+=solar*day*(disc+corona+diffuse);
        }
        return out;
    }
    V view(V d,float da)const{
        if(arrival){
            V moons=smallPlanet(d,unit(V(.975,.092,-.227)),.107f);
            return moons.x>=0?moons:night(d);
        }
        float pv=dot(center,d);
        float b2=dot(center,center)-pv*pv;
        if(pv<0)b2=8.f;
        bool planet=b2<=1.f;
        float hit=1e5f;
        V c(0);
        float pn=dot(center,pole),ang=dot(d,pole);
        if(planet){
            float alt=sqrtf(std::max(.0f,1.f-b2));
            hit=pv-alt;
            V n=unit(hit*d-center);
            float ld=dot(n,sun);
            float daylit=ramp(-.095f,.17f,ld);
            V nd=spin*n;
            V tex=cloud.polar(nd);
            float mask=1;
            float t=-dot(n,pole)/dot(sun,pole);
            if(t>0){
                float den=density(length(n+t*sun),.0036f+da*3);
                mask=expf(-den/std::max(.1f,std::abs(dot(sun,pole))));
            }
            float horizon=expf(-alt*6.3f);
            float scatter=powf(std::max(ld+.06f,0.f),.79f);
            V indirect=V(.004,.008,.014)*(.43f+.095f*std::max(dot(n,-Y),0.f));
            c=tex*(indirect+solar*scatter*mask*daylit*.69f);
            c+=V(.027,.066,.127)*horizon*(.09f+daylit*.91f)*(.28f+.72f*mask);
            // Grazing path through a second, narrow stratum near the limb
            c+=V(.19,.39,.65)*expf(-alt*17.f)*(.029f+1.5f*daylit);
            c+=V(.015,.029,.045)*daylit*scatter*.31f;
            c*=giant;
        }else{
            c=night(d);
            if(b2<1.26f){
                float alt=sqrtf(b2)-1;
                V n=unit(d*pv-center);
                float ld=dot(n,sun);
                float daylit=ramp(-.155f,.28f,ld);
                // Radius 60,000 km. For a 2.3 g/mol H2-He mix at about 210 K
                // and g = 17.1 m/s², H = RT/(mu g) = 44.4 km. At the
                // tangent a thin exponential column falls as exp(-h/H).
                // A fainter warm 475 K stratosphere has H close to 100 km.
                // Broader scattering, if any, belongs in the lens model.
                c+=giant*(.015f+daylit)*(V(.17f,.32f,.61f)*expf(-alt*1351.f)+
                     V(.035f,.075f,.132f)*expf(-alt*600.f));
            }
        }
        // Planetary rings account for planet occlusion, shadow cone, incidence
        // and the enhanced forward lobe of micron-sized ice.
        if(std::abs(ang)>.00001f){
            float k=pn/ang;
            if(k>0&&k<hit){
                V q=d*k-center;
                float r=length(q);
                float mu=std::abs(ang);
                float tau=density(r,da*.55f*k/(.15f+mu));
                if(tau>0){
                    float shade=dot(q,sun)<0?ramp(.972f,1.021f,length(cross(q,sun))):1.f;
                    float alpha=1-expf(-tau/mu);
                    float glow=1.f/(1.052f-dot(sun,d));
                    float cover=.87f+.19f*noise(r*97);
                    float frac=dot(sun,pole)*pn<=0?1.f:.48f;
                    V ice=mix(V(.325,.298,.275),V(.25,.291,.323),ramp(1.91f,2.56f,r));
                    V l=ice*solar*cover*(.32f+glow*.079f+.008f*glow*glow)*frac*(.062f+.938f*shade);
                    c=mix(c,l,alpha);
                }
            }
        }
        if(dot(d,rock)>.996f){V m=smallPlanet(d,rock,.046f);if(m.x>=0)c=m;}
        if(dot(d,other)>.994f){V m=smallPlanet(d,other,.085f);if(m.x>=0)c=m;}
        return c;
    }
};
