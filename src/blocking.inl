#pragma once
// All distances here are in km and times are editorial seconds. Translation
// and attitude are explicitly independent, including during the long burn.
inline V Stage::train(float time,int j)const{
    const V rows[]={V(0,.94,-1.41),V(-3.34,-1.55,3.57),V(-5.34,3.68,-5.22)};
    V spacing=rows[j];
    float run=std::max(.0f,time-322.f);
    return X*(-42.f+.208f*time+.193f*sq(run))+spacing+X*(j*.71f*ramp(318,328,time));
}
inline V Stage::cutmark(float time)const{
    return V(-4.8f+.297f*(time-89.f),5.22f-.046f*(time-89.f),1.4f-.127f*(time-89.f));
}
inline Pose Stage::carrier(float time)const{
    V normal=unit(V(.423f,-.834f,-.362f));
    V last=mouth-normal*5.4f;
    V c=V(-34.f+.19f*time,4.13f,6.42f-.002f*time);
    float x=lin(279,307,time);
    V start=V(19.01,4.13,5.862);
    if(time>279)c=path(start,start+V(1.77333333f,0,-.01866667f),last-normal*7.84f,last,x);
    if(time>307)c=last+normal*((time-307.f)*.84f);
    float bank=-3.5f+2.3f*sinf(time*.029f)+5.f*ramp(188,210,time)-15.3f*ramp(250,274,time)
        +29.f*ramp(273,305,time);
    float pitch=1.4f*sinf(.022f*time)-56.7f*ramp(257.f,299.f,time);
    float yaw=.83f+1.61f*sinf(.014f*time)+39.61f*ramp(267.f,302.f,time);
    return {c,flight(pitch,yaw,bank)};
}
inline Pose Stage::court(float time,int j)const{
    V base(32.4f-.052f*(time-66),6.31f,-22.f+.041f*(time-66));
    const V rows[]={V(0),V(2.4,-9.1,-8.5),V(-2,4.1,15.4),V(2.1,-10.5,19.7)};
    V p=base+rows[j];
    float q=ramp(151,199,time);
    p+=q*V(5.9,-4.3,2.97);
    p+=V(.036f,.018f,-.033f)*std::max(.0f,time-213);
    float g=std::min(1.f,ramp(174,199,time));
    V direction=unit(mix(unit(V(-1,-.164,.26)),unit(mouth-p),.962f*g));
    M r=orient(direction)*rx(.053f+.11f*j-.28f*ramp(60,89,time)+.11f*sinf(1.13f*j+.061f*time));
    return {p,r};
}
inline Pose Stage::donor(float time)const{
    float dt=std::max(0.f,time-weir::release);
    time=std::min(time,weir::release);
    Pose p{train(time)+V(1.76+.43*sinf(.05*time),1.34+.37*cosf(.072f*time),2.47+.38*sinf(.085f*time)),
        flight(-3+3.8f*sinf(.037f*time),-6+2.21f*sin(.043f*time),-14.f+8.f*cosf(.027f*time))};
    if(dt>0){
        p.p+=dt*V(.208f+.43f*.05f*cosf(.05f*time),
                 -.37f*.072f*sinf(.072f*time),.38f*.085f*cosf(.085f*time));
        p.r=weir::turn(dt)*p.r;
    }
    return p;
}
inline V Stage::throat(float time)const{
    Pose c=court(time);
    return mix(c.at(V(1.63,0,0)),mouth,ramp(201.55,212.74,time));
}
inline V Stage::drop(float time)const{
    V line=mouth+V(-11.52f+(.273f*(time-212.f)),5.27f,-1.2f);
    return line+V(.00561f,-.00373f,.00031f)*sq(std::max(.0f,time-213.25f));
}
inline void Stage::arks(float strength){
    for(int j=0;j<3;j++){
        V p=train(t,j);
        M r=rx(.021f*t*(j==1?-1:1)+j*.831f);
        ship(ARK,p,r,.383f+.046f*j+.25f*ramp(318,324,t),1,j);
        if(strength>.001){
            // Only the lead ark takes the initiating hit. Its neighbours
            // are on standby, with independent later impacts in duel().
            float q=j==0?t-109.3f:7.f;
            float weight=(j==0?1:.69f)*strength;
            if(j!=0&&t<109)weight*=ramp(103.f+j,104.5f+j,t);
            if(weight>.004)
               bubbles(p,V(1.98,.715,.715),I,V(.309,.172,.672),q,weight,.65f);
        }
    }
}
inline void Stage::station(float level){
    auto &g=ship(GATE,anchor,I,0);
    g.act=.052f+level*5.33f;
    g.light=.673f+.362f*level;
    // The six planes of each of 24 cassettes park ahead of the rotating
    // rim. Flying around the baffles before the exchange would leave a
    // vessel on the other side of the station, still in the Rán system.
    constexpr float pitch=1.944f;
    for(int k=0;k<24;k++){
        M base=rx(k*TAU/24.f);
        float start=318.26f+.024f*(k%6);
        for(int i=0;i<6;i++){
            float moved=ramp(start+i*.088f,322.81f+i*.056f,t);
            float r=mix((i+.5f)*pitch,12.73f,moved);
            V center=anchor+base*V(-2.70f+(i-2.5f)*.167f,r,0);
            auto &x=ship(SLAT0+i,center,base,0,1,k*6+i);
            x.light=.29f+.469f*moved;
        }
    }
    if(level<=.0f)return;
    float phase=t-317;
    float radius=11.653f;
    for(int j=0;j<8;j++){
        float a=j*PI/4.f;
        V origin=anchor+rx(a)*V(-2.03f,10.72f,0);
        float power=level*ramp(.05f+.29f*j,.33f+.29f*j,phase);
        flash(origin,MILK,.51f,power);
        lamp(origin,ICE*power*1.9f,3,false);
        if(power>.04f)spray.shell(anchor-X*2.03f,X,11.53f,ICE*power*1.22f,.061f,33,a-.385f,a+.38f);
    }
    if(level>.05f){
        shifts.push_back({anchor,radius,level,phase,X,V(.415f,.743f,1),2,level*.83f});
        spray.shell(anchor,X,radius,ICE*level*1.7f,.028f,282);
        for(int j=0;j<5;j++){
            float age=fract(t*.236f+j*.216f);
            float power=level*ramp(1,.21,age)*ramp(0,.14,age);
            spray.shell(anchor-X*age*1.62f,X,radius*(1-age),ICE*power*.84f,.021f,235,-.9f*age,5.42f-age);
        }
        lamp(anchor,ICE*level,14,false);
    }
}
inline Pose Stage::lifter(float time,int i)const{
    float side=(i%2==1)?1.f:-1.f;
    int n=i/2;
    V slot=podSlot(i);
    float cue=podCue(i);
    // Smoothly remove the carrier connection. Progress is the time
    // integral of the cubic zero-slope speed ramp. Both translation
    // and the turn start with the inertial motion at the actual shoe.
    float since=std::max(0.f,time-cue);
    float u=std::min(1.f,since/1.2f);
    float a=since<=1.2f?since*sq(u)*(1.f-.5f*u):since-.6f;
    Pose c=carrier(time-a);
    V off(0,-.128,side*.051f);
    off.x=.026f*(n-3.5f);
    float d=9.f*(1-expf(-a/9.f));
    // The outboard port row defers its climb until the carrier's roll
    // has taken the broad underside out of its return path.
    float recovery=.137f+.028f*n-(side<0?.043f*std::max(0,n-3):0.f)-(i==15?.07f:0.f);
    V e=c.at(slot)+V(.19f,0,-.002f)*a+off*d+V(-.006f+.0018f*n,.0029f,.0036f*side)*(a-d)
        +V(-.21f-.014f*n,recovery,.183f*side)*(a-d);
    return {e,c.r*flight(31*ramp(.4,5.3,a),side*-66*ramp(1.35,9.67,a),side*22*sinf(a*.19f))};
}
inline void Stage::evacuation(int selected){
    for(int i=0;i<16;i++){
        if(selected>=0&&selected!=i)continue;
        Pose p=lifter(t,i);
        float cue=podCue(i);
        float age=t-cue;
        float on=ramp(-1.8,-.16,age);
        Body &b=ship(POD,p.p,p.r,.036f+.62f*env(age,.24,1,6.13,7.2),1,i);
        b.light=.035f+.965f*on;
        float pulse=fract(.31f*t+i*.083f);
        float q=env(pulse,.10,.025,.19,.1)+env(pulse,.32,.025,.43,.13);
        float power=on*(.293f+.731f*q);
        b.clock+=i*.26774f;
        for(float s:{-1.f,1.f}){
            V loc=p.at(V(.00824f,-.00355f,s*.03192f));
            if(on>0){
                flash(loc,BRASS,id==38?.029f:.017f,power*.269f);
                if(id==37||id==47)lamp(loc,BRASS*power*.34f,.055f,false);
            }
        }
    }
}
inline void Stage::captain(float power){
    Pose p=carrier(t);
    float thr=.24f+.092f*ramp(109.f,135.f,t)-.213f*ramp(219,252,t)+1.69f*ramp(279,285.49,t);
    Body &b=ship(SOUND,p.p,p.r,thr*power);
    // The exposed carrier loop rejects the standing load at 1,320 K.
    // Only the excess above that operating point belongs to the launch.
    b.temp=.42f+.08f*env(t,132,46,219,32);
    b.act=ramp(116.4f,121.f,t);
    if(t>254)b.clock-=2.37f*ramp(255,263,t);
    if(t>250&&t<301)evacuation();
    if(t<148.f){
        for(int s:{-1,1})for(int j=0;j<12;j++){
            int slot=(11-j)*2+(s>0?1:0);
            float on=env(t,doorOpen(1,slot)-.29f,.29f,136.84f,1.23f);
            V q=p.at(launchOf(1,slot).p-Z*(.067f*s));
            for(float a:{1.f,-1.f}){
                V pt=q+p.r[1]*(a*(.018f+.048f*on));
                ship(LIP,pt,p.r*(s==1?I:rx(PI)),0).light=.12f;
                if(on>.015f){
                    // Recessed strips ride on each moving lip. Bank drivers
                    // step outward from the release lane, clear of the throat.
                    V rail=pt+p.r[2]*(s*.0082f)-p.r[1]*(a*.0144f);
                    float age=t-doorOpen(1,slot);
                    float live=ramp(.0f,.38f,age);
                    float cycle=(t-launchOf(1,slot).utc)/(.002985f*24*16);
                    for(int cell=0;cell<10;cell++){
                        float k=cell-4.5f;
                        float test=ramp(-.12f,.035f,age-.061f*std::abs(k));
                        float wave=.5f+.5f*cosf(TAU*(cycle-.117f*std::abs(k)));
                        float gain=(.66f+.32f*live*wave)*(.81f+.3f*rnd(slot*91+cell+(a<0?37:0)));
                        V loc=rail+p.r[0]*(.0165f*k);
                        V half=p.r[0]*(cell%5==2?.0042f:.00633f);
                        spray.line(loc-half,loc+half,ICE*(on*test*gain),.00126f);
                    }
                }
            }
            if((id==15||id==16)&&s>0){
                float g=.43f+.19f*sinf(t*6.34f+j);
                lamp(q+p.r[2]*.073f,ICE*on*g,.14f,false);
            }
        }
    }
}
inline void Stage::blockade(int count){
    for(int j=0;j<count;j++){
        Pose p=court(t,j);
        float phase=ramp(56.1f+j*.86f,60.18f+j*.94f,t);
        p.p+=V(4.48f,.11f,-.79f)*(1-phase);
        if(phase>.065f){
            Body &b=ship(JUDGE,p.p,p.r,.628f,1,j);
            b.light=.09f+phase*.91f;
            b.act=.4f+2.26f*env(t,189.76,9.016,203,13.17);
            // Illuminate the inside of the iris from the opposing contacts.
            // Follows its parent even in the dark during the approach.
            if(length2(cam.p-p.p)<18.f*18.f){
                for(float sign:{-1.f,1.f}){
                    V q=p.at(V(1.52f,sign*.396f,0));
                    lamp(q,V(.923f,.155f,.036f)*b.light*(.17f+.11f*b.act),.232f);
                }
            }
        }
        if(phase>.001f&&phase<.9999f){
            float g=std::sin(phase*PI);
            shifts.push_back({p.p,4.9f,g,t,p.r[2],FLAME,1,g});
            burstRing(p.p,p.r[0],2.34f,(1-phase)*1.3f,BRASS,4357+j,g);
        }
    }
}
inline void Stage::intakeField(float gain){
    if(t<198.02||t>320.27)return;
    V p=throat(t);
    float open=ramp(198.02f,201.74f,t);
    float growth=ramp(202.39f,214.7f,t);
    float shut=ramp(320.27f,317.41f,t);
    float r=(.28f*open+.384f*ramp(201.2f,205.2f,t)+1.089f*growth)*shut;
    float level=(.711f+.19f*growth+.39f*env(t,306,6,315.44,3.2f))*gain;
    aperture(p,r,t-198,level);
    if(t<=208.f){
        Pose c=court(t);
        float b=env(t,200,.44,204,3.83f);
        for(float s:{1.f,-1.f})seam(c.at(V(.98f,s*.677f,.01f)),p,Y,BRASS,.017f,t,.64f*b,88+int(s),1);
    }
}

