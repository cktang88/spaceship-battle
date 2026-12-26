#pragma once
// Sounding. Hardware built in the thousand-unit mould, before it is fitted to
// the existing 8,400 m envelope. One mould unit here is 7.3–8.2 metres.
inline void Build::flagship(int id){
    if(id!=SOUND||!rich)return;
    stat();
    Seed sample(0x351bec);
    auto chip=[&](int m,float amount=.15f){return Paint(m,1+amount*sample.s());};
    const M up(Y,Z,X),down(-Y,-Z,X);
    // An open-ended split shell. The back is a shadowed gap between a blind
    // impact layer and the pressure jacket. Every radial cut gets a return.
    auto shell=[&](V p,M frame,float r,float wall,float length,float start,float end,
                   int count,int finish,float taper=1.f){
        int base=m().p.size();
        for(int i=0;i<=count;i++){
            float t=mix(start,end,float(i)/count);
            V radial=frame[1]*cosf(t)+frame[2]*sinf(t);
            V l=frame[0]*(length*.5f);
            V inner=radial*(r-wall),outer=radial*r;
            int j=m().push(p-l+outer);
            m().push(p+l+outer*taper);m().push(p+l+inner*taper);m().push(p-l+inner);
            if(i)for(int k=0;k<4;k++){
                int h=(k+1)%4;
                m().quad(j-4+k,j+k,j+h,j-4+h,k==2?BLACK:k==0?finish:IRON);
            }
        }
        int j=base+count*4;
        m().quad(base,base+1,base+2,base+3,IRON);
        m().quad(j+3,j+2,j+1,j,IRON);
    };
    // Ceramic shutter cassettes. The black well sits below the rim, the
    // vanes cant inward to deny a direct sight line to the heat spreader.
    auto iris=[&](V q,M frame,float length,float span,float height,int leaves){
        port(q,frame,span,length,height,STEEL,SEAM);
        for(int i=0;i<leaves;i++){
            float h=.80f*span/leaves;
            V c=q+frame*V(-.206f*height,(i-(leaves-1)*.5f)*h,0);
            box(c,V(.30f*height,h*.54f,length-.22f*span),
                i%4?INK:IRON,frame*rz(-.37f));
        }
    };
    // Hexagonal phase plates have independent normals. Their dark gaps let
    // the view through to the concave bed. No powered light behind the face.
    auto mirror=[&](V hub,M axis,float radius,int density,bool gilded){
        M basis=axis*radius;
        turn(hub,basis,density>3?64:32,{{-.37f,.14f,BLACK},{-.30f,.49f,IRON},
             {-.15f,.87f,INK},{-.07f,1.f,TITANIUM},{.005f,1.0f,BONE},
             {.005f,.969f,INK},{-.062f,.945f,SEAM},{-.14f,.775f,SEAM},
             {-.229f,.52f,SEAM},{-.28f,.235f,SEAM},{-.294f,.015f,BLACK}});
        float pitch=1.f/(density+.69f);
        for(int j=-density;j<=density;j++)for(int k=-density;k<=density;k++){
            V2 at((k+.5f*(j%2))*pitch,.8660254f*j*pitch);
            float h=length2(at);if(h>sq(.957f-pitch*.51f))continue;
            int v=m().p.size();
            int finish=gilded?(sample.u()<.81f?GOLD:TITANIUM):
                (sample.u()<.44f?GLASS:STEEL);
            Paint tile(finish,.65f+.39f*sample.u());
            for(int i=0;i<6;i++){
                float a=(i+.5f)*TAU/6;
                V2 edge=at+pitch*.556f*V2(cosf(a),sinf(a));
                float focus=-.235f+.212f*(h+2.f*dot(at,edge-at));
                m().push(hub+basis*V(focus,edge.x,edge.y));
            }
            for(int i=1;i<5;i++)m().tri(v,v+i,v+i+1,tile);
        }
        for(int i=0;i<9;i++){
            M u=basis*rx(i*TAU/9);
            bar(hub+u*V(-.34f,.25f,0),hub+u*V(-.091f,.976f,0),
                radius*.033f,radius*.063f,IRON,u[2]);
        }
    };
    // Replace the rectangular projection head on the central moving pivot
    // only. The outer ring, tile bank and field probes turn on its old yaw
    // track. The bearing below is fixed and sits inside the shield collar.
    int swivel=-1;
    for(size_t i=1;i<out.parts.size();i++){
        const Mesh& p=out.parts[i];
        if(p.drive==YAW&&length2(p.pivot-V(45,60,0))<.001f)swivel=int(i);
    }
    if(swivel>=0){
        V base=out.parts[swivel].pivot;
        auto &head=out.parts[swivel];
        head.p.clear();head.t.clear();head.col.clear();
        // First the fixed mount, thrust shoes and the outer optical references.
        turn(base,up,96,{{-1.76f,20.3f,IRON},{-.26f,20.3f,BONE},{.06f,19.7f,INK},
            {.06f,17.8f,BLACK},{.67f,17.3f,BLACK},{.78f,16.5f,SEAM},
            {.80f,14.2f,INK},{1.16f,13.7f,IRON},{1.44f,12.9f,BLACK},
            {1.44f,11.8f,INK},{3.45f,11.66f,STEEL},{4.0f,11.02f,BLACK},
            {4.f,10.64f,BLACK}});
        for(int k=0;k<24;k++){
            float a=k*TAU/24;
            M frame=up*rx(a);
            shell(base+Y*.55f,up,19.53f,1.62f,1.07f,a+.007f,a+.256f,5,k%5?BONE:TITANIUM,.985f);
            shell(base+Y*1.07f,up,16.27f,.59f,.32f,a+.019f,a+.244f,4,k%8?COPPER:ORANGE);
            V pad=base+frame*V(2.54f,12.26f,0);
            block(pad,V(2.81f,1.37f,1.19f),k%3?STEEL:INK,frame,.51f);
            if(k%6==2)box(pad+frame[1]*.72f,V(.44f,.14f,.65f),QUIET,frame);
        }
        ring(base+Y*4.16f,11.65f,.78f,.58f,TITANIUM,up,96);
        // Two short-baseline instruments stay fixed when the mast slews.
        for(float s:{-1.f,1.f}){
            V c(40.f+s*17.5f,59,24.2f*s);
            cyl(c,6.8f,2.58f,INK,up,42,.83f);
            ring(c+Y*1.11f,5.92f,.65f,.81f,STEEL,up,48);
            turn(c,up,32,{{1.35f,4.81f,BLACK},{1.6f,4.36f,IRON},
                {3.78f,2.12f,TITANIUM},{4.36f,2.09f,STEEL}});
            V h=c+Y*6.f;
            M t=orient(V(-.21f,.93f,.62f+.13f*s));
            mirror(h,t,5.03f,3,false);
            for(int i=0;i<3;i++){
                M a=t*rx(i*TAU/3);
                rod(h+a[1]*4.65f,h+a[0]*2.95f,.095f,TITANIUM,6);
            }
            cyl(h+t[0]*3.06f,.4f,.97f,COPPER,t,10,.82f);
        }
        part=swivel;
        turn(base,up,72,{{4.2f,10.58f,IRON},{4.99f,10.48f,INK},{5.28f,9.94f,COPPER},
            {5.6f,9.95f,IRON},{6.23f,8.4f,TITANIUM},{6.48f,8.38f,SEAM},
            {6.67f,7.1f,BLACK},{7.71f,6.07f,INK},{7.71f,.021f,INK}});
        V h=base+Y*26.14f;
        M beam=orient(V(.755f,.401f,.68f));
        M frame=orient(beam[0]+.78f*Y+beam[2]*.35f);
        M inner=orient(beam[0]-.31f*Y-beam[2]*.26f);
        // The mount reacts at both poles. Its braced cheeks pass around
        // the outside of the rings leaving a clean throat for the optics.
        for(float s:{-1.f,1.f}){
            V pin=h+frame[2]*(18.23f*s);
            M b=orient(frame[2]*s);
            for(float a:{-1.f,1.f}){
                V foot=base+Y*6.79f+frame[2]*s*5.66f+frame[0]*(4.71f*a);
                foot.y=base.y+6.79f;
                V knee=base+Y*11.3f+frame[2]*s*13.7f+beam[0]*(6.49f*a);
                bar(foot,knee,2.62f,3.01f,INK,beam[1]);
                bar(knee,pin,2.2f,1.68f,IRON,frame[0]);
                bar(knee+frame[2]*(1.03f*s),pin+frame[2]*(1.32f*s),.79f,.72f,TITANIUM,frame[0]);
                cyl(knee,1.92f,2.79f,INK,b,20);
                cyl(knee+b[0]*1.38f,1.03f,.52f,COPPER,b,18);
                V outboard=b[0]*1.23f;
                pipe({foot+outboard,knee+outboard,pin+outboard},.23f,a>0?STEEL:COPPER,10);
            }
            turn(pin,b,36,{{-2.44f,2.89f,IRON},{-.95f,3.31f,INK},{1.18f,3.29f,BONE},
                {1.59f,2.99f,COPPER},{1.67f,2.69f,BLACK},{2.12f,2.41f,STEEL},
                {2.22f,2.13f,INK},{2.08f,1.96f,GLASS},{2.17f,.1f,BLACK}});
        }
        auto stator=[&](M f,float r,int count,int body){
            ring(h,r,.98f,1.21f,body,f,96);
            for(float dx:{-1.09f,1.09f}){
                ring(h+f[0]*dx,r+.43f,.67f,.45f,TITANIUM,f,96);
                ring(h+f[0]*(.7f*dx),r-.83f,.35f,.31f,COPPER,f,96);
            }
            for(int k=0;k<count;k++){
                float t=k*TAU/count,dt=TAU/count;
                M spine=f*rx(t);
                shell(h,f,r+.4f,.41f,1.65f,t+.05f*dt,t+.64f*dt,3,k%5?INK:STEEL);
                for(float a:{-.37f,.37f})
                    box(h+spine*V(a,r+.21f,0),V(.41f,.42f,.28f),k%8?TITANIUM:ORANGE,spine);
                if(k%6==0)box(h+spine*V(1.346f,r+.11f,.27f),V(.21f,.24f,.47f),QUIET,spine);
            }
        };
        stator(frame,16.81f,48,IRON);
        stator(inner,13.88f,36,INK);
        V pole=unit(cross(frame[0],inner[0]));
        for(float s:{-1.f,1.f}){
            cyl(h+pole*s*14.84f,1.52f,2.29f,IRON,orient(pole),16);
            rod(h+inner[1]*s*12.87f,h+beam[1]*(s*8.78f),.87f,STEEL,12);
        }
        V optic=h+beam[0]*2.23f;
        mirror(optic,beam,9.48f,6,true);
        turn(optic,beam,28,{{-14.61f,1.43f,BLACK},{-13.87f,2.44f,IRON},
             {-8.13f,2.6f,INK},{-6.01f,1.92f,BLACK},{-5.53f,2.54f,COPPER},
             {-5.f,2.63f,IRON},{-2.88f,3.51f,INK}});
        cyl(optic-beam[0]*14.62f,1.41f,.09f,GLASS,beam,24);
        V focus=optic+beam[0]*16.63f;
        for(int k=0;k<3;k++){
            M f=beam*rx(k*TAU/3);
            for(float s:{-1.f,1.f}){
                V a=optic+f*V(-.75,8.97,1.35*s),b=focus+f*V(-.78,1.35,.35*s);
                rod(a,b,.208f,TITANIUM,10);
                rod(a,mix(b,optic+f*V(-.75,8.97,-1.35*s),.35f),.14f,STEEL,7);
            }
            V sensor=focus+f[1]*1.83f;
            cyl(sensor,.87f,3.21f,INK,f,18);
            ring(sensor+f[0]*1.54f,.96f,.22f,.48f,k?STEEL:COPPER,f,20);
            cyl(sensor+f[0]*1.63f,.63f,.145f,GLASS,f,18);
        }
        cyl(focus,1.51f,4.8f,IRON,beam,24,.74f);
        ring(focus+beam[0]*2.42f,1.16f,.23f,.48f,TITANIUM,beam,24);
        cyl(focus+beam[0]*2.38f,.95f,.25f,QUIET,beam,24);
        stat();
    }

    // Bonded caps over the trunks have a continuously curved shoulder and
    // short tapered returns. The tangent strips are cut into separate faces
    // along the load path. R[1] always points out of the vessel.
    auto shield=[&](V p,M R,float l,float w,float h,int finish,int segments,float corner){
        constexpr int n=16;
        const float miter=std::min(corner*h,.41f*w);
        auto row=[&](float x,float y,float inset,int band,int last){
            int b=m().p.size();
            for(int k=0;k<n;k++){
                float py=0,pz=0;
                if(k==0||k==15){
                    pz=(k?1.f:-1.f)*(.5f*w-inset);
                }else{
                    int j=k<=7?k-1:14-k;
                    float a=j*PI/12.f;
                    py=h-miter-inset+y+miter*sinf(a);
                    pz=(k<=7?-1.f:1.f)*(.5f*w-miter-inset+miter*cosf(a));
                }
                m().push(p+R*V(x,py,pz));
            }
            if(last>=0)for(int k=0;k<n;k++){
                int j=(k+1)%n;
                m().quad(last+k,last+j,b+j,b+k,k==15?INK:band);
            }
            return b;
        };
        float roll=std::min(.17f*l,.24f*h);
        for(int i=0;i<segments;i++){
            float step=l/segments;
            float a=-.5f*l+i*step+.08f,b=a+step-.16f;
            float end=std::min(.14f*step,roll);
            int f=finish;
            if(f==BONE&&i%7==3)f=WHITE;
            int first=row(a,-.32f*end,.49f*end,IRON,-1);
            int j=row(a+.33f*end,-.11f*end,.13f*end,STEEL,first);
            j=row(a+end,0,0,f,j);
            j=row(b-end,0,0,f,j);
            j=row(b-.33f*end,-.11f*end,.13f*end,f,j);
            j=row(b,-.32f*end,.49f*end,IRON,j);
            // A convex section can close with a fan, one profile per cap.
            for(int k=1;k<n-1;k++){
                m().tri(first,first+k+1,first+k,INK);
                m().tri(j,j+k,j+k+1,IRON);
            }
        }
    };
    // A recessed split clamp transfers line loads into each shoulder.
    // The spoke and slot at the ends are alignment keys.
    auto seat=[&](V c,M frame,float r,float depth,float drop,int outer,int n){
        M B=frame;
        float h=r*1.22f;
        shell(c,B,h,.31f*r,depth,-PI*.5f,PI*.5f,n,outer);
        shell(c,B,h*1.048f,.07f*r,depth*.41f,-1.47f,1.47f,n,IRON);
        for(float s:{-1.f,1.f}){
            V p=c+B[2]*(s*1.067f*r), foot=p-B[1]*drop;
            box((p+foot)*.5f,V(depth,drop,.308f*r),outer,B);
            V key=foot+B[2]*(s*r*.108f);
            box(key,V(depth*1.54f,r*.52f,r*.71f),INK,B);
            box(key+B[1]*(.31f*r),V(depth*1.41f,.12f*r,.66f*r),STEEL,B);
            if(depth>=1.5f){
                V q=p+B[2]*s*(.163f*r);
                cyl(q,.22f*r,.148f*r,IRON,orient(B[2]),10);
                box(q+B[2]*(s*.08f*r),V(.073f*r,.23f*r,.096f*r),TITANIUM,B);
            }
        }
    };
    // Longitudinal transfer line. The dark core and overlapping armour have
    // separate radii. The small rings bridge an expansion gap inside the
    // load collar so the core is never exposed through that gap.
    auto duct=[&](V a,V b,V normal,float r,int leaves,int armor,int n){
        V axis=b-a;float len=length(axis);
        M f=orient(axis,normal);
        cyl((a+b)*.5f,r*.84f,len,INK,f,n);
        float step=len/leaves;
        for(int k=0;k<leaves;k++){
            V p=a+axis*((k+.5f)/leaves);
            int mat=k%6==2?TITANIUM:armor;
            shell(p,f,r,.19f*r,step-.19f*r,-1.50f,1.50f,n/2,mat);
            shell(p,f,r*.97f,.17f*r,step-.22f*r,1.63f,4.66f,n/2,IRON);
            if(k==0)continue;
            V joint=p-f[0]*(.5f*step);
            cyl(joint,1.043f*r,.178f*r,BLACK,f,n);
            for(float d:{-1.f,1.f}){
                V u=joint+f[0]*(d*.132f*r);
                cyl(u,1.077f*r,.096f*r,(d>0&&k%5==0)?COPPER:STEEL,f,n);
            }
        }
    };
    // Each ceramic field window has a sealed optical index at its centre.
    auto valve=[&](V u,M f,float size,int metal){
        M t=f*size;
        cyl(u,1.0f,1.68f,INK,t,18,.82f);
        cyl(u+t[0]*.71f,.93f,.24f,metal,t,24);
        ring(u+t[0]*.92f,.81f,.217f,.19f,STEEL,t,20);
        cyl(u+t[0]*.854f,.687f,.21f,GLASS,t,18);
        box(u+t[0]*1.012f,V(.102,.23,.53),QUIET,t);
    };
    // Recessed service cassette. Two longitudinal heat paths run
    // along one side of every opening.
    auto cassette=[&](V p,M R,float l,float w,float height,int color,int seed){
        V normal=R[1];
        shield(p,R,l,w,height,color,1,.63f);
        M face(normal,R[2],R[0]);
        float z=w*((seed&1)?.119f:-.119f);
        V q=p+R*V(l*.041f,height+.08f,z);
        iris(q+normal*(height*.23f),face,.64f*l,.51f*w,.272f*height,6);
        for(float d:{-1.f,1.f}){
            V s=q+R[0]*(l*d*.405f);
            box(s,V(l*.056f,height*.21f,w*.555f),INK,R);
            box(s+normal*height*.12f,V(.021f*l,height*.08f,w*.37f),seed%5?STEEL:ORANGE,R);
        }
        V v=p+R*V(0,height*.945f,-z*2.19f);
        for(float dx:{-.28f,.13f}){
            box(v+R[0]*l*dx,V(.21f*l,.24f*height,.094f*w),BLACK,R);
            if(dx>0)box(v+R[0]*l*.13f+normal*.128f*height,V(.137f*l,.08f*height,.047f*w),
                         seed%4?STEEL:QUIET,R);
        }
    };
    // Split brow around the projector. Elevation of the rotating collector
    // keeps its edge clear of this protective collar at every azimuth.
    for(float side:{-1.f,1.f}){
        V unitZ=side*Z;
        float x=45.f+side*39.3f;
        shield(V(x,55.45f,0),M(Z,Y,-X),52.6f,9.46f,5.47f,BONE,1,.86f);
        for(int k=0;k<4;k++){
            float z=-18.6f+k*12.4f;
            V q(x,60.7f,z);
            if((k==0||k==3)&&side>0){
                iris(q+Y*1.09f,up,5.3f,6.7f,1.36f,5);
            }else{
                box(q+Y*.26f,V(4.94,.39,.61),INK);
                box(q+Y*.497f,V(3.91,.12,.23),TITANIUM);
                for(float dx:{-3.f,3.f})box(q+V(dx,.31f,0),V(.61,.52,6.3),chip(STEEL));
            }
        }
        V seatLoc(47,56,side*28.71f);
        shield(seatLoc,I,79,5.4f,4.45f,BONE,1,.68f);
        for(int i=0;i<9;i++){
            float x=12.5f+8.7f*i;
            V q(x,59.48f,side*31.4f);
            box(q,V(2.78,1.31,.65),chip(IRON));
            box(q+unitZ*.34f,V(1.16,.44,.25),i%5==0?QUIET:BLACK);
            bar(q+unitZ*.37f,q+unitZ*1.79f-Y*4.57f,.66f,.51f,i%4?INK:TITANIUM,X);
        }
        duct(V(9,56,side*33.1f),V(92,56,side*33.1f),Y,1.50f,5,STEEL,16);
        for(int k=0;k<5;k++){
            seat(V(14+k*17,56,side*33.1f),I,1.62f,1.29f,5.91f,k==2?ORANGE:IRON,12);
        }
        for(float x:{8.f,92.f})pipe({V(x,56,side*33.1f),V(x,56,side*29.2f),V(x,52,side*25.8f)},1.05f,INK,12);
    }
    // The original return lines lie on the 68 and 104 mould ordinates.
    // Shells, expansion couplings and branch isolators share those axes.
    for(float s:{-1.f,1.f}){
        V axis=Z*s;
        int near=s>0;
        M field=orient(axis);
        for(int j=0;j<4;j++){
            float x=-355.f+105.f*j;
            V c(x+20.6f,66,68.f*s);
            duct(c,c+X*58.94f,Y,1.985f,near?4:3,STEEL,near?22:16);
            for(int k=0;k<4;k++){
                V q(x+21.f+18.f*k,66,68.f*s);
                seat(q,I,2.42f,3.65f,8.9f,k==3?BONE:INK,near?14:8);
            }
            if(j>1||near){
                V a(x+12.f,55,74*s);
                pipe({a,a+Y*7.f,a+V(4.07f,8.1f,0),a+V(67.1f,8.1f,0),a+V(72,3.2f,0),a+X*72.f},
                         .707f,INK,12);
                duct(a+V(4.43f,8.1f,0),a+V(66.6f,8.1f,0),Y,.939f,3,TITANIUM,12);
                for(int k=0;k<4;k++){
                    V q(x+21.f+18.f*k,63.1f,74.f*s);
                    bar(q,q-axis*6.f-Y*.8f,1.21f,1.37f,k==1?COPPER:IRON,X);
                    cyl(q,1.31f,1.42f,IRON,I,12);
                }
                valve(a+V(28,8.05f,1.52f*s),field,1.37f,STEEL);
            }
        }
        // Spine. Segmented vacuum cases are deliberately broken up at
        // each isolation manifold. A pocket between the shoulder plates is
        // wide enough for the narrow second trunk and its field jacket.
        for(int k=0;k<3;k++){
            float x=-244.f+k*107.f;
            V a(x,58,36.5f*s),b=a+X*95.3f;
            pipe({a-Y*7.f,a+X*3.72f,a+X*91.38f,b-Y*7.f},2.61f,INK,16);
            duct(a+X*4.34f,b-X*4.34f,Y,3.10f,4,k==1?TITANIUM:STEEL,18);
            for(int j=0;j<5;j++){
                V q=a+X*(8+19.1f*j);
                seat(q,I,3.18f,2.29f,7.89f,(j+k)%6?INK:ORANGE,12);
                if(j%2==1&&near)valve(q+Y*4.12f,up,.88f,IRON);
            }
        }
        for(int loop=0;loop<2;loop++){
            float z=(104.f+3.8f*loop)*s;
            V a(-81.1f,56,z);
            duct(a,V(55.3f,56,z),Y,loop?1.43f:1.83f,8,loop?STEEL:TITANIUM,near?24:16);
        }
        for(int k=1;k<7;k++){
            V q(-77.f+21*k,56,106*s);
            int color=k==3?ORANGE:k%3?IRON:STEEL;
            seat(q,I,3.97f,3.33f,10.68f,color,18);
            V p=q+axis*4.16f-Y*3.11f;
            valve(p,field,.92f,INK);
            for(float dx:{-1.36f,1.36f}){
                V v=q+X*dx+axis*4.13f;
                bar(v-Y*1.2f,v-Y*9.22f,.59f,.72f,color,X);
                box(v-Y*8.62f,V(1.87,1.84,2.47),BLACK);
            }
        }
        // A dark isolated channel backs the two smaller cross-feeds. The
        // white outer shield rolls over it and returns into the bay fascia.
        for(int i=0;i<7;i++){
            float x=-71.f+i*21.f;
            float y=47.42f-.0324f*(x+64);
            V q(x,y,116.92f*s);
            shield(q-Y*4.1f,I,20.89f,11.12f,5.f,BONE,1,.76f);
            if(i==1||i==4)iris(q+Y*1.76f,up,5.98f,5.02f,.91f,5);
            else {
                box(q+Y*.91f,V(5.65,.16,.56),INK);
                box(q+Y*.97f,V(4.12,.18,.15),STEEL);
            }
            if(i<6)bar(q+X*10.46f-axis*4.f,q+X*10.46f+axis*4.f,.51f,.44f,chip(IRON),Y);
        }
        // Line that supplies the outboard bay. The first layer sits on
        // the pressure housing. The final layer is a sacrificial half pipe.
        V a(-160,53.82f,132.f*s),b(-79,44.77f,129.9f*s),c(54,40.31f,125.63f*s);
        pipe({a+V(-8,-6.3,-5.f*s),a,b,c,c+V(25,-3,-4*s),c+V(31,-14,-5*s)},1.96f,INK,16);
        duct(a+X*.27f,b-X*.53f,Y,2.46f,4,STEEL,16);
        duct(b+X*.23f,c-X*.27f,Y,2.46f,6,STEEL,16);
        for(int k=0;k<8;k++){
            V p=k<3?mix(a,b,(k+.3f)/3):mix(b,c,(k-3+.59f)/5);
            V axisK=unit(k<3?b-a:c-b);
            M m=orient(axisK);
            seat(p,m,2.64f,2.73f,10.15f,k%4?IRON:ORANGE,13);
            bar(p-axis*2.98f,p-axis*9.51f-Y*5.5f,1.42f,1.33f,TITANIUM,X);
            V t=p+Y*2.5f-axis*3.4f;
            if(k<7){
                V q=k<2?mix(a,b,(k+1.3f)/3):mix(b,c,(k-2+.59f)/5);
                V w=q+Y*2.5f-axis*3.4f;
                bar(t,w,1.27f,.92f,INK);
                bar(t-Y*6.5f,w,.75f,.89f,STEEL,axis);
                bar(t,t-Y*7.f,1.34f,1.11f,TITANIUM,X);
            }
        }
    }

    // A continuous fairing, rolled into its feet on all four sides. Its
    // compound shoulder has a longer run at the aft end. A dark throat may
    // be turned down into the crown rather than projecting out of it.
    // The two dimensions of 'well' refer to local X and Z.
    auto cowl=[&](V p,M R,float l,float w,float h,int finish,V2 well,
                  float depth,float sweep,int res,bool vault=false){
        int n=4*(res+1),last=-1;
        auto section=[&](float y,float x0,float z0,float length,float width,
                         float radius,int color){
            float a=length*.5f,b=width*.5f,r=std::min(.968f*std::min(a,b),radius);
            int here=m().p.size();
            for(int j=0;j<4;j++)for(int i=0;i<=res;i++){
                float t=.5f*PI*(j+float(i)/res);
                float x=x0+((j==1||j==2)?r-a:a-r)+r*cosf(t);
                float z=z0+(j>=2?r-b:b-r)+r*sinf(t);
                m().push(p+R*V(x,y,z));
            }
            if(last>=0)for(int k=0;k<n;k++){
                int t=(k+1)%n;
                m().quad(last+k,here+k,here+t,last+t,color);
            }
            last=here;
        };
        auto close=[&](int color,bool bottom){
            for(int i=1;i+1<n;i++)
                m().tri(last,last+i+(bottom?0:1),last+i+(bottom?1:0),color);
        };
        float roll=std::min(.365f*w,std::min(.281f*l,h*.84f));
        float extra=std::min(l*.23f,h*sweep);
        if(well.x>0)roll=std::min(roll,.34f*std::min(l-well.x-extra,w-well.y));
        bool shell=l>27.f && (finish==BONE||finish==WHITE||finish==STEEL);
        if(shell)roll*=.61f;
        float r0=std::min(.37f*std::min(l,w),1.44f*roll);
        float rise=std::min(.87f*h,.64f*roll+.48f*extra);
        if(vault){
            // Maintain the pressure vessel clearance and the optical datum at
            // y=63.3. Bevel the armour carrier over the two load paths. Only
            // the transitions into the vertical skirt and lid have curvature.
            roll=6.64f;
            r0=8.19f;
            rise=7.1f;
        }
        if(shell){
            // A destructive strip and a recessed nipping land pass behind
            // the leading edge. The outer lip shades the translating seal.
            float w0=.31f*roll,v=.53f*(h-rise);
            section(0,0,0,l-.43f*w0,w-.43f*w0,r0,IRON);
            close(INK,true);
            section(.61f*v,0,0,l-.32f*w0,w-.32f*w0,r0,IRON);
            section(.68f*v,0,0,l-.75f*w0,w-.75f*w0,r0,STEEL);
            section(.78f*v,0,0,l-1.5f*w0,w-1.5f*w0,r0,SEAM);
            section(.955f*v,0,0,l-1.5f*w0,w-1.5f*w0,r0,SEAM);
            section(v,0,0,l-.483f*w0,w-.483f*w0,r0,INK);
            section(1.044f*v,0,0,l-.061f*w0,w-.061f*w0,r0,IRON);
            section(1.14f*v,0,0,l,w,r0,TITANIUM);
            if(finish==BONE||finish==WHITE)finish=TITANIUM;
        }else{
            section(0,0,0,l,w,r0,finish);
            close(finish,true);
        }
        section(h-rise,0,0,l,w,r0,finish);
        auto shoulder=[&](float d,float y){
            section(h-rise*(1-y),extra*.5f*d,0,l-(2*roll+extra)*d,w-2*roll*d,
                    r0*(1-.61f*d),finish);
        };
        if(vault){
            // Tangent circular-looking bends on either side of a long,
            // straight load web. Short and long ends have different rakes.
            int k=res/2+1;
            for(int j=1;j<=k;j++){
                float t=float(j)/k;
                shoulder(.09f*t*t,.17f*t+.0065f*t*t);
            }
            for(int j=0;j<=k;j++){
                float t=float(j)/k;
                shoulder(.81f+.18f*t+.01f*t*t,1.f-.0915f*(1-t)*(1-t));
            }
        }else for(int j=1;j<=res+2;j++){
            float t=.5f*PI*j/(res+2);
            shoulder(1.f-cosf(t),sinf(t));
        }
        if(well.x<.01f){close(finish,false);return;}
        float cx=.5f*extra;float r=.39f*std::min(well.x,well.y);
        float bead=std::min(depth*.23f,r*.33f);
        auto edge=[&](float v,float d,int mat){
            section(h-v,cx,0,well.x-d*2,well.y-d*2,r-d,mat);
        };
        edge(0,0,finish);
        edge(.067f*depth,.36f*bead,finish);
        edge(.26f*depth,.75f*bead,STEEL);
        edge(.71f*depth,.77f*bead,INK);
        edge(.91f*depth,.91f*bead,BLACK);
        edge(depth,bead,SEAM);
        close(SEAM,false);
    };
    // Above the recessed field window the only raised elements are the
    // shutter and its bearings. The coated optical surface is unlit.
    auto window=[&](V p,M f,float l,float w,int seed){
        float h=.29f*w;
        cowl(p,f,l,w,h,seed%2?STEEL:IRON,V2(.76f*l,.49f*w),h*.36f,.19f,4);
        M view(f[1],f[2],f[0]);
        V q=p+f*V(.018f*w,.84f*h,0);
        port(q,view,.314f*w,.71f*l,.23f*h,INK,GLASS);
        for(int i=0;i<3;i++){
            V slot=q+f*V((i-1.f)*.20f*l,-.025f*h,0);
            box(slot,V(.178f*l,.058f*h,.061f*w),i||seed%5?BLACK:QUIET,f);
        }
    };
    // A dark collector bed, with staggered vanes over a conductive floor.
    // The two long sides leave continuous slots for grazing radiation.
    auto sink=[&](V p,M R,float l,float w,float h,int blades){
        box(p,V(l,.24f*h,w),INK,R);
        float step=l/(blades+.32f);
        for(int i=0;i<blades;i++){
            V q=p+R*V((i-.5f*(blades-1))*step,h*.5f,0);
            box(q,V(.54f*step,.94f*h,w*.847f),i%7?BLACK:IRON,R*rz(-.14f));
            box(q+R[1]*(.465f*h),V(.24f*step,.045f*h,.835f*w),i%5?IRON:STEEL,R);
        }
        for(float s:{-1.f,1.f}){
            V q=p+R*V(0,.39f*h,w*.474f*s);
            box(q,V(l,.54f*h,w*.07f),BLACK,R);
            box(q+R[1]*.275f*h,V(l*.951f,.067f*h,w*.034f),TITANIUM,R);
        }
    };
    for(float s:{-1.f,1.f}){
        bool near=s>0;
        // The foredeck is a single sintered cap over each pressure vault.
        // Its machined cutout is just deep enough to shadow the shutters.
        // Two hot bays alternate so one can close when debris is inbound.
        V p(196.4f,38.7f,81.3f*s);
        cowl(p,I,147.6f,68.45f,24.6f,STEEL,V2(91,26.4f),3.79f,.57f,near?14:10,true);
        V q=p+V(7.011f,20.99f,0);
        for(float sign:{-1.f,1.f}){
            V a=q+Z*(5.73f*sign);
            for(int j=0;j<2;j++){
                V u=a+X*((j-.5f)*39.46f);
                if(sign*s<0&&j==0){
                    cowl(u-Y*.09f,I,38.15f,9.98f,1.89f,IRON,V2(0),0,.81f,6);
                    window(u+Y*1.73f,I,22.3f,5.31f,5);
                }else{
                    sink(u,I,36.83f,9.18f,1.65f,near?23:16);
                    for(float d:{-1.f,1.f}){
                        V b=u+X*(16.81f*d);
                        box(b+Y*1.68f,V(1.33f,.85f,9.6f),INK);
                        box(b+Y*2.08f,V(.43f,.18f,7.2f),j?STEEL:TITANIUM);
                    }
                }
            }
        }
        for(float d:{-1.f,1.f}){
            V a=q+X*(41.66f*d);
            cyl(a,2.55f,2.47f,IRON,up,26,.91f);
            cyl(a+Y*1.2f,1.46f,.28f,INK,up,24);
            box(a+Y*1.36f,V(.17,.29,1.39),d*s<0?TITANIUM:ORANGE);
        }
        // Bare shoulders are curved continuously around the beam. The line
        // itself is armoured all the way from the manifold to the ranger.
        for(int j=0;j<2;j++){
            float z=s*(46.f+3.7f*j);
            duct(V(213,61,z),V(365,61,z),Y,j?1.39f:1.82f,6,j?STEEL:TITANIUM,16);
            duct(V(383,56,z),V(437,56,z),Y,j?1.39f:1.82f,2,j?STEEL:TITANIUM,14);
        }
        for(int j=0;j<9;j++){
            if(j==6)continue;
            float x=220+24*j;
            seat(V(x,j<7?61:56,48*s),I,3.99f,3.93f,9.86f,
                 j==3?ORANGE:INK,near?12:8);
        }
        cowl(V(299.8f,53,72.8f*s),I,61.3f,41.6f,8.91f,STEEL,V2(28,11.2),1.61f,.28f,8);
        sink(V(301.55f,60.44f,72.8f*s),I,25.1f,8.f,1.1f,16);
        // Optical bearing for the fixed long-baseline ranger forward.
        V mast(316,56.5f,94*s);
        turn(mast,up,40,{{-1.7f,9.86f,STEEL},{1.86f,9.36f,IRON},{2.72f,7.15f,INK},
            {3.14f,6.93f,TITANIUM},{3.76f,6.44f,BLACK},{3.82f,5.26f,INK}});
        ring(mast+Y*3.89f,5.41f,.86f,1.03f,COPPER,up,40);
        for(int j=0;j<7;j++){
            M face=up*rx(j*TAU/7);
            box(mast+face*V(3.48,6.13,0),V(.7f,.89f,1.22f),INK,face);
        }
        // Finish the raised line without obstructing the fore projector.
        for(int j=0;j<2;j++){
            float x=j?431:365;
            float z=j?69:73;
            float y=j?52.15f:57.05f;
            for(float d:{-1.f,1.f}){
                V a(x,y,(z+d*17.f)*s);
                window(a,I,31,6.5f,j+(d<0?2:0));
            }
        }
    }

    // The return optics at the end of the foredeck look back down the
    // aperture line. The dark fan at the cutout is the deployed shutter.
    for(float side:{-1.f,1.f}){
        V axis=Z*side;
        M look(axis,-X,-Y*side);
        V q(123.16f,46.29f,84.6f*side);
        cowl(q,look,38.17f,8.62f,3.18f,IRON,V2(31.6f,4.68f),1.21f,.41f,10);
        V glass=q+look*V(.65f,2.30f,0);
        port(glass,M(-X,look[2],axis),3.12f,29.54f,.63f,BLACK,GLASS);
        for(int j=0;j<6;j++){
            V a=glass+look*V((j-2.5f)*4.5f,-.12f,0);
            box(a,V(4.39,.15,1.11),j==2?INK:BLACK,look);
            box(a+look[1]*.06f,V(2.97,.12,.19),j==2?QUIET:STEEL,look);
        }
        // The shoulders form a tapered seal over the feed line just before
        // it curves back into the axial casing. The bronze mark identifies
        // the isolation point, which must remain accessible from outside.
        cowl(V(91.8f,39.61f,99.6f*side),I,57.8f,22.96f,4.96f,BONE,
             V2(28.4f,10.16f),1.58f,.74f,8);
        sink(V(93.7f,43.11f,99.6f*side),I,24.8f,8.07f,1.13f,19);
        V elbow(65.09f,46.96f,106.f*side);
        M f=orient(V(1,-1,0),V(1,1,0));
        seat(elbow,f,4.21f,3.43f,7.84f,STEEL,16);
        for(int k=0;k<2;k++){
            V a=elbow+axis*(k?1.8f:-2.f);
            cyl(a-f[0]*2.47f,k?1.36f:1.71f,4.94f,INK,f,18);
            cyl(a-f[0]*3.4f,k?1.45f:1.88f,.76f,STEEL,f,18);
        }
        // The side of each fork is one smooth cover between the oxide
        // registration marks and the arc swept out by the yawing optics.
        M R(X,axis,-Y*side);
        for(int j=0;j<3;j++){
            float x=216.f+92*j+(j==1?15.8f:0.f);
            V a(x,j*3.f+6.f,(118.6f-5.f*j)*side);
            cowl(a,R,39.84f,27.1f,4.67f,j?BONE:WHITE,V2(26.68f,9.99f),1.47f,.81f,8);
            if(j!=1){
                sink(a+R*V(1.89f,3.34f,0),R,24.71f,7.87f,1.01f,14);
            }else{
                port(a+R*V(1.89f,3.81f,0),M(axis,-Y*side,X),7.4f,23.41f,1.43f,
                     STEEL,GLASS,3);
            }
        }
        // Close the forward load path with a sleeve. It wraps only the
        // root, leaving line of sight along all three projecting tips.
        V foot(466,18,100.1f*side);
        window(foot-Y*11.59f,R,27.f,8.2f,4);
        for(int j=0;j<3;j++){
            V u(475,3+8*j,52*side);
            cyl(u+X*14.f,1.74f,31.85f,INK,I,20,.87f);
            ring(u+X*28.f,1.95f,.51f,1.7f,j==1?COPPER:STEEL,I,24);
            ring(u+X*30.f,1.69f,.46f,.75f,TITANIUM,I,24,.0f,TAU,.89f);
        }
        // The protected end of the heat bus runs through the deep recess
        // between the upper projection base and the outboard flight line.
        cowl(V(4.f,40.12f,87.6f*side),I,136.2f,23.71f,11.89f,IRON,
             V2(96.7f,8.87f),2.65f,.94f,10);
        for(int j=0;j<3;j++){
            V u(-21.45f+j*31.19f,49.57f,87.6f*side);
            sink(u,I,29.29f,6.43f,1.95f,19);
            for(float d:{-1.f,1.f}){
                V a=u+X*14.74f*d;
                box(a+Y*1.45f,V(.72,2.79,6.51),IRON);
                box(a+Y*2.82f,V(.41,.16,3.72),j==2?COPPER:STEEL);
            }
        }
        // Independent diaphragms allow for expansion alongside the two
        // external lines. All compensators are inside a continuous jacket.
        for(int j=0;j<6;j++){
            V a(-66.5f+j*21,56,106*side);
            for(int loop=0;loop<2;loop++){
                float r=loop?1.43f:1.83f;
                V b=a+axis*(loop?1.8f:-2.f);
                float step=(loop?.67f:-.67f);
                cyl(b+X*step,r*1.086f,r*.59f,INK,I,18);
                ring(b+X*(step-r*.26f),r*1.128f,r*.17f,r*.15f,STEEL,I,20);
                ring(b+X*(step+r*.23f),r*1.128f,r*.17f,r*.21f,j==2?COPPER:TITANIUM,I,20);
            }
        }
        // One long shield rolls over each store. The inner slot under the
        // lip stays in shadow, with staggered vanes behind the field plate.
        cowl(V(-115.4f,53.85f,94.9f*side),I,97.96f,47.63f,5.46f,BONE,
             V2(40.27f,13.15f),1.49f,.73f,10);
        V u(-113.49f,57.9f,94.9f*side);
        sink(u,I,35.71f,10.28f,1.02f,24);
        window(V(-109.7f,59.01f,110.5f*side),I,29.3f,4.78f,5);
        cowl(V(-231,57.77f,99.7f*side),I,124.91f,56.4f,8.74f,STEEL,
             V2(68.2f,28.57f),2.41f,.7f,10);
        // The recessed cooler leaves the upper spine free for its bending
        // mode. The inner divider is a shielded coolant transfer path.
        V cooler(-227.96f,64.19f,99.7f*side);
        for(float d:{-1.f,1.f})
            sink(cooler+axis*6.34f*d,I,58.4f,11.49f,1.96f,30);
        cyl(cooler+Y*.63f,1.19f,65.2f,INK,I,18);
        ring(cooler+Y*.63f,1.47f,.36f,1.11f,STEEL,I,20);
        // The bridge to the other fork ends in a large return at either
        // side. It physically covers the edge where the sloping bus stops.
        cowl(V(132,48.29f,32.f*side),I,49,20.4f,8.12f,STEEL,
             V2(26.f,6.89f),2.17f,.76f,8);
        sink(V(135,54.36f,32.f*side),I,23.f,5.32f,1.65f,14);
    }
    // Longitudinal centreline. These three recessed openings serve the
    // stores below the aft projector, the relay and the transverse bridge.
    for(int j=0;j<3;j++){
        float x=j==0?-129.f:j==1?-51.f:131.f;
        float l=j==0?72.f:j==1?81.f:50.f;
        V a(x,j<2?59.79f:47.39f,0);
        cowl(a,I,l,48.3f,j<2?6.82f:9.48f,TITANIUM,V2(.58f*l,19.26f),2.29f,.83f,10);
        V u=a+V(j<2?2.83f:3.93f,j<2?4.69f:7.37f,0);
        if(j==1)window(u,I,41.3f,11.9f,1);
        else for(float s:{-1.f,1.f})sink(u+Z*4.31f*s,I,.51f*l,7.83f,1.67f,20);
    }

    // The asymmetric phase clock retains its alternating long and short
    // baselines. Six telescoping ceramic standoffs separate the collector
    // heads. Each head uses a circular lip to shade the reference crystal.
    cowl(V(-284,63,26),I,82.14f,36.8f,11.03f,IRON,V2(0),0,1.39f,12);
    cowl(V(-282.92f,73.33f,24),I,78.34f,31.63f,12.41f,BONE,
         V2(38.16f,10.61f),.89f,.47f,12);
    for(int j=0;j<6;j++){
        V p(-295+6*j,81,24);
        float h=j%2?13.f:26.f;
        ring(p+Y*4.19f,2.87f,.43f,.67f,INK,up,32);
        ring(p+Y*4.43f,2.76f,.27f,.21f,STEEL,up,32);
        for(float d:{-1.f,1.f}){
            V seat=p+V(0,4.24f,3.66f*d);
            cyl(seat,.83f,.54f,IRON,up,16);
            cyl(seat+Y*.3f,.61f,.18f,INK,up,16);
        }
        turn(p,up,24,{{1.13f,2.58f,IRON},{4.67f,2.58f,BONE},
             {5.12f,2.37f,STEEL},{5.32f,1.95f,INK},{6.24f,1.65f,IRON},
             {7.18f,1.38f,TITANIUM},{h*.39f+4.1f,.72f,STEEL},
             {h-.86f,.58f,INK},{h-.76f,.73f,STEEL},{h-.27f,.77f,GLASS},
             {h+.26f,.37f,GLASS},{h+.33f,.01f,INK}});
        for(float k:{.51f,.82f}){
            V q=p+Y*(h*k);
            cyl(q,k<.6f?1.02f:.92f,.35f,j%2?IRON:STEEL,up,20);
        }
        for(float s:{-1.f,1.f}){
            V u=p+Z*(2.7f*s)+Y*4.41f;
            bar(u,p+Y*(.43f*h),.34f,.51f,TITANIUM,X);
        }
    }
    // This aft-facing optical housing encases the long-bearing projectors
    // without moving the pivots, baselines, yoke arms or optical tips.
    for(size_t i=1;i<out.parts.size();i++){
        const auto& o=out.parts[i];
        if(o.drive!=YAW||int(i)==swivel)continue;
        if(o.pivot.x<0){director(i);continue;}
        float size=o.pivot.x>220?1.2f:1.32f;
        M R(X,o.axle,cross(X,o.axle));
        V p=o.pivot;
        V c=p+o.axle*(7.f*size);
        M B=orient(o.axle,X);
        turn(p,B*size,48,{{-1.46f,9.91f,IRON},{.46f,9.92f,STEEL},
             {1.49f,9.61f,TITANIUM},{1.94f,9.15f,INK},{2.35f,8.44f,INK},
             {2.44f,8.12f,STEEL},{2.58f,7.71f,BLACK}});
        ring(p+o.axle*(2.68f*size),8.11f*size,.39f*size,.27f*size,
             COPPER,B,48);
        part=i;
        // Coated saddle over the indexing drive. The central waveguide
        // sits between the arc of the two side bearings. Its top follows
        // the original 4.05-unit vertical clearance of each moving head.
        V saddle=c+R*V(.73f,.14f,0)*size;
        cowl(saddle,R,17.18f*size,18.43f*size,3.87f*size,STEEL,
             V2(11.12f*size,3.96f*size),.35f*size,.58f,9);
        V slot=saddle+R*V(1.11f,3.74f,0)*size;
        port(slot,M(R[1],R[2],X),2.94f*size,9.64f*size,.19f*size,IRON,GLASS,1);
        for(float s:{-1.f,1.f}){
            V actuator=c+R*V(1.53f,.64f,5.82f*s)*size;
            shield(actuator,R,11.56f*size,4.59f*size,3.39f*size,STEEL,1,.67f);
        }
        V back=c-X*(4.56f*size);
        M casing(R[2],-X,-R[1]);
        cowl(back,casing,17.75f*size,7.8f*size,4.76f*size,TITANIUM,
             V2(10.23f*size,4.93f*size),.86f*size,.16f,7);
        V glass=back-X*(4.16f*size)+R[2]*(.38f*size);
        port(glass,M(-X,-R[1],R[2]),3.24f*size,8.82f*size,.52f*size,INK,GLASS);
        for(int k=0;k<3;k++){
            V a=glass+R[2]*((k-1)*2.65f*size)-X*(.04f*size);
            cyl(a,.79f*size,.31f*size,k?BLACK:INK,I,18);
            cyl(a-X*.16f*size,.54f*size,.11f*size,k==1?QUIET:GLASS,I,16);
        }
        for(float side:{-1.f,1.f}){
            V d=R[2]*side;
            M axis=orient(d,X);
            turn(c,axis*size,36,{{5.8f,3.55f,STEEL},{7.7f,3.56f,IRON},
                {8.19f,3.38f,TITANIUM},{8.47f,2.96f,IRON},{8.51f,2.35f,BLACK},
                {8.67f,2.19f,STEEL},{8.77f,2.05f,IRON},{8.77f,1.88f,INK},
                {8.56f,1.73f,GLASS},{8.52f,.01f,INK}});
            for(int j=0;j<3;j++){
                float x=8.4f+5.58f*j;
                V k=c+R*V(x,-.067f*x,side*3.2f)*size;
                box(k+R[1]*(size*(2.53f-.066f*x)),V(5.25f,.42f,1.44f)*size,
                    j==2?INK:STEEL,R*rz(-.095f));
            }
            // The focusing rails stay clear of the central optical path.
            V a=c+R*V(2,1.39f,side*4.04f)*size;
            V b=c+R*V(18.92f,-.28f,side*4.04f)*size;
            rod(a,b,size*.51f,IRON,12);
            for(float u:{.36f,.47f,.86f})cyl(mix(a,b,u),.59f*size,.31f*size,
                u<.5f?STEEL:TITANIUM,orient(b-a),14);
        }
        stat();
    }

    // Sixteen evacuation stations. Pod shoes are located by the measured
    // fixing centres used after the hull is fitted. A lateral brace enters
    // the structural frame from either side, leaving the contact and the
    // entire downward release corridor clear. Down is -Y.
    const M keel(X,-Y,-Z);
    for(float s:{-1.f,1.f}){
        V z=Z*s;
        V r(-185.049f,-56.98f,65.961f*s);
        for(int j=0;j<8;j++){
            V shoe=r+X*(36.9975f*j);
            // The slot inside the shoe is the optical release monitor.
            // Its paired dark windows reference the centreline of the pod.
            V middle=shoe-Y*4.14f;
            port(middle,down,4.62f,5.79f,.31f,INK,GLASS);
            for(float d:{-1.f,1.f}){
                V p=middle+Z*d*1.09f+Y*.051f;
                box(p,V(4.52f,.107f,1.41f),BLACK);
                box(p-Y*.061f,V(3.93f,.062f,.31f),d>0?STEEL:QUIET);
                // Bearings sit entirely above the lowest bronze contact.
                // Dark keys lock both sides until after the final handshake.
                V bearing=shoe+X*(4.39f*d)-Y*2.68f;
                cyl(bearing,1.19f,2.37f,COPPER,I,20);
                M axle=orient(d*X,Y);
                cyl(bearing+d*X*1.16f,1.17f,.34f,INK,axle,22);
                cyl(bearing+d*X*1.34f,.83f,.24f,STEEL,axle,20);
                box(bearing+d*X*1.48f,V(.16f,.28f,1.15f),BLACK);
                V pylon=shoe+X*8.11f*d+Y*1.48f;
                shield(pylon,keel,4.46f,10.31f,4.21f,STEEL,1,.79f);
                V beam=shoe+X*(11.95f*d)+Y*3.29f;
                bar(pylon-Y*1.11f,beam,3.9f,4.3f,INK,z);
                // Outboard rail, inset pivot and the seal around the
                // tracking pupil just past the pod's lateral silhouette.
                V pin=shoe+z*6.28f+X*(3.56f*d)+Y*1.63f;
                M axis(X,-Y,-Z);
                cyl(pin,2.18f,6.13f,IRON,axis,18);
                cyl(pin-X*(2.37f*d),2.21f,1.18f,d>0?STEEL:TITANIUM,I,18);
                ring(pin+X*(1.81f*d),2.31f,.33f,.54f,INK,I,20);
                bar(pin,pylon+z*3.91f,2.2f,2.5f,IRON,Y);
            }
            V cradle=shoe+z*11.19f+Y*4.24f;
            cowl(cradle,keel,26.69f,10.22f,5.74f,BONE,V2(13.81f,3.6f),1.17f,.54f,6);
            V frame=cradle+X*1.56f-Y*5.02f;
            port(frame,down,2.41f,12.03f,.62f,IRON,GLASS,1);
            for(float d:{-1.f,1.f})
                box(frame+X*(4.07f*d),V(.29f,.19f,1.67f),d*s<0?STEEL:QUIET);
            // This recess gives each station a second access and isolates
            // the inboard umbilical from fragments in the flight corridor.
            V inboard=shoe-z*13.16f+Y*1.37f;
            cassette(inboard,keel,28.12f,10.12f,4.13f,IRON,j);
            for(float d:{-1.f,1.f}){
                V q=inboard+X*(11.51f*d);
                bar(q+Y*1.4f-z*4.f,q-Y*1.3f+z*4.2f,1.31f,1.62f,TITANIUM,X);
            }
        }
        // Twin loop over the keel. The transfer trunk stays inboard of
        // each bay and clear of the ejection corridor.
        V a(-194.8f,-57.91f,37.14f*s),b(85.7f,-57.91f,37.14f*s);
        for(int j=0;j<2;j++){
            V offset=z*(3.96f*j);
            V start=a+offset,stop=b+offset;
            pipe({start+V(-8,8,-1.18f*s),start,stop,stop+V(8,8,-1.18f*s)},
                 j?1.38f:1.68f,INK,16);
            duct(start+X*2.9f,stop-X*2.9f,-Y,j?1.61f:2.06f,8,j?IRON:STEEL,18);
        }
        for(int j=0;j<8;j++){
            V q=r+X*(36.997f*j)-z*27.f-Y*.93f;
            seat(q,keel,4.13f,3.97f,9.58f,j%5?IRON:ORANGE,14);
            bar(q-Y*2.08f-z*4.27f,q+X*4.19f-z*11.f,1.78f,1.27f,STEEL,X);
            bar(q-z*10.92f,q+Y*6.17f-z*5.68f,1.97f,2.46f,INK,X);
            if(j%2==0)valve(q-Y*5.33f,down,1.07f,IRON);
            V feed=q+z*5.49f;
            cyl(feed,1.44f,5.19f,INK,orient(z),14);
            cyl(feed+z*1.41f,1.76f,.69f,COPPER,orient(z),14);
            bar(feed+z*1.41f,feed+z*5.21f+Y*2.25f,1.68f,1.39f,STEEL,X);
        }
    }
    // Recesses in the central spine contain the emergency bus selector
    // and thermal shutters. Neither protrudes into the lower yaw sweep.
    for(int j=0;j<3;j++){
        V q(-135.4f+57.6f*j,-59.99f,0);
        cowl(q,keel,57.38f,54.67f,6.38f,j%2?TITANIUM:STEEL,
             V2(38.28f,28.18f),2.34f,.9f,11);
        V p=q+X*2.88f-Y*4.23f;
        for(float side:{-1.f,1.f}){
            if(j==1&&side<0)window(p+Z*(6.71f*side),keel,34.7f,9.88f,2);
            else sink(p+Z*(6.71f*side),keel,33.78f,11.37f,1.79f,21);
        }
        for(float side:{-1.f,1.f}){
            V b=q-Y*6.13f+Z*(side*19.99f);
            window(b,keel,22.6f,5.46f,j);
        }
    }

    // Exhaust apertures sit on the original eleven thrust axes. The insert
    // reaches in from the cool shoulder to the insulated lip, keeping the
    // full light cone clear. No added surface inside the jet emits light.
    auto exhaust=[&](V p,float r,int n,int count){
        bool small=r<16,main=r>30;
        M B=I*r;
        // The stepped annulus protects the electrical break between the
        // field lens and the load ring. All joins have a rounded return.
        turn(p,B,n,{{.112f,.842f,INK},{.028f,.828f,IRON},{-.024f,.829f,STEEL},
            {-.046f,.838f,INK},{-.053f,.847f,STEEL},{-.064f,.874f,TITANIUM},
            {-.065f,.887f,INK},{-.058f,.895f,BLACK},{-.053f,.900f,BLACK},
            {-.053f,.921f,IRON},{-.064f,.927f,BONE},{-.068f,.939f,BONE},
            {-.068f,.964f,STEEL},{-.065f,.973f,IRON},{-.056f,.986f,INK},
            {-.035f,.992f,IRON},{.013f,.997f,IRON}});
        // Continuous thrust fairing, flattened only where adjacent bells
        // meet. Small steering bells share an interlock on their midplane.
        struct Profile{float x,y;int finish;};
        int last=-1;
        for(Profile a:std::initializer_list<Profile>{
             {-.015f,.988f,IRON},{-.041f,1.012f,INK},{-.037f,1.026f,STEEL},
             {-.021f,1.039f,IRON},{.041f,1.049f,INK},{.102f,1.055f,STEEL},
             {.152f,1.057f,STEEL},{.288f,1.058f,IRON},{.323f,1.051f,INK},
             {.335f,1.044f,BLACK},{.351f,1.044f,INK},{.374f,1.051f,IRON},
             {.406f,1.061f,STEEL},{.699f,1.082f,STEEL},{.752f,1.087f,IRON},
             {.857f,1.096f,INK},{1.18f,1.111f,IRON}}){
            int k=m().p.size();
            for(int i=0;i<n;i++){
                float t=i*TAU/n;
                float y=cosf(t),z=sinf(t);
                if(main){y*=a.y;z*=a.y;}
                else{
                    float limit=small?.992f:1.038f;
                    // Continuous flattening avoids a seam along the join.
                    float h=std::max(0.f,std::min(1.f,(fabsf(y)-.67f)*3.1f));
                    float f=mix(a.y,limit,h*h*(3-2*h));
                    y*=f;z*=f;
                }
                m().push(p+B*V(a.x,y,z));
            }
            if(last>=0)for(int j=0;j<n;j++){
                int u=(j+1)%n;
                m().quad(last+j,last+u,k+u,k+j,a.finish);
            }
            last=k;
        }
        // Optical collimator on the central hub. The central obstruction
        // and outer aperture have exactly the original clear radii.
        turn(p,B,n/2,{{.121f,.045f,BLACK},{.087f,.045f,GLASS},
            {.069f,.073f,GLASS},{.062f,.087f,INK},{.061f,.104f,TITANIUM},
            {.069f,.122f,STEEL},{.075f,.136f,INK},{.127f,.154f,INK},
            {.202f,.176f,IRON}});
        ring(p+X*(.117f*r),.193f*r,.018f*r,.031f*r,STEEL,I,n/2);
        // Discrete ceramic stops bridge the insulation gap. The witness
        // marks are on the cold side and follow the radial load direction.
        for(int k=0;k<count;k++){
            float t=k*TAU/count;
            M frame=rx(t);
            bool gap=k%(small?3:5)==0;
            float dt=TAU/count;
            shell(p-X*(.061f*r),I,.922f*r,.023f*r,.012f*r,t+.08f*dt,t+.94f*dt,
                  3,gap?COPPER:STEEL);
            if(!small){
                V q=p+frame*V(-.065f,.95f,0)*r;
                box(q,V(.012f,.033f,.061f)*r,INK,frame);
                box(q-X*(.006f*r),V(.002f,.017f,.037f)*r,
                    k%6?STEEL:TITANIUM,frame);
            }
            if(gap){
                V point=p+frame*V(.081f,.139f,0)*r;
                bar(point,point+frame[1]*(.05f*r),.022f*r,.025f*r,STEEL,X);
            }
        }
        // The inboard face of the vectoring relief remains visible through
        // the gap at the root of the bell. Shutters face away from adjacent
        // clearances. The big centre bell has a pair in each quadrant.
        int leaves=main?12:small?4:8;
        for(int k=0;k<leaves;k++){
            float t=(k+.5f)*TAU/leaves;
            if(!main&&fabsf(cosf(t))>.74f)continue;
            M f=rx(t);
            float a=TAU/leaves*.34f;
            V centre=p+X*(.475f*r);
            shell(centre,I,1.084f*r,.043f*r,.45f*r,t-a,t+a,10,INK,1.014f);
            shell(centre+X*(.108f*r),I,1.108f*r,.036f*r,.30f*r,
                  t-a*.89f,t+a*.89f,9,k%4?STEEL:TITANIUM,1.017f);
            for(int j=0;j<5;j++){
                float blade=t+a*(j-2)*.319f;
                M b=rx(blade);
                V q=p+b*V(.32f,1.089f,0)*r;
                box(q,V(.11f,.019f,.021f)*r,j%2?BLACK:IRON,b);
            }
            V contact=p+f*V(.28f,1.057f,0)*r;
            bar(contact,contact+f[1]*(.04f*r),.034f*r,.082f*r,INK,X);
        }
    };
    exhaust(V(-501,0,0),32,108,40);
    for(float s:{-1.f,1.f}){
        for(float y:{-24.f,24.f})exhaust(V(-498,y,106*s),23,80,30);
        for(int k=0;k<3;k++)exhaust(V(-499,-20+20*k,66*s),10,52,18);
    }
    // Supply and recovery loops above the steering pack. The elbows live
    // in the shadow of the outer thrust bells. Flexible ceramic covers slide
    // in the sealed socket where each loop enters the buried manifold.
    for(float s:{-1.f,1.f})for(float d:{-1.f,1.f}){
        V start(-489,44*d,50.7f*s),stop(-488,44*d,90.9f*s);
        V axis=unit(stop-start);
        M frame=orient(axis,-X);
        duct(start,stop,-X,2.97f,3,STEEL,20);
        for(int k=0;k<3;k++){
            V p=mix(start,stop,.06f+.43f*k);
            seat(p,frame,3.09f,3.7f,10.37f,k==0?INK:IRON,14);
            V pressure=p-X*3.9f;
            valve(pressure,M(-X,Y,-Z),.96f,k?STEEL:INK);
            bar(p-Y*(3.9f*d),p+X*8.7f-Y*(8.93f*d),1.93f,2.36f,STEEL,Z);
        }
        V inlet(-485,33*d,29*s);
        cyl(inlet,3.49f,4.18f,INK,I,28);
        ring(inlet-X*2.07f,3.71f,.49f,1.19f,TITANIUM,I,28);
        // Rigid saddle beside the heat loop. Keep the expansion joints
        // fully behind the secondary bell, clear of its illuminated lip.
        M frame2=orient(V(-4,11*d,20*s),-X);
        V q=mix(inlet,start,.47f);
        seat(q,frame2,3.19f,4.21f,9.84f,STEEL,12);
    }

    // The aft outboard side of each engine room houses a line-of-sight
    // flux monitor in a protected recess. The cold shield over the paired
    // sensor case is smooth except at the aperture and emergency sink.
    for(float s:{-1.f,1.f}){
        V axis=Z*s;
        M R(X,axis,-Y*s);
        V a(-391,2,147.06f*s);
        cowl(a,R,133.6f,55.81f,11.42f,BONE,V2(90.82f,23.37f),3.71f,.87f,12);
        V well=a+R*V(4.95f,7.86f,0);
        for(int j=0;j<2;j++){
            V p=well+X*(j?16.7f:21.4f)+Y*(j?5.19f:-5.17f);
            sink(p,R,j?38.f:32.f,8.f,2.91f,20);
        }
        for(float d:{-1.f,1.f}){
            V hub=well+X*(d<0?-31.4f:-12.3f);
            M n=orient(axis);
            turn(hub,n,40,{{-.23f,8.17f,INK},{1.27f,8.12f,IRON},
                {2.02f,7.91f,STEEL},{2.51f,7.31f,INK},{2.61f,6.85f,TITANIUM},
                {2.41f,6.21f,BLACK},{1.06f,5.64f,INK},{.87f,5.37f,GLASS},
                {1.18f,3.42f,GLASS},{1.29f,.03f,GLASS}});
            ring(hub+axis*1.57f,3.83f,.39f,.47f,STEEL,n,28);
            ring(hub+axis*1.59f,2.31f,.31f,.48f,d<0?COPPER:IRON,n,28);
            cyl(hub+axis*1.52f,1.67f,.91f,INK,n,24,.78f);
            cyl(hub+axis*2.04f,1.02f,.32f,GLASS,n,24,.86f);
        }
        // The raised ends of the two aft banks need no exposed fasteners.
        // Their channels return heat conducted from the exhaust mount.
        for(float d:{-1.f,1.f}){
            M upper(X,Y*d,Z*d);
            V u(-383,59.73f*d,110.1f*s);
            cowl(u,upper,140.64f,41.38f,8.82f,STEEL,V2(91.97f,16.24f),3.3f,.88f,10);
            V q=u+upper*V(3.87f,5.71f,0);
            for(int j=0;j<2;j++){
                V b=q+X*(j?20.7f:-20.7f);
                sink(b,upper,39.77f,12.4f,2.37f,22);
                for(float k:{-1.f,1.f}){
                    V pad=b+upper*V(18.68f*k,1.82f,0);
                    box(pad,V(1.27f,1.66f,12.98f),INK,upper);
                    box(pad+upper[1]*.89f,V(.59f,.29f,5.61f),k*s>0?STEEL:COPPER,upper);
                }
            }
            // Optical bench on the end face, beyond the bell's shadow.
            V p(-477.f,32*d,132.f*s);
            M face(Y,-X,Z);
            cowl(p,face,19.58f,9.36f,4.87f,IRON,V2(9.86f,4.37f),1.21f,.29f,7);
            port(p+V(-3.99f,.7f,0),M(-X,Z,Y),3.25f,8.08f,.67f,INK,GLASS,1);
        }
    }
    // A short visor shields each rear-facing sensor at the yaw mount
    // from the adjacent heat slot, clear of the turning yoke.
    for(float s:{-1.f,1.f}){
        M frame=orient(Z*s);
        V pupil(40,57.81f,65.37f*s);
        for(int j=1;j<3;j++){
            V p=pupil-X*(25.f*j);
            port(p+frame[0]*1.91f,frame,2.61f,12.78f,.82f,INK,GLASS,1);
            V a=p+V(-7,1.43f,1.58f*s);
            bar(a,a+X*14.f,.76f,.62f,IRON);
            for(float k:{-1.f,1.f}){
                V q=p+X*(6.58f*k)+Z*1.09f*s;
                box(q,V(.8f,2.94f,1.88f),STEEL);
            }
        }
    }
    // The ceramised lips of the escape stations contain two independent
    // locks per shoe. The keys are flush with the contact shoulders,
    // leaving the same clearance as the original release contacts.
    for(float side:{-1.f,1.f})for(int j=0;j<8;j++){
        V p(-185.049f+36.9975f*j,-60.47f,65.961f*side);
        for(float d:{-1.f,1.f}){
            V q=p+X*(4.38f*d);
            // The latch slides parallel to the deck under magnetic load.
            V r=q-Y*.706f;
            box(r,V(1.86f,.036f,3.87f),INK);
            for(int k=0;k<3;k++){
                V a=r+Z*((k-1)*1.17f);
                box(a-Y*.019f,V(1.32f,.017f,.89f),k?STEEL:TITANIUM);
                box(a-Y*.027f,V(.91f,.017f,.42f),k==1?INK:IRON);
            }
            // A passive ranging pupil in the stationary cheek. A recessed
            // star-shaped retainer allows both locks to share one housing.
            V face=p+X*(7.96f*d)+Y*.99f;
            cyl(face,1.44f,.83f,INK,down,22,.94f);
            ring(face-Y*.43f,1.31f,.43f,.18f,STEEL,down,22);
            cyl(face-Y*.46f,.87f,.19f,BLACK,down,20);
            cyl(face-Y*.57f,.63f,.17f,GLASS,down,20);
            for(int k=0;k<5;k++){
                M t=down*rx(k*TAU/5);
                box(face+t*V(.55f,1.07f,0),V(.13f,.31f,.24f),INK,t);
            }
        }
    }
    stat();
}
