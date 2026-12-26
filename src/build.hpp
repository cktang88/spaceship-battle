#pragma once
#include "core.hpp"
// Authoring dimensions are thousandths of a class envelope. All transforms are
// baked in km after modeling. The same meshes feed the CPU film and the viewer.
struct Build{
 HullData out;
 int part=0,level=2,hull;
 Seed r;
 bool fine,rich;
 Build(int id,int detail=2):level(detail),hull(id),r(3206+id*5208),fine(detail>0),rich(detail>1){out.parts.emplace_back();}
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
 // Sloped return on a press-formed cover, keeping the mounting footprint
 // and box budget. Camera-side hatch covers on the Gannet get a full bevel.
 void cover(V p,V size,Paint s,M R){
    if(hull==NEEDLE&&rich&&p.y>0&&p.y<66){
        if(size.z>size.x)block(p,V(size.z,size.y,size.x),s,M(R[2],R[1],-R[0]),.42f);
        else block(p,size,s,R,.42f);
        return;
    }
    int a=m().p.size();
    box(p,size,s,R);
    // Tops of the oblique boxes can define a swept extent. Only draw the
    // return where the base already defines both transverse dimensions.
    if(maxi(glm::abs(R[1]))<.9999995f)return;
    float d=std::min(size.y*.42f,.18f*std::min(size.x,size.z));
    for(int k:{1,2,5,6})m().p[a+k]+=d*((k<4?1.f:-1.f)*R[0]+(k&1?1.f:-1.f)*R[2]);
 }
 // A station is a keel coordinate, two cross-section offsets and two half extents.
 struct Station{float x,y,z,h,w,ch=.25;};
 // Dress the principal edges after panel layout. Keeping the drafting faces
 // intact until then gives the same panel divisions and hardware locations at
 // any fillet resolution. The skins never get generated on the tangent strips.
 struct EdgeRun{int mesh,vertex,first,rows;bool shoulders;};
 vector<EdgeRun> rolls;
 bool drafting=true;
 void loft(V p,initializer_list<Station> stations,Paint s,M R=I,bool shoulders=false){
    if(rich&&drafting&&hull<=CRADLE){
        auto a=stations.begin();
        float span=(stations.end()-1)->x-a->x;
        float thick=std::min(a[1].h,a[1].w);
        bool small=hull==NEEDLE||hull==RAZOR;
        bool rollEnds=shoulders&&!small&&(hull!=POD||(thick>115&&span>20));
        if((span>=(small?120.f:36.f)&&thick>=(small?12.f:4.f))||(hull==POD&&s.m==AMBER))
            rolls.push_back({part,int(m().p.size()),int(m().t.size()),int(stations.size()),rollEnds});
    }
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
    loft(p,{{-h.x,0,0,h.y-e,h.z-e,ch},{-h.x+e,0,0,h.y,h.z,ch},{h.x-e,0,0,h.y,h.z,ch},{h.x,0,0,h.y-e,h.z-e,ch}},s,R,true);
 }
 // Hollow and solid turned parts rotate about local X. Arcs are measured from Y to Z.
 void ring(V p,float radius,float width,float depth,Paint s,M R=I,int n=40,float a=0,float b=TAU,float r1=1){
    if(!fine)n=std::max(3,n/2);
    V l=R[0]*(depth*.5f);
    int k=m().p.size();
    bool arc=b-a<TAU-.001f;
    for(int i=0;i<=n;i++){
        // Share the zero meridian on closed hoops so the normals meet too.
        bool weld=!arc&&i==n;
        if(!weld){
            float t=mix(a,b,float(i)/n);
            V u=R[1]*cosf(t)+R[2]*sinf(t);
            V x=u*radius,z=u*std::max(.01f,radius-width);
            m().push(p+x-l);m().push(p+x*r1+l);m().push(p+z*r1+l);m().push(p+z-l);
        }
        int j=k+4*i,h=weld?k:j;
        if(i>0)for(int f=0;f<4;f++){int o=(f+1)%4;m().quad(j-4+f,h+f,h+o,j-4+o,s);}
    }
    if(arc){m().quad(k,k+1,k+2,k+3,s);k+=4*n;m().quad(k+3,k+2,k+1,k,s);}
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
    if(pts.size()<2)return;
    if(!rich){
        for(size_t j=1;j<pts.size();j++){
            V a=pts[j-1],b=pts[j],f=unit(b-a);
            rod(a-rad*.47f*f,b+.47f*rad*f,rad,s,n);
        }
        return;
    }
    // Trim the meeting tubes and sweep a continuous jacket over each elbow.
    // Projecting the previous transverse axis avoids twisting the tube.
    vector<V> path{pts.front()};
    for(size_t i=1;i+1<pts.size();i++){
        V a=pts[i-1]-pts[i],b=pts[i+1]-pts[i];
        float d=std::min(2.5f*rad,.4f*std::min(length(a),length(b)));
        V q=unit(a)*d,r=unit(b)*d;
        int divisions=hull==NEEDLE?6:3;
        for(int j=0;j<=divisions;j++){
            float t=float(j)/divisions;
            path.push_back(pts[i]+q*sq(1-t)+r*sq(t));
        }
    }
    path.push_back(pts.back());
    V up=orient(path[1]-path[0])[1];
    int start=m().p.size();
    for(size_t i=0;i<path.size();i++){
        V tangent=O;
        if(i>0)tangent+=unit(path[i]-path[i-1]);
        if(i+1<path.size())tangent+=unit(path[i+1]-path[i]);
        M B=orient(tangent,up);up=B[1];
        int k=m().p.size();
        for(int j=0;j<n;++j){
            float a=TAU*j/n;
            m().push(path[i]+rad*(up*cosf(a)+B[2]*sinf(a)));
        }
        if(i)for(int j=0;j<n;j++){
            int a=k+j,b=k+(j+1)%n;
            m().quad(a-n,b-n,b,a,s);
        }
    }
    int end=m().p.size()-n;
    for(int j=1;j+1<n;j++){
        m().tri(start,start+j+1,start+j,s);
        m().tri(end,end+j,end+j+1,s);
    }
 }
 // Profile elements give the axial distance, radius and finish of the strip
 // leading to the next section. Sharing each circle allows smooth lens domes.
 struct Turn{float x,r;int finish;};
 void turn(V p,M B,int n,initializer_list<Turn> profile){
    int prev=-1,mat=IRON;
    for(auto s:profile){
        int k=m().p.size();
        for(int j=0;j<n;j++){
            float a=TAU*j/n;
            m().push(p+B*V(s.x,s.r*cosf(a),s.r*sinf(a)));
        }
        if(prev>=0)for(int j=0;j<n;j++){
            int l=(j+1)%n;
            m().quad(prev+j,prev+l,k+l,k+j,mat);
        }
        prev=k;mat=s.finish;
    }
 }
 // Recessed optical or thermal opening. p lies on the outer lip, +X looks
 // out. The jamb returns behind the rim and the pane sits inside the jamb.
 void port(V p,M B,float h,float w,float depth,int rim,int face=GLASS,int ribs=0){
    constexpr int n=16;
    int prev=-1;
    float scale=.5f*std::min(h,w);
    auto loop=[&](float x,float inset,int mat){
        float a=.5f*h-inset*scale,b=.5f*w-inset*scale;
        float r=scale*(.32f-.48f*inset);
        int k=m().p.size();
        for(int j=0;j<4;j++)for(int i=0;i<=3;i++){
            float q=PI*.5f*(j+i/3.f);
            float y=(j==1||j==2?r-a:a-r)+r*cosf(q);
            float z=(j>1?r-b:b-r)+r*sinf(q);
            m().push(p+B*V(x*depth,y,z));
        }
        if(prev>=0)for(int j=0;j<n;j++){
            int t=(j+1)%n;
            m().quad(prev+j,prev+t,k+t,k+j,mat);
        }
        prev=k;
    };
    loop(-1,0,IRON);
    loop(-.25f,0,INK);
    loop(0,.054f,rim);
    loop(0,.146f,rim);
    loop(-.46f,.21f,BLACK);
    int pole=m().push(p-B[0]*(.46f*depth));
    for(int j=0;j<n;j++)m().tri(pole,prev+j,prev+(j+1)%n,face);
    for(int j=0;j<ribs;j++){
        float y=(h-scale*.37f)*((j+1.f)/(ribs+1)-.5f);
        box(p+B*V(-.30f*depth,y,0),V(.53f*depth,scale*.104f,w-scale*.315f),j%3?INK:STEEL,B);
    }
 }
 void stem(V p,V normal,float height,float thick=1){
    if(!fine)return;
    // Only the time-transfer baseline is raised off Sounding’s deck.
    if(hull==SOUND&&!(p.y==81 && p.z==24)){r.u();return;}
    M R=orient(normal);
    cyl(p+normal*(height*.15f),thick*2.2f,height*.36f,STEEL,R,8,.62f);
    cyl(p+normal*height*.56f,thick*.48f,height*.88f,IRON,R,6,.48f);
    if(r.u()>.58)box(p+normal*height,V(thick*1.1f),hull<=RAZOR?GLASS:LAMP);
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
    // Retain the layout seed through the former stockyard calls. Mobile
    // equipment is beneath the continuous working surface. Only exposed
    // construction and docking stations keep the open service racks.
    size_t v0=m().p.size(),t0=m().t.size(),r0=rolls.size();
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
    if(hull<=RAZOR){
        m().p.resize(v0);m().t.resize(t0);m().col.resize(t0);
        rolls.resize(r0);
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
    bool gannet=hull==NEEDLE&&rich;
    int arcs=gannet?56:rich&&hull==SOUND&&a>16?64:n;
    ring(p+R[0]*a*.58f,a,.16f*a,a*1.28f,IRON,R,gannet?arcs:n,0,TAU,.89f);
    ring(p+R[0]*a*.85f,1.03f*a,a*.18f,a*.28f,STEEL,R,gannet?arcs:n);
    // The turned Gannet lip replaces the flat band, which would otherwise
    // sit entirely inside its cooling jacket.
    if(!gannet)ring(p,a*.99f,.045f*a,a*.055f,TITANIUM,R,arcs);
    cyl(p+R[0]*a*.47f,a*.821f,.13f*a,SEAM,R,arcs);
    cyl(p+R[0]*a*.36f,a*.57f,a*.05f,glow,R,arcs);
    ring(p+R[0]*a*.294f,a*.738f,.053f*a,.08f*a,glow,R,arcs);
    if(!fine)return;
    cyl(p+R[0]*a*.22f,.13f*a,.23f*a,IRON,R,arcs>=48?32:12,1.9f);
    ring(p+R[0]*a*.1f,.86f*a,.05f*a,a*.05f,glow==BLUE?COLD:AMBER,R,arcs);
    for(int j=0;j<n;j++){
        M B=R*rx(TAU*j/n);
        if(gannet)gannetShoe(p,B,a,n,r.range(.67,1.16),pick(j%3?STEEL:GRILLE));
        else box(p+B*V(a*.5f,a*.995f,0),V(r.range(.67,1.16)*a,.086*a,a*3.78f/n),pick(j%3?STEEL:GRILLE),B);
        if(j%3==0)box(p+B*V(a*.343f,a*.682f,0),V(.23f*a,.38f*a,.031f*a),BLACK,B);
    }
    if(gannet)gannetBell(p,a,R);
    if(arcs==64){
        // The axial hub, insulated throat and radial vane roots are all
        // visible between the ignition pulses of the carrier's main bells.
        turn(p,M(-R[0],R[1],-R[2]),32,{
            {-.19f*a,.186f*a,STEEL},{-.123f*a,.186f*a,TITANIUM},
            {-.08f*a,.149f*a,IRON},{-.08f*a,.104f*a,SEAM},
            {-.102f*a,.085f*a,GLASS},{-.095f*a,.052f*a,IRON}});
        ring(p+R[0]*(.27f*a),.46f*a,.026f*a,.17f*a,IRON,R,48);
        ring(p+R[0]*(.16f*a),.312f*a,.036f*a,.071f*a,TITANIUM,R,40);
        for(int j=0;j<12;j++){
            M B=R*rx(j*TAU/12);
            box(p+B*V(.23,.249,0)*a,V(.11,.158,.02)*a,STEEL,B*ry(.21f));
            box(p+B*V(.08,.923,0)*a,V(.19,.084,.134)*a,GRILLE,B);
        }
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
    if(rich){
        // Fixed bearing race below the moving yoke.
        ring(p+R[1]*(1.61f*s),8.08f*s,.81f*s,.58f*s,TITANIUM,B,32);
        for(int j=0;j<12;j++){
            M C=B*rx(j*TAU/12);
            box(p+C*V(1.92,7.64,0)*s,V(2.53,.85,1.14)*s,j%4?IRON:STEEL,C);
        }
    }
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
    if(rich){
        port(c-R[0]*6.45f*s,M(-R[0],R[1],-R[2]),4.4f*s,6.8f*s,.84f*s,STEEL,GLASS,1);
        for(float d:{-1.f,1.f}){
            V q=c+R*V(0,0,5.55f*d)*s;
            cyl(q+R[2]*d*2.23f*s,2.13f*s,.88f*s,BLACK,orient(R[2]*d),20);
            cyl(q+R[2]*d*2.72f*s,1.18f*s,.39f*s,TITANIUM,orient(R[2]*d),18,.84f);
        }
    }
    part=old;
 }
 void skin(int id);
 void apron(int id);
 void flagship(int id);
 void gantry();
 void gannetBell(V p,float a,M R);
 void gannetShoe(V p,M B,float a,int n,float len,Paint finish);
 void gannetVent(V p,V size,M frame,int count,int material);
 void gannetFittings();
 void formEdges();
 void fittings(int id);
 void sounding();
 void hardpoints(int id);
 void corridors(int id);
 void custody(int id);
 void traction();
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
    drafting=false;
    if(id==GATE||id==CRADLE)skin(id);
    formEdges();
    if(rich)fittings(id);
    if(rich&&id>=JUDGE&&id<=RAZOR){stat();custody(id);}
    if(rich&&(id==SOUND||id==LIP)){stat();apron(id);}
    if(rich&&id==SOUND){stat();flagship(id);}
    if(rich&&id==NEEDLE){stat();gantry();}
    out.fit(bounds[id]);
    if(id==SOUND||id==JUDGE){hardpoints(id);corridors(id);}
    if(rich&&id==SOUND&&!std::getenv("TARE_BARE_DRIVE")){stat();traction();}
    return std::move(out);
 }
};