// The screens fold into platoons on different planes. Elements keep their
// random serials throughout the sequence. Fallen serials never respawn.
inline void Stage::wings(int side,float extent,int seed){
    // Background losses occur between edits. A ship due to drop out in
    // this shot is already gone when we pick up its formation.
    const float rosterTime=float(round(t-a+span));
    if(side<=0){
        Seed r(seed);
        V p=carrier(std::min(255.f,t)).p+V(.134f,0,-.007f)*std::max(.0f,t-255);
        for(int k=0;k<17;k++){
            int rank=k/6;
            int col=k%6;
            float dy=((col%2)==0?-1.f:1.f)*(3.13f+2.44f*rank);
            V q=p+V(6.1f-5.84f*rank,dy,(col/2-1)*9.58f-6.2f)
               +r.vec()*V(2.7,2.4,4.36);
            V twist=r.vec();
            q+=twist*((t-43)*.012f);
            float fate=r.u(),sell=r.u(),roll=r.s();
            q+=V(-5.13f*fate,4.2f+7.71f*sell,-8+14.7f*fate)*ramp(195,275,t);
            if((id==5&&k==9)||fate>extent||length(q-train(t))<2.11f||length(q-p)<5.05f||rosterTime>146+224*fate)continue;
            Body&b=ship(TENDER,q,flight(-.74f+twist.x*7,-1.f+twist.y*9.f,roll*14.f-.028f*t),.38f+.25f*sell,1,k+10);
            b.temp=env(t,107,77,186,64)*fate;
        }
        for(int i=0;i<146;i++){
            int rank=i/18,patrol=(i%18)/3;
            int lead=i%3;
            float bend=TAU*rank/8+.123f*patrol;
            V outside(0,sinf(bend),cosf(bend)*1.44f);
            float x=(patrol-1)*4.212f+2.3f;
            V q=p+V(x-.58f*lead,-1.76f,-5.1f)+outside*(4.18f+patrol*1.65f)+
                (rx(bend)*Y)*(1.32f*(lead-1))+r.vec()*.631f;
            V k=r.vec();
            float fate=r.u(),sell=r.u(),turn=r.s();
            q+=k*(.0237f*(t-36.f));
            q+=V(-4.82f+4.13f*fate,4.f*turn,3.75f*k.z)*ramp(83,116,t);
            q+=V(-6.42f*fate,1.71f+10.f*sell,-8.f+14.7f*fate)*ramp(193,282,t);
            if((id==2&&i==20)||fate>extent||rosterTime>90.85f+285.2f*sq(fate)||length(q-p)<4.54f||length(q-train(t))<1.16f)continue;
            if(length(q-cam.p)<.65f)continue;
            M attitude=flight(k.y*12+6*sinf(.054f*t+fate*3),k.x*15+27*turn*env(t,72,21,142,107),k.z*23+turn*.13f*t);
            Body &b=ship(PICKET,q,attitude,.47f+.39f*sell,1,i+20);
            b.temp=env(t,143,44,175,39)*sell;
        }
    }
    if(side>=0){
        Seed r(181+seed);
        V p=court(t).p;
        for(int k=0;k<268;k++){
            bool heavy=k<72;
            int i=heavy?k:k-72;
            int rank=heavy?i/12:i/28,b=heavy?(i%12):i%28;
            int squad=heavy?b:b/4;
            float y=heavy?4.8f*(rank-2.5f):4.22f*(rank-3.f);
            float z=heavy?(b-4.8f)*5.91f:(squad-3.f)*8.73f+1.68f*(b%4)+1.8f;
            V onset=r.vec(),spin=r.vec();
            float dx=heavy?-4.16f-.174f*std::abs(z):-15.7f-.234f*std::abs(z);
            float fate=r.u(),turn=r.s(),sell=r.u();
            V q=p+V(dx,y-2.f,z+3.1f)+onset*(heavy?V(2.026,1.411,2.46):V(2.13,1.16,1.03));
            float phase=ramp(56+5*fate,59+5*fate,t);
            q+=V(5.81,-.004,1)*(1-phase);
            q+=spin*((t-66.f)*.0261f);
            q+=V(-3.6f-5.3f*sell,-2.7f+5.1f*fate,5.1f*std::abs(turn))*ramp(79,143,t);
            q+=V(9.2f*sell,2.32f+6.91f*sell,-6.13f+1.71f*fate)*ramp(190,279,t);
            // Two Harrows route below the convoy to clear its swept volume.
            if(k+345==490)q+=V(-3.061f,-5.683f,2.416f);
            if(k+345==491)q+=V(.376f,-5.672f,-2.147f);
            if(k+345==520)q+=V(-4.26f,-7.751f,-.741f);
            if(fate>extent||phase<.13f||rosterTime>148+235*fate||length(cam.p-q)<(heavy?2.f:.72f))continue;
            M ang=flight(-7.1f*sell+onset.y*5.f,194.f+spin.y*11.f,-10.f+9.8f*spin.z+turn*(t-75)*.087f);
            Body&hull=ship(heavy?WRIT:THORN,q,ang,.46f+.37f*sell,1,k+345);
            hull.light=phase;hull.act=1+fate*env(t,80,18,192,46);
        }
    }
}
inline void Stage::smallcraft(V pos,V dir,int side,float roll,float thrust,int number,float gain){
    V r=pos-cam.p;
    float d=dot(r,cam.f),clip=std::max(.14f,d)*cam.tanHalf;
    if(d<-.15f||std::abs(dot(r,cam.r))>1.13f*clip+.48f||std::abs(dot(r,cam.u))>.51f*clip+.45f)return;
    int h=side==1?NEEDLE:RAZOR;
    float size=maxi(bounds[h])/(cam.px*std::max(.015f,length(r)));
    if(size>2.55f){
        auto &b=ship(h,pos,orient(dir)*rx(roll),thrust,1,number);
        b.light=gain;
        if(size>4.7f)return;
    }else{
        // Stage::finish lights instanced craft. Use the same plume here
        // for the subpixel vehicles, with no second luminous proxy on top.
        Body proxy{h,{pos,orient(dir)*rx(roll)}};proxy.thr=thrust;proxy.light=gain;
        lightdrive(proxy,size);
    }
    // Faint reflected light gives the unresolved body a length and heading.
    float glint=.22f+.78f*sq(std::max(0.f,cosf(roll*3.1f+number*.041f)));
    float hull=gain*(1-ramp(1.9f,4.7f,size))*glint;
    V lengthwise=dir*bounds[h].x;
    drive::trail(spray,cam,pos+lengthwise*.34f,pos-lengthwise*.32f,MILK*(.16f*hull),.113f*bounds[h].x,.88f,.36f);
}
// A lane is deterministic in the local frame until it clears the hard parts.
// The middle of that lane bends in three axes. Later sections fan apart and
// include genuine out-of-plane routes. The wide shots then sample the ribbons.
inline void Stage::fitMotion(int n,int side,V &loc,V &aim,float &thrust,float &roll,Release b)const{
    Seed r((side==1?28:989)+n*251);
    float phi=r.u(),a1=r.u();
    V drift=r.vec();
    float age=t-b.utc;
    float up=(b.branch&1)?1.f:-1.f;
    float flank=(b.branch&2)?1.f:-1.f;
    float lambda=std::min(age,b.coast);
    float parentAt=b.utc+lambda;
    auto lead=[&](float dt){
        if(side!=1||n!=1837)return 0.f;
        float a=lin(.26f,1.96f,dt);
        return .79f*cube(a)*(10.f-15.f*a+6.f*a*a);
    };
    Pose parent=side>0?carrier(parentAt):court(parentAt,b.parent);
    V p0=parent.at(b.position(lambda));
    V v=parent.r*b.tangent(lambda);
    V floating=side==1?V(.19,0,-.002):V(-.052,0,.041);
    // When the craft leaves the departure connection it inherits not only
    // the parent's drift but the velocity of a point on the rotating frame.
    // Evaluate twice on attitude alone to avoid subtracting large origins.
    if(age>=b.coast-.36f){
        auto mount=[&](float t){return side>0?carrier(t).r:court(t,b.parent).r;};
        const float h=.03125f;
        V angular=(mount(parentAt+h)-mount(parentAt-h))*b.position(lambda)/(.0625f);
        floating+=angular*ramp(b.coast-.36f,b.coast,age);
    }
    if(age<=b.coast){
        loc=p0;
        aim=unit(v+floating*ramp(.39f,b.coast,age));
        roll=parent.r[1].z+.046f*age-lead(age);
        thrust=.034f+.47f*env(age,.017f,.143f,1.19f,.482f)+.142f*ramp(1.91f,b.coast,age);
        return;
    }
    float age2=age-b.coast;
    // The once-per-lane curves make a continuous ribbon. Release speed is
    // preserved at the boundary with the mixed group.
    float lag=(b.utc-(side==1?117.49f:129.f));
    float run=side==1?25.87f:16.43f;
    float s=sat(age2/run);
    float lane=side==1?(float(11-b.slot/2)-5.5f)*.182f:(float(b.slot/2)-3.5f)*.2857f;
    V center=V(1.96f+3.18f*lane,3.763f+up*(1.46f-.76f*lane),-4.2f+3.81f*flank+1.62f*lane);
    center+=V(.41f,-.093f,.131f)*lag;
    float sign=side>0?1.f:-1.f;
    V arrive=unit(V(1.48f*sign+.12f*lane,-up*.425f-.101f*lane,-.637f*sign-.38f*flank));
    arrive*=1.41f+.094f*lane;
    V p1=p0+(v+floating)*(run/3.f);
    V p2=center-arrive*(run/3.f);
    loc=path(p0,p1,p2,center,s)+arrive*std::max(.0f,age2-run);
    // Thrust need not share the velocity vector. Relax the attitude
    // separately while leaving the path and its derivative unchanged.
    // The final 0.53 s carry the last cubic direction into a fixed aim.
    auto ease=[](float a){a=sat(a);return cube(a)*(10.f-15.f*a+6.f*a*a);};
    float u=mix(s,1.f,ease((age2-run+.53f)/.53f));
    aim=unit((p1-p0)*sq(1-u)+(p2-p1)*2.f*u*(1-u)+(center-p2)*sq(u));
    float f=ramp(.48f,1.f,s);
    loc+=drift*f*((.317f+.834f*phi)*f);
    roll=parent.r[1].z+.046f*b.coast+up*(.87f+.274f*phi)*u+f*float(std::sin(double(t)*1.2+double(n)))-lead(age);
    if(age2<.53f){
        // Continue the incoming angular velocity through the first instant
        // of independent flight, then transfer to the crossing attitude.
        M orient0=(side>0?carrier(t):court(t,b.parent)).r;
        const float dt=.03125f;
        auto axle=[&](float a){return side>0?carrier(a).r:court(a,b.parent).r;};
        V spin=(axle(t+dt)-axle(t-dt))*b.position(age)/(2*dt);
        V move=side>0?V(.19,0,-.002):V(-.052,0,.041);
        V nose=unit(orient0*b.tangent(age)+move+spin);
        float e=ease(age2/.53f);
        aim=unit(mix(nose,aim,e));
        roll=mix(orient0[1].z+.046f*age-lead(age),roll,e);
    }
    thrust=.071f+.13f*ramp(.18,.0,s)+.461f*env(s,.11f,.073f,.41f+.07f*phi,.072f)+.411f*env(s,.681f,.24f,.906f,.172f);
    float passed=age2-run+1.24f*drift.z;
    if(passed>0){
        float f=ramp(.0,4.33f,passed);
        V nudge=unit(V(-.47f*sign,up*(.43f+.621f*phi),flank*.85f));
        float pass=.47f+1.9f*a1;
        loc+=nudge*(f*pass*passed*.413f);
        aim=unit(aim+f*pass*nudge);
        thrust+=.54f*env(passed,.18,.61,3.131,2.708);
        roll+=.381f*up*passed*ease(passed/.63f);
        if(passed>1.57f+124*sq(sq(r.u())))thrust=-1;
    }
}
inline void Stage::streams(int count,int side,int variant){
    int limit=side==1?6400:8192;
    count=std::min(count,limit);
    for(int i=0;i<count;++i){
        int n=i*limit/count;
        if(n==variant-1)continue;
        Release b=launchOf(side,n);
        // Continue visible vehicles back through the now open aperture.
        // At a distance the carrier hides the interior and plates the size
        // of an entire carrier can cover fewer than a hundred pixels.
        if(t<b.utc){
            if(t+.35f<b.utc||count<limit)break;
            Pose parent=side>0?carrier(t):court(t,b.parent);
            float age=t-b.utc;
            V loc=parent.at(b.merged(age));
            float apparent=maxi(bounds[side>0?NEEDLE:RAZOR])/(cam.px*std::max(.01f,length(loc-cam.p)));
            if(apparent<.95f)continue;
            // A short tip before departure avoids jumping from rigid transport
            // to a finite slew rate. At egress h'(0)=1, h''(0)=0.
            float a=lin(-.12f,0.f,age);
            float h=age*cube(a)*(10.f-15.f*a+6.f*a*a);
            M release=side>0?carrier(b.utc+h).r:court(b.utc+h,b.parent).r;
            M R=parent.r*transpose(release)*orient(release*b.tangent(h))*rx(release[1].z+.046f*h);
            auto &unit=ship(side>0?NEEDLE:RAZOR,loc,R,.034f*ramp(-.084f,0,t-b.utc),1,n);
            unit.light=(side==1?.611f:.856f)*ramp(-.11f,-.035f,t-b.utc);
            continue;
        }
        V loc,aim;float thrust,roll;
        fitMotion(n,side,loc,aim,thrust,roll,b);
        if(thrust<0)continue;
        if(length2(cam.p-loc)>.00061f)
            smallcraft(loc,aim,side,roll,thrust,n,side==1?.611f:.856f);
    }
}

