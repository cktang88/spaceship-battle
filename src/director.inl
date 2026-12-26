#pragma once
// The aft director retains the original traverse and counterweight axis.
// One unit on the fitted carrier is 14.11 m along the chassis, 12.56 m
// normal to the deck and 13.22 m across.
inline void Build::director(int index){
    Mesh &g=out.parts.at(index);
    V hub=g.pivot;
    const M A(X,g.axle,cross(X,g.axle)),mm=A*1.72f;
    const M spindle(mm[1],mm[2],mm[0]),radial(A[1],A[2],A[0]);
    auto p=[&](float x,float y,float z){return hub+mm*V(x,y,z);};
    auto lathe=[&](float h,float r,float w,float d,Paint f,int n=160,
                   float a=0.f,float b=TAU){
        ring(p(0,h,0),r*1.72f,w*1.72f,d*1.72f,f,radial,n,a,b);
    };
    stat();
    // Shingled dust trap around a fixed bearing. The inner power coupling
    // stays below the collar. Only the azimuth scale is visible from above.
    turn(hub,spindle,160,{{-1.1f,10.62f,IRON},{.3f,10.6f,INK},{.46f,10.55f,IRON},
        {1.65f,10.32f,IRON},{1.80f,10.24f,IRON},{1.86f,10.18f,STEEL},
        {1.89f,10.08f,SEAM},{1.89f,9.07f,BLACK},{1.71f,9.04f,BLACK},
        {1.78f,8.82f,INK},{2.01f,8.68f,IRON},{2.33f,8.58f,INK},
        {2.57f,8.43f,INK},{2.76f,8.10f,SEAM},{2.96f,8.08f,SEAM},
        {3.88f,7.69f,BLACK},{4.25f,7.43f,IRON},{4.29f,6.01f,INK},
        {4.29f,.01f,BLACK}});
    lathe(2.68f,8.237f,.13f,.024f,STEEL,192);
    lathe(3.71f,7.79f,.18f,.074f,IRON);
    lathe(4.14f,7.66f,.098f,.28f,INK);
    for(int j=0;j<16;j++){
        float a=TAU*j/16;
        lathe(1.925f,10.061f,.947f,.098f,Paint(IRON,.69f+.21f*cell(j,53)),
               14,a+.0014f,a+TAU/16-.0014f);
        lathe(1.944f,9.59f,.046f,.078f,SEAM,14,a+.0014f,a+TAU/16-.0014f);
        for(int k=1;k<18;k++){
            float r=a+k*TAU/288,L=k%6?.133f:.292f,w=k%6?.012f:.025f;
            V q=p(0,1.976f,0);
            M u=spindle*rx(r);
            face(q+u*V(0,9.86f,-w),q+u*V(0,9.86f,w),
                 q+u*V(0,9.86f-L,w),q+u*V(0,9.86f-L,-w),Paint(TITANIUM,.61f));
        }
    }
    part=index;g.p.clear();g.t.clear();g.col.clear();
    turn(hub,spindle,144,{{4.34f,6.31f,INK},{4.34f,7.35f,STEEL},
        {4.39f,7.49f,IRON},{4.61f,7.58f,INK},{4.93f,7.71f,INK},
        {5.36f,7.52f,IRON},{5.63f,7.13f,INK},{5.7f,.01f,INK}});
    lathe(4.495f,7.544f,.18f,.028f,BLACK,144);
    // Two halves of one carapace, parting at station 6.3. No texture
    // defines an opening. The long- and short-baseline lips end separately.
    for(int side:{-1,1}){
        float tip=side<0?21.91f:20.47f;
        auto patch=[&](float s,float u,bool lower=false){
            float x=s+(2.61f*(u-.52f)+.56f*sq(u-.5f))*
                ramp(-6.72f,-1.9f,s)*ramp(5.9f,2.4f,s);
            float a=ramp(-8.72f,-2.51f,x);
            float rear=sqrtf(std::max(0.f,1.f-sq(sat((-x-1.68f)/7.21f))));
            float main=ramp(-2.6f,17.9f,x),nose=ramp(6.3f,tip,x);
            float outer=(9.11f-6.933f*main-.27f*nose)*rear;
            float inner=1.17f*sqrtf(ramp(6.3f,15.2f,x));
            float z=mix(inner,outer,u);
            float r=sqrtf(sat(1.f-u*u));
            float edge=sqrtf(sat(1.f-sq(sat((.21f-u)/.21f))));
            float contour=(.57f*r+.43f*(1.f-u*u))*(1-.23f*ramp(6.3f,10.3f,x)*(1-edge));
            float middle=6.13f-.26f*main+.43f*a-.57f*nose;
            // The low outboard chine and the raised centre shed grazing
            // reflections onto different celestial backgrounds.
            float top=(3.64f+.864491f*a-3.874491f*main-.14f*nose)*rear;
            float rib=ramp(.36f,.046f,u)*ramp(-6.41f,-2.51f,x)*ramp(10.f,3.f,x);
            float line=.071f*ramp(.147f,.02f,std::abs(u-.272f));
            contour=contour*(.847f+.153f*rib-line);
            float bottom=(1.344f+.4f*a-1.18f*main)*rear;
            float rise=middle+.51f*rear*ramp(.67f,1.f,u)*(1-main);
            return p(x,lower?rise-bottom*r:rise+top*contour,side*z);
        };
        // The warped parameter grid wraps the shell around each diagonal
        // metrology cut. Crowded stations sample the turned edges.
        vector<float> ax,az;
        auto step=[](vector<float> &v,int n,float a,float b){
            for(int k=0;k<n;k++)v.push_back(mix(a,b,float(k)/n));
        };
        step(ax,10,-8.868f,-7.9f);step(ax,9,-7.9f,-5.78f);
        int band=ax.size();step(ax,1,-5.78f,-5.63f);step(ax,1,-5.63f,-5.56f);
        step(ax,1,-5.56f,-5.36f);step(ax,1,-5.36f,-5.29f);step(ax,1,-5.29f,-5.18f);
        step(ax,13,-5.18f,-.442f);
        int l=ax.size();step(ax,5,-.442f,.494f);int r=ax.size();
        step(ax,15,.494f,6.3f);int root=ax.size();
        step(ax,10,6.3f,10.12f);int collar=ax.size();
        step(ax,1,10.12f,10.23f);step(ax,1,10.23f,10.3f);
        step(ax,1,10.3f,10.59f);step(ax,1,10.59f,10.65f);
        step(ax,1,10.65f,10.79f);step(ax,31,10.79f,tip);ax.push_back(tip);
        step(az,14,0,.286f);int b=az.size();step(az,16,.286f,.75f);int e=az.size();
        step(az,9,.75f,.977f);step(az,5,.977f,.999f);az.push_back(1.f);
        const int W=az.size(),H=ax.size();
        int top=g.p.size();
        for(int i=0;i<H;i++)for(float u:az){
            float d=i==band+2||i==band+3?.119f:i==collar+2||i==collar+3?.078f:0.f;
            g.push(patch(ax[i],u)-mm[1]*(d*ramp(.998f,.58f,u)));
        }
        int low=g.p.size();
        for(float x:ax)for(float u:az)g.push(patch(x,u,true));
        auto quad=[&](int a,int b,int c,int d,Paint f){
            if(side==1)g.quad(a,d,c,b,f);else g.quad(a,b,c,d,f);
        };
        for(int i=0;i<H-1;i++){
            int start=i*W;
            for(int j=0;j<W-1;j++){
                int h=top+start+j,k=low+start+j;
                if(i<l||i>=r||j<b||j>=e)
                    quad(h,h+W,h+W+1,h+1,i==band+2||i==collar+2?Paint(SEAM):
                        i==band+3||i==collar+1?Paint(STEEL,.45f):
                        i<=band+1?Paint(INK,1.47f):i>=collar+3?Paint(IRON,.56f):Paint(IRON,.86f));
                quad(k,k+1,k+1+W,k+W,INK);
                if(i==0)quad(k,h,h+1,k+1,INK);
                if(i==H-2)quad(h+W,k+W,k+1+W,h+1+W,CHAR);
            }
            int h=top+start,k=low+start;
            if(i>=root)quad(h,k,k+W,h+W,i<root+8?BLACK:SEAM);
        }
        auto pocket=[&](float x,float u,float depth){
            return patch(x,u)-mm[1]*depth;
        };
        auto wall=[&](float x,float u,float y,float v){
            V a=pocket(x,u,0),b=pocket(y,v,0);
            face(a,b,b-mm[1]*.096f,a-mm[1]*.096f,Paint(STEEL,.68f));
            face(a-mm[1]*.096f,b-mm[1]*.096f,b-mm[1]*1.055f,a-mm[1]*1.055f,SEAM);
        };
        for(int i=l;i<r;i++){
            wall(ax[i],az[b],ax[i+1],az[b]);wall(ax[i+1],az[e],ax[i],az[e]);
            for(int j=b;j<e;j++){
                face(pocket(ax[i],az[j],1.055f),pocket(ax[i+1],az[j],1.055f),
                     pocket(ax[i+1],az[j+1],1.055f),pocket(ax[i],az[j+1],1.055f),BLACK);
            }
        }
        for(int j=b;j<e;j++){
            wall(ax[l],az[j+1],ax[l],az[j]);wall(ax[r],az[j],ax[r],az[j+1]);
            if(j+2>=e)continue;
            float u=az[j]+.009f;
            V a=pocket(ax[l],u,.223f),d=pocket(ax[r],u,.223f);
            bar(a,d,.048f,.061f,INK,A[1]);
            face(a,d,d-mm[1]*.581f+mm[2]*(side*.128f),
                 a-mm[1]*.581f+mm[2]*(side*.128f),SEAM);
        }
        for(float x:{-.16f,.21f}){
            V a=pocket(x,.708f,.47f);
            turn(a,spindle,22,{{-.618f,.146f,INK},{-.25f,.146f,BLACK},
                {-.06f,.119f,STEEL},{-.02f,.116f,INK},{-.02f,.098f,GOLD},
                {-.096f,.086f,GOLD},{-.095f,.055f,GLASS},{-.082f,.004f,GLASS}});
        }
        for(int i=root;i<H-1;i++){
            auto edge=[&](int n,float u){
                V q=mix(patch(ax[n],0),patch(ax[n],0,true),u);
                return q-mm[2]*(side*.013f*ramp(6.3f,10.4f,ax[n]));
            };
            face(edge(i,.278f),edge(i,.758f),edge(i+1,.758f),edge(i+1,.278f),GLASS);
            if(i>root+8&&i<H-6){
                V bias=mm[2]*(side*.002f);
                face(edge(i,.471f)-bias,edge(i,.497f)-bias,
                     edge(i+1,.497f)-bias,edge(i+1,.471f)-bias,QUIET);
            }
        }
    }
    // Match the existing extremal support on the lower director exactly.
    // No other keel station may shift when the original casing is removed.
    float high=0;
    for(auto q:g.p)high=std::max(high,dot(q-hub,g.axle));
    for(auto &q:g.p){
        float d=dot(q-hub,g.axle);
        if(d>10.f)q+=g.axle*((d-10.f)*(19.00772f-high)/(high-10.f));
    }
    stat();
}
