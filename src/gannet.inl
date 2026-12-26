#pragma once
// The Gannet fills an exterior inspection camera and carries a second
// camera over the starboard drive. These fittings are for that tier alone.
inline void Build::gannetBell(V p,float a,M R){
    M B(-R[0],R[1],-R[2]);
    // A rolled ceramic lip on a recessed retaining ring. The original
    // emissive annulus and the segmented cooling jackets remain visible.
    turn(p,B,56,{{-.11f*a,1.011f*a,IRON},{.028f*a,1.011f*a,STEEL},
        {.073f*a,.992f*a,TITANIUM},{.084f*a,.962f*a,STEEL},
        {.084f*a,.927f*a,INK},{.077f*a,.906f*a,IRON},
        {.048f*a,.879f*a,STEEL},{-.058f*a,.855f*a,INK}});
    turn(p,B,32,{{-.17f*a,.16f*a,STEEL},{-.113f*a,.16f*a,TITANIUM},
        {-.086f*a,.131f*a,IRON},{-.086f*a,.093f*a,SEAM},{-.104f*a,.07f*a,BLACK}});
    cyl(p+R[0]*(.097f*a),a*.06f,.021f*a,GRILLE,R,20);
    ring(p+R[0]*(.247f*a),.502f*a,.032f*a,.24f*a,IRON,R,48);
    for(int j=0;j<12;j++){
        M A=B*rx((j+.5f)*TAU/12);
        cyl(p+A*V(.086f,.947f,0)*a,.022f*a,.012f*a,j%3?IRON:TITANIUM,A,6,.87f);
        if(j%2==0)box(p+A*V(-.127f,.328f,0)*a,V(.035f,.35f,.017f)*a,STEEL,A);
    }
}

// Each tile follows the outer radius of the bell. Curl its leading edge
// back into the cone and leave a narrow gap between adjacent tiles.
inline void Build::gannetShoe(V p,M B,float a,int n,float len,Paint finish){
    float x0=std::max(.032f,.5f-len*.5f),x1=.5f+len*.5f;
    int arcs=n<24?6:4,k=m().p.size();
    for(int i=0;i<=arcs;i++){
        float angle=(2.f*i/arcs-1.f)*(2.08f/n);
        V radial=B[1]*cosf(angle)+B[2]*sinf(angle);
        float edge=i==0||i==arcs?.014f:0.f;
        int t=m().p.size();
        for(V2 v:{V2(x0,.94),V2(x0,1.008f-edge),V2(x0+.035f,1.038f-edge),
                  V2(x1-.045f,1.038f-edge),V2(x1,1.007f-edge),V2(x1,.906f)})
            m().push(p+a*(B[0]*v.x+radial*v.y));
        if(i)for(int j=0;j<6;j++){
            int l=(j+1)%6;
            m().quad(t-6+j,t+j,t+l,t-6+l,j==1?Paint(STEEL):finish);
        }
    }
    int t=k+arcs*6;
    for(int j=1;j<5;j++){
        m().tri(k,k+j,k+j+1,IRON);
        m().tri(t,t+j+1,t+j,IRON);
    }
}

// Rolled leading edges on the louvers. The pair of end rails supports the
// tilted fins above a continuous black backing.
inline void Build::gannetVent(V p,V size,M R,int count,int mat){
    box(p,size*V(1,.63,1),SEAM,R);
    float pitch=size.x/count;
    for(int i=0;i<count;i++){
        V c=p+R[0]*((i+.5f-.5f*count)*pitch);
        int k=m().p.size();
        for(float s:{-1.f,1.f})for(V2 v:{V2(-.29,.24),V2(.014,.24),V2(.29,.627),
                     V2(.24,.747),V2(.092,.796),V2(-.081,.724)})
            m().push(c+R*V(v.x*pitch,v.y*size.y,s*.462f*size.z));
        for(int j=0;j<6;j++){
            int u=k+j,v=k+(j+1)%6;
            m().quad(u,v,v+6,u+6,j==3?TITANIUM:j==5?IRON:mat);
        }
        for(int j=1;j<5;j++){
            m().tri(k,k+j+1,k+j,IRON);
            m().tri(k+6,k+6+j,k+7+j,IRON);
        }
    }
    for(float d:{-1.f,1.f}){
        block(p+R*V(0,.451f*size.y,d*.454f*size.z),V(size.x+2,.664f*size.y,2.6f),IRON,R);
        for(float s:{-1.f,1.f})
            cyl(p+R*V(s*.444f*size.x,.81f*size.y,d*.454f*size.z),.77f,.57f,STEEL,orient(R[1]),6);
    }
}