// Ground points for the engagement. The endpoints follow actual hero bodies
// on inserts. Distant clocks are distributed across the detached outer line.
inline void Stage::duel(int count,float ferocity){
    if(t<79.3f||t>303.9f)return;
    auto pressureAt=[&](float when){
        float ebb=env(when,81,17,176,19)*ramp(117,135,when)*.73f+.22f+env(when,97,36,164,90)*.286f;
        float intensity=id==27?1.f-sat((when-(t-a))/span):ferocity;
        return intensity*ebb*(1-.977f*env(when,251,6,282,5));
    };
    vector<int> escorts,inspectors;
    for(int k=0;k<int(cast.size());k++){
        auto &h=cast[k];
        if(h.split||length2(cam.p-h.pose.p)<6.01f)continue;
        if(h.h==TENDER||h.h==PICKET||h.h==SOUND)escorts.push_back(k);
        if(h.h==JUDGE||h.h==WRIT||h.h==THORN)inspectors.push_back(k);
    }
    // Keep each active event bound to its actual hulls as unrelated craft
    // leave the line. A removed target may change its own event only.
    auto selectHull=[&](const vector<int>& ids,uint seed){
        uint best=0;int chosen=ids.front();
        seed=h32(seed);
        for(int k:ids){
            auto &s=cast[k];
            uint score=h32(seed^h32(uint(s.h)*65537u+uint(s.number)));
            if(score>best){chosen=k;best=score;}
        }
        return chosen;
    };
    Seed r(18066);
    // Sample the entire pulse once. A per-frame cap made a flare
    // blink off as soon as an unrelated emitter acquired a lock.
    float waveChance=(id==20||id==21)?.22f:id==17?.38f:id==22?.25f:.46f;
    float jetChance=id==22?.46f:id==25?.32f:.26f;
    int wardCount=int(shields.size());
    count=int(count*(id==22?.53f:id==19||id==20||id==21?.183f:id==25?.34f:.32f));
    V red=court(t).p;
    V blue=carrier(std::min(279.f,t)).p;
    for(int j=0;j<count;j++){
        float cadence=r.range(.17f,.594f),offset=r.u(),kind=r.u();
        V aa=r.vec(),bb=r.vec(),drift=r.vec();
        float phase=offset+cadence*t;
        float i=std::floor(phase),f=phase-i;
        float life=rnd(j*3947+uint(i));
        float onset=t+(.42f-f)/cadence;
        if(life>pressureAt(onset)*.712f)continue;
        V a=blue+V(7,2,-7)+aa*V(13,10,17);
        V b=red+V(-7.52f,-.14f,4)+bb*V(10,13,18);
        int e=-1,h=-1;
        if(!escorts.empty()){
            e=selectHull(escorts,j*7321u+uint(i));
            a=cast[e].at(bounds[cast[e].h]*V(.34f,.18f,-.04f));
        }
        if(!inspectors.empty()){
            h=selectHull(inspectors,j*84u+uint(i));
            b=cast[h].at(bounds[cast[h].h]*V(.435f,0,0));
        }
        if(j%2==0)swap(a,b);
        if(j%3==1){
            // Phase front. The field produces a transient image where it
            // crosses the sightline and a short train of incandescent debris.
            float impact=env(f,.22f,.124f,.39f,.389f);
            if(impact>.001f){
                V focus=mix(a,b,.748f);
                V orange=mix(FLAME,MILK,.184f);
                if(kind>.33f&&cell(j,int(i),3301)<waveChance){
                    shifts.push_back({focus,2.016f+2.43f*kind,impact*.47f,t,unit(drift),orange,1,impact*.471f});
                }
                float p=fract(f+.24f);
                if(p>.514f&&p<.89f)burstRing(focus,a-b,.96f,p-.514f,orange,j,.69f);
                flash(focus,orange,.191f,impact*.617f);
            }
            continue;
        }
        // Only the projected screen outside the unarmed district can
        // serve as an inspection target. Blue never fires into its own ward.
        bool ward=wardCount==3&&j%7==2&&j%2==0&&onset>=117.f&&onset<221;
        if(ward){
            auto &skin=shields[h32(j+uint(i)*213u)%3];
            V d=unit(a-skin.p);
            b=skin.p+d/length(d/skin.rad);
            float age=(f-.42f)/cadence;
            // Decay before the earliest next cycle. Overlap only the
            // localized response, never a second copy of the standby glow.
            float strength=skin.react*env(age,-.053f,.091f,.42f,.526f);
            if(strength>.001f){
                Skin reaction=skin;
                reaction.pole=unit((b-skin.p)/skin.rad);
                reaction.age=age;reaction.bias=0;reaction.react=strength;
                reaction.heal=4.95f;
                shields.push_back(reaction);
            }
        }
        V hue=j%2==0?FLAME:ICE;
        V mv=V(.18,.031,.063)+drift*.38f;
        if(ward)mv=unit(a-b)*.17f;
        V tgt=b;
        float width=.0031f+.009f*kind;
        float peak=ferocity*.377f;
        float ttl=env(f,.006f,.056f,.34f,.23f);
        if(ttl>0&&kind>.751f){
            seam(a,b,Y,hue,width,f*3.5f,ttl*peak,j,1);
            if(kind>.964f)flash(a,hue,.42f,.5f*ttl);
        }else if(f<.47f){
            float cue=f*2.12f;
            seam(a,b,Y,hue,width,cue,peak,j);
            if(!ward&&j%11==0){
                V c=drift*.286f;
                seam(a+c,b+c*.17f,Y,hue,width*.82f,cue+.109f,peak,j);
            }
        }
        float age=(f-.42f)/cadence;
        if(age>0&&age<1.6f&&j%5!=2&&!ward){
            float q=std::exp(-5.f*age);
            V hit=tgt+mv*age;
            float s=.24f+.58f*kind;
            flash(hit,mix(hue,BRASS,.7f),s,ferocity*q*.47f);
            if(kind>.73f&&cell(j,int(i),9068)<jetChance){
                V axis=unit(a-b);
                float extent=s*(.054f+1.96f*age);
                gas.push_back({hit+axis*(extent*.34f),extent,age,FLAME,4.6f,j,
                               orient(axis)*rx(TAU*cell(j,18)),V(1,.46f,.35f),3});
            }
            if(j%5==1)burstRing(hit,b-a,s,age,hue,j,q);
            if(j%3==0)chips(tgt,unit(a-b)+drift,mv,age,s*1.41f,j,26);
        }
    }
}
inline V Stage::running(float time,int side)const{
    float q=time-149.12f;
    return V(.74f+side*q*1.45f,3.14f-.129f*q,.18f-side*.393f*q)+V(-.15,.07,-.017)*sinf(q*.31f);
}
inline void Stage::crossing(int n,float weight){
    for(int i=0;i<n;i++){
        Seed r(2324+i*27);
        int sign=i%2?1:-1;
        float q=t-(146.7f+r.u()*11.822f);
        float speed=sign*(1.14f+r.u()*1.07f);
        int row=i%11;
        V drift=r.vec();
        V color=sign>0?ICE:FLAME;
        V base=V(.38f,3.f,.18f)+drift*V(.92,.27,.64);
        base+=V(.2f,sign*.043f,sign*-.375f)*float(row-5);
        float course=.085f*r.s();
        V d=V(1,-.014f+course,-.32f+.076f*r.s())*speed;
        float turn=sign*drift.y<0?1:-1;
        if(id==21){
            int group=(i/3)%6;
            base.y=3.14f+.028f*drift.y+.019f*(group-2.5f);
            base.z=.26f+.219f*drift.z+.216f*(group-2.5f);
            d.y*=.5f;
        }
        V s=base+q*d;
        float ag=t-151.52f;
        float sp=ramp(-.43f,2.18f,ag)*(.43f+1.91f*r.u());
        float lean=ramp(4.8f,.16f,std::abs(s.x-.48f));
        V push=V(.131f*sign,1.149f*turn,.031f);
        s+=push*(sp*lean);
        d+=push*(sp*.54f*lean*sign*(s.x>.48f?-1:1));
        float alpha=r.u();
        if(length2(s-cam.p)<.003f)continue;
        float thrust=.193f+.693f*env(q,-.546f,.578f,.26f,1.07f)+.34f*sp*lean;
        if(alpha>.864f&&q>0){
            if(q<1.1f){
                V pos=base+d*q;
                flash(pos,color,.041f,.711f*expf(-10*q)*weight);
                if(alpha>.949f)chips(base,unit(d),d*.64f,q,.135f,i*23,16);
                if(alpha>.992f&&id==20)burstRing(pos,d,.086f,q,color,i,weight);
            }
            continue;
        }
        smallcraft(s,unit(d),sign,r.u()*TAU+q*.83f,thrust,i,weight);
        if(alpha<.063f&&q>-.41f&&q<0)
            seam(s,base+drift*.633f,Y,color,.0025f,q*2.41f,.841f*weight,i);
    }
}
inline void Stage::conflict(int n,float weight){
    // Aged fast machines, now independent of either launch platform.
    for(int j=0;j<n;j++){
        Seed r(26218+71*j);
        int sign=(j&1)?1:-1;
        V center=mix(carrier(std::min(t,280.f)).p,court(t).p,.53f)+V(-5,0,0);
        float t0=j%26;
        float orbit=(.048f+.008f*t0)*t+t0*5.11f;
        float spread=9.f+.53f*t0;
        V s=V(cosf(orbit)*spread,sinf(orbit*2.f)*4.62f,sinf(orbit)*spread);
        V loc=center+s+V(0,9.17f*sinf(t0*5.197f),.832f*(t0-13.f))+r.vec()*V(1.44,1.48,1.87);
        V vel=V(-sinf(orbit)*spread,9.24f*cosf(orbit*2),cosf(orbit)*spread);
        if(t>192)loc+=r.vec()*V(.18,.16,.15)*(t-192);
        float aft=fract(.046f*t+r.u());
        float power=.216f+.68f*env(aft,.01f,.021f,.27f,.014f)+.37f*r.u();
        if(length2(loc-cam.p)<.02f)continue;
        smallcraft(loc,unit(vel),sign,.713f*t+4.13f*t0,power,j,weight);
    }
}


