#pragma once
// Rán auxiliary hulls. Dimensions are the stations of Build::support and
// Build::civilian prior to metric fit. Keep each light's actual triangles
// and the complete drive stacks, including the lips used in the survey.
// The hot rectangles on Weir retain both the backing height and bar pitch.
namespace yard2300 {
using Loop=vector<V>;
struct Frame {
    Build &b;
    int id;
    bool fine,rich;
    V lo=V(1e6f),hi=V(-1e6f);
    Frame(Build &build,int h):b(build),id(h),fine(b.fine),rich(b.rich){}
    void fixtures(){
        for(auto &m:b.out.parts){
            m.limits();lo=glm::min(lo,m.lo);hi=glm::max(hi,m.hi);
            vector<char> keep(m.t.size());
            for(int j=0;j<int(m.t.size());++j){
                int mat=m.col[j].m;
                Tri t=m.t[j];
                auto a=m.p[t.a],d=m.p[t.b],e=m.p[t.c];
                // Retain all the lamps and incandescence from the early
                // blocking geometry, including the moving projector core.
                if(mat>=COLD||mat==RADIATOR)keep[j]=1;
                if(id==TENDER&&mat==SEAM&&std::min({a.y,d.y,e.y})>74.f)keep[j]=1;
                // Locate a whole turned motor by its emissive disk after
                // the dark backing. Match Build::engine at all three LODs.
                if(j>0&&(mat==BLUE||mat==EMBER)&&m.col[j-1].m==SEAM){
                    int n=id==POD?16:24,nx=fine?n:n/2;
                    int start=j-3*nx*8-(4*nx-4);
                    int end=j+12*nx-4;
                    if(fine)end+=44+nx*8+12*(n+(n+2)/3);
                    assert(start>=0&&end<=int(m.t.size()));
                    for(int k=start;k<end;k++)keep[k]=1;
                }
            }
            // Preserve the authored pivot, axis, speed and clock.
            vector<int> lut(m.p.size(),-1);vector<V> pos;
            auto copy=[&](uint v){
                if(lut[v]<0){lut[v]=pos.size();pos.push_back(m.p[v]);}
                return uint(lut[v]);
            };
            int k=0;
            for(int j=0;j<int(m.t.size());j++)if(keep[j]){
                auto t=m.t[j];
                m.t[k]={copy(t.a),copy(t.b),copy(t.c)};
                m.col[k++]=m.col[j];
            }
            m.p.swap(pos);m.t.resize(k);m.col.resize(k);
        }
        b.stat();
    }
    // Rounded returns are confined to the edge itself. Broad lengths of
    // the ceramic film stay flat, including along a sharply folded chine.
    struct Profile {float x,y,z,h,w,ch=.31f;};
    static Loop section(Profile p){
        const float h=p.h,w=p.w,s=std::min(w,h)*p.ch;
        Loop r;
        for(auto pt:{V2(h,-w+s),V2(h,w-s),V2(h-s,w),V2(-h+s,w),
               V2(-h,w-s),V2(-h,-w+s),V2(-h+s,-w),V2(h-s,-w)})
            r.push_back({p.x,p.y+pt.x,p.z+pt.y});
        return r;
    }
    void shell(const vector<Loop>& stations,vector<Paint> finish,float bevel=.8f,
               V origin=O,M R=I,bool sealed=true){
        // Adjacent facets share a continuous radiused tangent. The coating
        // does not get a painted line at any station or subdivision.
        int cuts=rich?4:fine?1:0;
        int n=stations[0].size(),steps=1+cuts;
        Mesh &m=b.m();int prev=-1;
        auto cap=[&](int root,int dir,Paint mat){
            V aim=O;
            for(int j=0;j<n*steps;j++)aim+=m.p[root+j]/float(n*steps);
            int pole=m.push(aim);
            for(int j=0;j<n*steps;j++)m.tri(pole,root+j,root+(j+n*steps+dir)%(n*steps),mat);
        };
        for(auto &r:stations){
            int k=m.p.size();
            for(int j=0;j<n;j++){
                V c=r[j],u=r[(j+n-1)%n]-c,v=r[(j+1)%n]-c;
                if(!cuts){m.push(origin+R*c);continue;}
                float f=std::min(bevel,.28f*std::min(length(u),length(v)));
                u=unit(u)*f;v=unit(v)*f;
                for(int l=0;l<=cuts;l++){
                    float a=float(l)/cuts;
                    m.push(origin+R*(c+sq(1-a)*u+sq(a)*v));
                }
            }
            if(prev>=0){
                for(int j=0;j<n*steps;j++){
                    int q=(j+1)%(n*steps);
                    int edge=((j+(steps+1)/2)/steps+n-1)%n;
                    Paint mat=finish[edge%finish.size()];
                    m.quad(prev+j,k+j,k+q,prev+q,mat);
                }
            }else if(sealed)cap(k,1,finish.back());
            prev=k;
        }
        if(sealed)cap(prev,-1,finish.back());
    }
    void sleeve(const vector<Profile>& p,vector<Paint> coat,float bevel=.7f,V o=O,M R=I,bool cap=true){
        vector<Loop> r;
        for(auto v:p)r.push_back(section(v));
        shell(r,coat,bevel,o,R,cap);
    }
    // The aft thermal break takes the complete annular load into a fairing.
    // All new faces are outside the exhaust cone or behind the active disk.
    void fair(V p,float r){
        if(!fine)return;
        int n=rich?80:28;
        b.turn(p,I,n,{{.292f*r,1.018f*r,INK},{.339f*r,1.037f*r,IRON},
            {.86f*r,1.044f*r,BLACK},{.888f*r,1.071f*r,IRON},{.901f*r,1.088f*r,STEEL},
            {.934f*r,1.091f*r,IRON},{1.257f*r,1.024f*r,INK},{1.5f*r,r,BLACK}});
        if(!rich)return;
        // Ceramic recollimator transitions are separated from the electroded
        // throat by a carbon gap. These are short radii around the datum lip.
        b.turn(p,I,96,{{-.055f*r,.948f*r,IRON},{-.048f*r,.935f*r,INK},
            {-.022f*r,.926f*r,STEEL},{.006f*r,.923f*r,IRON},
            {.056f*r,.924f*r,BLACK},{.082f*r,.894f*r,STEEL},{.116f*r,.871f*r,IRON}});
        for(int j=0;j<32;j++){
            float u=j*TAU/32,h=TAU/32;
            b.ring(p+X*r*.189f,1.057f*r,.032f*r,.294f*r,
                j%8?Paint(IRON,1.08f):Paint(STEEL,.759f),I,4,u+.029f*h,u+.971f*h,1.004f);
            if(j%4==0)b.ring(p+X*.348f*r,1.070f*r,.016f*r,.031f*r,
                STEEL,I,6,u+.038f*h,u+.962f*h);
        }
    }
    // Both the fixed lateral pairs and the yawing dorsal array use the
    // same three emitters. Two cooling trunks run back into the annular
    // return race around the optical axis. The emitting slots are untouched.
    void projector(V p,M R,float scale,bool mobile){
        auto at=[&](float x,float y,float z){return p+R*V(x,y,z)*scale;};
        M rotor=R*rz(.5f*PI);int steps=rich?72:fine?36:12;
        auto disc=[&](float y,float r,float h,Paint m,float end=1){
            b.cyl(at(0,y,0),r*scale,h*scale,m,rotor,steps,end);
        };
        auto hoop=[&](float y,float r,float w,float h,Paint m){
            b.ring(at(0,y,0),r*scale,w*scale,h*scale,m,rotor,steps);
        };
        disc(.01,12.22,2.87,INK,.89);
        disc(1.93,10.92,1.46,Paint(IRON,1.16f),.89f);
        disc(2.82,9.54,.46,BLACK,.974f);
        if(fine){
            hoop(2.29,9.99,.46,.17,STEEL);
            if(mobile){
                hoop(3.24,9.60,.48,.43,STEEL);
                hoop(3.16,9.036,.462,.37,INK);
            }else{
                hoop(3.27,8.73,1.07,.49,STEEL);
                hoop(3.36,8.19,.79,.49,INK);
            }
        }
        if(rich){
            for(int i=0;i<24;i++){
                float u=i*TAU/24;
                b.ring(at(0,2.82,0),9.48f*scale,.31f*scale,.53f*scale,
                    i%6?IRON:TITANIUM,rotor,4,u+.022f,u+TAU/24-.022f);
                if(i%6==0)b.ring(at(0,2.91,0),9.44f*scale,.19f*scale,.47f*scale,
                    BLACK,rotor,5,u+.038f,u+TAU/24-.038f);
            }
        }
        if(mobile&&fine)b.part=1;
        disc(3.628,7.71,.952,INK,.94f);
        disc(4.08,7.11,.58,IRON,.88f);
        auto sh=[&](vector<Profile> stations,vector<Paint> mats,float bevel){
            for(auto &v:stations){v.x*=scale;v.y*=scale;v.z*=scale;v.h*=scale;v.w*=scale;}
            sleeve(stations,mats,bevel*scale,p,R);
        };
        sh({{-7.44,7,0,1.12,3.36},{-5.94,7.06,0,2.24,5.34},
            {-1.61,7.02,0,2.62,6.823},{3.16,7.08,0,2.41,5.18},{5.72,7,0,2.06,3.55}},
            {Paint(STEEL,.74),IRON,INK,IRON,BLACK,IRON,INK,IRON},.28);
        for(float s:{-1.f,1.f}){
            sh({{-5.8,7.51,5.14f*s,.64,1.08},{-.61,7.24,5.64f*s,2.29,1.56,.61},
                {4.1,7.11,4.32f*s,1.86,1.39},{9.2,7.01,3.40f*s,1.37,1.22},
                {18.72,6.92,3.28f*s,.943,1.11},{21.89,6.98,3.11f*s,.51,.741}},
                {Paint(STEEL,.92),IRON,Paint(IRON,.76),INK,BLACK,INK,Paint(IRON,.76),IRON},.14);
            if(fine){
                V hub=at(-.44,7,6.42*s);
                M arm(R[2]*s,R[1],-R[0]*s);
                b.cyl(hub,2.24f*scale,1.42f*scale,INK,arm,steps,.81f);
                b.ring(hub+.77f*scale*arm[0],1.69f*scale,.18f*scale,.23f*scale,STEEL,arm,steps);
                b.cyl(hub+.81f*scale*arm[0],1.42f*scale,.28f*scale,BLACK,arm,steps,.94);
                b.cyl(hub+.941f*scale*arm[0],.91f*scale,.082f*scale,IRON,arm,steps,.96);
            }
            if(rich){
                for(int j=0;j<2;j++){
                    float y=j?1:-1;
                    b.pipe({at(7,7+.56f*y,3.12f*s),at(9,7+.56f*y,2.12f*s),
                        at(18.72f,7+.49f*y,2.13f*s),at(20,7+.38f*y,2.43f*s)},
                        .177f*scale,IRON,12);
                }
                for(int j=0;j<16;j++){
                    V q=at(10.17f+.61f*j,7,2.13f*s);
                    b.box(q,V(.05f,1.03f,.19f)*scale,INK,R);
                    b.rod(q-R[2]*s*.28f*scale+R[1]*.36f*scale,
                        q+R[2]*s*.45f*scale+R[1]*.86f*scale,.071f*scale,STEEL,10);
                }
            }
        }
        if(id==TENDER&&(mobile||std::abs(R[1].z)>.75f)){
            float roof=(mobile?hi.y-p.y:hi.z-std::abs(p.z))/scale;
            if(mobile&&fine)roof=10.78f;
            sh({{-4.8f,9.05f,0,.51f,2.14f},{-2.8f,9.37f,0,roof-9.37f,2.51f},
                {.1f,9.37f,0,roof-9.37f,2.41f},{3.5f,9.29f,0,.53f,1.31f}},
                {Paint(IRON,1.31),STEEL,INK,BLACK},.19);

        }
        if(fine){
            V c=at(5.671,7,0);
            b.ring(c,1.89f*scale,.22f*scale,1.63f*scale,INK,R,steps);
            b.ring(c+R[0]*scale*.84f,1.843f*scale,.15f*scale,.2f*scale,STEEL,R,steps);
            b.port(at(-7.41,7,0),M(-R[0],R[1],-R[2]),2.1f*scale,5.21f*scale,.37f*scale,INK,GLASS,2);
        }
        b.stat();
    }

