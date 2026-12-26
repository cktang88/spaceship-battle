#pragma once
// Only the near Gannet sees these parts. Measurements below use the same
// station drawing as the compact meshes. X points towards the ceramic nose.
namespace gannet {
struct Skin {
    Build &b;
    // Original fitted stations of the back and launch shoe. The formerly
    // stamped panels at these extremities are now part of the curved skin.
    static constexpr float crown=81.68986f,sole=-62.67710f;
    static float arc(float u){return sqrtf(std::max(0.f,4.f*u*(1.f-u)));}
    // Fillet a change in station slope without moving either straight run.
    static float knee(float x,float h){
        if(x<=-h)return 0;
        return x>=h?x:sq(x+h)/(4.f*h);
    }
    static float shoulder(float x){return x*powf(.069f+.931f*sq(x),-.18f);}

    // Thin formed sheet, with a rolled lip over an open carbon channel.
    // One face describes the membrane. At the exposed perimeter it turns
    // back under itself. A 2.6 mm edge return follows the hollow channel.
    // The sheet itself is represented by a single surface.
    void panel(int nx,int ny,const function<V(float,float)> &shape,float side,
               Paint finish,Paint trim=IRON,float width=.44f,float drop=1.24f,
               array<int,4> opening={-1,-1,-1,-1}){
        auto &m=b.m();
        int step=ny+1,first=m.p.size(),face=m.t.size();
        auto quad=[&](int a,int c,int d,int e,Paint s){
            if(side>0)m.quad(a,c,d,e,s);else m.quad(a,e,d,c,s);
        };
        for(int i=0;i<=nx;i++)for(int j=0;j<=ny;j++)
            m.push(shape(float(i)/nx,float(j)/ny));
        // If an aperture is present, its coaming is cut out of the same
        // surface grid. The two sides remain tangent around both ends.
        auto [left,right,low,high]=opening;
        vector<int> rim;
        for(int j=0;j<ny;j++)rim.push_back(first+j);
        for(int i=0;i<nx;i++)rim.push_back(first+i*step+ny);
        for(int j=ny;j>0;j--)rim.push_back(first+nx*step+j);
        for(int i=nx;i>0;i--)rim.push_back(first+i*step);
        for(int i=0;i<nx;i++)for(int j=0;j<ny;j++){
            if(i>=left&&i<right&&j>=low&&j<high)continue;
            int k=first+i*step+j;
            quad(k,k+1,k+1+step,k+step,finish);
        }
        // Work in the physical metric here so vertical and horizontal
        // edges have the same radius on the pressure shell.
        const V metric(1,1.698f,.9674f);
        auto hem=[&](float width,float drop){
            int start=m.p.size(),total=rim.size();
            vector<V> rolled;
            rolled.reserve(total);
            for(int k:rim){
                int x=(k-first)/step,y=(k-first)%step;
                V u=m.p[k+(x<nx?step:0)]-m.p[k-(x?step:0)];
                V v=m.p[k+(y<ny?1:0)]-m.p[k-(y?1:0)];
                V n=unit(cross(v*metric,u*metric))*side;
                V du=unit(u*metric),dv=unit(v*metric);
                V edge=width>0?(x==0?du:x==nx?-du:O)+(y==0?dv:y==ny?-dv:O):
                             (x==left?-du:x==right?du:O)+(y==low?-dv:y==high?dv:O);
                V p=m.p[k];
                float w=std::min(std::abs(width),.32f*std::min(length(u*metric),length(v*metric)));
                rolled.push_back(p+edge*w/metric);
                m.push(p+(edge*.25f-n*.21f)*w/metric);
                m.push(p-n*(.74f*w)/metric);
                m.push(p+(edge*.39f*w-n*drop)/metric);
                m.push(p+(edge*.39f*w-n*(drop+.07f)+.07f*edge)/metric);
            }
            for(int i=0;i<total;i++){
                int j=(i+1)%total,k=start+i*4,l=start+j*4;
                m.p[rim[i]]=rolled[i];
                quad(rim[j],rim[i],k,l,trim);
                quad(l,k,k+1,l+1,trim);
                quad(l+1,k+1,k+2,l+2,BLACK);
                quad(l+2,k+2,k+3,l+3,trim);
            }
        };
        hem(width,drop);
        if(left>=0){
            auto index=[&](int x,int y){return first+x*step+y;};
            rim.clear();
            for(int i=left;i<right;i++)rim.push_back(index(i,low));
            for(int j=low;j<high;j++)rim.push_back(index(right,j));
            for(int i=right;i>left;i--)rim.push_back(index(i,high));
            for(int j=high;j>low;j--)rim.push_back(index(left,j));
            hem(-width,drop);
            // Samples inside the opening served only to differentiate the
            // adjacent curves. Omit them from the instanced mesh.
            vector<int> map(m.p.size()-first);
            int next=first;
            for(int i=first;i<int(m.p.size());i++){
                int x=(i-first)/step,y=(i-first)%step;
                if(x>left&&x<right&&y>low&&y<high)continue;
                map[i-first]=next;
                m.p[next++]=m.p[i];
            }
            m.p.resize(next);
            for(int i=face;i<int(m.t.size());i++){
                Tri &t=m.t[i];
                t.a=map[t.a-first];t.b=map[t.b-first];t.c=map[t.c-first];
            }
        }
    }