// Differential fall. The connected frame crosses the scale before the joints
// part, so the registration time is independent of the state of the wreck.
inline void Stage::haul(bool hull){
    int h=hull?SOUND:TENDER;
    V n=unit(V(.423,-.834,-.362));
    Pose origin=hull?carrier(t):Pose{drop(t),flight(-4.f-21.f*ramp(215,232,t),-3.f-4.f*ramp(220,234,t),3.f-34.f*ramp(221,239,t))};
    float age=t-(hull?308.66f:225.56f);
    Body base{h,origin};
    base.thr=hull?1.788f:.534f;
    base.clock=t;base.temp=mix(hull?.42f:.31f,.92f,ramp(-1.3,1.7,age));base.light=1;
    if(age<0){cast.push_back(base);return;}
    float lengthAt[]={-.41f,-.23f,-.028f,.17f,.395f};
    V pulls[5];float visible[5];
    for(int i=0;i<5;i++){
        float k=lengthAt[i];
        V local=X*(bounds[h].x*k);
        V q=origin.at(local);
        V field=unit(mouth-q);
        float life=hull?age-3.92f+8.41f*k:age-12.33f+8.04f*k;
        float proximity=hull?ramp(-2.48f,.062f,life):ramp(-6.91f,.619f,life);
        V drift;
        if(hull){
            float torsion=(i-2)*.0093f*sq(age);
            drift=V(.27,-.12,.219)*torsion+cross(n,Z)*(.286f*sinf(age*1.1f+i)*ramp(.16,3.54,age));
            q+=drift;
            q=mix(q,mouth,proximity*.76f);
        }else{
            Seed r(7161+i);
            V force=field*(i-2.f)*.0164f+r.vec()*.0104f;
            drift=r.vec()*.044f*age+force*sq(age)*.63f;
            q+=drift;
            q=mix(q,mouth,proximity);
        }
        Body sub=base;sub.split=i+1;
        V axis=unit(V(.61f*sinf(i*3.12f),-.834f+.256f*i,.776f*cosf(i*1.24f)));
        float degrees=age*(hull?.086f:.143f)*(i==0?.49f:1.f);
        sub.pose.r=rot(axis,degrees)*origin.r;
        sub.thr*=i==0?1:0;
        float w=ramp(.53f,-.746f,life);visible[i]=w;
        pulls[i]=q;
        if(w<.001f)continue;
        sub.size=w;
        sub.pose.p=q-sub.pose.r*local*w;
        sub.temp=mix(base.temp,.66f+.23f*age+.72f*proximity,ramp(.0f,.55f,age));
        sub.light=w*(i==0?1:expf(-.354f*age));
        cast.push_back(sub);
        if(i==0){
            V jet=sub.at(V(hull?-4.14f:-1.39f,-.049f,0));
            V end=jet-sub.pose.r[0]*(w*(hull?1.42f:.372f));
            float residue=hull?.032f*ramp(1.67f,0.f,age):1.f;
            spray.line(jet,end,ICE*4.16f*w*residue,hull?.102f:.096f,.046f,.67f);
            flash(jet,ICE,hull?.286f:.176f,w*.251f*residue);
        }
        if(hull){
            V m=unit(mouth-q);
            V rad=unit(cross(m,Z),Y);
            float heat=env(life,-2.5f,2.1f,-.42f,1.1f);
            if(heat>.001f){
                for(int j=0;j<2;j++){
                    V location=q+rad*(j==0?.46f:-.39f)*w;
                    seam(location,mouth+rad*.61f,V(.84,.439,.17),BRASS,.019f,t,.78f*heat,j+i*8,1);
                    flash(location,BRASS,.386f,heat*.6f);
                    lamp(location,BRASS*heat*2.f,.96f,false);
                }
            }
        }
    }
    for(int i=1;i<5;i++){
        float warm=visible[i]*visible[i-1]*env(age,.27,.764,hull?4.1f:5.27f,4.4f);
        if(warm<.016f)continue;
        V p=pulls[i-1],q=pulls[i];
        int n=hull?19:9;
        for(int k=0;k<n;k++){
            Seed r(1057+i*502+k);
            V a=r.vec()*(hull?.38f:.118f);
            V b=r.vec()*(hull?.43f:.152f);
            float brightness=(k==0?1.83f:r.u()*.74f);
            V color=mix(FLAME,BRASS,r.u())*warm*brightness;
            spray.line(p+a,q+b,color,hull?.018f:.0041f,.16f,.97f);
        }
    }
}
inline void Stage::rubble(float scale){
    Seed rand(88291);
    for(int j=0;j<1776;j++){
        float rad=rand.range(2.9f,19.71f);
        float q=rand.u()*TAU+t*(.23f+rand.u()*.32f)/rad;
        V m=V(sinf(q)*rad,rand.s()*(.517f+rad*.21f),cosf(q)*rad);
        V pt=mouth+rz(.264f)*m+V(-.06f,0,.031f)*(t-223);
        float theta=rand.u(),rt=rand.s()*.13f;
        if(j%7==0){
            M f=rot(rand.dir(),rt*t);
            ship(j%4?SHARD:SLIVER,pt,f,0,(.08f+.61f*cube(theta))*scale).temp=.14f;
        }else {
            V col=mix(V(.187,.453,.88),V(1,.327,.094),rand.u());
            float p=rand.u();
            spray.point(pt,col*(.138f+.47f*sq(p)),scale*(.0007f+.0048f*cube(theta)));
        }
    }
}


