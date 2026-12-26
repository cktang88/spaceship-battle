#pragma once
// Deflection and equatorial crossings of incoming null rays.
// Units in the ODE are Schwarzschild radii. Radius on screen is the critical
// impact parameter, b_crit = (sqrt(27)/2) Rs. Beyond the virtual aperture
// we taper the deflection. That aperture is an invention of this story.
struct Bending{
    static constexpr int Width=6144,Height=1024;
    static constexpr float critical=2.59807621135f;
    Buffer<float> radial;
    array<float,Width> alpha={};
    void create(){
        vector<V2> flyby;
        int i;float x,delta;
        ifstream input("design/physics/bending.tsv");
        while(input>>i>>x>>delta)flyby.push_back({x/critical,delta});
        if(flyby.size()<320)throw runtime_error("Need bending table");
        radial.allocate(Height,Width);
        #pragma omp parallel for
        for(int j=0;j<Width;j++){
            float r=(j-2048.f)/2048.f;
            r=std::max(.00001f,1+cube(r));
            float alphaR=0.f;
            if(r>1){
                int k=std::clamp(int(40*(6+log10f(r-1))),0,318);
                auto a=flyby[k],b=flyby[k+1];
                alphaR=mix(a.y,b.y,lin(a.x,b.x,r));
            }
            alpha[j]=alphaR;
            // The phase equation is integrated once for each ray family.
            double u=0,v=1.0/(critical*r),h=3.1*PI/(Height-1);
            auto acc=[](double t){return 1.5*t*t-t;};
            for(int k=0;k<Height;k++){
                radial.xy(k,j)=float(u);
                double a=acc(u),b=acc(u+.5*h*v),c=acc(u+.5*h*(v+h*.5*a)),d=acc(u+h*(v+h*.5*b));
                u+=h*(v+h*(a+b+c)/6.);
                v+=h*(a+2*b+2*c+d)/6.;
                if(u<=0)break;
                if(u>=1){
                    // A captured ray stays inside the horizon. Interpolating
                    // from here to a zero-filled cell would make the ray
                    // re-cross every emitting radius in one sample.
                    std::fill_n(&radial.xy(k,j)+1,Height-1-k,1.f);
                    break;
                }
            }
        }
    }
    float coordinate(float b)const{return std::clamp(2048.f*(1+cbrtf(b-1)),1.f,float(Width-2));}
    float angle(float k)const{int i=int(k);return mix(alpha[i],alpha[i+1],k-i);}
    V annulus(float k,V d,V n,float impact,V axis,float phase,float pixel,float intensity,V heat,float &through)const{
        float a=dot(d,axis),b=dot(n,axis);
        float phi=atan2f(a,b);if(phi<0)phi+=PI;
        V ex=unit(cross(Z,axis),X),ey=cross(axis,ex);
        // azimuth = atan2(x,y), so increasing azimuth follows -axis × r.
        // Dot the velocity with the photon heading toward the observer
        // in a local static frame. impact is in Schwarzschild radii.
        float sense=dot(axis,cross(n,d));
        V color(0);
        for(int j=0;j<3;j++,phi+=PI){
            float inv=radial.get(phi*((Height-1)/(3.1f*PI)),k);
            if(inv<.057f||inv>.391f)continue;
            float r=1.f/inv;
            float active=ramp(2.63f,3.38f,r)*ramp(15.81f,6.63f,r);
            if(active<.0001f)continue;
            V rd=n*sinf(phi)-d*cosf(phi);
            float arc=atan2f(dot(rd,ex),dot(rd,ey));
            float w=1.73f*sqrtf(inv*inv*inv);
            float u=arc-phase*w-1.26f*logf(r);
            V2 v=V2(cosf(u),sinf(u));
            float rad=r*.85f+.068f*n2(v*5.f)+.068f*sin(arc*2+phase*.26f);
            float fil=0.f;
            if(pixel<.032f){
                float foams=fb(V2(3.5f*v.x,29.f*rad+v.y*3.5f),4);
                float band=fb(V2(8.f*v.y,76.f*rad+v.x*3.5f),3);
                fil=mix(foams+.51f*band,0.f,ramp(.003f,.032f,pixel));
            }
            float density=std::max(.05f,.91f+1.54f*fil+.77f*(noise(rad*48)-.5f)+.55f*(n2(v*3.f)-.5f));
            float towards=sense*sat(impact*inv*sqrtf(1.f-inv));
            // Circular Schwarzschild orbit in the local static frame. Combine
            // lapse, transverse redshift and the line-of-sight Doppler term.
            // Continue at the marginal speed across the short inner taper.
            float beta=.5f;
            if(r>3.f)beta=sqrtf(.5f/(r-1.f));
            float doppler=sqrtf((1.f-inv)*(1.f-beta*beta))/(1.f-beta*towards);
            float power=active*powf(3.6f*inv,3.78f)*cube(doppler)*density;
            float hot=ramp(.08f,1.76f,power);
            V blackbody=mix(V(1,.236,.046),V(1,.854,.62),hot);
            if(j==0)blackbody*=mix(V(1,.73,.55),V(1),ramp(.63f,1.51f,doppler));
            color+=through*heat*blackbody*power*intensity*(j==0?1.f:j==1?.69f:.39f);
            through*=1-.69f*active;
        }
        return color;
    }
};
struct Singularity {
    V p;
    float radius;
    V axis=unit(V(-.2,1,.08));
    float charge=1,phase=0,reach=1;
    V heat=V(1);
    // First ask the true scene for the nearest solid. The warp only affects
    // light originating behind the foreground, within the bounded field.
    bool sees(V o,V d,float t)const{
        V r=p-o;
        float l=dot(r,d),s=length2(r);
        // A thin virtual aperture is transverse to the eye-centre axis.
        // Its intersection with this ray is s/l. Closest approach l is
        // only the impact-parameter construction, never the depth test.
        if(l<=0.f||l*l<=.0064f*s||l*t<s)return false;
        return length2(r-d*l)<sq(7.89f*radius);
    }
    template<class Painter> V trace(const Lighting& lit,const Bending& table,V o,V d,float dist,const Painter& behind,float u,float v)const{
        V w=p-o;float len=length(w),l=dot(w,d);
        V away=d*l-w;
        float b=length(away)/radius;
        V q=unit(away,Y);
        float px=lit.px*l/radius;
        float k=table.coordinate(b);
        float surface=ramp(7.89f,4.4f,b)*ramp(.08f,.52f,l/len);
        V bent(0);
        if(b>1.00001f){
            float a=table.angle(k)*surface;
            V dir=d*cosf(a)-q*sinf(a);
            V base=o+d*(length2(w)/l);
            // Trace the second leg from the virtual image plane. Very large
            // deflections return a different sector of the astronomical sky.
            float forward=dot(w,dir)/len;
            if(forward<=0.f)bent=lit.sky.view(dir,lit.px)*.76f;
            else{
                bent=behind(base,dir,u,v);
                if(forward<.08f)bent=mix(lit.sky.view(dir,lit.px)*.76f,bent,ramp(0.f,.08f,forward));
            }
            bent*=ramp(1.00001f,1.025f,b);
        }
        V disk(0);
        float through=1.f;
        if(b<6.17f)disk=table.annulus(k,d,q,Bending::critical*b,axis,phase,px,charge*2.34f,heat,through);
        float delta=std::abs(b-1);
        float edge=.33f*expf(-delta*33)+1.23f*expf(-delta/(.006f+.29f*px))*(.006f/(.006f+.22f*px));
        float flow=.62f+.23f*dot(q,unit(cross(d,axis)))+.15f*sinf(21*dot(q,X)+phase*.22f);
        disk+=charge*heat*V(1,.73,.43)*edge*flow;
        disk+=charge*V(.008,.004,.002)*surface*expf(-1.34f*delta);
        return bent*(1.f-surface*(1.f-through))+surface*disk;
    }
};
struct Distortion {
    V p;
    float radius,weight,age;
    V axis;
    V tint;
    int kind=0;
    float intensity=1;
    // The apparent direction specifies a point on the far side of the
    // wave. It must never sample a second copy of the observer's own
    // ship. Use the same front surface that gated the direct ray below.
    float redirect(V o,V &d,float t,V &add,float px)const{
        V before=d;
        apply(o,d,t,add,px);
        if(length2(d-before)<=1.e-14f)return 1e7f;
        float z=kind==2?dot(axis,p-o)/dot(axis,before):dot(p-o,before)-.13f*radius;
        return std::max(1.e-5f,z);
    }
    // A finite standing caustic, an expanding induction wave or a passage.
    void apply(V o,V &d,float t,V &add,float px)const{
        V delta=p-o;float z=dot(delta,d);
        if(z<0||z>t+radius*.13f)return;
        V q=d*z-delta;
        float r=length(q)/radius;
        if(r>1.5f)return;
        V dir=unit(q);
        float rad=radius/z;
        float nw=std::max(.003f,px/rad*.65f);
        if(kind==0){
            // Standing shear. Rays cross the field without striking matter.
            float strength=ramp(1.35f,.54f,r);
            float longitudinal=dot(q,axis)/radius;
            float s=longitudinal+.041f*sinf(2.8f*r+age*3.8f);
            float m=expf(-sq(s*8.f));
            d=unit(d+axis*rad*m*(s-.081f)*strength*weight*4.2f);
            float caustic=expf(-std::abs(s-.071f)/std::max(.005f,nw));
            add+=tint*intensity*strength*(m*.056f+caustic*.51f);
        }else if(kind==1){
            float r1=r-.68f-.14f*sin(2.8f*age);
            float rip=expf(-sq(r1*6.1f));
            d=unit(d+rad*weight*(dir*.24f*rip+axis*.044f*expf(-2*r*r)*ramp(1.46,1.29,r)));
            add+=tint*intensity*(.055f*rip+.27f*expf(-std::abs(r1)/(.012f+nw)));
        }else if(kind==2){
            float den=dot(axis,d);
            if(std::abs(den)<.03f)return;
            float h=dot(axis,delta)/den;
            if(h>t||h<0)return;
            V u=o+h*d-p;float a=length(u)/radius;
            if(a>1.05f)return;
            V normal=unit(axis*sign(den));
            float fall=ramp(1.016f,.973f,a);
            V flow=unit(u);
            float focus=.29f*fall*cosf(10.f*a+age*1.79f);
            d=unit(mix(d,normal,weight*.61f*fall)+weight*flow*focus);
            float ring=expf(-std::abs(a-.969f)/std::max(.009f,nw));
            float noise=fb3(u*1.36f+axis*age,3);
            float caustic=.51f+.26f*cosf(38*a-3*age+noise*5)+.33f*noise;
            add+=tint*intensity*fall*(.21f*caustic+.095f/(a*a+.056f)+2.f*ring);
        }
    }
};
