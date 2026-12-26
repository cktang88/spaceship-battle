#pragma once
#include "rupture.hpp"
inline void Stage::rockfall(V o,V velocity,int count,float radius,int key,float scale){
    Seed g(key);
    for(int i=0;i<count;i++){
        V n=g.vec();float h=g.u();
        V loc=o+radius*n*V(1,.175f,1)+velocity*(.83f+.3f*g.u())*a;
        float sz=(.08f+2.1f*h*h*h*h)*scale;
        if(i%4==0||h>.67f){
            V axis=g.dir();
            ship(i%6?SHARD:HAIL,loc,rot(axis,t*(.07f+g.u()*.17f)/(.15f+sz)),0,sz);
        }else spray.point(loc,BRASS*(1.3f*g.u()),.0032f*scale);
    }
}
inline void Stage::chips(V p,V push,V v,float age,float amount,int seed,int count,float pull,float fragmentScale){
    if(age<0||age>18)return;
    Seed g(seed);
    V center=p+age*v;
    M m=orient(push);
    for(int j=0;j<count;j++){
        float az=g.u()*TAU,cone=g.range(.21,1.39);
        float width=g.u(),speed=g.range(.14f,1.1f);
        V axis=m*V(cosf(cone),sinf(cone)*cosf(az),sinf(cone)*sinf(az));
        V impulse=axis*speed*amount*(.47f+2.65f*width*width);
        float s=std::max(0.f,age-g.u()*.23f);
        float drag=.78f+.22f*g.u();
        V pt=center+impulse*(s*drag)+g.vec()*.029f*amount;
        float fall=1;
        if(pull>0){
            float to=s*pull*g.range(.817f,1.318f);
            V toHole=mouth-pt;
            V f=unit(cross(Y,toHole));
            pt+=toHole*sat(sq(to))+f*sinf(PI*sat(to))*.81f*amount;
            fall=1-ramp(.79f,1.f,to);
            impulse+=2*pull*to*toHole;
        }
        float px=amount*(.0009f+.0074f*sq(g.u()));
        float out=ramp(4.8f,.34f,s);
        float energy=out*(.16f+cube(g.u())*13.f)*fall;
        V hue=mix(V(.89,.091,.019),V(1,.776,.441),sq(g.u())*out);
        V vel=v+impulse*drag;
        float dev=g.range(.006f,.096f);
        V ax=g.dir();
        if(j%6==0){
            if(s>.032f&&fall>.01f){
                auto &b=ship(j%12==0?SHARD:SLIVER,pt,rot(ax,s*g.range(-3,3)),0,
                    amount*(.084f+.47f*cube(width))*fall*fragmentScale);
                b.temp=out;b.light=out;
            }else g.u();
        }
        if(s>0)spray.line(pt,pt-vel*std::min(dev,s),hue*energy,px,.087,.91f);
    }
}
inline void Stage::burstRing(V p,V normal,float size,float age,V color,int seed,float level){
    if(age<0.f||age>8.f)return;
    Seed g(seed);
    M m=orient(unit(normal));
    float alpha=level*expf(-2.1f*age);
    if(alpha<.0002f)return;
    for(int i=0;i<68;i++){
        float start=g.u()*TAU,off=.26f*g.u();
        float d=size*(age*2.78f+.038f)*(.82f+off);
        float s=g.range(.016f,.44f);
        spray.shell(p+m[0]*size*g.s()*.011f,normal,d,color*(alpha*g.range(.13,1.54)),size*(.0047f+off*.019f),3,start,start+s);
    }
}
// Locate a torn utility on its own moving fragment. Positions and normals
// are expressed in the fitted, intact frame. The hot source follows that
// piece. Freed particles coast in their own ejection directions.
inline void Stage::vent(Body host,V site,V normal,float age,float scale,int seed,bool large){
    if(age<-.12f||age>10.f)return;
    int piece=breach::fragment(bounds[host.h],site);
    for(auto it=cast.rbegin();it!=cast.rend();++it)
        if(it->h==host.h&&it->split==piece){host=*it;break;}
    V axis=unit(host.pose.r*normal);
    V p=host.at(site)+axis*(scale*.003f);
    // On Weir, an opening return sheds chips of the joint. Keep
    // the cone of luminous droplets independent of the size of the
    // solids. At equal density this bounds their mass to one part
    // in a thousand of the larger battle wreckage at equal scale.
    blast(p,axis,O,age,scale,seed,large,true,host.h==TENDER?.1f:1.f);
}
inline void Stage::blast(V p,V normal,V vel,float age,float scale,int seed,bool large,bool attached,float fragmentScale){
    if(age<-.17f||age>12.f)return;
    // Unlike the deliberate field cut, a collision cannot preheat
    // its own contact point before the two ridges meet.
    float pop=id==50?env(age,0.f,.014f,.058f,.179f):env(age,-.12f,.148f,.04f,.35f);
    float burst=age<0?0:expf(-1.79f*age);
    V c=p+vel*age;
    if(age<4.7){
        float rad=scale*(.16f+1.23f*sqrtf(std::max(.0f,age)));
        float e=pop*19+burst*9.4f;
        V flame=mix(FLAME,V(1,.827,.612),pop);
        float gain=attached?(large?.76f:.52f):1.f;
        lamp(c+normal*scale*(attached?.17f:.34f),flame*e*gain,scale*(attached?1.27f:1.843f),large||attached);
        if(attached){
            // The broad flash is the emitting volume below. Only the short
            // point of contact can produce the unresolved optical return.
            spray.point(c,flame*(gain*(105.f*pop+1.17f*burst)),scale*.033f);
            spray.point(c,flame*(gain*(5.8f*pop+.31f*burst)),scale*.096f);
        }else flash(c,flame,scale*(.47f+.56f*pop),pop*3.79f+burst*.071f);
        if(age>0){
            // Ejection into vacuum. A short-lived radiating column leaves the
            // opening, followed by colder fragments with persistent speeds.
            // The ejecta seen at late times are the slower material.
            V axis=unit(normal);
            M base=orient(axis)*rx(6.28f*cell(seed,17));
            float r=scale*(.041f+1.73f*age);
            float jet=std::min(r,1.98f*rad);
            float open=scale*(.036f+1.16f*age);
            V origin=c+axis*(.44f*open);
            V width(1,.38f+.17f*cell(seed,2),.31f+.17f*cell(seed,3));
            V tint=mix(FLAME,BRASS,.46f*cell(seed,13));
            gas.push_back({origin,jet,age,tint,large?10.4f:6.1f,seed,base,width,large?5:3,c,attached?axis:O});
            if(large){
                Seed g(seed+14);
                for(int j=0;j<7;j++){
                    float phi=(j+g.u())*TAU/7;
                    float theta=g.range(.33f,1.29f);
                    V dir=base*V(cosf(theta),sinf(theta)*cosf(phi),sinf(theta)*sinf(phi));
                    float speed=g.range(.78f,1.72f);
                    float spread=g.range(.22f,.62f);
                    V point=c+dir*(open*speed);
                    M frame=orient(dir,base[2]);
                    V dim=V(1,g.range(.24f,.62f),g.range(.37f,.77f));
                    gas.push_back({point,jet*spread,age*1.12f,mix(tint,BRASS,g.u()),
                        g.range(2.23f,6.78f),seed+32*j+3,frame,dim,3,c,attached?axis:O});
                }
            }
        }
        if(large&&!attached)burstRing(c,normal,scale,age,BRASS,seed,.214f);
    }
    if(age>0)chips(p,normal,vel,age,scale,seed,large?317:61,0,fragmentScale);
}
inline void Stage::seam(V a,V b,V up,V color,float w,float age,float on,int seed,int type){
    if(on<=.0001f||length2(a-b)<1e-8f)return;
    V d=b-a;M frame=orient(d,up); Seed rng(seed);
    V n=frame[2],v=frame[1];
    if(type==0){
        // Thin impulse, bright at the moving focus. Only a short fraction is live.
        float tip=lin(.0,.83,fract(age));
        float tail=lin(.18f,1,fract(age));
        V s=mix(a,b,tail),f=mix(a,b,tip);
        spray.line(f,s,color*(on*15.f),w,.085f);
        spray.line(f,s,color*(on*1.2f),w*2.76f,.085f);
        spray.point(f,color*((1-tip)*on*3.47f),w*2.25f);
        return;
    }
    int strands=type==1?6:13;
    for(int i=0;i<strands;i++){
        float seed1=rng.range(.1,630.f);
        float spread=type==1?.079f:.029f;
        float wave=rng.range(1.3f,3.5f),drift=rng.s();
        float e=i==0?2.4f:rng.range(.054f,.55f);
        int num=type==1?48:41;
        V last=a;
        for(int j=1;j<=num;j++){
            float f=float(j)/num;
            float envelope=sinf(f*PI)*spread*length(d);
            float phase=f*wave*TAU+age*1.673f+seed1;
            V delta=v*(sinf(phase)*.33f+.35f*drift)+n*(.24f*cosf(phase)+.83f*(noise(seed1+f*9+age*1.37f)-.5f));
            if(type==2)delta+=v*(.63f*rng.s())+n*(.34f*rng.s());
            V pt=a+d*f+delta*envelope*(i?.8f:.13f);
            float width=w*(i?.5f:1.f);
            float power=on*e*(.65f+.72f*noise(32*f+age*4));
            spray.line(last,pt,color*power,width,.96f,.81f);
            if(!i)spray.line(last,pt,color*(power*.164f),width*3.16f);
            last=pt;
        }
    }
}
inline void Stage::snap(Body b,float age,int seed,V tide,float factor){
    if(age<0){cast.push_back(b);return;}
    Seed r(seed);
    float l=bounds[b.h].x*b.size;
    float c[]={-.421f,-.22f,-.028f,.168f,.395f};
    float t=std::max(.0f,age);
    for(int i=0;i<5;i++){
        Body o=b;o.split=i+1;
        V local=X*(l*c[i]);
        float h=i-2.f;
        V twist=r.dir();float m=r.range(.11,.43);
        float e=age*factor;
        V pull=tide*(.26f*h*sq(e)*(.53f+.4f*r.u()))+V(0,h*.002f*ramp(0,.14f,t),0);
        // Preserve the flight negative's sample order on compilers
        // which evaluate constructor arguments from left to right.
        float kickZ=r.s(),kickY=r.s();
        V vel=l*(b.pose.r*V(.027f*h,kickY*.048f,kickZ*.059f));
        V drift=b.pose.r*local+vel*e+pull;
        if(b.h==PICKET){
            auto part=rupture::shoal(i+1,l,t);
            V arm=b.pose.r*X*part.pivot;
            o.pose.r=b.pose.r*rz(part.angle);
            o.pose.p+=arm-o.pose.r*X*part.pivot+b.pose.r*X*part.distance;
        }else if(b.h==TENDER){
            // A failed shoulder does not throw megatonne sections hundreds
            // of metres. Integrate smoothstep to the release velocity in
            // 0.32 s, then coast. Subtract the uniform-keel mass average.
            float u=sat(t/.32f),coast=.32f*(cube(u)-.5f*sq(sq(u)))+std::max(0.f,t-.32f);
            // Keep each centre's original translation and tangential
            // velocity. Only the material around that centre keeps turning.
            // The five centroids follow from the nominal cut stations.
            constexpr float centres[]={-.413f,-.220f,-.028f,.1705f,.3915f};
            V pivot=X*(centres[i]*l);
            V delta=X*(.000530f*(h-.099f)*coast);
            M initial=transpose(weir::turn(t))*b.pose.r;
            o.pose.p+=initial*delta+cross(weir::omega(),initial*pivot)*t+
                      (initial-b.pose.r)*pivot;
        }else{
            o.pose.r=rot(twist,m*e)*b.pose.r;
            o.pose.p+=drift-o.pose.r*local;
        }
        o.temp=b.h==TENDER?b.temp*expf(-.16f*t):
               mix(b.temp,1.09f,ramp(0,.31f,t))*expf(-.16f*t);
        o.light=expf(-t*(i==0?.27f:.75f));
        o.thr*=i==0?1:0;
        if(b.h==WRIT||b.h==PICKET)o.thr*=expf(-7.6f*t);
        cast.push_back(o);
    }
}
inline void Stage::bubbles(V p,V extent,M axes,V impact,float age,float power,float base){
    V local=unit((transpose(axes)*impact)/extent);
    shields.push_back({p,extent,axes,local,age,power,base});
    V spot=p+axes*(local*extent);
    float flare=env(age,-.105f,.13f,.04f,.48f);
    if(flare>.0001f){
        flash(spot,V(.691f,.797f,1),extent.y*.28f,power*3.1f*flare);
        lamp(spot,ICE*flare*3.f,extent.y*.77f);
    }
    if(age<0||age>5.9f)return;
    // Return flow along a curved tangent as the hole is closed.
    Seed r(17329);
    M basis=orient(local);
    // Four weighted areas on the moving return seam illuminate the hull.
    // Each follows the same ellipsoidal opening as Skin::composite.
    float ph=.09f+.34f*ramp(-.02f,.94f,age);
    ph*=ramp(4.9f,1.22f,age);
    for(int j=0;j<4;j++){
        float phi=(j+.125f)*.25f*TAU;
        V tangent=basis[1]*cosf(phi)+basis[2]*sinf(phi);
        V q=p+axes*(extent*(local*cosf(ph)+tangent*sinf(ph)));
        lamp(q,mix(MILK,ICE,ramp(.23f,2.48f,age))*power*.44f*
             env(age,.01f,.34f,3.52f,1.99f),extent.y*(.075f+.27f*ph));
    }
    for(int j=0;j<256;j++){
        float phi=r.u()*TAU;
        V dv=basis[1]*cosf(phi)+basis[2]*sinf(phi);
        float offset=r.u()*.55f;
        float s=std::max(0.f,age-offset);
        float omega=r.range(.31f,.91f);
        float arc=omega*(.12f+2.2f*s*expf(-.71f*s))*ramp(5.37f,2.13f,s);
        auto pos=[&](float f){return p+axes*(extent*(local*cosf(f)+dv*sinf(f)));};
        float energy=env(age,offset,.08f,2.94f,1.7f);
        V c=mix(ICE,MILK,r.u())*(energy*power*r.range(.27f,2.36f));
        spray.line(pos(arc),pos(arc-.072f*r.s()),c,extent.y*.0024f,.01f);
    }
}
inline void Stage::aperture(V p,float size,float at,float light){
    if(size<.0001f)return;
    Singularity hole{p,size,unit(V(-.336f+.048f*sinf(.36f*t),1,.16f)),light,at*2.56f};
    wells.push_back(hole);
    lamp(p,BRASS*light*1.73f,2.1f*size,false);
    // Infall in thin, clumpy streams. The disk itself is ray-traced in gravity.inl.
    Seed r(2648);
    M b=orient(hole.axis);
    for(int j=0;j<1176;j++){
        float drift=r.range(.05,.34);
        float q=fract(r.u()+drift*at);
        // Same handedness as the annulus. The streak extends forward in phase.
        float a=r.u()*TAU+1.13f*j-q*(2.61f+q*4.64f);
        float radius=size*(1.15f+sq(1-q)*3.23f);
        V n=b[1]*cosf(a)+b[2]*sinf(a);
        V next=b[1]*sinf(a)-b[2]*cosf(a);
        V c=p+n*radius+b[0]*r.s()*(.026f+.102f*q)*size;
        float e=ramp(0,.25f,q)*ramp(1,.84f,q)*sq(r.u())*light;
        spray.line(c,c+(next-n*.1f)*size*(.01f+r.u()*.122f),mix(FLAME,BRASS,q)*e*.77f,size*r.range(.001,.0042),.07);
    }
}
inline void Stage::drift(int n,float radius,float power,int seed){
    Seed g(seed);
    // Fixed volume in inertial space. Leave a hole around an observation platform.
    V o=cam.p+cam.f*(radius*.47f);
    for(int j=0;j<n;j++){
        V k=g.vec();
        V p=radius*(k+V(.032,.009,0)*a);
        float r=.000031f+.00039f*cube(g.u());
        V q=o+p;
        float depth=dot(q-cam.p,cam.f);
        float v=power*sq(g.u())*(.091f+.84f*sq(noise(t*1.08f+91*j)))*ramp(.05f,.34f,depth/radius);
        spray.point(q,mix(ICE,BRASS,g.u())*v,r*radius);
    }
}