    // Armoured heat exchanger. Two headers take axial growth at opposite
    // ends. The steam-coloured conduits end in recessed pintles, never
    // traverse the top of a hot bar and have independent returns.
    void bank(float x,float s,int index){
        M R(X,Y,Z*s);
        V p(x,0,147*s);
        auto at=[&](float u,float y,float z){return p+R*V(u,y,z);};
        sleeve({{-50.68,36,-1,10,22,.52},{-46,43,0,16.5,25,.48},
            {-39,43,0,20,29,.48},{37,43,0,20,29,.48},{45,42,1,15,25,.49},{50.6,34,0,8,21,.48}},
            {INK,Paint(IRON,1.27),INK,BLACK},1.5,p,R);
        sleeve({{-43,55,0,5,21,.5},{-38,62.5,0,9,24.4,.33},
            {-35,63.5,0,10.44,25.6,.32},{35,63.5,0,10.44,25.6,.32},
            {38,62.5,0,9,24.4,.33},{43,55,0,5,21,.5}},
            {BLACK,IRON,Paint(STEEL,.655),INK},.73,p,R);
        // Float the tray above the return plenum on compliant cold feet.
        // The plenum crown is Y=73.94 and the tray underside Y=74.055.
        // Two rows leave room for expansion. Both bite into solid support.
        int feet=fine?11:3;
        for(float d:{-1.f,1.f})for(int j=0;j<feet;j++){
            float u=(j-.5f*(feet-1))*(65.f/feet);
            b.box(at(u,73.986f,15.8f*d),V(fine?2.9f:8.9f,.88f,6.31f),INK);
        }
        if(!fine)return;
        for(float d:{-1.f,1.f}){
            // An expansion joint sits below the hot plane, with its rod
            // ending at the root of the sliding refractory edge.
            b.cyl(at(38*d,53,25),5.94,14.6,INK,M(Z*s,Y,-X*s),rich?48:16,.93);
            V hub=at(38*d,53,33.03);
            M joint(Z*s,Y,-X*s);
            b.turn(hub,joint,rich?54:24,{{-4,5.61,STEEL},{.32,5.45,IRON},
                {.86,4.94,INK},{1.35,4.75,IRON},{1.47,3.81,BLACK},
                {.71,3.54,INK},{-.4,3.26,BLACK}});
            b.cyl(hub,3.54f,1.51f,IRON,joint,rich?48:16);
            // Outer side and hinge brackets protect the travelling valve.
            b.pipe({at(38*d,53,26),at(38*d,63,26),at(38*d,67,22),
                at(38*d,67,-19),at(38*d,61,-26),at(38*d,43,-29)},
                2.15,Paint(STEEL,.68),rich?16:8);
            b.pipe({at(38*d,53,29),at(38*d,42,29),at(36*d,35,28),
                at(29*d,30,29)},2.91f,IRON,rich?16:8);
            V spine=at(0,65,25*d);
            sleeve({{-33,0,0,1.32,1.91},{-28,1.5,0,2.73,2.31},
                {28,1.5,0,2.73,2.31},{33,0,0,1.32,1.91}},
                {Paint(IRON,1.21),STEEL,INK,IRON},.37,spine,R);
            // The retaining rails allow the hot bars to grow under them.
            // Lower edge 77.265, top of each hot bar 77.07.
            float zRail=d<0?-9.f:10.f;
            b.box(at(0,77.88f,zRail),{70,1.23,1.31},INK);
            for(float u:{-1.f,1.f})
                b.rod(at(34.65f*u,73,zRail),at(34.65f*u,77.91f,zRail),.693f,STEEL,10);
            if(!rich)continue;
            for(int j=0;j<4;j++){
                float a=j*TAU/4;
                b.ring(hub+joint[0]*.87f,5.18f,.38f,.28f,Paint(STEEL,1.17),joint,13,
                    a+.026f,a+TAU/4-.026f);
            }
            for(int j=0;j<4;j++){
                float z=-12.27f+j*8.113f;
                b.ring(at(38*d,67,z),2.55,.41,.85,BLACK,joint,26);
                b.ring(at(38*d,67,z-.46f),2.33,.26,.15,STEEL,joint,24);
            }
            b.ring(at(38*d,59,26),2.37,.31,.41,INK,rz(.5*PI),24);
            b.ring(at(38*d,52,-27.5),2.41,.3,.7,STEEL,orient(V(0,18,3*s)),24);
            V bearing=at(0,68,25*d);
            b.cyl(bearing,1.51,61,INK,I,24);
            for(int i=0;i<4;i++){
                V q=bearing+X*(17.f*(i-1.5f));
                b.ring(q,1.821,.45,1.93,STEEL,I,24);
                b.ring(q+X*.85f,1.96,.18,.235,TITANIUM,I,24);
            }
            // Each thermal finger has a cold sliding contact beneath it.
            // Recess these contacts to avoid occluding the measured surface.
            for(int j=0;j<11;j++){
                float k=(j-5)*(65.f/11);
                V c=at(k,72.45,22.036*d);
                b.port(c,M(Z*s*d,Y,-X*s*d),2.36,4.32,1.038,IRON,INK,1);
                for(float u:{-1.f,1.f})b.rod(c+X*u*1.33f-Y*.787f,
                    c+X*u*1.33f+Y*1.08f,.14f,STEEL,8);
            }
        }
        if(!rich)return;
        V n=Z*s;
        // A dial on the isolated branch, aimed at the service gallery.
        V valve=at(0,41,29.5);
        b.turn(valve,M(n,Y,-s*X),48,{{-3,9,IRON},{.13,8,STEEL},{.44,7.36,INK},
            {.62,6.82,BLACK},{.13,6.07,INK},{.13,4.05,IRON},{.42,3.81,TITANIUM},{.44,2.89,GLASS}});
        b.cyl(valve,3.1f,.79,GLASS,M(n,Y,-s*X),36);
        for(int i=0;i<3;i++){
            float a=i*TAU/3;
            b.ring(valve+.78f*n,7.41f,.83f,.381f,index==2&&i==0?RUST:IRON,
                M(n,Y,-s*X),17,a+.12f,a+TAU/3-.12f);
        }
        // The front cut in the film lands at the inboard elbow on bank 2.
        if(index==2){
            auto c=at(2.78,67.07,-25.205);
            b.cyl(c,5.67,3.4,INK,orient(-n),48);
            b.turn(c,orient(-n),56,{{.16,5.13,STEEL},{2.16,5.03,IRON},
                {2.65,4.51,INK},{3.16,3.62,BLACK},{2.93,3.17,STEEL}});
            b.cyl(c-3.07f*n,3.33f,.541f,IRON,orient(-n),40);
        }
    }
    // Refractory bridge. Light travels through a recessed spool on the
    // protected side of the hand-off ledge. It reaches the donor endpoints.
    void inlet(float x,float s){
        V p(x,55.49f,139.142f*s);
        M R(Y,-X,s*Z);
        int n=rich?72:24;
        b.cyl(p-Y*8.95f,12.67,13.24,IRON,R,n,.69);
        b.turn(p,R,n,{{-4.46f,9.68f,IRON},{-3.21f,9.25f,INK},{-2.61f,8.51f,STEEL},
            {-2.03f,8.27f,IRON},{-1.72f,7.62f,BLACK},{-2.78f,6.32f,INK}});
        b.cyl(p-2.42f*Y,6.77f,1.224f,GLASS,R,n,.85);
        if(!rich)return;
        for(int j=0;j<12;j++){
            float a=j*TAU/12;
            b.ring(p-Y*1.81f,7.65f,.77f,.62f,j%3?IRON:TITANIUM,R,7,a+.031f,a+TAU/12-.031f);
        }
        b.ring(p-Y*1.73f,5.64f,.157f,.181f,STEEL,R,64);
    }
    // Lateral donor and vent ends use the same replaceable plug. The
    // optical surface is at x = 0 in plug axes. A narrow blast rim and
    // three sacrificial keys protect the mouth without blocking its axis.
    void transfer(V p,M R,float r,bool exhaust=false){
        int n=rich?64:fine?28:12;
        auto at=[&](float t){return p+R[0]*(r*t);};
        b.cyl(at(-1.16f),1.49f*r,1.85f*r,IRON,R,n,.751f);
        b.turn(p,R*r,n,{{-1.51f,1.41f,INK},{-.96f,1.46f,IRON},{-.72f,1.41f,STEEL},
             {-.68f,1.37f,INK},{-.41f,1.24f,IRON},{-.137f,1.18f,STEEL},
             {-.03f,1.031f,INK},{-.094f,.947f,BLACK},{-.42f,.91f,INK}});
        b.cyl(at(-.267f),.96f*r,.534f*r,exhaust?INK:GLASS,R,n,.878f);
        if(!fine)return;
        b.ring(at(-.143f),.938f*r,.096f*r,.228f*r,STEEL,R,n);
        b.ring(at(-.31f),1.276f*r,.163f*r,.16f*r,INK,R,n);
        for(int j=0;j<3;j++){
            float a=TAU*(j+.5f)/3;
            b.ring(at(-.132f),1.218f*r,.164f*r,.118f*r,j?IRON:TITANIUM,
                   R,rich?8:3,a-.116f,a+.116f);
            if(rich)b.ring(at(-.111f),1.209f*r,.093f*r,.109f*r,INK,R,6,a-.072f,a+.072f);
        }
        if(rich&&exhaust){
            b.ring(at(.014f),.816f*r,.081f*r,.036f*r,BLACK,R,n);
            for(int j=0;j<7;j++){
                float a=j*TAU/7;
                b.ring(at(.004f),.706f*r,.511f*r,.023f*r,IRON,R,9,a+.017f,a+TAU/7-.017f);
            }
        }
    }
    void tender(){
        sleeve({{-430,3,0,37,33,.54},{-397,1,0,49,61,.51},{-303,1,0,61,86,.54},
            {-206,2,0,65,95,.46},{-148,2,0,65,96,.45},{-15,0,0,59,95,.46},
            {82,0,0,52,93,.52},{161,-1,0,46,87,.41},{223,.66,0,39,77,.56},
            {322,1,0,32,61,.61},{424,7,0,25,42,.57},{485,13,0,13,25,.66},
            {507,16,0,6,16,.61},{511,16,0,3.36,11,.62}},
            {Paint(STEEL,.77),Paint(IRON,1.41),IRON,INK,Paint(IRON,.91),INK,IRON,Paint(IRON,1.41)},2.5);
        fair({-450,0,0},41);
        // The reactor stays under the continuous load spine. A separate
        // short, bevelled shelf takes the projector without an open deck.
        sleeve({{-399,39,0,5,16},{-346,57,0,15,38},{-265,62,0,19,51},
            {-232,62,0,14,55,.57},{-198,63,0,13,55,.61},{-149,62,0,13,54,.56},
            {-92,58,0,13,48},{-37,52,0,13,31},{34,51,0,8,27}},
            {Paint(IRON,1.29),IRON,INK,IRON},1.78);
        // A narrow thermal downpipe sits above the ventral service arch.
        sleeve({{-372,-41,0,5,28},{-299,-47,0,19,42},{-198,-51,0,14,44},
            {-74,-49,0,-49-lo.y,41},{45,-42,0,18,48},{191,-36,0,13,43},
            {306,-22,0,9,29},{391,-12,0,4,18}},
            {BLACK,INK,Paint(IRON,.84),IRON},1.5);
        sleeve({{62,39,0,9,32},{132,38,0,11,39},{162,36,0,12,27},
            {209,36,0,12,22},{235,36,0,12,17},{270,33,0,6,12}},
            {IRON,Paint(STEEL,.72f),INK,IRON},1.3);
        projector({-174,76,0},I,2.37,true);
        projector({221,48,0},I,1.45,false);
        if(fine){
            // A two-bearing, aft-looking metrology head shares the root
            // of the projector's fibre clock. The top face sets height.
            sleeve({{-339,61,-27,6,16},{-303,69,-27,13,19},{-253,71,-27,9,16},
                {-228,70,-27,7,8}}, {INK,IRON,BLACK,IRON},1.38);
            V c(-282,79,-27);
            M R(Y,-X,Z);
            b.turn(c,R,rich?64:24,{{-4,13,IRON},{.3,12,STEEL},{2.1,10,INK},
                {2.88,8.96,BLACK},{3.75,8.23,IRON},{14,5.6,INK},{16.61,5.74,STEEL}});
            V p=c+Y*(hi.y-79.f);
            b.cyl(p-Y*4.6f,6.73,9.2,INK,R,rich?56:24,.84);
            b.ring(p-Y*3.77f,6.82,1.23,4.1,GLASS,R,rich?56:24);
            b.ring(p-Y*.82f,6.55,1.1,.81f,STEEL,R,rich?56:24);
        }
        for(float s:{-1.f,1.f}){
            M side(X,Y,s*Z);
            fair({-424,-6,118*s},41);
            // Tapered exchanger girders bridge both wing roots, with the
            // vulnerable returns recessed inside. Each end fractures clear.
            sleeve({{-406,-4,116,34,29,.65},{-378,-5,118,47,56,.62},
                {-331,-4,122,54,58,.62},{-278,-3,120,57,61,.59},
                {-251,-3,119,56,60,.57},{-207,-3,119,55,60,.52},
                {16,-4,122,53,58,.58},{114,-6,125,47,51,.65},
                {168,-5,126,44,41,.64},{217,1,123,34,41,.65},
                {294,1,94,26,29,.48},{324,4,79,16,19,.62},
                {346,7,58,9,8,.68},{366,6,57,7,8,.72},{388,7,57,3,7,.68}},
                {Paint(IRON,1.17),IRON,Paint(IRON,.71),INK,BLACK,Paint(IRON,.9),INK,IRON},2.1,O,side);
            sleeve({{-405,2,77,13,16},{-345,1,77,39,31},{-244,3,79,44,36},
                {-32,1,77,39,31},{165,6,76,36,45},{231,9,80,27,38},
                {317,3,60,18,29},{347,6,52,13,13},{427,6,45,9,14}},
                {Paint(IRON,1.25),IRON,INK,BLACK},1.8,O,side);
            // Outer continuous bumper around a cold return line. Upper
            // longitudinal header terminates short of each side projector.
            for(float d:{-1.f,1.f}){
                sleeve({{-371,-3,149,9,13},{-322,-15,163,13,16},
                    {-265,-17,171,12,15},{-142,-18,170,12,14},
                    {44,-22,169,9,13},{158,-18,150,7,13},{224,-12,132,4,9}},
                    {INK,Paint(STEEL,.59),IRON,INK},1.3,O,M(X,d*Y,s*Z));
            }
            projector({-244,8,178*s},rx(.5f*PI*s),1.88,false);
            for(int i=0;i<5;i++)bank(-338+102*i,s,i);
            if(fine){
                // Recess beneath a whole wing. One feed and one return,
                // each interrupted only at the independently closing roots.
                for(int k=0;k<2;k++){
                    float z=(179.5f+k*4.5f)*s;
                    b.pipe({{-387,22,161*s},{-377,36,z},{-320,36,z},{69,36,z},{119,32,z},
                        {146,27,165*s}},k?1.64f:2.63f,k?INK:IRON,rich?16:8);
                    for(int i=0;i<5;i++){
                        float x=-338+i*102;
                        b.cyl({x,36,z},k?2.01f:3.04f,20,INK,I,rich?28:10);
                        b.ring({x+7.6f,36,z},k?2.29f:3.33f,.531,1.72,STEEL,I,rich?28:12);
                        b.ring({x-7.6f,36,z},k?2.29f:3.33f,.531,1.72,STEEL,I,rich?28:12);
                    }
                }
            }
            // The dorsal forward ledge meets the visible shield handoff.
            sleeve({{137,23,128,13,11},{161,29,136,16,19},{206,32,136,16,22},
                {226,29,131,11,17},{258,21,113,6,12}}, {IRON,Paint(STEEL,.71),INK,IRON},.83,O,side);
            inlet(205.66,s);
            // Aft handoff passes beneath the radiator and exits outside
            // the flank. The common return vents on the opposite shoulder.
            transfer({-147.17,20,191.2f*s},M(s*Z,Y,-s*X),8.39f);
            transfer({-57.6,44.6,178.5f*s},M(s*Z,Y,-s*X),4.12f,true);
            // Recessed belly shoes keep their sight line during the roll.
            sleeve({{-67,-44,104,7,13},{-44,-50,109,10,17},
                    {-21,-52,109,9,17},{-4,-48,110,9,15},{17,-39,111,6,9}},
                    {INK,IRON,Paint(STEEL,.65),INK},.97,O,side);
            transfer({-25.37,-66,109*s},M(-Y,X,s*Z),7.51f);
            // Steering slit and protected leading thermal knife.
            sleeve({{234,8,59,18,17},{283,9,63,15,17},{343,9,63,14,11},
                {357,8,62,10,6},{384,8,62,6,6},{435,8,52,3,4},{476,11,31,2,2}},
                {Paint(STEEL,.635),IRON,INK,BLACK},.86,O,side);
            // Protected feedback aperture and capture pallet. The return
            // is wider than a beam at the transfer interface in shot 26.
            sleeve({{219,16,102,17,21,.62},{273,18,104,17,18,.59},
                {295,22,101,12,14,.61},{323,21,100,10,11,.48},
                {337,17,88,8,10,.64},{348,12,62,5,7,.47}},
                {Paint(STEEL,.67),IRON,INK,BLACK},1.17,O,side);
            if(fine){
                for(float d:{-1.f,1.f})
                    b.rod({348,8+3.08f*d,67.3*s},{391,8+1.74f*d,67.3*s},
                        1.11f,STEEL,rich?16:8);
                b.port(V(309,22,117*s),M(s*Z,Y,-X*s),14.8,37,7,INK,GLASS,3);
            }
        }
    }

