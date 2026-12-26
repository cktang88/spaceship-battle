#pragma once
// Visible diagnostic return, on the insulating surface behind the lip. The
// field crosses the whole usable ellipse. No hot gas fills the open space.
// SI pressure normalized by the 5 MPa design ceiling (see drive/dynamics.py).
struct DryBank {
    float load[5]{},start[5]{},axial=0,effective=0;
    static constexpr float cues[]={279.24f,280.05f,280.852f,281.662f,282.78f};
    static int station(V p){
        float z=std::abs(p.z);
        if(z>.62f)return (p.z<0)+2*(p.y<-.0748752f);
        return z<.31f?4:-1;
    }
    void frame(float t){
        if(t<279.f)return;
        float u=std::min(307.f,t);
        float a=DEG*(1.4f*sinf(.022f*u)-56.7f*ramp(257.f,299.f,u));
        float b=DEG*(.83f+1.61f*sinf(.014f*u)+39.61f*ramp(267.f,302.f,u));
        V d(cosf(a)*cosf(b),sinf(a),-cosf(a)*sinf(b));
        V acc=mix(V(-8.73801993f,-7.0273473f,-6.46669815f),
                  V(20.47671796f,-42.87488813f,-15.05064762f),(u-279.f)/28.f);
        float g[5];
        effective=0;
        for(int i=0;i<5;++i){
            g[i]=ramp(cues[i],cues[i]+.42f,u);
            effective+=.90f*PI*g[i]*(i==4?233.588383f*245.96569f:167.891656f*176.787845f);
            start[i]=env(t,cues[i],.174f,cues[i]+.227f,.489f);
        }
        // After the latch a collapsing field can still emit. This short
        // afterglow does not extend the commanded acceleration past 307.
        axial=effective>1?48000.f*std::max(0.f,dot(acc,d))/(5.f*effective):0;
        for(int i=0;i<5;++i)
            load[i]=axial*g[i]*ramp(310.33f,307.f,t);
    }
    V leak(V q,float pixel)const{
        int i=station(q);
        if(i<0 || load[i]+start[i]<=0)return O;
        bool center=i==4;
        float y=(q.y-(center?-.0748752f:i<2?.10031607f:-.25006652f))/
                    (center?.23358838f:.16789165f);
        float z=(q.z-(center?0.f:i%2?-.81476134f:.81476134f))/
                    (center?.24596569f:.17678785f);
        float r=sqrtf(y*y+z*z);
        float footprint=pixel/(center?.239697f:.172282f);
        float w=std::max(.002f,.61f*footprint);
        auto line=[&](float a,float h){
            return (std::min(h,a+w)-std::max(-h,a-w))/(2.f*w);
        };
        // The interruptions follow the two banks of measuring taps. The
        // integration width follows the solid angle of the camera sample.
        float side=std::abs(z);
        float near=ramp(.21f-w,.247f+w,side)*ramp(.723f+w,.665f-w,side);
        float taps=.22f+.78f*near;
        float outer=std::max(0.f,line(r-.869f,.0067f))*(.049f+.65f*near);
        float ring=std::max(0.f,line(r-.748f,.0121f))*taps;
        float split=ramp(.48f+w,.438f-w,side);
        float inner=std::max(0.f,line(std::abs(y)-.187f,.016f))*split;
        float diffuse=.034f*sat(1.f-r*1.03f);
        float flare=(.34f*outer+ring+.62f*inner+diffuse)*(.257f*sqrtf(load[i])+1.073f*start[i]);
        return V(.68f,.928f,1.138f)*flare;
    }
};
