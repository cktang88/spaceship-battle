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
    float glow=1,grain=1,flare=1,sat=.98f;
};
#include "radiometry.inl"
#include "finish.inl"
#include "ignition.inl"
struct Lighting{
    Sky &sky;Textures &tex;Trace &tr;
    FilmLook look;
    vector<Source> sources;
    float now=0,px=0;
    int quality=1;
    V sunA,sunB;
    bool archive=false,share=!std::getenv("TARE_UNSHARED");
    DryBank bank;
    void setSun(){
        bank.frame(now);
        sunA=sky.starRadius()*unit(cross(sky.sun,X));
        sunB=cross(sky.sun,sunA);
        archive=length2(sky.center)<5;
    }
    // A field exit need not glow across its effective area. On the two
    // Rán escorts only a narrow alignment return emits visible light.
    // The other two throats are normally cold. Distinct from the Pharos
    // beacons and the exposed charge ring on the carrier.
    static V escortReturn(const Body &b,V q,float pixel){
        bool heavy=b.h==TENDER;
        if(std::abs(q.z)>.062f)return O;
        float yc=heavy?-.052f:-.02287f;
        float ry=heavy?.12042f:.05502f,rz=heavy?.11344f:.04155f;
        float w=std::max(.019f,pixel/ry);
        float horizontal=std::abs(q.y-yc)/ry;
        float height=.057f;
        float stripe=ramp(height+w,abs(height-w),horizontal)*std::min(1.f,height/w);
        float edge=ramp(.555f+w,.403f-w,std::abs(q.z)/rz);
        return V(.197f,.293f,.362f)*b.thr*b.light*(stripe*edge*.62f);
    }
    V radiator(const Body& obj,int m,V local,float footprint=0)const{
        if((obj.h==TENDER||obj.h==PICKET)&&local.x<-.409f*bounds[obj.h].x&&
           (m==COLD||m==BLUE))return escortReturn(obj,local,footprint);
        if(obj.h==SOUND&&local.x<-4.f&&(m==COLD||m==BLUE))
            return bank.leak(local,footprint)*obj.light;
        if(m==FURNACE||m==RADIATOR||m==GRILLE)return hotFace(obj,m,local,now);
        if(m<COLD)return O;
        bool hot=obj.h>=JUDGE&&obj.h<=RAZOR;
        float gain=obj.light;
        if(m==COLD||m==LAMP||m==RED)gain*=.0682f;
        if(m==BLUE)gain*=obj.h==SOUND?.028f:obj.h==NEEDLE?.014f:.064f;
        if(m==EMBER)gain*=.076f;
        if(m==AMBER){
            gain*=obj.h==POD?.154f:.046f;
            if(obj.h==POD||obj.h==ARK){
                // Serrated ceramic cells inside a transparent amber sleeve.
                // The joins run across a strip and around a hoop.
                float sector=atan2f(local.z,local.y)/TAU;
                float u=sector*(obj.h==ARK?92.f:43.f);
                if(obj.h==POD&&std::abs(local.x)<.019f)u=local.x*278.f;
                float cell=fract(u+.03f);
                gain*=(.39f+.53f*ramp(.02f,.19f,cell)*ramp(.99f,.76f,cell))
                      *(.62f+.49f*noise(floorf(u+.03f)*4.55f+71.f));
            }
        }
        if(obj.h==ARK&&m==AMBER)gain*=.63f;
        if(obj.h==GATE)gain*=m==ARC?.021f:.22f;
        if(hot&&m==EMBER)gain*=.126f+.41f*std::max(.0f,obj.act-1.f);
        if(hot&&m==RED)gain*=.4f;
        if(m==BLUE||m==EMBER){
            float phase=obj.clock*5+475*local.y+obj.number*.83f;
            gain*=obj.thr*(.96f+.037f*sinf(phase)+.014f*cosf(phase*4.f));
            if(m==BLUE&&obj.h==NEEDLE){
                // Line emission from the narrow refractory returns only.
                // The machine coasts with a nearly dark channel. The field
                // itself is invisible. Its load does not imply visible flux.
                float strip=std::abs(local.y+.00036f);
                // The 7 mm return is optically bright even in coast.
                // A low pilot current keeps the optical reference alive.
                // Increase the resolved tooth signal without making the
                // entire mouth a luminous surface.
                float running=ramp(.033f,.47f,obj.thr);
                float normal=(.08f+.92f*running)*obj.thr;
                float pilot=.036f*ramp(0,.033f,obj.thr)*(1-running);
                float phaseGain=gain/std::max(1.e-5f,obj.thr);
                float shape=.09f+.91f*ramp(.00085f,.00059f,strip);
                return V(71.f,94.f,117.f)*(normal+pilot)*phaseGain*shape;
            }
        }
        if(obj.h==WRIT&&local.x<-.76f&&(m==AMBER||m==EMBER)){
            // Only the narrow annulus of the trim references leaks
            // visible light. The converter faces are recessed ceramic.
            bool trim=std::abs(local.y)>.14f;
            gain*=m==EMBER?(trim?.0031f:.072f):(trim?.0082f:.11f);
            if(m==AMBER)gain*=.24f+.76f*obj.thr;
        }
        if(m==AMBER&&obj.h==POD)gain*=.15f+env(fract(obj.clock*.31f),.1f,.026f,.19f,.1f)+env(fract(obj.clock*.31f),.32f,.025f,.43f,.13f);
        if(m==AMBER&&obj.h==ARK)gain*=.44f+.24f*sq(sinf(obj.clock*.54f));
        if(m==ARC&&obj.h==GATE)gain*=obj.act;
        if(m==HALO&&obj.h==GATE)gain*=ramp(.0,.41,obj.act);
        return finishes[m].glow*gain;
    }
    V reflected(V o,V d,Hit &h,float bias)const{
        auto &it=tr.items[h.inst];
        const auto &body=tr.bodies[it.body];
        Paint tint=it.geo->mesh->col[h.prim];
        const int m=tint.m;
        V ng=normal(it,h,d),p=o+h.t*d;
        V n=opticalNormal(it,h,ng,d);
        V local=transpose(it.pose.r)*(p-it.pose.p)/it.scale;
        V flux=radiator(body,m,local);
        V diffuse=sky.arrival?O:openSky(n,archive);
        V albedo=tex.paint[m]*tint.v();
        float nl=dot(n,sky.sun);
        if(nl>0&&dot(ng,sky.sun)>0&&!tr.shadow(p+ng*bias,sky.sun,570,bias))
            diffuse+=sky.solar*nl;
        // A single diffuse re-emission at secondary hits. Specular paths
        // into the stellar disk are handled by the primary microfacet term.
        const auto &f=finishes[m];
        Coating coat(m,albedo,f.rough,f.metal);
        return flux+coat.diffuse*(ONE-coat.f0)*diffuse;
    }
    V shade(V o,V d,Hit &hit,float a0,float a1,Gather *gather=nullptr)const{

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
        V emiss=radiator(obj,m,local,dx);
        if((obj.h==TENDER||obj.h==PICKET)&&local.x<-.409f*bounds[obj.h].x&&
           (m==COLD||m==BLUE)){
            base=V(.0104f,.0136f,.0173f);rough=.461f;metal=0;
        }
        if(obj.h==SOUND&&local.x<-4.f&&(m==COLD||m==BLUE)){
            base=V(.0097f,.0147f,.018f);rough=.39f;metal=0;
        }
        if(obj.h==WRIT&&local.x<-.76f&&(m==EMBER||m==AMBER)){
            base=V(.0161f,.0105f,.0086f);rough=.431f;metal=0;
        }
        if(obj.h==NEEDLE){
            // Cooled SiC and carbon faces, protected by a low-gloss overcoat.
            // The polished drive edges do not reflect as bare chrome.
            if(m==BLUE){base=V(.034f,.046f,.058f);rough=.351f;metal=0;}
            if(local.x<-.016f&&local.x>-.0189f&&std::abs(local.y+.00036f)<.00125f&&
               std::abs(local.z)<.0072f&&(m==STEEL||m==IRON||m==GRILLE||m==INK)){
                // Refractory erosion lands expose the tougher bond coat
                // where the channel narrows. Conserve the dark backing.
                base*=V(1.12f,1.2f,1.31f);rough=.342f;
            }
            if(m==STEEL||m==IRON||m==INK||m==BLACK){
                float t=1000.f*local.x;
                float aft=ramp(-12.f,-18.f,t);
                rough-=.046f+.047f*aft;
                base*=V(1.19f,1.043f,.886f);
                if(dx<.00027f){
                    float fine=ramp(.00027f,.000022f,dx);
                    FilmField coat(1000.f*local*V(1.23f,8.74f,8.76f)+V(-4.19f,42.5f,37.64f));
                    float fade=coat.value*fine;
                    rough=std::clamp(rough+.048f*fade,.208f,.73f);
                    base*=1.f+.124f*fade;
                }
            }
        }
        if(m==AMBER&&(obj.h==ARK||obj.h==POD)){
            // The luminous strips also return the local daylight. Mask
            // the narrow seams where adjacent lengths meet.
            base*=.37f;
            if(obj.h==POD&&std::abs(local.x)<.019f&&an.z>.825f){
                float div=std::abs(fract(local.x*278.f)-.5f);
                float part=ramp(.436f,.5f,div);
                base=mix(base,tex.paint[IRON],part);
                emiss*=1.f-.97f*part;
            }
        }
        if(m<COLD&&m!=GLASS&&m!=STONE&&m!=FROST&&m!=SEAM){
            if(obj.h<=RAZOR || obj.h==LIP || obj.h==EYE || obj.h==PACK){
                topcoat(local,dx,-dot(ng,d),it,obj,m,base,n,rough);
                if(obj.h==NEEDLE&&dx<.00022f&&FoldOptics::skin(m)){
                    it.geo->folds.apply(hit.prim,hit.bary,it.pose.r,dx,n,rough);
                }
            }else{
                // The stationary frame is assembled in orbit. Its exposed
                // replaceable tiles are distinct from mobile vehicle skins.
                float size=obj.h==GATE?.927f:std::clamp(span*.056f,.035f,.48f);
                float fp=2048*dx/(size*sqrtf(std::max(.193f,-dot(ng,d))));
                V2 at=uv/size+V2(.019f*obj.h,.54f);
                Tile t=tex.sample(at,fp*.68f);
                Tile b=tex.sample(1.73f+V2(at.y,-at.x)*.227f,fp*.203f);
                float coverage=ramp(608.f,112.f,fp);
                base*=mix(1.f,t.albedo*mix(.95f,b.albedo,.73f),coverage*.80f);
                rough=std::clamp(rough+t.rgh*.39f+b.rgh*.19f,.188f,.9f);
                V grad=xu*(t.slopeX-.81f*b.slopeY)+xv*(t.slopeY+.81f*b.slopeX);
                n=unit(n-(it.pose.r*grad)*(.41f*coverage));
            }
            if(dot(n,d)>-.019f)n=ng;
            // Replaceable ablative rings bolted around the stern master
            // orifice. Only the aft bulkhead receives these local markings.
            if(obj.h==SOUND&&m==IRON&&an.x>.998f&&std::abs(local.x+4.016f)<.004f){
                V2 q=(V2(local.y,local.z)+V2(.074872f,0.f))*V2(1.026f,.975f);
                float radius=length(q);
                if(radius>.219f&&radius<.386f){
                    float t=std::max(dx,.0016f);
                    float gate=ramp(.219f,.25f,radius)*ramp(.386f,.365f,radius)*ramp(.018f,.003f,dx);
                    int band=int(floorf((radius-.253f)/.039f));
                    float angle=atan2f(q.y,q.x)*(32.f/TAU)+.5f*band;
                    float side=(.5f-std::abs(fract(angle)-.5f))*radius*(TAU/32.f);
                    float end=(.5f-std::abs(fract((radius-.253f)/.039f)-.5f))*.039f;
                    float gap=std::min(side,end);
                    float seed=cell((int(floorf(angle))+16)&31,band);
                    float tile=(.69f+.55f*seed)*(.24f+.76f*ramp(.00047f,.00274f+.33f*t,gap));
                    float oxide=ramp(.366f,.26f,radius)*(.76f+.23f*seed);
                    base*=mix(ONE,V(tile)*(ONE-oxide*V(.045f,.167f,.337f)),gate);
                    rough=mix(rough,.53f+.21f*seed,gate);
                }
            }
            // Printed technical markings use ship coordinates, never camera coordinates.
            if((obj.h==SOUND||obj.h==JUDGE||obj.h==PICKET||obj.h==POD||obj.h==TENDER)&&an.z>.85f){
                V a=local/bounds[obj.h];V2 anchor(0);int k=0;float width=.209f;
                if(obj.h==SOUND){anchor={-.397,.046};width=.157f;}
                if(obj.h==JUDGE){anchor={-.263,.119};k=1;width=.271f;}
                if(obj.h==TENDER){anchor={.184,.076};k=5;width=.219f;}
                if(obj.h==PICKET){anchor={-.29,.13};k=6;width=.21f;}
                if(obj.h==POD){anchor={-.106,.166};k=7;width=.247f;}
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
        // Keep offsets in kilometres. A cool shadow corresponds to a real
        // piece of hardware between the facet and a visible light source.
        float bias=std::max(3e-6f,std::min(.000135f,hit.t*7.4e-7f));
        V pos=p+ng*bias;
        float nv=sat(dot(n,-d));
        Coating coat(m,base,rough,metal);
        V rho=coat.diffuse*(ONE-coat.f0);
        V s=emiss;
        float sn,cs;
        sincosf(TAU*a1,&sn,&cs);
        V sun=unit(sky.sun+sqrtf(a0)*(sunA*sn+sunB*cs));
        if(dot(ng,sun)>0&&dot(n,sun)>0&&!tr.shadow(pos,sun,570,bias*.65f)){
            s+=coat.eval(n,-d,sun,sky.solar,.25f*sq(sky.starRadius()));
        }

        V ri=reflect(d,n);
        float clarity=ramp(.38f,.123f,rough);
        V fview=coat.fresnel(nv);
        V skySpec(0),diffuse(0);
        V indirect(0);
        bool glossy=quality>=2&&dot(ng,ri)>.008f&&
                    (rough<.37f||maxi(fview)>.22f);
        // One random hemisphere direction can represent the footprint
        // of a persistent surface over the shutter. Require a matching
        // body, paint, geometric normal and depth. Glossy paths and all
        // direct source tests remain distinct for each primary ray.
        uint32_t key=1+uint32_t(m)+uint32_t(obj.h)*64u+uint32_t(obj.number)*4096u;
        if(glossy)key|=0x80000000u;
        bool reuse=share && gather && m<COLD && gather->align(key,ng,hit.t,px);
        float visible=1.f;
        if(!sky.arrival&&(!reuse||glossy)){
            const auto &patch=archive?july:yard;
            {
                // Convolution over the actual planetary disk and four
                // portions of the ring. Choose the visibility ray in
                // proportion to the cosine-weighted light at this point.
                float cumul[5];
                for(int k=0;k<5;k++){
                    const auto &q=patch[k];
                    float nl=dot(n,q.dir);
                    if(nl>0){
                        diffuse+=q.flux*nl;
                        V h=unit(q.dir-d);
                        float nh=sat(dot(n,h));
                        float a=sq(sq(rough))+q.variance;
                        float D=a/sq((1.f-nh*nh)+a*nh*nh);
                        float G=.5f/(nl*sqrtf(nv*nv*(1-a)+a)+nv*sqrtf(nl*nl*(1-a)+a)+.00001f);
                        skySpec+=q.flux*(nl*D*G)*coat.fresnel(dot(-d,h));
                    }
                    cumul[k]=diffuse.g;
                }
                if(quality>0&&diffuse.g>.00006f){
                    int k=0;
                    float level=fract(a1+.235f)*diffuse.g;
                    while(k<4&&level>cumul[k])k++;
                    V wi=patch[k].dir;
                    if(dot(wi,ng)<0||tr.shadow(pos,wi,145,bias))visible=0;
                }
            }
        }
        indirect+=visible*diffuse;
        float localRange=std::clamp(span*it.scale*.47f,.005f,4.5f);
        if(!reuse&&quality>0&&maxi(rho)>.0012f&&m<COLD){
            V tangent=unit(cross(n,std::abs(n.y)>.9f?Z:Y));
            V bitangent=cross(n,tangent);
            V wi=n*sqrtf(1-a0)+(sn*tangent+cs*bitangent)*sqrtf(a0);
            Hit h;h.t=localRange;
            if(dot(ng,wi)>0&&tr.trace(pos,wi,h,bias)){
                V q=reflected(pos,wi,h,bias);
                // Finite sample limit on very small emissive details.
                q*=std::min(1.f,.94f/(maxi(q)+1.e-6f));
                indirect+=q;
            }
        }
        // Wide sky highlights share the diffuse visibility filter. Polished
        // objects keep their own directional sample and silhouette.
        bool filtered=!glossy&&m<COLD;
        if(filtered){
            V norm=glm::max(rho,V(.027f));
            indirect=(rho*indirect+skySpec*visible)/norm;
            rho=norm;
        }
        if(reuse)indirect=gather->energy/float(gather->samples);
        if(!gather||m>=COLD||maxi(rho)<=.0001f||
           !gather->record(indirect,rho,ng,hit.t,key))s+=indirect*rho;
        if(glossy){
            Hit h;h.t=localRange*1.56f;
            if(tr.trace(pos,ri,h,bias)){
                V reflection=reflected(pos,ri,h,bias);
                float sharp=mix(.44f,.98f,clarity);
                s+=mix(skySpec*visible,reflection*fview,sharp*(1-.38f*rough));
            }else{
                if(clarity>.001f){
                    // Stellar specular already evaluated analytically.
                    V env=dot(ri,sky.sun)>.99995f?O:sky.view(ri,sq(rough));
                    s+=mix(skySpec,env*fview,clarity);
                }else s+=skySpec;
            }
        }else if(!filtered)s+=skySpec*visible;
        for(auto &lamp:sources){
            V dist=lamp.p-p;float t2=dot(dist,dist),k=lamp.rad*lamp.rad;
            if(t2>k*121)continue;
            float l=sqrtf(t2+.000000001f);
            V wi=dist/l;
            if(dot(ng,wi)<0||dot(n,wi)<=0)continue;
            if(lamp.occlude&&tr.shadow(pos,wi,l*.995f,bias))continue;
            float angle=k/(k+t2);
            s+=coat.eval(n,-d,wi,lamp.col*angle*ramp(121*k,64*k,t2),.25f*angle);
        }
        return glm::max(O,s);
    }
};