    void petals(V p,M R,float a);
    void trunk(float s);
    void saddle(float s);
    void wing(float s);
    void spine();
    void prow(float s);
};
}

// Three staggered rows of swept ceramic petals allow circumferential
// expansion independently of the field ring and the pylon skin.
inline void gannet::Skin::petals(V p,M R,float a){
    // Scalloped refractory liner inside the bell. The vane returns bury
    // in the casting and stop before the narrow luminous field gap.
    int count=a>36?24:18;
    for(int i=0;i<count;i++){
        auto liner=[&](float u,float v){
            float t=TAU*(i+.72f*(v-.5f))/count+.085f*u;
            float x=mix(-.044f,.202f,u)+.012f*(v-.5f);
            float r=.941f-.16f*(x+.071f)-.3694f*std::max(x+.021f,0.f)
                    -.3566f*std::max(x-.064f,0.f)-.114f*std::max(x-.178f,0.f);
            r-=.008f+.012f*arc(u)+.006f*v;
            return p+R*V(x,r*cosf(t),r*sinf(t))*a;
        };
        panel(6,4,liner,-1,Paint(IRON,.81f),STEEL,.18f,.059f*a);
    }
    // The return electrode sits inside two concentric insulating cuts.
    // Short radial webs brace the shield. None crosses the annular gap.
    b.turn(p,R,64,{{.112f*a,.128f*a,BLACK},{.074f*a,.147f*a,IRON},
        {.063f*a,.141f*a,STEEL},{.063f*a,.119f*a,INK},
        {.067f*a,.108f*a,BLACK},{.085f*a,.102f*a,SEAM}});
    b.turn(p,R,72,{{.317f*a,.284f*a,BLACK},{.256f*a,.282f*a,IRON},
        {.244f*a,.301f*a,STEEL},{.243f*a,.312f*a,INK},
        {.25f*a,.326f*a,BLACK},{.283f*a,.336f*a,IRON},
        {.285f*a,.361f*a,INK},{.266f*a,.377f*a,STEEL},
        {.265f*a,.386f*a,IRON},{.28f*a,.407f*a,BLACK},
        {.31f*a,.412f*a,SEAM}});
    for(int j=0;j<12;j++){
        auto web=[&](float u,float v){
            float t=TAU*(j+.5f)/12+.117f*u+(.133f-.07f*u)*(v-.5f);
            float r=.39f+.231f*u;
            float x=.307f-.12f*(r-.298f)-.012f-.027f*sq(1-u);
            return p+R*V(x,r*cosf(t),r*sinf(t))*a;
        };
        panel(5,2,web,1,Paint(IRON,.91f),STEEL,.16f,.048f*a);
    }
    for(int k=0;k<3;k++){
        float offset=TAU*k/3-.69f;
        for(int row=0;row<3;row++){
            auto vane=[&](float u,float v){
                float t=offset+v*2.076f+row*.46f+.44f*u;
                float arch=sinf(PI*v);
                float l=row==0?-.237f+.178f*v:row==1?-.138f+.247f*v:-.027f+.181f*v;
                float h=row==0?.188f:row==1?.307f:.61f;
                float x=mix(l,h,u)-.137f*arch*(1-u);
                float r=row==0?1.011f+.047f*u+.022f*arch-.043f*sat(-x/.24f):
                        row==1?1.063f+.03f*u+.036f*arch:1.123f+.095f*arc(u)+.041f*arch;
                return p+R*V(x,r*cosf(t),r*sinf(t))*a;
            };
            panel(9,32,vane,1,row==0?Paint(IRON,.93f):row==1?Paint(INK,1.13f):Paint(INK,1.52f),
                  row==2?Paint(COPPER,.88f):Paint(STEEL,1.04f),.37f,1.44f);
        }
    }
}

