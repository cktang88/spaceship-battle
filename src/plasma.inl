#pragma once
#include "deflection.inl"
const V ICE(.291f,.669f,1.f),FLAME(1.f,.258f,.063f),BRASS(1,.49f,.17f),MILK(.827f,.94f,1.f),VIOLET(.481f,.43f,1);
struct Skin {
    V p,rad;
    M r;
    V pole;
    float age,react,bias=0;
    V color=ICE;
    float heal=1.f;
    // Thin, ellipsoidal sheet. Opening and closing edges have different speeds.
    // The defect, traveling normal wave and returning seam move independently.
    void composite(V o,V d,float depth,V &light,float px)const{
        V a=transpose(r)*(o-p)/rad,b=transpose(r)*d/rad;
        float b2=dot(b,b),c=dot(a,b),k=c*c-b2*(dot(a,a)-1);
        if(k<=0)return;
        float t=(-c-sqrtf(k))/b2;
        if(t<0)t=(-c+sqrtf(k))/b2;
        if(t<=0||t>depth)return;
        V sphere=unit(a+b*t);
        float incidence=std::abs(dot(r*unit(sphere/rad),d));
        float e=1-incidence;
        float phi=length(sphere-pole);
        float pixel=px*t/std::max(.04f,rad.y);
        float front=age*.951f;
        float gap=(.09f+.34f*ramp(-.02f,.94f,age))*ramp(4.9f,1.22f,age*heal);
        float maxreach=std::max(gap+.62f,front+.29f);
        float amp=ramp(maxreach,maxreach-.21f,phi);
        float life=env(age,-.08f,.13f,4.52f,1.71f);
        if(amp*life<.001f&&e<.415f&&bias<.01f)return;
        V q=sphere*6.f+pole*(age*.41f)+V(11.3f,41.7f,-7.36f);
        float low=fb3(q,3);
        float high=fb3(q*4.f+V(low*2.71f),3);
        float warp=phi+.18f*low+.068f*high;
        float w=warp-front;
        float x=warp-gap;
        float rim=expf(-std::abs(w)/(pixel+.018f));
        float tide=ramp(.19f,-.038f,w)*ramp(-.51f,-.09f,w);
        float repair=expf(-std::abs(x)/(pixel+.024f+.009f*low));
        float crackle=expf(-std::abs(high+.11f*low+.041f*sinf(age*3))/(.016f+pixel));
        float arcs=expf(-std::abs(low+.24f*high)/(.019f+pixel));
        float outside=ramp(-.05f,.036f,x);
        float bridge=life*amp*(.06f+.52f*crackle+.4f*arcs)*ramp(.87f,.027f,phi)*ramp(1.4f,4.1f,age);
        V hue=mix(color,V(.128,.591,.702),sat(.47f+.8f*low));
        float haze=(.009f+.26f*fifth(e))*(.36f+low+.65f*high)*(.81f+crackle*.79f);
        float bright=bias*(.009f+std::max(0.f,haze));
        bright+=life*amp*(outside*(.038f*tide+.46f*rim+.21f*crackle*tide)+bridge+.025f*outside*arcs);
        bright+=life*sq(e)*outside*(.33f*arcs+.077f);
        V edge=mix(V(1,.508,.215),MILK,ramp(.58f,2.85f,age));
        V glow=hue*bright+edge*life*amp*repair*(.49f+.9f*arcs+.87f*crackle);
        glow+=MILK*life*expf(-phi*phi*15)*expf(-age*4.f)*5.3f;
        light+=glow*react;
    }
};
struct Plasma {
    V center;
    float radius,age;
    V heat;
    float energy;
    int seed;
    // Thin expanding photosphere with a receding, optically thick core. Larger
    // bits have their own physical transforms and are traced separately.
    void mixInto(V o,V d,float depth,V &color,float &through)const{
        V s=center-o;
        float z=dot(s,d);
        if(z<0||z>depth+radius)return;
        V q=(d*z-s)/radius;float r=length2(q);
        if(r>=1.f)return;
        float h=sqrtf(1.f-r);
        if(depth<z-h*radius)return;
        float visible=ramp(z-h*radius,z+h*radius,depth);
        V p=q-d*(h*.53f);
        float t=age;
        float scale=2.78f+.48f*std::min(3.f,t);
        V warm=V(seed%37,seed%13,seed%71);
        float v=fb3(p*scale+warm+t*.25f,4);
        float u=fb3(p*scale*2.48f+warm-v*1.49f-t*.18f,3);
        float w=fb3(p*scale*6.7f+warm+(u+v)*2.2f,3);
        float rho=sqrtf(r)*(.95f+u*.32f+v*.29f)+.34f*v+.18f*w;
        float ds=std::abs(rho-(.52f+.16f*ramp(.0,.38,t)));
        float shell=expf(-ds*(7.4f+2*t));
        float life=expf(-1.35f*t),gas=expf(-.36f*t);
        float expo=std::max(.004f,.87f+v*1.3f+u*.83f+w*.49f);
        float core=expf(-r*(3.2f+3.7f*t))*(.33f+life);
        float brightness=(core*5.5f*life+shell*expo*1.7f+std::max(.0f,1-rho*1.82f))*life*energy*
            (1.6f*expo*expo)*ramp(1,.37,r)*(.32f+.68f*visible);
        float white=ramp(.25f,5.9f,brightness);
        V emission=mix(heat*V(1,.63f,.46f),mix(heat,ONE,.778f),white);
        float opacity=sat((shell*.61f+core*.7f+expo*.18f)*gas*visible*ramp(1,.47,r));
        V dust=V(.012f,.011f,.009f)*expo+.004f;
        color=mix(color,dust,opacity)+emission*brightness;
        through*=1-opacity;
    }
};
struct Streak{
    V a,b,color;
    float radius,tip=1,feather=.25f;
};
struct Spray {
    vector<Streak> trails;
    void line(V a,V b,V color,float w,float tip=1.f,float falloff=.25f){
        if(w>1e-8f&&maxi(color)>.00003f)trails.push_back({a,b,color,w,tip,falloff});
    }
    void point(V a,V color,float w){line(a,a,color,w,1,.9);}
    void shell(V p,V axis,float radius,V color,float w,int n=120,float start=0,float end=TAU){
        auto A=orient(axis);
        V last=p+(A[1]*cosf(start)+A[2]*sinf(start))*radius;
        for(int j=1;j<=n;++j){
            float a=mix(start,end,float(j)/n);
            V v=p+(A[1]*cosf(a)+A[2]*sinf(a))*radius;
            line(last,v,color,w);
            last=v;
        }
    }
    // A broad point return can occupy a quarter-million pixels. For the
    // two radial Gaussians, factor the exponent into column and row terms.
    // Keep the per-pixel cutoff, occlusion and insertion order of the direct
    // path. A straight streak, including an end-on one, still uses depth
    // interpolation below unless both projected endpoints coincide in 3D.
    struct AxisWeight {float x2,narrow,wide;};
    vector<AxisWeight> weights;
    static AxisWeight lobes(float delta,float inv){
        float x2=delta*delta;
        return {x2,expf((-2.88f*inv)*x2),expf((-1.25f*inv)*x2)};
    }
    void cloud(Image& im,const vector<float>& depth,const Streak &q,V2 begin,
               float z,float broad,float margin,V rgb){
        int left=std::max(0,int(begin.x-margin)),right=std::min(im.w-1,int(begin.x+margin));
        int top=std::max(0,int(begin.y-margin)),bottom=std::min(im.h-1,int(begin.y+margin));
        if(left>right||top>bottom)return;
        const int width=right-left+1;
        if(weights.size()<size_t(width))weights.resize(width);
        float core=broad*broad+.291f,inv=1.f/core;
        float gain=broad/sqrtf(core);
        V color=glm::max(rgb,O)*(gain*gain);
        float near=1.f/(1.f/z),forward=q.radius*1.4f;
        for(int i=0;i<width;i++)weights[i]=lobes(left+i-begin.x,inv);
        for(int j=top;j<=bottom;j++){
            auto row=lobes(j-begin.y,inv);
            if(row.x2*inv>10.f)continue;
            const int k=j*im.w+left;
            const float a=(1.f-q.feather)*row.narrow,b=q.feather*row.wide;
            for(int i=0;i<width;i++){
                auto col=weights[i];
                if((row.x2+col.x2)*inv>10.f||depth[k+i]+forward<near)continue;
                im.p[k+i]+=color*(a*col.narrow+b*col.wide);
            }
        }
    }
    // Single-writer, depth-tested film splats. Rays for surfaces and plasma have
    // already contributed to the same floating point exposure.
    void expose(Image &im,const Camera &cam,const vector<float> &depth,const vector<Singularity> &wells,V2 offset,const vector<Distortion> &shifts={}){
        const bool fast=!std::getenv("TARE_DIRECT_GLOW");
        for(auto &q:trails){
            V a=q.a,b=q.b;V color=q.color;
            float za=dot(a-cam.p,cam.f),zb=dot(b-cam.p,cam.f);
            float near=.006f;
            if(za<near&&zb<near)continue;
            if(za<near)a=mix(a,b,lin(za,zb,near));
            if(zb<near)b=mix(a,b,lin(za,zb,near));
            // Direct image of a light behind the displaced horizon.
            for(auto &hole:wells){
                V v=hole.p-cam.p;float l=length(v);
                float z=dot(a-cam.p,v/l),dz=z-l;
                if(dz<-.621f*hole.radius)continue;
                V delta=(a-cam.p)*(l/std::max(z,.001f))-v;
                float u=length(delta)/hole.radius;
                if(u>7.f)continue;
                color*=ramp(.941f,1.064f,u);
                if(dz<0)continue;
                V off=unit(delta)*hole.radius*ramp(7,2,u)*(.68f/std::max(.56f,u))*std::min(1.f,dz/hole.radius);
                a+=off;b+=off;
            }
            if(!shifts.empty()){
                auto aa=deflection::apparent(cam,a,shifts);
                auto bb=length2(b-a)<1.e-13f?aa:deflection::apparent(cam,b,shifts);
                // Do not join distinct branches across a caustic.
                float stretch=length(bb.world-aa.world)/(length(b-a)+3.f*q.radius+1.e-6f);
                color*=std::min(aa.weight,bb.weight)*ramp(5.f,2.f,stretch);
                a=aa.world;b=bb.world;
            }
            if(maxi(color)<.0001f)continue;
            V p=cam.proj(a),s=cam.proj(b);
            float footprint=q.radius/cam.px;
            float radius=std::min(footprint/std::max(.001f,std::min(p.z,s.z)),im.w*.126f);
            float margin=2.f+3.2f*radius;
            V2 begin=V2(p)-offset,finish=V2(s)-offset;
            if(std::min(begin.x,finish.x)>im.w+margin||std::max(begin.x,finish.x)<-margin||
               std::min(begin.y,finish.y)>im.h+margin||std::max(begin.y,finish.y)<-margin)continue;
            V2 e=finish-begin;
            float l2=length2(e),inv=1.f/std::max(l2,.00001f);
            if(fast&&l2==0.f&&p.z==s.z&&radius>2.9f){
                cloud(im,depth,q,begin,p.z,std::min(radius,footprint*(1.f/p.z)),margin,color);
                continue;
            }
            float across=l2<1e-10f?margin:1.42f*margin;
            bool vert=std::abs(e.y)>std::abs(e.x);
            int m=vert?1:0,k=1-m;
            int na=m?im.h:im.w,nb=m?im.w:im.h;
            int lo=std::max(0,int(std::min(begin[m],finish[m])-margin));
            int hi=std::min(na-1,int(std::max(begin[m],finish[m])+margin));
            float dz=1.f/s.z-1.f/p.z;
            float sl=std::abs(e[m])>.001f?e[k]/e[m]:0;
            for(int j=lo;j<=hi;j++){
                float along=j-begin[m];
                float ctr=begin[k]+sl*along;
                int beg=std::max(0,int(ctr-across));
                int end=std::min(nb-1,int(ctr+across));
                for(int i=beg;i<=end;i++){
                    V2 delta;delta[m]=along;delta[k]=i-begin[k];
                    float u=sat(dot(delta,e)*inv);
                    float dist=length2(delta-u*e);
                    float invZ=1.f/p.z+dz*u;
                    float z=1.f/invZ;
                    float fil=std::min(radius,footprint*invZ);
                    float taper=mix(1.f,q.tip,u);
                    float w=fil*(.31f+.69f*taper);
                    float core=w*w+.291f;
                    float v=dist/core;
                    if(v>10)continue;
                    int idx=m?j*im.w+i:i*im.w+j;
                    if(depth[idx]+q.radius*1.4f<z)continue;
                    float cover=w/std::sqrt(core);
                    float energy=(1-q.feather)*expf(-2.88f*v)+q.feather*expf(-1.25f*v);
                    color=glm::max(color,O);
                    im.p[idx]+=color*(energy*taper*cover*(l2>.29f?1.f:cover));
                }
            }
        }
    }
};