// Optical baffles protect the neutral survey. The shroud rises and drops
// through the two outer guide rails as the first image is made.
inline void Stage::iceShutter(){
    float v=ramp(-.47f,6.3f,t);
    if(v>=1)return;
    for(float s:{1.f,-1.f}){
        V p=cradle+V(2.73f,.526f+s*(1.46f+3.39f*v),.0f);
        ship(SHUTTER,p,s>0?I:rx(PI),0).light=.472f;
    }
}
// Ordinary thrust cannot prevent the Compact from taking a mooring.
// A load-bearing optical reference closes toward the bronze tow eye.
inline void Stage::leadLine(){
    V p=cutmark(t);
    float age=t-89.51f;
    V eye=p+V(1.624f+.033f*age,-.132f,.177f);
    V tip=p+V(.436f,-.023f,-.084f);
    if(id==9){
        float q=ramp(71,78.4,t);
        tip=p+V(-.13,.06,-.51)*q+flight(-1.3f,20.f+74.f*q,-17*q)*V(.441f,.01f,.07f);
    }
    V far=eye+V(7.736f,1.29f,-3.481f);
    M m=orient(eye-tip)*rx(.27f*t);
    ship(EYE,eye,m,0,1.53f).light=.46f;
    float latch=ramp(72.4f,89.8f,t);
    V pt=mix(tip,eye,latch*ramp(90.8f,89.51f,t));
    seam(eye,far,Y,BRASS,.0087f,t,.48f,132,1);
    if(t<90.21f&&latch>.026f){
        seam(tip,pt,Y,ICE,.004f,t,.731f*ramp(90.03f,89.57f,t),352,1);
        flash(pt,ICE,.087f,.31f*ramp(90.013f,89.633f,t));
    }
    if(age>0)chips(eye-X*.323f,Y,X*.017f,age,.091f,4502,64);
}
// Two recognizably different flights. The bright upper signatures are
// created by distributed glints. They cannot stand in for a physical load.
inline void Stage::spear(float gain){
    float z=lin(124,165.29,t);
    V at=V(10.682f,7.286f,-9.362f);
    V origin=carrier(123).p;
    M m=orient(at-origin);
    for(int b=0;b<2;b++){
        float up=b?1.f:-1.f;
        V a=origin+V(4.163f,up*14.12f,up*3.7f);
        V c=b?at+V(-2,14,6):at+V(-6.24,-19.51,6.03);
        V end=b?at+V(12,7,-4):at;
        Seed r(411+b);
        float power=env(t,126,4,167,2)*gain;
        for(int j=0;j<395;j++){
            float f=std::max(.0f,z-.053f*r.u());
            V q=path(origin,a,c,end,f);
            V dir=unit(path(origin,a,c,end,f+.008f)-q);
            V s=r.vec();float radial=(b?.644f:.468f)+.23f*sq(s.y);
            q+=s*(radial*ramp(1.03f,.91f,f)*ramp(0,.23f,f));
            if(power>0)smallcraft(q,dir,1,.82f*t+j,.47f,j+745+395*b,power*(b?1.19f:(id==22?2.63f:1.f)));
        }
        if(!b){
            if(id==22){
                // Traces of cold wakes, short enough to distinguish the
                // lower course behind the hot high pilot without a diagram.
                for(int k=0;k<26;k++){
                    float lag=.015f+.071f*r.u();
                    V q=r.vec()*.388f;
                    for(int i=0;i<6;i++){
                        float f=z-lag-i*.004f;
                        V p0=path(origin,a,c,end,f),p1=path(origin,a,c,end,f-.004f);
                        spray.line(p0+q,p1+q,ICE*power*.831f*sq(1.f-i/6.f),.014f,.42f,.792f);
                    }
                }
            }
            continue;
        }
        V x=path(origin,a,c,end,z);
        float e=env(t,128,2.6,159,4.1)*gain;
        for(int k=0;k<6;k++){
            V q=x+V(k*.243f-1.476f,.214f*(k%2),.284f*(k/2-1));
            flash(q,ICE,.246f,e*(.4f+.46f*sq(sinf(4.17f*t))));
        }
        for(int j=0;j<149;j++){
            V red=court(t,j%4).p;
            float f=lin(133,162,t)-r.range(.0,.15);
            V offset=r.vec();
            if(f>0){
                V q=mix(red,x,f)+offset*.71f;
                smallcraft(q,unit(x-red),-1,.471f*t+j,.76f,j+596,e*.91f);
            }
        }
        if(t>155){
            flash(x,ICE,.986f,e*env(t,157,2.71,159.17,1.54));
            int ix=0;
            for(int i:{-1,1}){
                V p=court(t,++ix).p;
                seam(p,x+V(0,0,i*.31f),Y,FLAME,.013f,t,env(t,156.424f+i*.5f,.67,159.13,1.82)*.68f,i+11,1);
            }
            burstRing(x,X,2.184f,t-159.41f,ICE,117,.741f);
        }
    }
}
inline void Stage::clockRaid(float age){
    V p=V(10.682f,7.286f,-9.362f)+V(-.261f,.041f,.086f)*age;
    float split=t-171.338f;
    V guide=V(1.07f,.33f,-.486f)*std::max(0.f,age);
    V fixed=p+V(-1.923f,.091f,-.416f);
    V eye=p+V(.33f,.001f,.012f)+guide*.246f;
    V returning=fixed+V(.436f,.31f,.27f);
    if(age>0)eye+=Y*.234f*age;
    if(split>0)returning+=V(-.691f,.142f,-.038f)*split;
    ship(EYE,eye,orient(unit(eye-returning))*rx(.176f*t),0,.629f).light=.61f*ramp(1.734f,.381f,age);
    ship(EYE,returning,flight(7.f+18.f*ramp(0,2,split),197,34.f*t),0,1.27f).light=.571f*ramp(2.47f,.64f,split);
    float link=ramp(.412f,.01f,age);
    V q=mix(returning,eye,link);
    if(link>.001f){
        seam(returning,q,Y,BRASS,.0097f,t,.673f*link,132,1);
        seam(eye,eye+V(2.07f,1.4f,-9.43f),Y,BRASS,.0041f,t,.49f*link,189,1);
    }
    // Phase loss at a stationary attachment. The far end is no longer
    // animated as a physical cable whipping tens of kilometres in a second.
    // The field loses coherence locally, then the rest of the line fades.
    float decay=ramp(.49f,.048f,split);
    V tail=returning+unit(anchor-returning)*(.56f*ramp(.03f,.41f,split));
    seam(tail,anchor,Y,BRASS,.0064f,t,.54f*decay,355,1);
    if(id==24){
        // A late machine from the low flight severs the return from below.
        V at=p+V(-1.035f,-.465f,.669f)+V(.715f,1.376f,-.525f)*split;
        seam(at,returning,X,ICE,.0037f,t,.758f*env(split,-.518f,.168f,-.048f,.081f),935,1);
    }
    if(id==23){
        // Second flight on the far side. Offset successive six-lane
        // ranks out of their predecessors' wake and clear of the tow.
        V run(.715f,1.376f,-.525f),axis=unit(run);
        V n=unit(cross(axis,Y)),up=cross(n,axis);
        V d=unit(run+V(-.261f,.041f,.086f));
        for(int i=0;i<93;i++){
            float at=age+.72f-.099f*(i/6);
            V k=p+V(-.05f,-.036f,-.95f)+n*(.063f*(i%6-2.5f))
               +.058f*up*float((i/6)%3-1)+run*at;
            smallcraft(k,d,1,i*2.13f,.36f,i,.753f);
            if(i%17==0)seam(k,eye,X,ICE,.0027f,t,env(at,-.221,.238,.343,.11)*.41f,i,1);
        }
    }
}
inline void Stage::lockArms(float weight){
    V c=drop(t);
    V hook=c+V(.919f,-.059f,.226f);
    V destination=mouth+unit(c-mouth)*1.673f;
    float power=weight*env(t,212.22f,3.476f,223.697f,2.54f);
    seam(hook,destination,Z,ICE,.011f,t,.71f*power,34,1);
    flash(hook,BRASS,.167f,env(t,214.97f,.156f,215.738f,1.883f)*.64f);
    lamp(hook,BRASS*.913f*power,.412f);
}
inline void Stage::fallingArc(float weight){
    // Crossing sheet. Arrival at the scale at 354 s. The point-shower is
    // concentrated on a few curved caustics with a cold, unilluminated side.
    float lead=354.f-t;
    V drift=V(.823703243f,-9.68348913f,-8.96366377f);
    V apex=anchor-lead*drift+sq(lead/362)*V(.95f,.52f,3.29f);
    V d=unit(apex-anchor);float radius=length(apex-anchor);
    if(t>205.f&&t<353.f){
        // Leading fast chips cross the local frame ahead of the main return.
        for(int j=0;j<831;j++){
            Seed r(668+j);
            float at=215.f+130.f*r.u();
            V n=V(24,.63f,-2)+r.vec()*V(28,4.17,18);
            V p=n+(t-at)*(drift+r.vec()*.124f);
            if(length2(cam.p-p)>195.f*195.f||length2(cam.p-p)<.06f)continue;
            float size=.021f+.81f*cube(r.u());
            if(j%5==0)ship(j%2?SHARD:HAIL,p,rot(r.dir(),t*.138f+j),0,size*2.21f);
            V color=mix(V(.166,.26,.37),BRASS,.09f*r.u());
            spray.line(p,p-drift*.027f,color*size*.638f,.023f*size,.01f);
        }
    }
    V normal=unit(V(.174f,1,.126f));V across=unit(cross(d,normal));
    V u=unit(cross(across,d),Y);
    float scale=ramp(3400,200,radius);
    V axis=unit(apex-cam.p);
    if(dot(cam.f,axis)<-.36f)return;
    Seed r(91017);
    float sweep=t*.0061f;
    int n=id==34||id==40||id==44||id==47?8213:3542;
    for(int j=0;j<n;j++){
        float lon=r.s();
        float band=j%4;
        float rise=12.f*sinf(4.1f*lon+1.09f*band)+5.41f*band;
        float side=r.range(-.57f,1);
        float foam=.31f+2.12f*sq(r.u());
        float offsetY=(rise+14.7f*side*foam)+22.47f*lon*lon-14.7f;
        V p=apex+across*(lon*1463.f)+u*offsetY+d*(r.s()*37.7f);
        V w=p-cam.p;
        float depth=dot(w,cam.f);
        float size=r.u();
        float physical=.016f+.276f*sq(size)+.831f*cube(size);
        V tangent=unit(-d+.012f*r.vec());
        float fire=.21f+.77f*sq(sinf(sweep*j*.031f+j*.23f));
        if(depth<.5f||std::abs(dot(w,cam.r))>1.17f*depth*cam.tanHalf)continue;
        if(std::abs(dot(w,cam.u))>.51f*depth*cam.tanHalf)continue;
        if(physical/(depth*cam.px)>2.3f&&j%7==0){
            ship(j%3==0?SHARD:HAIL,p,rx(.054f*t+j)*ry(.19f*t+j*3.31f),0,physical*.391f);
        }else{
            V c=mix(ICE,BRASS,.38f)*weight*fire*(.132f+.26f*scale);
            spray.line(p,p-tangent*physical*1.39f,c,physical*.166f,.097f);
        }
    }
}