// Each split ring seats the petals against the original engine casting.
// Retain the angular indexing of the attachment shoes on both drive sizes.
inline void Build::gannetShoe(V p,M B,float a,int n,float len,Paint finish){
    float h=(PI-.014f)/n;
    ring(p+B[0]*(a*.15f),1.03f*a,.067f*a,(.15f+.076f*len)*a,
         Paint(BLACK,finish.v()),B,n==12?7:4,-h,h);
}

inline void Build::gannetBell(V p,float a,M R){
    // Keep the actual blue disk and throat ring in place. The flow liner
    // hides the disk, leaving a narrow blue annulus between its two lips.
    auto &shell=m();
    for(int i=int(shell.col.size())-1;i>=0&&shell.col[i].m!=BLUE;--i)
        if(shell.col[i].m==COLD)shell.col[i]=Paint(BLACK);
    M B(-R[0],R[1],-R[2]);
    turn(p,B,88,{{-.176f*a,1.008f*a,BLACK},{.063f*a,1.008f*a,IRON},
        {.082f*a,.994f*a,INK},{.084f*a,.958f*a,IRON},
        {.071f*a,.941f*a,BLACK},{.021f*a,.933f*a,BLACK},
        {-.064f*a,.888f*a,BLACK},{-.178f*a,.787f*a,BLACK},
        {-.223f*a,.742f*a,INK},{-.253f*a,.726f*a,BLACK}});
    turn(p,B,72,{{-.32f*a,.138f*a,SEAM},{-.307f*a,.298f*a,BLACK},
        {-.277f*a,.548f*a,BLACK},{-.26f*a,.682f*a,INK},{-.252f*a,.697f*a,BLACK}});
    turn(p,R,48,{{.089f*a,.146f*a,BLACK},{.114f*a,.165f*a,BLACK},
        {.301f*a,.256f*a,SEAM},{.329f*a,.26f*a,SEAM}});
    cyl(p+R[0]*(.088f*a),.15f*a,.015f*a,SEAM,R,40);
    ring(p+R[0]*(.273f*a),1.119f*a,.15f*a,.17f*a,INK,R,72);
    gannet::Skin{*this}.petals(p,R,a);
}

// The shutter bank is fitted after the saddle is swept over the pylon.
// Reserve the heat sink on the original deck without protruding grille bars.
inline void Build::gannetVent(V p,V size,M R,int,int){
    block(p,V(.91f*size.x,.42f*size.y,.92f*size.z),RADIATOR,R);
}

