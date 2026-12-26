#pragma once
// Units and derivation in design/physics/Photometry.md. One unit of scene
// luminance is 8,625 cd m^-2. Directional sources carry illuminance / pi.
struct SkyPatch {
    V dir,flux;
    float variance; // half-vector variance
};
const SkyPatch yard[5]={
    {V(-0.276979f,-0.193893f,-0.941110f), V(0.0103691f,0.0120335f,0.0129155f),sq(.171f)},
    {V(-0.195711f,-0.977845f,-0.074267f), V(0.0039250f,0.0034317f,0.0029301f),sq(.260f)},
    {V(-0.820249f,-0.375658f,-0.431361f), V(0.0073434f,0.0060973f,0.0049833f),sq(.200f)},
    {V(+0.477238f,-0.644104f,-0.597808f), V(0.0070169f,0.0058043f,0.0047279f),sq(.198f)},
    {V(-0.261078f,-0.710961f,-0.652972f), V(0.0054475f,0.0041831f,0.0031721f),sq(.185f)},
};
// Seen from the July encounter the same rings occupy the other hemisphere.
const SkyPatch july[5]={
    {V(-0.865239f,+0.132887f,+0.483428f), V(0.0058140f,0.0054997f,0.0055747f),sq(.213f)},
    {V(-0.301316f,+0.139506f,+0.943264f), V(0.0058715f,0.0044541f,0.0031163f),sq(.213f)},
    {V(+0.205713f,-0.976975f,+0.056591f), V(0.0031646f,0.0023289f,0.0015262f),sq(.213f)},
    {V(-0.468771f,+0.001809f,-0.883318f), V(0.0102909f,0.0090605f,0.0083346f),sq(.213f)},
    {V(+0.946797f,-0.214107f,+0.240278f), V(0.0124323f,0.0102027f,0.0083551f),sq(.213f)},
};
inline V openSky(V n,bool archive=false){
    V L(0);
    for(auto& q:(archive?july:yard))L+=q.flux*sat(dot(q.dir,n));
    return L;
}
struct Coating {
    V diffuse,f0;
    float r;
    Coating(int m,V tint,float rough,float metal):r(rough){
        // Visible normal incidence reflectance. Real dielectric indices
        // n=1.45, 1.62, 1.71, 1.83, 1.94 give ~.034, .056, .069, .086, .102.
        // Nominal values span the outer coatings. They say nothing by
        // themselves about the substrate, IR emittance or heat transport.
        float coverage=0;
        f0=V(.04f);
        switch(m){
        case TITANIUM:f0=V(.086f);break;
        case STEEL:f0=V(.069f);break;
        case IRON:case INK:f0=V(.056f);break;
        case GRILLE:case RADIATOR:f0=V(.102f);break;
        case BONE:case WHITE:f0=V(.034f);break;
        case FROST:f0=V(.019f);break;
        case COPPER:f0=mix(f0,V(.912f,.623f,.519f),coverage=metal);break;
        case GOLD:f0=mix(f0,V(1,.732f,.353f),coverage=metal);break;
        }
        diffuse=glm::clamp(tint,O,V(.94f))*(1.f-coverage);
        if(m==GLASS)diffuse*=.116f;
        // White-furnace envelope for the grazing microfacet lobe.
        if(m==WHITE||m==BONE||m==FROST||m==STONE){
            float cap=1.f-.643f*expf(-4.f*(r-.188f));
            diffuse*=std::min(1.f,cap/std::max(1.e-5f,maxi(diffuse)));
        }
    }
    // GGX distribution with joint Smith masking. The source is divided by
    // pi, cancelling the normalizer in both the Lambert and specular terms.
    V eval(V n,V view,V dir,V flux,float variance,float specAmount=1)const{
        float nl=dot(n,dir);
        if(nl<=0)return O;
        V h=unit(dir+view);
        float nh=sat(dot(n,h)),nv=std::max(.0002f,dot(n,view));
        float a2=std::min(1.f,sq(sq(r))+variance);
        float D=a2/sq((1.f-nh*nh)+nh*nh*a2);
        float gl=nl*sqrtf(nv*nv*(1-a2)+a2);
        float gv=nv*sqrtf(nl*nl*(1-a2)+a2);
        float G=.5f/(gl+gv);
        V F=f0+(ONE-f0)*fifth(1-sat(dot(view,h)));
        return flux*nl*(diffuse*(ONE-F)+F*(specAmount*D*G));
    }
    V fresnel(float nv)const{
        return f0+(ONE-f0)*fifth(1-sat(nv));
    }
};
// Log-interpolate Planck radiances sampled against the CIE 1931 observer.
// These are working face temperatures. A grille hides cooler surfaces.
inline V incandescence(float K){
    if(K<=850)return O;
    auto blend=[&](float a,float b,float ar,float ag,float br,float bg){
        float x=sat((K-a)/(b-a));
        return V(ar*powf(br/ar,x),ag*powf(bg/ag,x),0);
    };
    if(K<1000)return blend(850,1000,.000019f,.00000014f,.0013f,.00001f);
    if(K<1200)return blend(1000,1200,.0013f,.00001f,.056f,.003f);
    if(K<1320)return blend(1200,1320,.056f,.003f,.32f,.028f);
    if(K<1400)return blend(1320,1400,.32f,.028f,.863f,.093f);
    return blend(1400,1570,.863f,.093f,5.106f,.769f);
}
inline V hotFace(const Body& b,int m,V local,float time){
    float drive=std::max(0.f,b.temp);
    float k=drive<.42f?mix(715.f,1320.f,drive/.42f):
                    mix(1320.f,1570.f,(drive-.42f)/1.1f);
    // The exposed outboard return on one shoulder carries the overload.
    // The opposite spar still runs at its rated temperature.
    if(b.h==TENDER&&time>181.f&&time<192.f){
        float x=std::abs(local.x+.35f);
        float heat=ramp(-.01f,.20f,local.z)*ramp(1.12f,.235f,x);
        float front=ramp(.15f+.62f*x,2.66f+.49f*x,time-181.f);
        float room=std::max(k-1320.f,0.f);
        k-=room*(1.f-heat*front);
    }
    if(m==GRILLE)k-=260.f;
    return incandescence(k);
}
struct Gather {
    V energy=O;  // irradiance / pi, with no primary texture
    V rho=O;     // integrated albedo
    V guide=O;   // guide normal and camera range for edge stops
    float t=0;
    int samples=0;
    uint32_t key=0;
    bool align(uint32_t surface,V n,float range,float px)const{
        return samples && key==surface && dot(n,guide)>.995f &&
            std::abs(range-t)<std::max(5.e-6f,3.f*t*px);
    }
    bool record(V e,V r,V n,float distance,uint32_t surface){
        if(!samples){guide=n;t=distance;key=surface;}
        if(key!=surface)key=0;
        if(dot(n,guide)<.6f||std::abs(distance-t)>.04f*t)return false;
        energy+=e;rho+=r;samples++;return true;
    }
};

