#pragma once
#include "gallery.inl"
// Protection and thermal paths common to the Compact's three tall ships.
// All dimensions remain in authoring coordinates until the original fit.
// No pseudo-random calls here. The layout of the magazines depends on the
// construction seed travelling unchanged through this step.
inline void Build::custody(int id){
    if(!rich||id<JUDGE||id>RAZOR)return;
    stat();
    const bool judge=id==JUDGE,writ=id==WRIT;
    const int trim=id==THORN?RUST:COPPER;

    // A continuous fairing, rolled into its feet on all four sides. Its
    // compound shoulder has a longer run at the aft end. A dark throat may
    // be turned down into the crown rather than projecting out of it.
    // The two dimensions of 'well' refer to local X and Z.
    auto shell=[&](V p,M R,float l,float w,float h,int finish,V2 well,
                  float depth,float sweep,int res,float tip=0){
        int n=4*(res+1),last=-1;
        auto section=[&](float y,float x0,float z0,float length,float width,
                         float radius,int color){
            float a=length*.5f,b=width*.5f,r=std::min(.968f*std::min(a,b),radius);
            int here=m().p.size();
            for(int j=0;j<4;j++)for(int i=0;i<=res;i++){
                float t=.5f*PI*(j+float(i)/res);
                float x=x0+((j==1||j==2)?r-a:a-r)+r*cosf(t);
                float z=z0+(j>=2?r-b:b-r)+r*sinf(t);
                // A tapered end clears the return stroke of the next
                // vane. The central seating and its aperture stay flat.
                float u=tip!=0?ramp(.678f,1.f,x/(.5f*l)):0;
                float a0=z*(1.f-.33f*u)+tip*.089f*w*u;
                m().push(p+R*V(x,y*(1.f-.39f*u),a0));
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
        float r0=std::min(.425f*std::min(l,w),2.12f*roll);
        float rise=std::min(.93f*h,1.01f*roll+.86f*extra+.22f*h);
        section(0,0,0,l,w,r0,finish);
        close(finish,true);
        section(h-rise,0,0,l,w,r0,finish);
        for(int j=1;j<=res+2;j++){
            float t=.5f*PI*j/(res+2),d=1.f-cosf(t);
            section(h-rise*(1-sinf(t)),extra*.5f*d,0,l-(2*roll+extra)*d,w-2*roll*d,
                    r0*(1-.61f*d),finish);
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

    // The only discontinuities in the ceramic finish are sight lines,
    // shutters and running clearances. A sensor or a heat louvre fits
    // inside its rounded return, below the impact plane.
    auto iris=[&](V p,M f,float l,float w,float depth,int pane,int n){
        port(p+f[1]*depth*.84f,M(f[1],f[2],f[0]),w,l,depth,INK,pane,n);
    };
    auto reject=[&](V p,M R,float l,float w,float h,int blades){
        box(p,V(l,.19f*h,w),RADIATOR,R);
        float pitch=l/(blades+.46f);
        for(int i=0;i<blades;i++){
            V q=p+R*V((i-.5f*(blades-1))*pitch,.43f*h,0);
            box(q,V(.49f*pitch,.77f*h,w*.89f),BLACK,R*rz(-.158f));
            box(q+R[1]*(.366f*h),V(.21f*pitch,.082f*h,w*.878f),IRON,R);
        }
        for(float d:{-1.f,1.f}){
            V q=p+R*V(0,.31f*h,w*.467f*d);
            box(q,V(l,.62f*h,w*.062f),INK,R);
            box(q+R[1]*.321f*h,V(l*.988f,.102f*h,w*.03f),STEEL,R);
        }
    };
    if(id==RAZOR){
        // The pursuit blade carries a consumable clock. Leave the two
        // scarlet points in their original positions and protect each
        // line of sight with a stepped black receiver at the wing root.
        for(float d:{-1.f,1.f}){
            M F(X,d*Z,-d*Y);
            for(float s:{-1.f,1.f}){
                V p(-66,114*s,96*d);
                shell(p,F,437,81,42.3f,INK,V2(0),0,.42f,10);
                V q(-91,117*s,135*d);
                shell(q,F,205,24,6.49f,BLACK,V2(169,10),2.62f,.82f,6);
                reject(q+F*V(2.64f,3.87f,0),F,158,8.25f,2.2f,26);
                V c(96,128*s,137.5f*d);
                shell(c,F,63,14,4.5f,IRON,V2(48,8.8f),2.5f,0,6);
            }
            // Forward and aft baselines share the same buried optical bus.
            V p(-26,0,121*d);
            shell(p,F,645,115,21.25f,BLACK,V2(353,34),4.8f,2.2f,10);
            for(float s:{-1.f,1.f})
                iris(p+F*V(23.4f+84.1f*s,16.45f,0),F,157,23,4.67f,GLASS,1);
        }
        // Return the forward edge of the original radiant plate into
        // a protective lip. Its outer plane still defines the nose station.
        for(V &v:m().p){
            if(v.x==492.f&&std::abs(v.y)==16.f&&std::abs(v.z)==68.5f)v.x=465.5f;
        }
        M nose(Z,X,Y);
        shell(V(326,0,0),nose,171,84,166,BLACK,V2(106,22),12,0,12);
        iris(V(480,0,0),nose,98,15,11.2f,RED,0);
        // Independent optical baselines above and below the exit.
        for(float s:{-1.f,1.f}){
            M F(X,s*Y,s*Z);
            shell(V(264,10*s,0),F,429,143,39,BLACK,V2(0),0,1.6f,8);
            shell(V(392,43*s,0),F,98,52,11,INK,V2(63,32),4,1,6);
            iris(V(397,50*s,0),F,57,25,3.3f,GLASS,1);
        }
        return;
    }

    // The shield trunk and field shutter share a continuous curved skin.
    // Each side has its own optical line and isolated set of heat exits.
    // Keep the outermost crown below the original span of each class.
    for(float d:{-1.f,1.f}){
        M F(X,Z*d,-Y*d),up(Y,Z*d,X*d);
        float top=judge?150.21f:writ?134.31f:135.37f;
        float rise=top-85.f,well=judge?5.74f:4.12f;
        V p(-111,0,85*d);
        shell(p,up,231,159,rise,INK,V2(166,94),well,0,judge?14:11);
        V bed(-111,0,d*(top-well));
        // A field pickup sees straight out through a sealed longitudinal
        // pane. Thermal shutters on either side move in buried guides.
        iris(bed,up,153,20,well*.91f,GLASS,2);
        for(float side:{-1.f,1.f}){
            V q=bed+X*(25*side);
            reject(q,up,143,22,well*.91f,judge?56:31);
            V ledge=bed+X*(38.68f*side);
            box(ledge+F[1]*.51f,V(1.16f,118,1.07f),trim);
        }
        // The aft shell blends the axis into the engine raft. Brake slit
        // is wholly clear of the gimbal and the paired exhaust cones.
        V aft(-205,0,76*d);
        shell(aft,up,195,103,49.72f,BLACK,V2(107,22),6.32f,0,9);
        iris(aft+up[1]*43.4f,up,101,15,5.49f,GLASS,1);
        for(float s:{-1.f,1.f}){
            float q=judge?1.f:writ?1.45f:1.06f;
            V foot(-53*q,149*s,79*d);
            float high=judge?56.f:writ?54.32f:54.74f;
            shell(foot,F,226*q,95.14f,high,IRON,V2(121*q,22.5f),5.4f,.37f,
                  judge?12:9);
            V tile=foot+F*V(.185f*high,high-5.4f,0);
            iris(tile-X*41.f*q,F,28.f*q,13,4.6f,GLASS,1);
            reject(tile+X*15.64f*q,F,76.f*q,16.1f,4.62f,judge?31:19);
            // Pointing heads sit on a shoulder separate from the thermal
            // trough. Its outer seal returns beneath the rotating table.
            if(judge){
                M axle(F[1],X,d*Y);
                V c(-36,196*s,136*d);
                turn(c,axle,64,{{-29.f,21.f,BLACK},{-8.3f,19.f,INK},
                    {-3.7f,17.5f,INK},{-1.8f,15.9f,IRON},{-.61f,14.5f,IRON},
                    {.32f,13.4f,BLACK},{.51f,12.42f,INK},{.63f,12.1f,STEEL},
                    {.73f,11.87f,BLACK},{.66f,10.52f,BLACK}});
            }
            // One smooth hood per heat vane. The hot face is recessed,
            // with thin staggered blades so that a strike across the
            // leading edge does not directly illuminate the loop behind.
            for(int j=0;j<(judge?6:4);j++){
                float x=judge?-98+12*j:writ?-153+26*j:-110+35*j;
                float y=222+41*j,z=judge?92-10*j:109-12*j;
                float l=judge?268-j*29:writ?343-j*47:177-j*33;
                V center(x,s*y,d*z);
                M B=rz(s*(.085f+j*.018f))*F;
                float span=l*1.114f;
                if(writ&&j==0)span=352;
                float depth=judge?4.55f:4.16f;
                float rise=writ&&j==0?25.27f:25.91f;
                float sweep=l*.121f;
                V p=center+B*V(.014f*l,-.28f,0);
                int finish=j==0?IRON:INK;
                shell(p,B,span,38.43f,rise,finish,V2(l*.517f,19.16f),depth,
                      sweep/rise,judge?10:7,-d*s);
                V c=p+B*V(.5f*sweep,rise-depth,0);
                float n=.458f*l;
                reject(c,B,n,15.8f,depth*.84f,int(n/(judge?2.94f:5.72f))+5);
                if(j==1){
                    // Existing hot witness line is retained on the measured
                    // bank. Protected by the shadow of the outer lip.
                    V lens=c+B*V(.102f*l,.33f*depth,7.92f*s*d);
                    box(lens,V(.206f*l,.53f,1.08f),RED,B);
                }
            }
            // The three distributed pickups feed the collimator. Most of
            // the line frigate's inner pair is hidden behind the foil.
            M fin(s*Y,d*Z,s*d*X);
            for(int i=0;i<3;i++){
                if(!judge&&i>0)continue;
                float x=judge?131+39*i:101+58*i;
                float y=judge?173:114;
                float l=judge?172.f:119.f;
                V p(x,s*y,d*(74-6*i));
                shell(p,fin,l,38.79f,27.1f,i==1?trim:INK,V2(l*.745f,22.f),
                      5.33f,.23f,judge?9:6);
                V sink=p+fin*V(3.116f,21.77f,0);
                reject(sink,fin,l*.689f,18.4f,4.81f,judge?36:23);
            }
        }
    }
    // A fitted rotating shoe must be round in metres. The orthographic
    // authoring frame is independently scaled along each axis. Compensate
    // the two moving sections before fit so each has a constant gap to the
    // stationary poles and to its opposite number at every clock angle.
    V lower(1e10f),upper(-1e10f);
    for(const auto &o:out.parts)for(V p:o.p){
        lower=glm::min(lower,p);upper=glm::max(upper,p);
    }
    V unitScale=bounds[id]/(upper-lower);
    float aspect=unitScale.y/unitScale.z;
    M metric(X,Y,Z*aspect);
    // Remove just the swept volumes from the fixed collector backs.
    // These two regular polygons circumscribe the outer running surfaces.
    // Clip planes stay well inside the first magazine at |y|=752 m.
    auto bore=[&](float a,float b,float r){
        constexpr int n=16;
        array<gallery::Plane,n+2> cuts;
        cuts[0]={Z,-a}; cuts[1]={-Z,b};
        for(int j=0;j<n;++j){
            float t=j*TAU/n;
            cuts[2+j]={V(cosf(t),sinf(t)/aspect,0),r};
        }
        gallery::Channel hole{O,M(Y,Z,X),r*1.025f,r*1.025f,0,0,a,0,0};
        gallery::subtract(m(),hole,cuts);
    };
    bore(169.31f,206.41f,130.8f);
    bore(206.37f,245.98f,106.8f);
    // Inward returns to the two collector pairs. Leave the lateral
    // quadrants of the socket open for the transverse field.
    for(int k=0;k<2;k++){
        float R=k?106.45f:130.45f;
        float a=k?206.4f:169.32f,b=k?245.9f:206.39f;
        for(float side:{-1.f,1.f}){
            M F=metric*M(X,side*Y,side*Z);
            float arc=judge?.427f:writ?.552f:.49f;
            ring(X*((a+b)*.5f),R+5.15f,5.15f,b-a,INK,F,36,-arc,arc);
            ring(X*(b-2.8f),R,1.11f,3.4f,trim,F,36,-arc,arc);
        }
    }
    // Keep each original part, axle, pivot and signed speed. Re-form the
    // old rectangular shoes around the same 16 optical axes. Two clock
    // tracks lie deep in the inner radius with a radiation stop between.
    for(int k=0;k<2;k++){
        part=int(out.parts.size())-2+k;
        auto &rotor=m();
        if(rotor.drive!=(k?COUNTER:COIL))continue;
        rotor.p.clear();rotor.t.clear();rotor.col.clear();
        V C=rotor.pivot;
        float r=112.f-24.f*k;
        int n=judge?144:80;
        turn(C,metric,n,{{-8.8f,r-13,INK},{-8.8f,r-11,IRON},
            {-8.3f,r-9.6f,IRON},{-5.3f,r-8.3f,BLACK},{2.2f,r-7.7f,INK},
            {4.4f,r-8.3f,IRON},{6.1f,r-9.4f,trim},{7.8f,r-11,trim},
            {9.2f,r-12.3f,INK},{9.9f,r-15,BLACK},{10.4f,r-15.3f,STEEL},
            {12.9f,r-15.4f,INK},{14.1f,r-16.1f,k?EMBER:RED},
            {14.1f,r-18.9f,IRON},{13.4f,r-19.4f,BLACK},{10.f,r-20,INK},
            {6.f,r-21.7f,BLACK},{.5f,r-21.4f,BLACK},{-6.6f,r-19,IRON},
            {-8.8f,r-16,IRON},{-8.8f,r-13,INK}});
        ring(C+X*11.4f,r-14.24f,1.51f,2.67f,trim,metric,n);
        for(int i=0;i<16;i++){
            M A=metric*rx(TAU*i/16);
            M F(-A[1],A[0],A[2]);
            V q=C+A[1]*(r+.6f);
            // The flexure and electrical isolation are inside a smooth
            // low-emissivity hood. Every fourth pole is the clock reference.
            bool ref=i%4==0;
            int facets=judge?56:36;
            // Each laminated pole fans from a narrow neck into an oval
            // pressure sleeve. The reference poles read the passing phase
            // marks through two sapphire windows next to the central slit.
            M H(A[0],A[1]*(k?1.35f:1.31f),A[2]);
            int body=ref?RUST:BLACK;
            turn(q,H,facets,{{-8.1f,.03f,INK},{-8.1f,8.16f,INK},
                {-7.94f,8.74f,IRON},{-7.42f,9.24f,INK},{-5.29f,9.77f,body},
                {-.34f,10.18f,body},{8.16f,10.67f,body},{12.51f,10.79f,body},
                {15.8f,10.57f,body},{18.44f,10.17f,body},{20.8f,9.63f,body},
                {22.68f,8.8f,body},{23.91f,7.84f,body},{24.55f,7.02f,body},
                {24.72f,6.44f,INK},{24.73f,6.16f,IRON},{24.59f,5.86f,BLACK},
                {24.02f,5.66f,INK},{23.88f,.025f,INK}});
            iris(q+X*23.97f,F,14.f,4.41f,1.32f,RED,0);
            for(float d:{-1.f,1.f}){
                V center=q+A*V(24.03f,0,d*3.84f);
                turn(center,A,judge?20:12,{{-.41f,1.21f,INK},{.41f,1.26f,IRON},
                    {.68f,1.15f,STEEL},{.71f,1.04f,BLACK},{.71f,.83f,BLACK},
                    {.51f,.68f,ref?GLASS:IRON},{.48f,.03f,GLASS}});
            }
            // All supply and return paths remain inside the pole body.
            if(ref){
                V u=q+A*V(7.53f,12.52f,0);
                shell(u,A,11.65f,7.27f,3.3f,INK,V2(7.7f,3.54f),.68f,.16f,5);
                iris(u+A*V(.26f,2.62f,0),A,6.52f,2.68f,.66f,GLASS,1);
            }
        }
    }
    stat();
}