// One curved back from the centre drive to the sight fairing. The dark
// strips are flush optical collectors. Keep the crest exactly on the
// station drawing so the same mount and catapult offsets apply.
inline void gannet::Skin::spine(){
    auto dome=[&](float x,float a,float gap=0.f){
        float d=x+240.f;
        float h=crown-(d<0?.000697f:.000177f)*d*d;
        float w=49.2f+61.5f*(1-expf(-std::max(0.f,x+456)/53.f))-.000248f*sq(std::max(0.f,x+161.f));
        float c=8.f*ramp(-453,-362,x);
        float y=c+(h-c)*mix(cosf(a),shoulder(cosf(a)),c*.125f);
        return V(x,y+gap*cosf(a),w*sinf(a)+gap*sinf(a));
    };
    auto roof=[&](float u,float v){
        float a=(v*2-1)*(1.91f-.36f*ramp(.34f,.9f,u));
        float x=u<.375f?mix(-456.f+2.7f*sq(a),-240.f,u/.375f):
                         mix(-240.f,221.f-15*sq(a),(u-.375f)/.625f);
        return dome(x,a);
    };
    panel(104,72,roof,1,Paint(BONE,.96f),TITANIUM,.39f,4.19f);
    for(float s:{-1.f,1.f}){
        auto strip=[&](float u,float v){
            float a=.435f+.22f*sq(1-u)+(.076f+.21f*arc(u))*(v-.5f);
            float x=mix(-421.f,-274.f,u);
            return dome(x,s*a,.39f);
        };
        panel(31,10,strip,s,INK,STEEL,.36f,1.63f);
        auto collector=[&](float u,float v){
            float a=.305f+.112f*sq(1-u)+(.045f+.138f*arc(u))*(v-.5f);
            return dome(mix(-187.f,25.f,u),s*a,.41f);
        };
        panel(32,8,collector,s,BLACK,IRON,.33f,1.63f);
        auto wear=[&](float u,float v){
            float a=.89f-.108f*arc(u)+v*(.016f+.026f*arc(u));
            return dome(mix(-411.f,-68.f,u),s*a,.36f);
        };
        panel(36,3,wear,s,Paint(TITANIUM,1.02f),STEEL,.16f,.98f);
    }
}

// An uninterrupted ceramic saddle wraps from the thrust bearing to the
// forward cheek. Only the rejection vanes break its surface. Their long
// edges follow the same curve as the opening and sit below its rolled rim.
inline void gannet::Skin::saddle(float s){
    auto section=[&](float x,float t,float gap){
        float d=std::max(x+505.f,0.f);
        float z=219-.036f*d-.215f*knee(x+219,36);
        float h=51.74f+16.4f*(1-expf(-d/61.f))-.000353f*sq(std::max(0.f,x+289));
        float w=38.54f+24.5f*(1-expf(-d/11.f))-.00032f*sq(std::max(0.f,x+251));
        float y=13+(h-13)*mix(cosf(t),shoulder(cosf(t)),ramp(0,64,d));
        return V(x,y+gap*cosf(t),s*(z+(w+gap)*sinf(t)));
    };
    auto sill=[](float u,float e){
        return .228f+.12f*(1-u)+e*(.126f+.376f*arc(u));
    };
    auto edge=[](float t){return -478.f+13*t+8.7f*sq(std::min(0.f,t+.16f));};
    auto cowl=[&](float u,float v){
        float p=lin(.15625f,.5625f,u);
        float a=sill(p,-1),c=sill(p,1);
        float t=v<.5f?mix(-2.41f,a,v*2):v<.75f?mix(a,c,(v-.5f)*4):mix(c,2.41f,(v-.75f)*4);
        float x0=-505.71f+.18f*sq(t);
        float x=u<.15625f?mix(x0,edge(t),u/.15625f):
                 u<.5625f?mix(edge(t),-315.f+13*t,p):
                 mix(-315.f+13*t,-84.f-8*sq(t),(u-.5625f)/.4375f);
        return section(x,t,0);
    };
    panel(96,64,cowl,s,Paint(BONE,.95f),Paint(TITANIUM,1.15f),.52f,5.63f,{15,54,32,48});
    auto throat=[&](float u,float v){
        float t=mix(-.54f,1.06f,v);
        return section(mix(-486.f,-308.f,u)+13*t,t,-4.58f);
    };
    panel(30,16,throat,s,BLACK,INK,.42f,3.17f);
    for(int k=0;k<9;k++){
        auto fin=[&](float u,float v){
            float t=sill(u,.191f*(k-4)+.113f*(v-.5f));
            return section(mix(edge(t),-315.f+13*t,u),t,-1.65f-.81f*v);
        };
        panel(36,3,fin,s,k%3?Paint(IRON,.81f):Paint(INK,1.19f),IRON,.29f,3.86f);
    }
    // A shallow bridge shades the recoil joint, with a clear opening below.
    auto bridge=[&](float u,float v){
        float x=mix(-406.f+42.5f*sinf(PI*v),-124.f,u)+16*sq(v-.25f);
        float y=30.f+21.4f*ramp(-398,-316,x)+6.15f*sq(2*v-1);
        return V(x,y-.00061f*sq(std::max(0.f,x+256)),s*mix(52.f,189.f,v));
    };
    panel(35,24,bridge,s,Paint(BONE,.86f),STEEL,.51f,7.3f);
}

