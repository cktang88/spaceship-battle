#pragma once
#include "heavens.inl"
struct Tile{
    float albedo,slopeX,slopeY,rgh,lamp;
    Tile operator+(Tile b)const{return {albedo+b.albedo,slopeX+b.slopeX,slopeY+b.slopeY,rgh+b.rgh,lamp+b.lamp};}
    Tile operator*(float w)const{return {albedo*w,slopeX*w,slopeY*w,rgh*w,lamp*w};}
};
struct Source{
    V p,col;float rad;
    bool occlude=true;
};
struct Textures{
    array<Buffer<Tile>,7> pl;
    Buffer<unsigned char> letters;
    array<V,NMAT> paint;
    void load(){
        for(int j=0;j<7;j++)pl[j].load("plating"+to_string(j)+".f",2048>>j,2048>>j);
        for(int i=0;i<NMAT;i++)paint[i]=srgb(finishes[i].color);
        letters.load("marks.b",2048,1024);
    }
    Tile sample(V2 uv,float footprint)const{
        int lod=std::clamp(int(log2f(1+footprint)),0,6);
        int w=pl[lod].w;
        V2 p=fract(uv)*float(w);
        int u=int(p.x),v=int(p.y),i=(u+1)&(w-1),j=(v+1)&(w-1);
        u=u&(w-1);v=v&(w-1);
        float x=fract(p.x),y=fract(p.y);
        const auto &map=pl[lod];
        return (map.xy(u,v)*(1-x)+map.xy(i,v)*x)*(1-y)+(map.xy(u,j)*(1-x)+map.xy(i,j)*x)*y;
    }
    float stencil(int slot,V2 uv)const{
        if(uv.x<=.0||uv.y<=0||uv.x>=1.f||uv.y>=1.f)return 0;
        int x=int(uv.x*2047),y=int(uv.y*127);
        return letters.xy(x,slot*128+y)/255.f;
    }
};
struct FilmLook{
    V key=V(1),bounce=V(.087,.137,.183),fill=V(.027,.039,.057);
    float shadow=.89f,fog=.00039f,glow=1,grain=1,flare=1;
    float mid=1,sat=.877f;
};
struct Lighting{
    Sky &sky;Textures &tex;Trace &tr;
    FilmLook look;
    vector<Source> sources;
    float now=0,px=0;
    int quality=1;
    V light(V p,V N,V view,V tint,float metal,float rough,V dir,V col,float soft)const{
        float nls=sat(dot(N,dir));if(nls<.0001f)return O;
        V halfv=unit(view+dir);
        float nh=sat(dot(N,halfv)),nl=sat(dot(dir,N)),nv=sat(dot(view,N))+.00001f;
        float vh=sat(dot(view,halfv));
        float a=std::max(.005f,rough*rough+soft);
        float d=a*a/sq(1+nh*nh*(a*a-1));
        float k=.5f*a;
        float g=1.f/(4*(nv*(1-k)+k)*(nl*(1-k)+k));
        V f=mix(V(.047f),tint,metal);
        f+=fifth(1-vh)*(ONE-f);
        return col*nl*(tint*(1-.67f*metal)+f*(g*d)*.56f);
    }
    V shade(V o,V d,Hit &hit,float a0,float a1,int depth=0)const{
        const auto &it=tr.items[hit.inst];const auto &obj=tr.bodies[it.body];
        V p=o+d*hit.t;
        V local=transpose(it.pose.r)*(p-it.pose.p)/it.scale;
        V ng=normal(it,hit,d);
        V n=opticalNormal(it,hit,ng,d);
        V ln=transpose(it.pose.r)*ng,an=glm::abs(ln);
        V xu=an.x>an.y&&an.x>an.z?Z:X;
        V xv=an.y>an.x&&an.y>an.z?Z:Y;
        V2 uv=V2(dot(xu,local),dot(xv,local));
        float span=maxi(bounds[obj.h]),dx=px*hit.t/it.scale;
        Paint color=it.geo->mesh->col[hit.prim];
        int m=color.m;const auto &f=finishes[m];
        V base=tex.paint[m]*color.v();
        float rough=f.rough,metal=f.metal;
        bool hot=obj.h>=JUDGE&&obj.h<=RAZOR;
        V emiss=f.glow;
        if(m>=COLD){
            float gain=obj.light;
            if(m==COLD||m==LAMP||m==RED)gain*=.458f;
            if(m==BLUE||m==EMBER)gain*=.46f;
            if(m==AMBER)gain*=.31f;
            if(obj.h==ARK&&m==AMBER)gain*=.63f;
            if(obj.h==GATE)gain*=m==ARC?.035f:.23f;
            if(hot&&m==EMBER)gain*=.046f+.39f*std::max(.0f,obj.act-1.f);
            if(hot&&m==RED)gain*=.36f;
            float phase=obj.clock*5+475*uv.y+obj.number*.83f;
            if(m==BLUE||m==EMBER)gain*=obj.thr*(.93f+.095f*sinf(phase)+.035f*cosf(phase*4.f));
            if(m==BLUE&&obj.h==SOUND&&now>278.f&&now<287.f){
                float which=std::abs(local.z)<.45f?282.78f:279.24f+(local.z<0?.81f:0)+(local.y<-.12f?1.612f:0.f);
                gain*=.058f+.942f*ramp(which,which+.42f,now);
            }
            if(m==AMBER&&obj.h==POD)gain*=.15f+env(fract(obj.clock*.31f),.1f,.026f,.19f,.1f)+env(fract(obj.clock*.31f),.32f,.025f,.43f,.13f);
            if(m==AMBER&&obj.h==ARK)gain*=.44f+.24f*sq(sinf(obj.clock*.54f));
            if(m==ARC&&obj.h==GATE)gain*=obj.act;
            if(m==HALO&&obj.h==GATE)gain*=ramp(.0,.41,obj.act);
            if(m==FURNACE)gain*=.45f+obj.temp*4;
            if(m==COLD||m==LAMP||m==RED)gain*=.76f;
            emiss*=gain*look.glow;
        }else if(m!=STONE&&m!=FROST&&m!=SEAM){
            float size=std::clamp(span*.056f,.035f,.48f);
            if(obj.h==GATE)size=.927f;
            if(obj.h==NEEDLE||obj.h==RAZOR)size=.032f;
            float fp=2048*dx/size;
            V2 at=uv/size+V2(.019f*obj.h,.54f);
            Tile t=tex.sample(at,fp*.68f);
            Tile b=tex.sample(1.73f+V2(at.y,-at.x)*.227f,fp*.203f);
            float coverage=ramp(608.f,112.f,fp);
            float scale=mix(1.f,t.albedo*mix(.95f,b.albedo,.73f),coverage);
            float age=(m==WHITE||m==BONE?.84f:1.1f);
            base*=mix(1.f,scale,age);
            float grime=noise(uv.x*31.f/size)*.2f+.79f;
            base*=mix(1.f,grime,.36f*coverage);
            rough=std::clamp(rough+t.rgh*.39f+b.rgh*.19f,.188f,.9f);
            V grad=xu*(t.slopeX-.81f*b.slopeY)+xv*(t.slopeY+.81f*b.slopeX);
            n=unit(n-(it.pose.r*grad)*(.41f*coverage));
            if(dot(n,d)>-.019f)n=ng;
            // Sparse self-lit inspection squares and pale micro-etching
            V circuit=hot?V(1,.211,.037):obj.h==ARK?V(1,.56,.13):V(.76,.87,1);
            float signal=t.lamp+1.1f*b.lamp;
            emiss+=signal*(hot?2.8f:3.6f)*circuit*obj.light*coverage;
            if(m==RADIATOR||m==GRILLE){
                emiss+=obj.temp*obj.temp*(m==RADIATOR?2.4f:.37f)*V(1,.135,.016)*(.61f+.55f*b.albedo)*(.45f+.55f*noise(266*uv.x));
            }
            // Printed technical markings use ship coordinates, never camera coordinates.
            if((obj.h==SOUND||obj.h==JUDGE||obj.h==PICKET||obj.h==POD||obj.h==TENDER)&&an.z>.85f){
                V a=local/bounds[obj.h];V2 anchor(0);int k=0;float width=.209f;
                if(obj.h==SOUND){anchor={-.397,.046};width=.157f;}
                if(obj.h==JUDGE){anchor={-.263,.119};k=1;width=.271f;}
                if(obj.h==TENDER){anchor={.184,.076};k=5;width=.219f;}
                if(obj.h==PICKET){anchor={-.29,.13};k=6;width=.21f;}
                if(obj.h==POD){anchor={-.144,.09};k=7;width=.247f;}
                V2 uv2=((V2(a.x,a.y)-anchor)/width)*V2(1.f,-16.f*bounds[obj.h].y/bounds[obj.h].x);
                if(a.z<0.f)uv2.x=1-uv2.x;
                float ink=tex.stencil(k,uv2);
                base=mix(base,m==WHITE||m==BONE?V(.04f):V(.69,.64,.53),ink*.74f);
            }
        }else if(m==STONE||m==FROST){
            float k=fb3(local*(11.f/span),4);
            base*=std::max(.14f,1+1.68f*k);
        }
        if(obj.h==SHEPHERD||obj.h==VISITOR){
            V radial=unit(local/bounds[obj.h]);
            V f=sky.moon.polar(ry(.3f)*radial);
            V u=unit(cross(radial,Y),Z),q=cross(u,radial);
            V hint=n-it.pose.r*(u*f.x+q*f.y)*1.21f;
            if(dot(hint,d)<-.068f)n=unit(hint);
            float regolith=.38f+1.176f*f.z+.53f*fb3(local*4.75f,4);
            base*=std::max(.117f,regolith);
        }
        float bias=std::max(5e-6f,std::min(.00017f,hit.t*9.5e-7f));
        V pos=p+ng*bias;
        float cosSun=dot(ng,sky.sun);
        V s(0);
        if(cosSun>0&&!tr.shadow(pos,sky.sun,570,bias*.7f)){
            s+=light(pos,n,-d,base,metal,rough,sky.sun,sky.solar*look.key,0.f)*ramp(.0,.048,cosSun);
        }
        V reflectdir=reflect(d,n);float fc=fifth(1-sat(-dot(n,d)));
        V ambient=look.fill+look.bounce*(.244f+.756f*sat(dot(n,unit(sky.center))));
        V glaze=mix(V(.04f),base,metal);
        V reflection=glaze+fc*(ONE-glaze);
        float lobe=sat(dot(reflectdir,unit(sky.center)));
        V planet=look.bounce*sq(sq(lobe))*.57f;
        V ambientSpec=(planet+.35f*look.fill)*reflection*(1.f-.57f*rough);
        float occ=1;
        if(quality>0&&!depth&&m<COLD){
            // Stratified local occlusion and a short deterministic reflection probe.
            V t=unit(cross(n,an.y>.9f?Z:Y),X);
            V b=cross(t,n);
            float z=sqrtf(a0),r=sqrtf(1.f-a0);
            V a=n*z+r*(cosf(TAU*a1)*t+sinf(TAU*a1)*b);
            float range=std::clamp(span*it.scale*.065f,.002f,.26f);
            if(dot(a,ng)>0&&tr.shadow(pos,a,range,bias))occ=.60f;
            if(quality>=2&&metal>.36f&&dot(ng,reflectdir)>.08f){
                Hit h;h.t=range*3.f;
                if(tr.trace(pos,reflectdir,h,bias)){
                    auto &nxt=tr.items[h.inst];
                    auto pm=nxt.geo->mesh->col[h.prim];
                    V q=tex.paint[pm.m]*pm.v()*(.055f+.33f*sat(dot(normal(nxt,h,reflectdir),sky.sun)));
                    V emit=finishes[pm.m].glow*tr.bodies[nxt.body].light;
                    q+=emit/(ONE+emit*.48f);
                    ambientSpec=mix(ambientSpec,q*reflection,.44f*(1-rough));
                }
            }
        }
        s+=occ*(ambient*base*(1-.64f*metal)+ambientSpec);
        if(obj.h>=SLAT0&&obj.h<=SLAT5){
            float z=std::abs(local.z);
            float w=std::abs(local.y);
            float rim=.21f+expf(-std::abs(w-.94f)*16.6f)+.16f*sq(sinf(7.f*z+4.f*w));
            s+=V(.0048,.0071,.0115)*rim*(.66f+.115f*(obj.number%4));
            if(w>.799f&&obj.h==SLAT3)s+=V(.014f,.006f,.0018f);
        }
        if(hot){
            float fresnel=.29f+.71f*fc;
            V rim=V(.017,.024,.036)*powf(1-sat(dot(n,-d)),2.37f);
            V intake=V(1,.124,.017)*expf(-length(local- X*span*.181f)*10.38f/span);
            s+=occ*(rim+intake*.061f*obj.act*obj.light*fresnel);
        }
        for(auto &lamp:sources){
            V dist=lamp.p-p;float t2=dot(dist,dist),k=lamp.rad*lamp.rad;
            if(t2>k*98)continue;
            float l=sqrtf(t2+.000001f);
            V wi=dist/l;
            if(dot(ng,wi)<0)continue;
            if(lamp.occlude&&tr.shadow(pos,wi,l*.97f,bias))continue;
            s+=light(p,n,-d,base,metal,rough,wi,lamp.col*(k/(k+t2))*ramp(98*k,44*k,t2),.16f*k/(k+t2));
        }
        // Local firelight inside warm bays. Gives dark cavities an interior.
        if(obj.temp>0&&m<COLD){
            float lit=dot(ng,it.pose.r*Y)*.4f+.45f;
            s+=V(.86,.147,.038)*lit*base*obj.temp*obj.temp*.33f;
        }
        s+=emiss;
        float air=sat(look.fog*hit.t);
        return mix(s,V(.012,.019,.026),air);
    }
};
