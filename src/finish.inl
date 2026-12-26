#pragma once
#include "lattice.hpp"
// A differentiable scalar field in the material, including d(field)/d(position).
// No face projection, so a change of dominant axis cannot introduce a seam.
struct FilmField {
    float value;
    V slope;
    explicit FilmField(V p) {
        V i=floor(p),u=p-i,v=u*u*(V(3)-2.f*u);
        int x=int(i.x),y=int(i.y),z=int(i.z);
        float m[8];lattice8(m,x,y,z);
        float a=m[0],b=m[1],c=m[2],d=m[3],e=m[4],f=m[5],g=m[6],h=m[7];
        float ab=mix(a,b,v.x),cd=mix(c,d,v.x),ef=mix(e,f,v.x),gh=mix(g,h,v.x);
        float near=mix(ab,cd,v.y),far=mix(ef,gh,v.y);
        value=mix(near,far,v.z)-.5f;
        slope=6.f*u*(ONE-u)*V(mix(mix(b-a,d-c,v.y),mix(f-e,h-g,v.y),v.z),
                             mix(cd-ab,gh-ef,v.z),far-near);
    }
};
// Shallow waviness follows the carrier sheet. A substantially finer directional
// finish follows the deposition pass. Correlation lengths in metres, held
// constant throughout a shot. These are optical assumptions, not metrology.
inline void topcoat(V local,float pixel,float cosine,const Instance &it,const Body &obj,
                    int m,V &base,V &normal,float &rough){
    V p=1000.f*local;
    float footprint=pixel*1000.f/sqrtf(std::max(.075f,cosine));
    float span=std::clamp(26.f*maxi(bounds[obj.h]),1.44f,115.f);
    if(footprint>=span*1.2f)return;
    const bool pale=m==WHITE||m==BONE||m==TITANIUM;
    const bool working=m==COPPER||m==GOLD||m==GRILLE||m==RADIATOR||m==RUST;
    V org(9.823f*obj.h+4.37f,13.069f,-1.805f);
    // An oblique deposition direction avoids axis alignment with engineering lands.
    const M xform(V(.8f,.48f,.36f),V(-.6f,.64f,.48f),V(0.f,-.6f,.8f));
    FilmField a(xform*(p/span)+org);
    float gain=ramp(1.2f*span,.31f*span,footprint);
    float mixRatio=gain*a.value;
    V deriv=transpose(xform)*a.slope*(.00115f*gain);
    // Thin refractory surfaces change burnish faster under the same dose.
    float variation=working?.195f:pale?.101f:.163f;
    float band=mixRatio;
    if(footprint<.297f*span){
        float detail=ramp(.297f*span,.069f*span,footprint);
        FilmField b(p*(V(1.43f,6.73f,6.73f)/span)+V(31.46f,19.22f,27.73f));
        band+=b.value*(detail*.62f);
        deriv+=b.slope*V(.00024f,.00113f,.00113f)*detail;
    }
    if(footprint<.68f){
        // At metre and sub-metre scale the gloss changes earlier than colour.
        // The sub-pixel part of the spectrum already contributes to GGX roughness.
        float fade=ramp(.68f,.094f,footprint);
        FilmField c(xform*(p*V(.83f,3.71f,3.71f))+org);
        deriv+=transpose(xform)*c.slope*V(.00051f,.00228f,.00228f)*fade;
        band+=c.value*(fade*.26f);
        rough+=c.value*fade*.038f;
        if(footprint<.093f){
            float fine=ramp(.093f,.012f,footprint);
            FilmField d(p*V(22.8f,13.2f,15.2f)+org);
            deriv+=d.slope*V(.0036f,.0021f,.0024f)*fine;
            band+=d.value*(fine*.41f);
        }
    }
    // Large continuous coats show a deposition field on the scale of a
    // service carriage. Alter colour and microfacet width together. A
    // polished repair halo changes the grazing lobe without opening a joint.
    if(span>=17.f && !working && footprint<8.9f){
        float transfer=ramp(8.9f,1.55f,footprint);
        // The projected alignment is carried with the rotating mount.
        V along=V(p.x-.162f*p.z+.31f*p.y,p.y+.19f*p.z,p.z-.024f*p.x);
        FilmField mid(along*V(.023f,.097f,.095f)+org);
        float blend=mid.value*transfer*(pale?.56f:1.f);
        rough+=.074f*blend;
        deriv+=mid.slope*V(.00035f,.00163f,.00151f)*transfer;
        band+=1.63f*blend;
        float local=ramp(.24f,.41f,mid.value+.58f*mixRatio)*transfer;
        base*=ONE+V(.068f,.053f,.030f)*local;
        rough-=.064f*local;
        if(footprint<2.8f){
            float scan=ramp(2.8f,.38f,footprint);
            V fine=along*V(.081f,.463f,.392f)+org;
            FilmField lay(fine+V(1.78f,1.23f,-.614f)*mid.value);
            float mottled=scan*lay.value*(pale?.56f:1.f);
            band+=.94f*mottled;
            rough+=.083f*mottled;
            deriv+=lay.slope*V(.00021f,.00111f,.00113f)*scan;
        }
    }
    if(obj.h==NEEDLE&&footprint<.29f&&!working){
        // A sealed skin with a shallow, satin lapping pass. Material
        // transport follows the long axis. On-board patch repairs bond
        // flush to it. Their heat-affected band has a broader lobe and
        // fractionally less neutral reflectance. No panel grid or seams.
        float k=ramp(.29f,.041f,footprint);
        V s=V(p.x+.16f*p.z,p.y-.53f*p.z,p.z+.013f*p.x);
        FilmField lap(s*V(.44f,1.81f,2.16f)+org);
        FilmField back(xform*(p*V(1.74f,3.42f,3.96f)+V(.084f,.132f,.113f)*lap.value)+org);
        FilmField fine(s*V(6.31f,15.17f,17.61f)+org);
        float grain=ramp(.083f,.017f,footprint);
        float ribbon=lap.value+.36f*back.value;
        float heal=ramp(.251f,.345f,ribbon);
        float edge=ramp(.085f,.018f,std::abs(ribbon-.327f));
        float mottled=.83f*lap.value+.97f*back.value+grain*1.36f*fine.value;
        band+=k*mottled;
        base*=ONE+k*(heal*V(.076f,.044f,.013f)-edge*V(.044f,.038f,.025f));
        rough+=k*(.126f*mottled+.053f*heal-.031f*edge);
        deriv+=k*(back.slope*V(.0016f,.0033f,.0037f)+grain*fine.slope*.0062f);
    }
    // Broad launch covers use a diffuse anti-spall ceramic. Preserve
    // the narrower, polished reference lands at the exit and at the joint.
    if(obj.h==SOUND&&m==IRON&&p.y>147.f&&p.y<266.f&&
       std::abs(p.z)>1102.f&&p.x>-2445.f&&p.x<922.f){
        float face=ramp(1102.f,1180.f,std::abs(p.z))*ramp(147.f,162.f,p.y);
        rough=mix(rough,.565f,face);
    }
    base*=1.f+variation*band;
    base*=ONE+V(.015f,-.003f,-.026f)*mixRatio;
    rough=std::clamp(rough+(working?.111f:.068f)*band,.22f,.89f);
    V grad=(it.pose.r*deriv)*(working?1.7f:1.f);
    normal=unit(normal+normal*dot(normal,grad)-grad);
}