// Sacrificial field-return spine. The support and its end flexures nest
// inside the uninterrupted carbon sleeve, outside the pressure boundary.
inline void gannet::Skin::trunk(float s){
    auto shape=[&](float x,float t,float gap){
        float a=ramp(-469,-351,x),c=ramp(-259,-106,x);
        float w=8.52f+10.6f*a-9.f*c;
        float y=21.f+23.f*a-12*c;
        float z=243.f+23.f*ramp(-473,-421,x)-35.f*c;
        return V(x,y+(.92f*w+gap)*shoulder(cosf(t)),s*(z+(w+gap)*sinf(t)));
    };
    auto sheath=[&](float u,float v){
        return shape(mix(-474.f,-114.f,u),mix(-1.28f,2.41f,v),0);
    };
    panel(68,35,sheath,s,Paint(IRON,.78f),INK,.37f,4.8f);
    auto strip=[&](float u,float v){
        float t=.84f+.1f*sq(u)+v*(.038f+.081f*arc(u));
        return shape(mix(-435.f,-192.f,u),t,.28f);
    };
    panel(29,3,strip,s,Paint(INK,.94f),IRON,.12f,1.05f);
}

// The outer spar has one continuous surface around the directional
// receiver. The moving throat lives in a separate cavity above it.
inline void gannet::Skin::wing(float s){
    auto section=[&](float x,float a,float gap){
        float t=(x+524-knee(x+489,10))/35;
        float u=(knee(x+489,10)-knee(x+150,43))/339;
        float v=(knee(x+150,43)-knee(x-95,36))/245;
        float q=(knee(x-95,36)-knee(x-263,17))/168;
        float end=knee(x-263,17)/59;
        float z=355-43*t-120*u-103*v-46*q-35*end;
        float y=-19+9*t+19*u-3*v-10*q+9*end;
        float w=11+36*t+55*u-35*v-45*q-14*end;
        float h=8+15*t+20*u-11*v-14*q-10*end;
        float r=std::min(w+8.6f+gap,365.71f-z);
        return V(x,y+(h+9+gap)*shoulder(cosf(a)),s*(z+r*sinf(a)));
    };
    auto cut=[&](float u,float d){
        float angle=1.026f+.084f*sinf(u*4.81f);
        float slot=.037f+.061f*arc(u)+.104f*expf(-sq((u-.22f)/.121f));
        return angle+d*slot;
    };
    auto run=[&](float u,float a){return -451.f+u*294.f+10*(a-1)-3.2f*sinf(5*a);};
    auto spar=[&](float u,float v){
        u*=112.f/96;
        float p=lin(.15625f,.65625f,u),lo=cut(p,-1),hi=cut(p,1);
        float a=v<.5f?mix(-1.01f,lo,2*v):v<.625f?mix(lo,hi,8*v-4):mix(hi,2.61f,(v-.625f)/.375f);
        float x0=-516.56f+4*sq(a-.36f);
        float x=u<.15625f?mix(x0,run(0,a),u/.15625f):u<.65625f?run(p,a):
                mix(run(1,a),322.f-1.4f*sq(a),(u-.65625f)*(96.f/49));
        return section(x,a,0);
    };
    panel(112,64,spar,s,Paint(IRON,.84f),Paint(COPPER,.69f),.38f,5.31f,{15,63,32,40});
    auto slot=[&](float u,float v){
        float a=mix(cut(u,-1.2f),cut(u,1.2f),v);
        return section(run(u,a),a,-3.43f);
    };
    panel(56,11,slot,s,BLACK,INK,.32f,2.66f);
    for(float t:{.075f,.619f}){
        auto sensor=[&](float u,float v){
            float k=t+.196f*u,a=mix(cut(k,-.64f),cut(k,.64f),v);
            return section(run(k,a),a,-2.61f);
        };
        panel(13,6,sensor,s,GLASS,IRON,.43f,2.74f);
    }
    for(float e:{-1.f,1.f}){
        auto baffle=[&](float u,float v){
            float a=cut(u,e*(.68f+.19f*v));
            return section(run(u,a),a,-.84f-v*3.f);
        };
        panel(31,2,baffle,s,INK,IRON,.26f,2.66f);
    }
    // A flush ablation indicator follows the edge most exposed during
    // separation. It occupies the same curved mould line as the spar.
    auto strip=[&](float u,float v){
        float a=.046f+.21f*sq(1-u)+(v-.5f)*(.098f+.19f*arc(u));
        return section(mix(-496.f,-181.f,u),a,.46f);
    };
    panel(36,9,strip,s,Paint(BONE,.84f),TITANIUM,.28f,1.87f);
    auto edge=[&](float u,float v){
        float a=.585f+.058f*sinf(8*u)+v*(.029f+.046f*arc(u));
        return section(mix(-477.f,-157.f,u),a,.38f);
    };
    panel(34,3,edge,s,Paint(INK,1.08f),IRON,.21f,1.4f);
}