    // Paired look-ahead mirrors. The external guard is a sharp trapezoid,
    // spaced off the actual window. The stationary labyrinth is concentric
    // with the rotating mirror in metres, accounting for anisotropic fit.
    void glass(float s){
        const V o(477,20,58*s);
        const M fit(X,Y*((bounds[PICKET].z/(hi.z-lo.z))/(bounds[PICKET].y/(hi.y-lo.y))),Z*s);
        const int n=rich?80:fine?28:12;
        auto at=[&](float x,float y,float z){return o+fit*V(x,y,z);};
        auto casing=[&](float x,float h,float w,float ch,float slope){
            auto r=section({x,0,0,h,w,ch});
            for(auto &v:r)v.x-=slope*v.y;
            return r;
        };
        // Real cut-away returns on the leading dust deflector.
        Loop a=casing(-2,17.5,18,.59,0),d=casing(12.4,16.5,17,.6,-.31);
        Loop rear=casing(-4.7,15.26,15.24,.54,0);
        shell({a,casing(9.6,17,17.6,.59,-.309f),d,
                casing(12.96,16.09,16.59,.62,-.31),
                casing(12.7,15.38,15.46,.56,-.31),rear},
                {Paint(IRON,1.23),STEEL,IRON,Paint(INK,.81)},.47f,o,fit,false);
        // Clear aperture radius 11.84 at every field angle. The bearing
        // starts beyond 12.67, with dual coolant seals around the bore.
        b.turn(o,fit,n,{{-7.43,18.41,IRON},{-5.4,17.38,INK},{-5,16.65,STEEL},
            {-4.95,15.14,IRON},{-3.71,15.04,INK},{4.11,15.11,IRON},
            {4.71,14.69,STEEL},{4.78,13.61,IRON},{4.12,12.69,BLACK},{-6.42,12.67,BLACK}});
        auto ring=[&](float x,float r,float w,float h,int mat){
            b.ring(at(x,0,0),r,w,h,mat,fit,n);
        };
        if(fine){
            for(float x:{-3.22f,-1.76f}){
                ring(x,13.24,.47,.58,IRON);
                ring(x+.384f,13.29,.45,.21,STEEL);
            }
            for(int k=0;k<8;k++){
                float q=k*TAU/8;
                b.ring(at(5.03,0,0),14.93,.91,.823,k%2?IRON:STEEL,fit,
                    rich?11:4,q+.08f,q+TAU/8-.08f);
            }
            if(rich){
                for(int k=0;k<3;k++){
                    float a=k*TAU/3;
                    b.ring(at(4.95,0,0),13.96,.144,.117,TITANIUM,fit,26,a+.138f,a+TAU/3-.138f);
                }
                b.motor(COIL,-.049f*s,o,X);
            }
        }
        // A rolled off-axis pupil sweeps a small circle while the fixed
        // outer cowl remains motionless. The opposite pupil counter-rotates.
        b.turn(o,fit,n,{{-6.78,12.17,INK},{1.12,12.21,STEEL},{1.66,11.73,IRON},
            {1.73,10.74,BLACK},{.33,10.29,INK},{-.28,9.83,IRON},{-.44,8.88,GLASS}});
        b.cyl(at(-3.81,0,0),11.73,5.47,BLACK,fit,n);
        if(fine){
            for(int k=0;k<3;k++)ring(.52f-1.51f*k,11.81,.48,.26,STEEL);
            ring(1.82f,11.38,.29,.24,IRON);
            ring(-.414f,9.681,.251,.253,TITANIUM);
        }
        V focal=at(-.92,1.17,.504);
        M optical=fit*rz(.031f)*ry(.018f);
        // Slightly tilted objective with a recessed, blackened edge.
        b.turn(focal,optical,n,{{-.32,8.51,IRON},{.13,8.34,STEEL},
            {.16,8.14,BLACK},{.08,7.94,GLASS},{.26,6.02,GLASS},
            {.36,4.83,GLASS},{.43,3.27,GLASS},{.47,1.01,GLASS},{.47,.181,GLASS}});
        b.cyl(focal+optical[0]*.45f,.45,.05,GLASS,optical,rich?32:12);
        if(rich){
            // Annular slit encoder. Two optics can disagree and be
            // isolated independently, with all parts inside the baffle.
            for(int k=0;k<53;k++){
                float a=k*TAU/53;
                b.ring(at(2.031,0,0),11.93,k%13?.208:.46,.337,k%13?INK:STEEL,fit,3,
                       a+.016f,a+TAU/53-.016f);
            }
            for(int k=0;k<4;k++){
                M Q=optical*rx(k*TAU/4);
                V p=focal+Q*V(1.218,0,0);
                b.rod(p+Q*V(.49,2.31,0),p+Q*V(-.26,8.41,0),.186,INK,12);
                b.ring(p,2.37,.26,.573,IRON,Q,24,0,TAU/4);
            }
            b.cyl(focal+optical[0]*1.28f,2.44,1.06,INK,optical,36,.92f);
            b.ring(focal+optical[0]*1.784f,2.35,.22,.291,STEEL,optical,48);
            b.cyl(focal+optical[0]*1.87f,1.933,.27,GLASS,optical,36,.903f);
            b.stat();
        }
    }
    void picket(){
        fair({-450,0,0},41);
        // An exposed deep slot between the two prows keeps their horizons
        // clear. The central tenon takes tow loads independently of the glass.
        sleeve({{-429,0,0,29,31,.68},{-391,0,0,45,57,.68},
            {-292,-1,0,55,68,.71},{-159,3,0,61,71,.65},
            {-98,4,0,62,64,.63},{-43,5,0,51,59,.58},
            {66,4,0,45,53,.54},{152,5,0,37,51,.76},
            {218,7,0,32,42,.74},{268,7,0,28,36,.64},
            {363,13,0,19,23,.63},{451,17,0,11,19,.63},
            {493,17,0,7,12,.57},{501,17,0,5,7,.53},
            {508,17,0,3,5,.62},{511,17,0,1.11f,2.67f,.86f}},
            {Paint(STEEL,.66),IRON,Paint(IRON,.86),INK,BLACK,INK,Paint(IRON,.86),IRON},1.68);
        // Sloped service deck at the ranging root. The tower is a short,
        // shielded phase standard, with a slanted watch window on each side.
        float maxh=hi.y;
        sleeve({{-346,44,0,9,17},{-290,51,0,15,25,.54f},
            {-184,56,0,14,37,.55f},{-129,56,0,17,35,.59f},
            {-82,56,0,14,27,.61f},{-24,47,0,11,22,.62},{43,39,0,9,13}},
            {Paint(IRON,1.35),STEEL,IRON,INK},1.16);
        V c(-113,68,0);
        M turret(Y,X,-Z);
        if(fine){
            b.turn(c,turret,rich?76:24,{{-8,26,INK},{1,25.6,IRON},{4,23.71,STEEL},
                {5,22,INK},{6,19.63,BLACK},{10,18.34,IRON},{14,14,INK}});
            b.ring(c+Y*10.f,18.38,2.16,4.23,GLASS,turret,rich?64:24);
            b.cyl(c+Y*8.72f,18,12.42,INK,turret,rich?60:24,.82);
            b.ring(c+Y*14.71f,15.64,1.22,.977,STEEL,turret,rich?64:24);
            if(rich)for(int i=0;i<6;i++){
                float a=i*TAU/6;
                b.ring(c+Y*11.06f,18.938,1.46,5.81,IRON,turret,4,a-.061f,a+.061f);
                b.ring(c+Y*8.81f,19.64,.58,.922,BLACK,turret,8,a+.085f,a+TAU/6-.085f);
            }
        }
        float foot=fine?81.f:59.f;
        V o(-113,.5f*(foot+maxh),0);
        float h=.5f*(maxh-foot);
        sleeve({{-26,-.417f*h,0,.31f*h,7},{-19,0,0,h,11},
            {1,0,0,h,13},{17,-.32f*h,0,.649f*h,10},{24,-.46f*h,0,.491f*h,4}},
            {IRON,Paint(STEEL,.74),INK,IRON},.78,o);
        if(fine)for(float s:{-1.f,1.f}){
            V loc=o+V(-7,1,12.51*s);
            b.port(loc,M(s*Z,Y,-X*s),9.2,16,2.1,STEEL,GLASS,1);
        }
        sleeve({{-372,-28,0,9,31},{-305,-43,0,16,62},{-157,-50,0,-50-lo.y,68},
            {-54,-48,0,18,62},{93,-43,0,11,49},{226,-19,0,12,32},
            {333,-8,0,4,17}},
            {INK,IRON,Paint(IRON,.92),BLACK},1.01);
        sleeve({{47,31,0,14,26},{119,36,0,11,31},{182,41,0,7,23},
            {235,41,0,7,18},{271,33,0,4,11}},
            {IRON,Paint(STEEL,.65),INK,INK},.87);
        projector({221,48,0},I,1.45,false);
        for(float s:{-1.f,1.f}){
            M r(X,Y,Z*s);
            fair({-425,0,96*s},26);
            sleeve({{-411,0,96,26,19,.61},{-368,2,103,44,34,.63},
                {-302,3,102,56,48,.59},{-202,5,104,52,46,.61},
                {-91,6,104,43,42,.63},{27,8,101,31,33,.58},
                {133,10,96,25,27,.66},{254,10,85,21,22,.59},
                {316,11,74,19,21,.61},{339,15,60,17,14,.57},
                {352,21,55,11,12,.64},{386,21,55,11,12,.64},
                {398,18,57,15,16,.61},
                {429,18,58,17,17,.62},{466,20,58,15,19,.56},
                {470,20,58,14,18,.59}},
                {Paint(IRON,1.32),Paint(STEEL,.78),IRON,INK,
                 Paint(IRON,.82),BLACK,INK,IRON},1.3,O,r);
            // Twin compression struts close under the crossing cheek.
            sleeve({{-392,4,59,12,16},{-317,7,66,37,39,.47},
                {-156,3,70,39,41,.52},{-78,4,70,31,37,.64},
                {48,4,65,27,41,.69},{186,7,61,22,43,.72},
                {252,9,59,15,35,.73},{327,11,53,10,15,.64},
                {351,11,54,7,10,.64},{381,11,55,7,10,.64}},
                {Paint(INK,1.29),IRON,INK,BLACK},1.31,O,r);
            sleeve({{344,8,58,7,7},{354,8,58,6,8.168},
                    {384,8,58,6,8.168},{396,9,58,7,6}},
                    {IRON,INK,BLACK,INK},.64,O,r);
            // Integrated lateral pointing slit. The original optical beacon
            // lies in the channel between the upper and lower strips.
            for(float d:{-1.f,1.f}){
                sleeve({{252,9+5*d,56,2,7},{327,8+6*d,58,4.43,9.31},
                    {355,8+5*d,58,3.6,8.71},{381,8+5*d,58,3.6,8.71},
                    {407,9+5*d,58,2.97,6.71}},
                    {IRON,STEEL,INK,BLACK},.64,O,r);
            }
            // A continuous edge rail with a cold slot behind it, mounted
            // at the same datum as the tow anchor in the close shot.
            sleeve({{386,16,21,7,8},{426,16,21,9,10},
                {458,17,21,8,11},{478,17,21,8,10},{486.01f,17.2,22,6,9}},
                {IRON,Paint(STEEL,.76),INK,IRON},.74,O,r);
            V attach(486.8827f,17.2009f,29.2607f*s);
            M a=orient(V(.85f,-.036f,.521f*s));
            b.cyl(attach-a[0]*5.63f,6.8,8.89,INK,a,rich?48:16,.78);
            b.ring(attach-a[0]*1.33f,4.96,.87,1.89,STEEL,a,rich?48:16);
            b.cyl(attach-a[0]*.49f,4.04,.98,GLASS,a,rich?36:14,.92);
            if(rich)for(int k=0;k<8;k++){
                float u=k*TAU/8;
                b.ring(attach-a[0]*1.63f,5.72,.58,1.1,IRON,a,6,u+.084f,u+TAU/8-.084f);
            }
            glass(s);
            // One long thermal trench above each prow. Two overlapping
            // roofs protect the detector train from off-axis illumination.
            sleeve({{-315,49,103,6,11},{-271,56,103,7,17},
                {-203,52,103,11,16},{-109,46,102,6,13},
                {-63,36,101,5,11},{67,28,95,5,8}},
                {INK,IRON,Paint(IRON,.88),BLACK},1,O,r);
            if(!fine)continue;
            V c(-203,63,103*s);
            b.port(c+Y*1.46f,M(Y,s*Z,X),23,127,3.8,IRON,INK);
            const int count=rich?66:22;
            for(int i=0;i<count;i++){
                float offset=112.f*(float(i+.5f)/count-.5f);
                float w=112.f/count;
                V p=c+X*offset+Y*.54f;
                b.box(p,{w*.61f,1.586f,16.8f},CHAR,rz(.165));
                if(rich)for(float j:{-1.f,1.f}){
                    b.cyl(p+Z*(7.7f*j),.297f,1.26f,STEEL,orient(Z),8);
                }
            }
            if(!rich)continue;
            // Separate receiver, skin gap and short moving thermal joint.
            b.port(V(-236,5,150*s),M(s*Z,Y,-s*X),19,46,6.2,INK,GLASS,2);
            b.port(V(-102,-8,145*s),M(s*Z,Y,-s*X),11,43,6.7,STEEL,INK);
            b.port(V(-156,-65,52*s),M(-Y,Z,X),22,77,5.1,IRON,BLACK,3);
            for(int j=0;j<2;j++){
                V p(-28+31*j,22,102*s);
                b.pipe({p,p+V(-28,5,26*s),p+V(-65,4,26*s),p+V(-86,1,24*s)},
                       1.43,INK,14);
            }
        }
    }
    void repeater(){
        // The original amber annulus sits on station +500. A conic guard
        // makes room for a black glass return and a recessed optical comb.
        V p(0,-28,0);
        int n=rich?128:fine?48:16;
        b.turn(p,I,n,{{382,103,INK},{403,117,IRON},{425,115,STEEL},
            {428,111,INK},{437,110,IRON},{449,102,INK},{451,96,BLACK},
            {455,95,IRON},{477,78,STEEL},{480,77,INK},{482,73,IRON},
            {485,72,BLACK},{492,65,INK},{498,63,STEEL},{502,59,IRON},
            {504,57,INK},{504,51,BLACK},{503,49,TITANIUM},{503,46,IRON},
            {502,41,BLACK},{497,40,BLACK}});
        if(!rich){
            b.cyl(p+X*496.f,43,5,INK,I,n);
            return;
        }
        // Mount only outside the illuminated sectors. The seven inner
        // supports join a receiver through a gap behind the orange light.
        b.cyl(p+X*493.f,42,8,BLACK,I,64);
        b.turn(p,I,96,{{496,23,INK},{501,23,STEEL},{502,22,IRON},
            {502,21,BLACK},{501.7,20,GLASS},{502,16,GLASS},
            {502.3f,11,GLASS},{502.34f,8,BLACK},{498.5,6,INK}});
        for(int j=0;j<7;j++){
            float a=TAU*j/7;
            M R=rx(a);
            b.bar(p+R*V(500.68f,22,0),p+R*V(500.74f,42,0),.72f,.83f,INK,X);
            b.ring(p+X*500.814f,39.748f,1.035f,.613f,IRON,I,12,a+.027f,a+TAU/7-.027f);
            b.ring(p+X*502.286f,46.5f,.41f,.77f,j==2?TITANIUM:INK,I,19,
                a+.017f,a+TAU/7-.017f);
        }
        for(int j=0;j<48;j++){
            float a=j*TAU/48;
            b.ring(p+X*501.22f,61.69f,j%6?1.24f:2.14f,.91f,
                j%6?IRON:STEEL,I,4,a+.016f,a+TAU/48-.016f);
            if(j%4)continue;
            M R=rx(a);
            auto at=[&](float x,float h,float w){return p+R*V(x,h,w);};
            b.rod(at(435,109,1),at(455,99,1),2.61f,INK,14);
            b.rod(at(455,99,1),at(478,79,1),1.89f,STEEL,14);
            b.ring(at(449,103,1),2.87f,.62f,3.67f,IRON,R*rz(-.46365f),22);
            b.ring(at(476,81,1),2.37f,.66f,3.11f,IRON,R*rz(-.716f),22);
            b.ring(p+X*435.81f,111.62f,1.32f,3.178f,
                j==8||j==32?RUST:Paint(STEEL,.74),I,12,a+.074f,a+TAU/12-.074f);
        }
    }
    void beacon(float s){
        M R(Z*s,Y,-X*s);
        V c(54,-14,178.05f*s);
        // An optical hood leaves the timing strip exposed at station
        // +179. Recess the protective glazing and bonds behind that plane.
        // The lip stops short of the registration volume of the carrier.
        b.port(c,R,43.2f,140.2f,16.1f,IRON,BLACK);
        if(!fine)return;
        for(float d:{-1.f,1.f}){
            V offset=V(0,12.21*d,0);
            for(int j=0;j<2;j++){
                b.rod(c+offset+V(-52,1.4f*j*d,-2.12*s),
                      c+offset+V(52,1.4f*j*d,-2.12*s),.89f,
                      j?INK:STEEL,rich?16:8);
            }
            for(int j=-1;j<2;j++){
                V w=c+offset+V(45.f*j,0,-2.83*s);
                b.ring(w,1.27f,.33f,2.64f,STEEL,I,rich?24:8);
                b.ring(w-X*1.4f,1.42f,.38f,.39f,BLACK,I,rich?24:8);
            }
            if(!rich)continue;
            for(int j=0;j<11;j++){
                float q=(j-5)*10.1f;
                V o=c+V(q,9.41f*d,-2.31f*s);
                b.bar(o+X*.89f,o+Y*d*4.f,.81f,1.21f,INK,Z);
            }
            // Four receiver optics bracket the beacon. Keep each out of
            // the signal path so the two bursts read at tangential angles.
            V p=c+V(d*62.32f,0,-1.26f*s);
            b.cyl(p,3.63f,3.15f,INK,R,28,.92);
            b.ring(p+R[0]*1.43f,3.19f,.41f,.56f,STEEL,R,28);
            b.cyl(p+R[0]*1.78f,2.62f,.41f,GLASS,R,36,.977);
        }
        auto at=[&](float x,float y,float z){return c+R*V(x,y,z);};
        for(int i=0;i<4;i++){
            float u=i*21.f;
            b.rod(at(-1,-5,31.5f-u),at(-1,5,31.5f-u),.141f,INK,8);
        }
    }
    void pharos(){
        // Unlike the escorts, the isolated media vault stays behind a
        // double pressure barrier. A slate thermal shroud and two visible
        // amber identification bands distinguish a refuge from a drone.
        sleeve({{-449,0,0,61,79,.76},{-433,0,0,78,93,.79},
            {-326,0,0,127,129,.64},{-282,0,0,142,139,.61},
            {-226,0,0,143,151,.64},{-212,0,0,145,151,.62},
            {34,0,0,148,154,.65},{209,0,0,144,153,.61},
            {297,-2,0,138,146,.59},{358,-11,0,119,131,.67},
            {414,-23,0,96,114,.69},{441,-28,0,74,93,.65}},
            {Paint(TITANIUM,.774),Paint(STEEL,.93),Paint(STEEL,.87),IRON,
                Paint(STEEL,.671),IRON,Paint(STEEL,.87),Paint(STEEL,.93)},7.23f);
        for(float s:{-1.f,1.f}){
            M side(X,Y,Z*s);
            for(float d:{-1.f,1.f}){
                fair(V(-488,74*d,123*s),42);
                // Pantograph shoulders remain below the captive rail.
                // They terminate at the release seam around the motor tray.
                sleeve({{-461,74,123,36.6f,36.6f,.61},
                    {-432,74,121,47.1f,49.1f,.64},{-379,76,115,55.1f,55.5f,.57},
                    {-288,76,111,58,55,.6},{-258,73,102,57,56,.62},
                    {-247,74,101,52,55,.62},{-237,74,99,45,50,.57}},
                    {Paint(IRON,1.18),Paint(STEEL,.74),INK,IRON},
                    4.61,O,M(X,d*Y,s*Z));
            }
            // Each bar repeats the same code as the front annulus. The
            // shutter width and outer datum come from the optical train.
            sleeve({{-181,0,141,24,11,.35},{-126,0,148,36,15,.41},
                    {-71,-7,149,37,17,.44},{-39,-12,151,35,17,.4},
                    {126,-14,151,35,18,.48},{160,-13,146,29,17,.51},
                    {181,-9,138,18,11,.57}},
                {Paint(IRON,1.35),INK,IRON,BLACK},2.94,O,side);
            beacon(s);
            // Cold pressure path and dry maintenance interface.
            sleeve({{241,8,119,24,12,.42},{282,9,136,30,20,.51},
                    {312,7,135,29,19,.53},{359,1,125,24,17,.63},
                    {394,-7,108,12,12,.6}},
                {Paint(STEEL,.83),IRON,INK,BLACK},2.48,O,side);
            if(!fine)continue;
            V c(315,6,154.8f*s);
            M R=orient(V(.207,0,s));
            b.port(c,R,31,70,8.2f,STEEL,GLASS,1);
            if(rich){
                V ml=c+R[1]*10.2f-R[0]*.58f;
                b.rod(ml+R[2]*21.f,ml-R[2]*21.f,.811f,BLACK,14);
                for(float d:{-1.f,1.f}){
                    b.ring(ml+R[2]*d*17.2f,1.118f,.63f,3.91f,IRON,orient(R[2]),24);
                    b.cyl(ml+R[2]*d*11.7f,1.12f,2.71f,INK,orient(R[2]),20);
                }
            }
        }
        for(float x:{-219.f,237.f}){
            // A three-point release and a thermal break straddle the
            // luminous strip. A cut in either side still leaves one code.
            for(float d:{-1.f,1.f}){
                V p(x+19*d,0,0);
                sleeve({{-13,0,0,147,150,.607},{-9,0,0,153,158,.619},
                    {9,0,0,153,158,.619},{13,0,0,147,150,.615}},
                    {d<0?INK:IRON,Paint(STEEL,.71),IRON,INK},1.27,p);
                if(fine){
                    sleeve({{-2.2f,0,0,152,155,.617},{-1.5f,0,0,155,160,.618},
                        {1.5f,0,0,155,160,.618},{2.2f,0,0,152,155,.617}},
                        {INK,IRON,INK,BLACK},.68f,p+X*3.21f*d);
                }
                if(rich)for(float s:{-1.f,1.f}){
                    V c=p+V(0,79,129*s);
                    M r=orient(V(0,.707,.707*s));
                    b.cyl(c,6.23,14.81,INK,r,38,.81f);
                    b.ring(c+r[0]*7.4f,4.97,.96,1.08,STEEL,r,32);
                    b.cyl(c+r[0]*7.78f,3.94,.74,IRON,r,32,.89);
                }
            }
        }
        // Underside capture spine and the top heat strips both sit
        // between the bands, so the rails cannot mask the repeaters.
        float low=lo.y;
        sleeve({{-177,-130,0,8,22},{-126,-141,0,-141-low,31,.51},
            {123,-141,0,-141-low,31,.51},{176,-136,0,8,21}},
            {IRON,INK,IRON,BLACK},1.41f);
        float maxh=hi.y;
        sleeve({{-191,127,0,9,36},{-147,141,0,maxh-144,46},
            {132,141,0,maxh-144,46},{171,126,0,11,35}},
            {INK,Paint(IRON,1.37),IRON,BLACK},2.21f);
        int count=rich?39:fine?17:7;
        float span=239.f;
        for(int j=0;j<count;j++){
            float q=(float(j+.5f)/count-.5f)*span;
            float width=.316f*span/count;
            V o(q,maxh-2.72f,0);
            sleeve({{-width,0,0,1.19f,36},{-.72f*width,0,0,2.72f,38},
                    {.72f*width,0,0,2.72f,38},{width,0,0,1.89f,36}},
                    {CHAR,IRON,INK,BLACK},.62f,o);
            if(!rich)continue;
            for(float d:{-1.f,1.f}){
                V p=o+Z*37.f*d;
                b.ring(p,1.85,.38,3.47,IRON,orient(Z),18);
                b.ring(p+Z*d*1.54f,2.01,.23,.641,STEEL,orient(Z),20);
            }
        }
        repeater();
    }
    void run(){
        fixtures();
        if(id==TENDER)tender();
        if(id==PICKET)picket();
        if(id==POD)pharos();
        b.stat();
    }
};
}
inline void Build::escort(int id){yard2300::Frame{*this,id}.run();}
