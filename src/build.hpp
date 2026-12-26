#pragma once
#include "core.hpp"
// Authoring dimensions are thousandths of a class envelope. All transforms are
// baked in km after modeling. The same meshes feed the CPU film and the viewer.
struct Build{
 HullData out;
 int part=0,level=2;
 Seed r;
 bool fine,rich;
 Build(int id,int detail=2):level(detail),r(3206+id*5208),fine(detail>0),rich(detail>1){out.parts.emplace_back();}
 Mesh& m(){return out.parts[part];}
 int motor(Motion drive,float speed,V p=O,V axis=X){
    out.parts.emplace_back();
    part=out.parts.size()-1;
    m().drive=drive;m().speed=speed;m().pivot=p;m().axle=axis;
    return part;
 }
 void stat(){part=0;}
 Paint pick(int mat,float contrast=.16f){return Paint(mat,1.f+r.s()*contrast);}
 void face(V a,V b,V c,V d,Paint s){
    int k=m().push(a);m().push(b);m().push(c);m().push(d);m().quad(k,k+1,k+2,k+3,s);
 }
 void box(V p,V size,Paint s,M R=I){
    V h=size*.5f,x=R[0]*h.x,y=R[1]*h.y,z=R[2]*h.z;
    int a=m().p.size();
    for(auto v:{p-x-y-z,p-x+y-z,p-x+y+z,p-x-y+z,p+x-y-z,p+x+y-z,p+x+y+z,p+x-y+z})m().push(v);
    m().quad(a,a+3,a+2,a+1,s);m().quad(a+4,a+5,a+6,a+7,s);
    for(int i=0;i<4;++i){int j=(i+1)%4;m().quad(a+i,a+j,a+j+4,a+i+4,s);}
 }
 // A station is a keel coordinate, two cross-section offsets and two half extents.
 struct Station{float x,y,z,h,w,ch=.25;};
 void loft(V p,initializer_list<Station> stations,Paint s,M R=I){
    int prev=-1;
    for(Station a:stations){
        float h=a.h,w=a.w,miter=a.ch*std::min(h,w);
        int k=m().p.size();
        V q=p+R*V(a.x,a.y,a.z);
        for(V2 b:{V2(-h,-w+miter),V2(-h+miter,-w),V2(h-miter,-w),V2(h,-w+miter),V2(h,w-miter),V2(h-miter,w),V2(-h+miter,w),V2(-h,w-miter)})m().push(q+R[1]*b.x+R[2]*b.y);
        if(prev==-1){for(int i=1;i<7;i++)m().tri(k,k+i+1,k+i,s);}
        else {for(int i=0;i<8;i++){int j=(i+1)%8;m().quad(prev+i,prev+j,k+j,k+i,s);}}
        prev=k;
    }
    for(int i=1;i<7;i++)m().tri(prev,prev+i,prev+i+1,s);
 }
 void block(V p,V size,Paint s,M R=I,float ch=.32){
    V h=.5f*size;
    float e=std::min(.24f*h.x,ch*std::min(h.y,h.z)*.68f);
    if(e<.1f||!fine){box(p,size,s,R);return;}
    loft(p,{{-h.x,0,0,h.y-e,h.z-e,ch},{-h.x+e,0,0,h.y,h.z,ch},{h.x-e,0,0,h.y,h.z,ch},{h.x,0,0,h.y-e,h.z-e,ch}},s,R);
 }
 // Hollow and solid turned parts rotate about local X. Arcs are measured from Y to Z.
 void ring(V p,float radius,float width,float depth,Paint s,M R=I,int n=40,float a=0,float b=TAU,float r1=1){
    if(!fine)n=std::max(3,n/2);
    V l=R[0]*(depth*.5f);
    int k=m().p.size();
    for(int i=0;i<=n;i++){
        float t=mix(a,b,float(i)/n);
        V u=R[1]*cosf(t)+R[2]*sinf(t);
        V x=u*radius,z=u*std::max(.01f,radius-width);
        m().push(p+x-l);m().push(p+x*r1+l);m().push(p+z*r1+l);m().push(p+z-l);
        int j=k+4*i;
        if(i>0)for(int f=0;f<4;f++){int o=(f+1)%4;m().quad(j-4+f,j+f,j+o,j-4+o,s);}
    }
    if(b-a<TAU-.001f){m().quad(k,k+1,k+2,k+3,s);k+=4*n;m().quad(k+3,k+2,k+1,k,s);}
 }
 void cyl(V p,float radius,float depth,Paint s,M R=I,int n=16,float end=1){
    if(!fine)n=std::max(5,n/2);
    int k=m().p.size();
    for(int i=0;i<n;++i){
        float a=TAU*i/n; V v=(R[1]*cosf(a)+R[2]*sinf(a))*radius;
        m().push(p+v-R[0]*depth*.5f);m().push(p+v*end+R[0]*depth*.5f);
    }
    for(int i=0;i<n;++i){int j=k+2*i,h=k+2*((i+1)%n);m().quad(j,h,h+1,j+1,s);}
    for(int i=1;i<n-1;++i){
        m().tri(k,k+2*i+2,k+2*i,s);m().tri(k+1,k+2*i+1,k+2*i+3,s);
    }
 }
 void rod(V a,V b,float rad,Paint s,int n=6){cyl(.5f*(a+b),rad,length(a-b),s,orient(b-a),n);}
 void bar(V a,V b,float width,float h,Paint s,V up=Y){box(.5f*(a+b),V(length(b-a),h,width),s,orient(b-a,up));}
 void pipe(vector<V> pts,float rad,Paint s,int n=8){
    for(int i=1;i<(int)pts.size();i++){
        V a=pts[i-1],b=pts[i],f=unit(b-a);
        rod(a-rad*.47f*f,b+.47f*rad*f,rad,s,n);
    }
 }
 void stem(V p,V normal,float height,float thick=1){
    if(!fine)return;
    M R=orient(normal);
    cyl(p+normal*(height*.15f),thick*2.2f,height*.36f,STEEL,R,8,.62f);
    cyl(p+normal*height*.56f,thick*.48f,height*.88f,IRON,R,6,.48f);
    if(r.u()>.58)box(p+normal*height,V(thick*1.1f),LAMP);
 }
 // R columns are longitudinal, surface normal and transverse. Designed negative
 // space separates panel groups. Black recessed seams have their own material.
 void grille(V p,V size,M R,int count,Paint mat=IRON,int base=SEAM){
    box(p,size*V(1,.63,1),base,R);
    if(!fine)return;
    float dx=size.x/count;
    for(int i=0;i<count;i++){
        box(p+R*V((i-(count-1)*.5f)*dx,.43f*size.y,0),V(dx*.52f,.52f*size.y,size.z*.95f),mat,R);
    }
 }
 void yard(V p,float l,float w,float h,M R,int rows,int cols,int base=STEEL,int lamp=COLD){
    if(!fine)return;
    float dz=w/rows;
    for(int j=0;j<rows;j++){
        float z=(j+.5f-rows*.5f)*dz;
        float x=-l*.5f;
        for(int i=0;i<cols;i++){
            float b=(i==cols-1)?l*.5f:std::min(l*.5f,x+(l*.5f-x)/(cols-i)*r.range(.5,1.55));
            float a=b-x;V q=p+R*V(x+.5f*a,0,z);x=b;
            if(a<=.04f||r.u()<.085)continue;
            float height=r.range(.08f,1)*h;
            float u=a*r.range(.87,.986),v=dz*r.range(.75,.97);
            int mat=r.u()<.67?base:r.u()<.35?int(IRON):int(BLACK);
            V center=q+R[1]*height*.45f;
            if(r.u()<.2&&rich&&a>3)block(center,V(u,height,v),pick(mat,.3),R);
            else box(center,V(u,height,v),pick(mat,.3),R);
            if(!rich)continue;
            V top=q+R[1]*height*.94f;
            int type=r.n(11);
            if(type<=1){grille(top,V(u*.77f,h*.18f,v*.67f),R,5,GRILLE);}
            if(type==2){for(int a=0;a<2;a++)cyl(top+R[2]*((a-.5f)*v*.35f),std::min(v*.113f,h*.24f),u*.95f,STEEL,R,6);}
            if(type==3||type==4){
                for(int j=0;j<2;j++)box(top+R*V(0,.045f*h,(j-.5f)*v*.45f),V(u*.9f,.13f*h,v*.36f),pick(IRON),R);
            }
            if(type>=8){
                int n=1+r.n(3);
                float start=r.range(-.31f,.16f);
                for(int j=0;j<n;j++)box(top+R*V(u*(start+j*.089f),h*.031f,.27f*v),V(std::min(h*.18f,u*.052f),h*.074f,std::min(h*.123f,.09f*v)),r.u()<.4?LAMP:lamp,R);
            }
        }
    }
 }
 // Ribbed launch wells and cooling vanes
 void truss(V p,float l,float height,float b,M R,int count,int mat=STEEL){
    for(float side:{-1.f,1.f})box(p+R[1]*(height*.5f*side),V(l,b,b),mat,R);
    if(!fine)return;
    for(int j=0;j<count;j++){
        V a=p+R*V(l*(float(j)/count-.5f),height*.5f*(j%2?1:-1),0);
        V b1=p+R*V(l*(float(j+1)/count-.5f),height*.5f*(j%2?-1:1),0);
        bar(a,b1,b*.7f,b*.74f,mat,R[2]);
    }
 }
 void engine(V p,float a,int glow=BLUE,M R=I,int n=24){
    // p is the open face. Collar extends along +X into the ship.
    ring(p+R[0]*a*.58f,a,.16f*a,a*1.28f,IRON,R,n,0,TAU,.89f);
    ring(p+R[0]*a*.85f,1.03f*a,a*.18f,a*.28f,STEEL,R,n);
    ring(p,a*.99f,.045f*a,a*.055f,TITANIUM,R,n);
    cyl(p+R[0]*a*.47f,a*.821f,.13f*a,SEAM,R,n);
    cyl(p+R[0]*a*.36f,a*.57f,a*.05f,glow,R,n);
    ring(p+R[0]*a*.294f,a*.738f,.053f*a,.08f*a,glow,R,n);
    if(!fine)return;
    cyl(p+R[0]*a*.22f,.13f*a,.23f*a,IRON,R,12,1.9f);
    ring(p+R[0]*a*.1f,.86f*a,.05f*a,a*.05f,glow==BLUE?COLD:AMBER,R,n);
    for(int j=0;j<n;j++){
        M B=R*rx(TAU*j/n);
        box(p+B*V(a*.5f,a*.995f,0),V(r.range(.67,1.16)*a,.086*a,a*3.78f/n),pick(j%3?STEEL:GRILLE),B);
        if(j%3==0)box(p+B*V(a*.343f,a*.682f,0),V(.23f*a,.38f*a,.031f*a),BLACK,B);
    }
 }
 void plate(V p,float l,float w,float h,M R,int mat,int n=4){
    block(p,V(l,h,w),pick(mat,.088f),R,.44f);
    if(!fine)return;
    V q=p+R[1]*(h*.51f);
    int count=n;
    for(int i=0;i<count;i++){
        float len=l*.94f/count;
        V c=q+R[0]*(len*(i-(count-1)*.5f));
        box(c,V(len*.988f,h*.043f,w*.87f),pick(mat,.15f),R);
        if(i%3==1)box(c+R*V(len*.3f,.028f*h,-.25f*w),V(len*.21f,h*.04f,w*.048f),BLACK,R);
        if(i%3==0&&rich){
            for(int k=0;k<3;k++)box(c+R*V(len*.31f,.03f*h,.19f*w+k*w*.057f),V(len*.095f,h*.05f,w*.02f),pick(k==0?ORANGE:IRON),R);
        }
    }
 }
 void gun(V p,M R,float s,int glow,bool move){
    // A field projector has three cantilevered prongs instead of a barrel.
    M B=R*rz(.5f*PI);
    int old=part;
    cyl(p+R[1]*(1.6f*s),8.1f*s,4.4f*s,BLACK,B,24,.96f);
    ring(p+R[1]*(3.74f*s),7.1f*s,.67f*s,.78f*s,STEEL,B,24);
    if(move&&fine)motor(YAW,.35,p,R[1]);
    V c=p+R[1]*7.f*s;
    block(c,V(12,6.5,9)*s,IRON,R);
    cyl(c,4.f*s,13.f*s,STEEL,R*ry(.5f*PI),16);
    for(float side:{-1.f,1.f}){
        plate(c+R*V(0,1,side*5.5f)*s,9*s,4.7*s,5.4*s,R,TITANIUM,2);
        loft(c+R[2]*side*3.2f*s,{{0,0,0,2.2f*s,1.25f*s},{16*s,0,0,1.57f*s,1.13f*s},{22*s,-.8f*s,0,.66f*s,.83f*s}},STEEL,R);
        box(c+R*V(15,0,1.97f*side)*s,V(10,.68,.25)*s,glow,R);
    }
    block(c+R*V(7,2.6,0)*s,V(13,2,3)*s,BONE,R);
    cyl(c+R[0]*6.3f*s,1.6*s,1*s,glow,R,12);
    part=old;
 }
 void skin(int id);
 void sounding();
 void hardpoints(int id);
 void archive(int id);
 void support(int id);
 void civilian(int id);
 void tall(int id);
 void gate();
 void dock();
 void debris(int id);
 HullData make(int id){
    switch(id){
    case SOUND:sounding();break;
    case TENDER:case PICKET:case NEEDLE:support(id);break;
    case POD:case ARK:civilian(id);break;
    case JUDGE:case WRIT:case THORN:case RAZOR:tall(id);break;
    case GATE:gate();break;
    case CRADLE:dock();break;
    default:debris(id);
    }
    skin(id);
    out.fit(bounds[id]);
    if(id==SOUND||id==JUDGE)hardpoints(id);
    return std::move(out);
 }
};