// The optical apertures keep the original boresights. The cheeks extend
// past the panes as glare stops. Nothing passes across their clear area.
inline void gannet::Skin::prow(float s){
    // A flared return from the rounded sight jamb to the curved skin.
    // The dark optical stop has a burnished compression land at its lip.
    auto reveal=[&](V center,M R,float h,float w,float reach,float spread){
        auto &m=b.m();
        int prev=-1;
        auto loop=[&](float x,float dy,float dz,int color){
            float a=.5f*h+dy,c=.5f*w+dz,r=.16f*h+.72f*dy;
            int k=m.p.size();
            for(int j=0;j<4;j++)for(int i=0;i<=8;i++){
                float t=.5f*PI*(j+i*.125f);
                float y=(j==1||j==2?r-a:a-r)+r*cosf(t);
                float z=(j>1?r-c:c-r)+r*sinf(t);
                m.push(center+R*V(x,y,z));
            }
            if(prev>=0)for(int j=0;j<36;j++){
                int q=(j+1)%36;
                m.quad(prev+j,prev+q,k+q,k+j,color);
            }
            prev=k;
        };
        loop(-1.7f,-.43f,-.43f,BLACK);
        loop(-.48f,-.19f,-.19f,BLACK);
        loop(-.19f,.14f,.14f,STEEL);
        loop(-.19f,.61f,.61f,STEEL);
        loop(-.52f,1.09f,1.34f,INK);
        loop(-1.23f,1.79f,2.31f,IRON);
        loop(-1.81f,2.09f,spread*.48f,INK);
        loop(-1.96f,2.42f,spread*.62f,TITANIUM);
        loop(-2.56f,3.22f,spread*.78f,IRON);
        loop(-3.17f,4.16f,spread,IRON);
        loop(-reach,5.66f,spread+1.25f,INK);
    };
    auto visor=[&](float x,float t,float gap){
        float u=lin(48,320,x),v=lin(320,511,x);
        float h=57-26*u-19*v+1.71f*ramp(435,474,x),w=83-36*u-29*v;
        return V(x,4*u+17*v+(h+4+gap)*shoulder(cosf(t)),
                 s*(w+4+gap)*sinf(t));
    };
    auto crown=[&](float u,float v){
        float x=mix(176.f,506.6f,u)-14*sq(2*v-1);
        float e=ramp(355,385,x)*ramp(466,434,x);
        float t=(2*v-1)*(1.72f-.54f*e);
        return visor(x,t,.11f+.66f*arc(u));
    };
    if(s>0)panel(54,44,crown,s,Paint(BONE,.94f),TITANIUM,.36f,5.93f);
    auto jaw=[&](float u,float v){
        float x=mix(237.f,493.f,u)+5.61f*v;
        float t=mix(1.8f,2.49f,v);
        return visor(x,t,.19f);
    };
    panel(23,8,jaw,s,Paint(IRON,.81f),IRON,.41f,5.13f);
    M nose=orient(V(29.f/191,0,s));
    V window(409,14.6f,s*(47-89*29.f/191));
    b.port(window+nose[0]*3.15f,nose,13.3f,44,4.3f,TITANIUM,GLASS,1);
    reveal(window+nose[0]*3.15f,nose,13.3f,44,9,7.2f);

    auto cheek=[&](float x,float a){
        float u=lin(-214,25,x),v=lin(25,211,x);
        float end=ramp(210,249,x);
        float y=22-3*u+13*v-12*end,z=209-38*u-82*v-31*end;
        float h=37-8*u-12*v-9*end,w=58-18*u-10*v-20*end;
        return V(x,y+h*shoulder(cosf(a)),s*(z+w*sinf(a)));
    };
    auto fairing=[&](float u,float v){
        float x=u<.5f?mix(-138.f,63.f,u*2):u<.75f?mix(63.f,160.f,4*u-2):
                mix(160.f,251.f,4*u-3);
        float axis=1.57f+.002f*(x-112);
        float t=v<.625f?mix(-1.73f,axis-.326f,v/.625f):
                v<.8125f?mix(axis-.326f,axis+.34f,(v-.625f)/.1875f):
                mix(axis+.34f,3.16f,(v-.8125f)/.1875f);
        return cheek(x,t);
    };
    panel(64,32,fairing,s,Paint(BONE,.91f),IRON,.41f,6.71f,{32,48,20,26});
    M sight=orient(V(92.f/186,0,s));
    V q(112,25,s*(207-87*92.f/186));
    b.port(q+sight[0]*4.f,sight,11.45f,81,5.7f,STEEL,SEAM,1);
    reveal(q+sight[0]*4.f,sight,11.45f,81,11,12.61f);
    for(int j=0;j<3;j++)
        b.block(q+sight*V(3,0,(j-1)*26),V(2.25,9.8,3.4),INK,sight);

    // Sheath the sliding keel guide except where the castellated lip
    // registers in the carrier and where the recovery marker must show.
    auto shoe=[&](float x,float t,float d){
        return V(x,-49+(12.46f+d)*cosf(t),s*(87+(20.42f+d)*sinf(t)));
    };
    auto shield=[&](float u,float v){
        float x=mix(-112.f,213.f,u)+7.4f*v;
        // Sample the contact line itself rather than a chord above it.
        float theta=PI+(v-.9375f)*3.8f;
        return shoe(x,theta,(-49.f-sole-12.46f)*arc(u));
    };
    panel(26,32,shield,s,Paint(IRON,.84f),IRON,.31f,4.78f);
    for(int j=0;j<2;j++){
        auto edge=[&](float u,float v){
            float x=mix(214.f,284.f,u)+6.91f*v;
            return shoe(x,j?mix(1.53f,3.27f,v):mix(-.41f,.64f,v),.28f);
        };
        panel(11,11,edge,s,Paint(INK,1.13f),STEEL,.38f,5.1f);
    }
    for(int i=0;i<3;i++){
        float x=65+i*77;
        V end(x,-46,87*s);
        b.bar(end,V(x-21,-14,(71-i*9)*s),10,11,IRON);
        auto brace=[&](float u,float v){
            float t=mix(-.65f,2.11f,v);
            return mix(end,V(x-21,-14,(71-i*9)*s),u)+V(7.6f*sinf(t),0,s*7.3f*cosf(t));
        };
        panel(4,8,brace,s,INK,IRON,.44f,3.42f);
    }
}

// Lay the carrier-side mounting surfaces under the fairings. The lower
// guide rail, drive lips, extremities and the forward sight are untouched.
inline void Build::gannetFittings(){
    auto &shell=m();
    for(Paint &col:shell.col)
        if(col.m==BONE||col.m==ORANGE||col.m==LAMP)col=Paint(INK,col.v());
}

inline void Build::gantry(){
    Mesh &shell=m();
    gannet::Skin skin{*this};
    for(V &p:shell.p){
        float z=std::abs(p.z),x=p.x;
        bool main=x>=-475&&x< -395&&p.y*p.y+z*z<sq(53.f);
        bool side=x>=-523&&x< -465&&sq(p.y-13)+sq(z-219)<sq(40.f);
        if(main||side||p.y<0||x>287)continue;
        p.y*=1-.34f*ramp(287,223,x);
    }
    skin.spine();
    for(float s:{-1.f,1.f}){
        skin.saddle(s);
        skin.trunk(s);
        skin.wing(s);
        skin.prow(s);
    }
}