inline void Build::gannetFittings(){
    auto head=[&](V p,V n,float r,int mat=STEEL){
        cyl(p,r,.61f*r,mat,orient(n),6,.84f);
    };
    auto unionNut=[&](V p,V axis,float r,float l){
        M B=orient(axis);
        cyl(p,r,l,IRON,B,16);
        cyl(p+axis*(l*.32f),1.069f*r,l*.24f,TITANIUM,B,12,.97f);
    };
    for(float s:{-1.f,1.f}){
        // Twin lines run from the drive casing over the four saddles into
        // the wing root. The small return follows the outer clamp face.
        V a(-457,27,253*s),b(-399,55,266*s),c(-221,55,267*s),d(-174,29,242*s);
        V run=unit(c-b),up=Y,out=s*Z;
        pipe({a,b,c,d},4.2f,STEEL,20);
        pipe({a+V(-7,2,-1*s),V(-411,43,275*s),V(-221,43,275*s),d-Y*8.f},
              1.47f,s>0?COPPER:TITANIUM,12);
        unionNut(mix(a,b,.65f),unit(b-a),5.41f,8.5f);
        unionNut(mix(c,d,.36f),unit(d-c),5.17f,8.f);
        for(int i=0;i<4;i++){
            V u=b+run*(15.f+49*i);
            int mat=i==2?ORANGE:IRON;
            ring(u,6.27f,2.22f,8.43f,mat,orient(run),20);
            block(u-Y*12.f-out*3.7f,V(9.53,17.3,13),mat);
            bar(u+out*5.f,u-Y*12.f+out*8.6f,3.4f,4.f,mat,X);
            V cap=u-Y*12.f+out*8.6f;
            cyl(cap,2.69f,5.1f,STEEL,I,12);
            head(u+up*6.27f,up,1.35f);
            head(cap+out*2.65f,out,1.04f,INK);
        }
        V p(-262,24,267*s);
        box(p,V(152,12,7),INK);
        for(int k=0;k<5;k++)
            box(p+V(-55+27*k,0,3.7f*s),V(18,4,3),k==0?QUIET:GLASS);
        // A slide-in service cartridge. The orange saddle is its safety lock.
        block(V(-344,64.51f,213*s),V(11.6,1.8,35.1),IRON);
        for(int i=0;i<3;i++){
            V q(-345,65.46f,(202+i*11)*s);
            box(q,V(7.9,.58,8.12),i==0?STEEL:BLACK);
            head(q-X*1.95f+Y*.4f,Y,.91f);
        }
        // Triangulated engine bridge, with a line crossing above the web.
        V j(-397,24,179*s);
        block(j,V(39,21,18),IRON);
        bar(V(-415,29,65*s),j,9,10,STEEL);
        bar(V(-314,30,78*s),j,12,8,INK);
        pipe({V(-410,33,62*s),V(-412,39,82*s),V(-397,37,153*s),j},
              2.08f,STEEL,12);
        for(int k=0;k<3;k++){
            float f=(k+1)*.25f;
            bar(mix(V(-415,29,65*s),j,f),mix(V(-412,39,82*s),V(-397,37,153*s),f),
                2.7f,2.2f,IRON);
        }
        // Recess the root connector in the otherwise bare aft plate.
        M aft(-X,Y,-Z);
        port(V(-495.6f,23,256*s),aft,20,11,4.35f,STEEL,SEAM,2);
        for(float e:{-1.f,1.f})head(V(-493.26f,34.2f,218*s+e*32),-X,1.62f,TITANIUM);
        // Tangent and normal of a ruled armour panel in the original loft.
        auto panel=[&](float x,float y,float start,float z,float slope){
            V n=unit(V(-slope,0,s));
            return pair<V,M>{V(x,y,s*(z+(x-start)*slope)),orient(n)};
        };
        auto flank=[&](float x,float y){return panel(x,y,-489,359,-65.f/339.f);};
        auto shoulder=[&](float x,float y){return panel(x,y,-150,294,-138.f/245.f);};
        auto cheek=[&](float x,float y){return panel(x,y,25,207,-92.f/186.f);};
        auto nose=[&](float x,float y){return panel(x,y,320,47,-29.f/191.f);};
        // The forward isolation panel and a louvered outlet have distinct
        // depths. Keep open stretches of ceramic between the access points.
        {
            auto [q,B]=flank(-365,-4);
            port(q+B[0]*4.5f,B,21,75,6,STEEL,RADIATOR,3);
            for(float v:{-1.f,1.f})for(float u:{-1.f,1.f})
                head(q+B*V(4.52f,9.32f*v,33.f*u),B[0],1.26f,TITANIUM);
            for(float x:{-434.f,-425.f}){
                auto [u,A]=flank(x,-6.5f);
                box(u+A[0]*1.f,V(2.4f,30,x<-430?6.f:2.f),x<-430?ORANGE:BLACK,A);
            }
        }
        {
            auto [q,B]=shoulder(-94,5);
            port(q+B[0]*5.33f,B,30,64,6.6f,INK,STEEL);
            for(float v:{-1.f,1.f})for(float u:{-1.f,1.f})
                head(q+B*V(5.34f,13.46f*v,27.82f*u),B[0],1.15f);
            box(q+B*V(2.7f,0,-10),V(1.7f,11,2.18f),IRON,B);
            box(q+B*V(2.7f,0,10),V(1.7f,11,2.18f),IRON,B);
            auto [r,C]=shoulder(-68,24);
            pipe({r+C*V(-4,0,-68),r+C*V(4,0,-57),r+C*V(4,0,67),r+C*V(-4,0,75)},
                1.6f,TITANIUM,12);
            for(int k=0;k<4;k++)
                box(r+C*V(2.45f,0,-46+k*34),V(6.4f,4.76f,3.9f),k==1?ORANGE:IRON,C);
        }
        {
            auto [q,B]=cheek(112,25);
            port(q+B[0]*4.f,B,11.45f,81,5.7f,STEEL,SEAM,1);
            for(int j=0;j<3;j++)
                box(q+B*V(3,0,(j-1)*26),V(2.25,9.8,3.4),j==0?ORANGE:IRON,B);
            auto [u,A]=nose(409,14.6f);
            port(u+A[0]*3.15f,A,13.3f,44,4.3f,TITANIUM,GLASS,1);
            for(float j:{-1.f,1.f})head(u+A*V(.17f,0,j*25),A[0],1.27f,IRON);
            auto [v,C]=nose(461,16);
            box(v+C[0]*1.2f,V(2.68f,17.8f,5.2f),ORANGE,C);
        }
        // Bottom guide rail. The inboard knees land on the keel before
        // the wing tapers away. A guard crosses the marker on the outboard rim.
        for(int i=0;i<3;i++){
            float x=65+i*77;
            V u(x,-46,87*s);
            bar(u,V(x-21,-14,(71-i*9)*s),10,11,STEEL);
            cyl(u+out*14.f,5.4f,8.5f,INK,orient(out),16);
            head(u+out*18.5f,out,2.31f);
        }
        for(int i=0;i<3;i++)box(V(230+15*i,-44,106.7f*s),V(2.6,10,1.86),IRON);
    }
    // Backbone. The removable grey cover is clamped against a black gasket.
    M deck=rz(atanf(29.f/160.f));
    V ctr(-395,49+35*29.f/160,0);
    block(ctr,V(53,4.1,89),INK,deck);
    block(ctr+deck[1]*2.21f,V(48,2.3,84),STEEL,deck);
    for(float s:{-1.f,1.f}){
        for(float d:{-1.f,1.f})
            head(ctr+deck*V(19*d,3.5,36*s),deck[1],1.42f,TITANIUM);
        box(ctr+deck*V(0,3.53f,s*29),V(28,.72,2.6),IRON,deck);
    }
}
