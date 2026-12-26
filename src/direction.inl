#pragma once
// TARE. The shot numbers, durations and intent live in design/Edit.psv.
// Y is the local normal of the exchange port. The convoy moves in +X.
inline void Stage::action(){
    if(id>48)preface();
    else if(id<=7)assembly();
    else if(id<=15)inspection();
    else if(id<=27)crossfire();
    else if(id<=36)intake();
    else if(id<=45)exchange();
    else if(id<=47)receipt();
    else camera(Z,O,45,0,0);
    if(id==2||id==4||id==7||id==10||id==13||id==17||id==22||id==25||id==34||id==36||id==38||id==40||id==44||id==47)fallingArc();
    if(id==30||id==31)lockArms();
    if(id!=48)afterimage();
}
inline void Stage::afterimage(){
    // Film gate response varies with viewing platform. Avoid gelatinous
    // follow cams. The exposure jump is tied to a live source, where present.
    if(id==20||id==24||id==18)lit.look.flare=.58f;
    if(id==39||id==16)lit.look.flare=.43f;
    if(id>=28&&id<=44)lit.look.sat=.849f;
}
inline void Stage::assembly(){
    float slow=sc(u);
    switch(id){
    case 1:{
        // Ring six has lost its long-standing shadow. We travel just above
        // the machinery, with the far jaw initially masking the primary.
        ship(CRADLE,cradle);iceShutter();
        V p=cradle+V(-1.912f+1.09f*u,.46f+.463f*u,1.413f-.72f*u);
        V aim=cradle+V(.19f+1.44f*u,-.79f+.511f*slow,-.11f-.314f*u);
        camera(p,aim,67.5f-5.31f*u,-2.42f+2.054f*u,1.214f-.121f*u,Y,.008f);
        drift(478,3.5f,.21f);
        rockfall(cradle+V(2.2,2.85,-6.9),V(-.052,.005,.014),138,7.6,356,.49f);
        station();
        break;}
    case 2:{
        V p=V(-64+u*13.8,24-6.16*u,79-4.6*u);
        camera(p,V(-7.6+7.8*u,1.13f,-4),60.3f-3.1f*u,-1.28f-.79f*u,1.16f,Y,.006f);
        station();arks();captain();wings(-1);
        ship(CRADLE,cradle);iceShutter();
        rockfall(V(-33.2,-10.2,23.5),V(.122f,.022,-.136f),273,27.f,190,1.97f);
        ship(RELAY,V(-46.6,9,36.26),flight(12.8f,-36,4.3f*u),0);
        break;}
    case 3:{
        V p=cradle+V(3.826f-3.62f*u,1.422f+10.98f*slow,3.89f-.489f*u);
        camera(p,mix(cradle+V(-1.5,.114f,.572f),train(t)+V(.41,-.41,-.87),.145f+.858f*ramp(.015f,.642f,u)),60.71f-16.71f*slow,6-4.34f*u,1.16f);
        ship(CRADLE,cradle);iceShutter();
        arks();captain();wings(-1,.36f);
        rockfall(cradle+V(-3,2.7,-.49),V(.058,.016,-.037f),86,4.14f,147,.37f);
        break;}
    case 4:{
        V p=train(t);
        V eye=p+V(-15.31f+5.34f*u,2.614f-3.17f*u,22.43f+1.46f*u);
        camera(eye,p+V(-3.12f+.86f*u,-.16f,1.28f),48.42f+.68f*u,-2.22f-.317f*u,1.19f,Y,.009f);
        arks();
        for(int j=0;j<4;j++){
            V q=p+V(-4.3f+.57f*a-1.41f*j,1.92f-.26f*j,4.93f-.82f*j);
            ship(PICKET,q,flight(4+j,14,-4-j*2),.451,1,45+j);
        }
        ship(TENDER,p+V(8.57,-2.51,-2.67),flight(0,2,9),.27f);
        drift(381,24,.41f);
        break;}
    case 5:{
        Pose b=carrier(t);
        V eye=b.at(V(4.31f-6.44f*u,-.681f+3.918f*slow,2.14f+6.23f*u));
        V aim=b.at(V(1.27f-1.92f*u,-.11f+.29f*u,-.187f));
        camera(eye,aim,76.f-13.18f*u,-11.6f+8.29f*u,1.173f-.092f*slow,Y,.012f);
        captain();arks();wings(-1,.56f);
        for(int i=0;i<3;i++)
            ship(RELAY,b.at(V(-3.26f+.54f*a+.17f*i,-.995f-.021f*i,1.823f-.11f*i)),b.r*flight(-2,1,-3),0,.077f);
        break;}
    case 6:{
        Pose b=carrier(t);
        V eye=b.at(V(-3.41f+.426f*a,1.002f-.31f*u,.953f+.929f*u));
        V aim=b.at(V(-.938f+.49f*a,.17f,.501f));
        camera(eye,aim,61.25f-3.f*u,-3.462f-3.63f*u,1.012f,b.r[1],.019f);
        captain();wings(-1);
        for(int i=0;i<4;i++){
            V q=b.at(V(-3.05f+.869f*a+.212f*i,.81f+.047f*i+.062f*a,1.401f-.131f*i-.127f*a));
            ship(RELAY,q,b.r*flight(2.57f,11.65f,-5.6f+.53f*a),0,.087f);
        }
        ship(PICKET,b.at(V(6.35f+.531f*a,1.027f,-.1f)),flight(-6.f*u,20.f,6.f),.73f);
        station();
        break;}
    case 7:{
        V p=cutmark(t);
        V eye=p+V(-5.5f+.661f*a,3.7f-2.5f*u,9.66f+3.2f*u);
        camera(eye,mix(p+V(-.11,.24,-1.7),court(t).p+V(-6.3f,-1.47f,4.36f),.014f+.926f*slow),
            59-11*u,15.7f-22*slow,.922f,Y,.021f);
        for(int i=-2;i<4;i++)
            ship(PICKET,p+V(-1.44f*i,.731f*i,-1.1f*i),flight(-1.5f,22.f,13.f-5*i),.852f,1,13+i);
        wings(1);blockade();station();
        float q=env(a,1.31,2.36,5.76,3.23);
        V r=court(t).p+V(-1.2f,-1.42f,1.52f);
        if(q>0){
            shifts.push_back({r,25.4f,q*.79f,t,unit(V(.122,1,.03)),BRASS,0,q*.82f});
            seam(r+V(-12.f,1.9,17),r+V(12,-1.47,-17),Y,BRASS,.036f,t,q,514,1);
            flash(r,BRASS,.83f,q*.75f);
        }
        nudge(4.2f,.114f);
        break;}
    }
}


// Both lenses see the same hull and the same two failing returns. Avoid
// resetting the shard count, clock or world orientation across the cut.
namespace shoal {
constexpr float release=89.51f;
const V site(-.0781978f,.0625973f,.0119285f);
inline Body rupture(Stage &s,V p){
    Body b{PICKET,{p,flight(-3.4,14.71,-6)}};
    b.clock=s.t;b.thr=.817f;
    float hit=s.t-release;
    s.snap(b,hit,196,V(.033,-.122,-.026),.82f);
    s.vent(b,site,V(.275385,.961334,0),hit,.127f,871,true);
    s.vent(b,V(.195764,-.038643,.0896465),V(.045723,-.998954,0),hit-.713f,.076f,457);
    return b;
}
}
inline void Stage::inspection(){
    float ease=sc(u);
    switch(id){
    case 8:{
        Pose m=court(t);
        V p=m.p+V(-5.92f-4.16f*u,-1.41f+6.28f*u,-2.55f-2.98f*u);
        camera(p,m.p+V(-1.07f-.28f*u,-.165f+.39f*u,.071f),56.f+5.f*u,7.3f+2.4f*u,1.29f,Y,.013f);
        blockade();wings(1);station();
        for(int j=0;j<4;j++)
            ship(THORN,m.p+V(-3.651f-.26f*j-.307f*a,1.31f+j*.591f,1.62f+.773f*j+.042f*a),flight(-6,203,18),.4f);
        break;}
    case 9:{
        V p=cutmark(t);
        V main=court(t).p;
        camera(p+V(-5.65f+.23f*a,2.94f-1.01f*u,4.17f+2.18f*u),
            mix(p+V(.82f,.11f,.27f),main+V(-4.27f,-4.42f,3.31f),.014f+.223f*ease),
            52.6f-12.6f*u,5.3f-3.8f*ease,1.084f,Y,.0134f);
        blockade();wings(1);station();
        for(int j=-3;j<=4;j++){
            float phase=ramp(71+j*.41f,78.4f+.28f*j,t);
            V q=p+V(-1.4f*j,.724f*j,-1.25f*j)+V(-.13,.06,-.51)*phase;
            ship(PICKET,q,flight(-1.3f,20.f+74.f*phase,j*-4.f-17*phase),.673f,1,j+14);
        }
        leadLine();
        for(int j=0;j<3;j++){
            ship(TENDER,p+V(-4*j+2.16f,2.15f-2.3f*j,-4.73f+j*1.43f),flight(-2,38.4f+67.1f*ease,-2+5*j),.431f,1,25+j);
        }
        break;}
    case 10:{
        V m=court(t).p+V(-17.126f-.22f*a,-2.156f,13.87f+.134f*a);
        camera(m+V(-5.69f+4.58f*u,1.96f-.478f*a,7.352f-.723f*u),
            m+V(-.267f-.97f*ease,-.041f,.13f),55.77f,-6.3f+3.38f*u,1.094f,Y,.016f);
        V start=m+V(-2.193,-.391,-.092);
        V end=m+V(2.046,.53,-.542);
        M orient1=orient(unit(cutmark(t)-start))*rx(.26f);
        M orient2=orient(unit(cutmark(t)-end))*rx(.147f);
        auto &b=ship(WRIT,start,orient1,.613);
        auto &c=ship(WRIT,end,orient2,.593);
        float g=env(a,.61,2.43,4.62,1.73),fires=ramp(3.86f,5.26f,a);
        b.act=c.act=.591f+2.32f*g;
        V p=b.at(V(.91f,0,0)),v=c.at(V(.92f,0,0)),w=(p+v)*.5f;
        w+=unit(cutmark(t)-w)*sq(fires)*8.07f;
        seam(p,w,Y,FLAME,.017f,a,g*1.2f,793,1);seam(v,w,Y,FLAME,.017f,a,g*1.2f,5313,1);
        float pulse=env(a,2.39f,1.92f,4.17f,.713f);
        for(V o:{p,v}){
            flash(o,BRASS,.193f,pulse*.82f);lamp(o,FLAME*(2.82f*g),.47f);
            burstRing(o,unit(cutmark(t)-o),.37f,a-4.124f,FLAME,381);
        }
        if(g>0){
            shifts.push_back({w,3.29f,g,a,unit(V(-.026f,1,.085f)),FLAME,0,g*.86f});
            flash(w,BRASS,.431f,2.43f*pulse);lamp(w,BRASS*pulse,2.16f);
        }
        nudge(4.13f,.269f);
        blockade();wings(1);
        break;}
    case 11:{
        V p=cutmark(t);
        float hit=t-shoal::release;
        camera(p+V(-.046f+.482f*u,.461f+.721f*u,1.289f+.211f*ease),
           p+V(.074f-.195f*ease,.044f+.063f*ease,.015),48.15f+6.13f*u,3.61f-8.74f*ease,1.082f,Y,.024f);
        leadLine();
        Body b=shoal::rupture(*this,p);
        V cut=b.at(shoal::site);
        V source=cut+V(1.314f,.24f,-.64f);
        float peak=env(hit,-.66f,.55f,.04f,.491f);
        if(peak>0){
            V slice=cut+V(.39,-.164,-.1)*-hit;
            shifts.push_back({slice,.719f,peak,t,unit(V(.793,.69,-.146)),BRASS,0,peak});
            seam(source,slice,Y,FLAME,.0067f,t,peak*1.6f,419,1);
            flash(slice,BRASS,.082f,peak*.56f);
        }
        nudge(2.51f,.392f);nudge(3.22f,.173f);
        ship(PICKET,p+V(.43,-1.8,-5.84),flight(-2,14,-7),.61f);
        ship(PICKET,p+V(-.916f,.63f,-3.62f),flight(-2,14,1.4f*a),.61f);
        blockade();wings(1);
        break;}
    case 12:{
        V p=cutmark(t);M m=flight(-2,20,5);
        V dir=unit(court(t).p-p);
        camera(p+V(-1.187f,3.36f-.091f*a,4.56f+.817f*u),p+dir*1.20f,54.41f-7.61f*u,6.7f-2.071f*u,1.06f);
        for(int j=-3;j<=3;j++)if(j){
            float q=ramp(1.31f,6.6f,a);
            V c=p+V(.33f*j,.45f*j,.92f*j)+V(.21f*j,.287f*j,.08f*j)*q;
            ship(PICKET,c,m*ry(.412f*q),.579f,1,j+4);
        }
        shoal::rupture(*this,p);
        blockade();wings(1);
        for(int j=0;j<3;j++){
            float dt=a-1.412f*j-.54f;
            float energy=env(dt,0,.52,1.36,.53);
            V source=court(t).p+V(-11.f,3.21f*j-3.42f,.75f*j+10.52f);
            V focus=mix(source,p-dir*9.f,lin(.21,1.64,dt))+V(0,.175*j,.15);
            seam(source,focus,Y,FLAME,.010f,dt,energy*.77f,j+34,1);
            if(energy>0){
                flash(focus,BRASS,.36f,energy*.68f);
                shifts.push_back({focus,3.73f,energy,t,V(0,1,0),FLAME,0,energy*.84f});
            }
        }
        leadLine();
        nudge(1.71f,.127f);nudge(3.14f,.176f);
        break;}
    case 13:{
        V p=train(t);
        Pose b=donor(t);
        camera(p+V(-6.7f+4.76f*u,6.f-2.61f*u,9.2f),p+V(.11,.83,-.2),53.12f-3.15f*u,4.f+3.f*u,1.052f);
        float light=ramp(1.55f,5.66f,a);
        arks(.832f*light);captain();blockade();wings(0,.52f);
        Body &h=ship(TENDER,b.p,b.r,.44f);
        h.temp=.43f*light;
        float e=env(a,1.577f,1.074f,6.34f,2.14f);
        for(float s:{-1.f,1.f}){
            V origin=b.at(s<0?V(-.52001,.00675,-.52904):V(.51998,.11098,-.385));
            V pos=p+V(.262f+s*.981f,.451f,.337f);
            seam(origin,pos,X,ICE,.0128f,t,e*.91f,44+int(s),1);
            flash(origin,ICE,.24f,.32f*e);
            lamp(pos,ICE*e,.99f);
        }
        for(int i=0;i<6;i++){
            float y=2.f+.67f*i;
            V c=p+V(2.61f,3.71f-i*1.71f,-9.25f);
            float d=a-y;
            seam(c+X*11.f,c,Y,FLAME,.017f,d,env(d,0,.05,1.43f,.49),19);
        }
        duel(38,.81f);
        break;}
    case 14:{
        V p=train(t);
        camera(p+V(-1.91f+2.571f*u,.744f-.621f*u,3.16f-.434f*ease),
          p+V(.421f-.46f*ease,.131f,.16f),55.38f+7.34f*u,-6.66f+12.93f*u,1.013f,Y,.012f);
        arks(1.17f);
        float hit=t-109.3f;
        V dir(.309f,.172f,.672f);
        V focus=p+dir/length(dir/V(1.98,.715,.715));
        V src=focus+V(5.98,1.26,3.72);
        seam(src,focus,Y,FLAME,.009f,hit*1.21f,.92f*env(hit,-.81f,.31f,-.03f,.32f),134,1);
        // Nothing has penetrated this ward. Deflected light and
        // replenishment belong to the field, with no hull spall.
        nudge(1.31f,.221f);
        ship(PICKET,p+V(1.23+.13f*a,-.59,-3.07),flight(-1,9,2),.371);
        wings(1,.41f);
        break;}
    case 15:{
        Pose p=carrier(t);
        V eye=p.at(V(1.16f-.497f*a,.21f+.042f*a,1.779f+.113f*a));
        camera(eye,p.at(V(-1.77f+.273f*a,-.059f,.739f)),60.f+6.83f*u,8.2f-12*u,.946f,p.r[1],.029f);
        captain();arks(.61f);wings(-1,.43f);
        streams(6400);
        duel(55,.77f);nudge(3.052f,.101f);
        break;}
    }
}


inline void Stage::crossfire(){
    float ease=sc(u);
    switch(id){
    case 16:{
        // One thirty-eight metre machine as a reference for the wide.
        // 64 fps exterior camera played at 24. Resume real time in 17.
        int n=1837;
        Release b=launchOf(1,n);
        t=b.utc+.154f+.375f*a;sky.clock=t;lit.now=t;
        Pose c=carrier(t);
        V p,d;float thrust,roll;
        fitMotion(n,1,p,d,thrust,roll,b);
        M m=orient(d)*rx(roll);
        V eye=p+c.r*V(-.068f+.017f*u,.012f+.018f*ease,.019f+.041f*ease);
        camera(eye,p+c.r*V(.008f*ease,.001,.009),57.8f-6.12f*u,-5.58f-16.14f*ease,.928f,c.r[1],.031f);
        ship(NEEDLE,p,m,thrust*.32f,1,n);
        captain();streams(6400,1,n+1);nudge(.266f,.13f);
        break;}
    case 17:{
        Pose c=carrier(t);
        camera(c.at(V(-10.263f+6.53f*u,3.47f+3.91f*ease,12.16f+9.68f*u)),
            c.p+V(2.41f+2.59f*u,1.042f,-.34f-2.64f*u),58.f+11.3f*u,9.4f-9.f*u,.901f,Y,.013f);
        captain();arks(.74f);blockade();station();wings();
        streams(6400);streams(8192,-1);
        spear(.51f);duel(218,.981f);
        break;}
    case 18:{
        V p=V(-9.11f,6.39f,4.04f)+V(1.142f,-.156f,-.661f)*a;
        M r=orient(V(1.142,-.156,-.661))*rx(.44f-1.33f*ease);
        // A separate observation vehicle rides the branch. Leave margin
        // for the nose and the outer coupons throughout the 76° roll.
        V eye=p+r*V(-.0418f-.0014f*u,.0124f-.0015f*u,.0252f+.0022f*u);
        V aim=p+r*V(-.006f,-.0033f,-.001f);
        camera(eye,aim,58.6f-1.19f*u,5.61f-12.3f*u,1.046f,r[1],.031f);
        ship(NEEDLE,p,r,.033f+.096f*env(a,3.067,.21f,4.761,.23f));
        for(int j=0;j<27;j++){
            float k=j+1;
            float spread=.149f+.077f*std::abs(k-7);
            V delta=V(.04f+.117f*k+.091f*std::sin(.87f*a+k),.07f*std::sin(k*3.1f+a),-.136f*(j%4-1.35f));
            delta+=V(.04,.13,-.37)*(.47f+spread);
            V q=p+r*delta;
            ship(NEEDLE,q,r*rx(.077f*j+.81f*ease),.35f+.324f*sq(sinf(k+a)),1,j+114);
        }
        streams(6400);streams(8192,-1);
        wings();station();blockade();arks(.7f);captain();duel(131,.78f);
        for(int j=0;j<7;j++){
            Seed s(3271+j);
            float at=.83f+j*.816f;
            V center=V(-9.11f,6.39f,4.04f)+V(1.142f,-.156f,-.661f)*at;
            rockfall(center+V(-.041,.032,-.031f),V(.021,.003,.016),35,.36f,711+j,.098f);
        }
        nudge(2.51f,.247f);
        break;}
    case 19:{
        V p=court(t,2).p+V(-13.81f,1.04f,3.13f);
        camera(p+V(5.01f-1.61f*u,5.41f-1.173f*u,-7.48f+.44f*u),p+V(-.827f-2.29f*ease,-.193f-2.591f*ease,.411f),
          38.2f-4.9f*u,-16.38f+4.38f*u,1.32f,Y,.021f);
        for(int i=0;i<366;i++){
            Seed s(54224+i);
            int row=i%9;
            float x=a-i*.0108f;
            float m=ramp(-.09f,1.49f,x+.23f*s.u());
            V base=p+V(row*.218f-.841f,(i/9-19)*.083f,.233f*row-.811f)+s.vec()*.033f;
            V q=base+V(-1.08f-.61f*s.u(),-2.64f,.48f+.1f*row)*m;
            q+=V(-.74f,-.25,.254f)*std::max(.0f,x)*m;
            M r=flight(-67.f+53.f*m,204.f,-17.f+31.6f*m+3.14f*row);
            ship(RAZOR,q,r,.34f+.68f*m,1,i+499);
        }
        ship(WRIT,p+V(1.96f-.43f*a,1.1f-.51f*a,1.8f),flight(-26.f+8.f*ease,204.f,-16.71f),.63);
        wings(1);blockade();streams(8192,-1);streams(6400);duel(97,.63f);
        break;}
    case 20:{
        V p=running(t,1);
        V eye=p+V(-.081f-.059f*u,.024f+.051f*u,.058f+.054f*u);
        M m=orient(running(t+.01f)-p)*rx(.74f-.796f*u);
        camera(eye,p+V(.018f+.036f*u,.008f,-.013f),
          65.f-5.41f*u,10.2f-29.6f*ease,.867f,Y,.092f);
        ship(NEEDLE,p,m,.041f);
        for(int j=0;j<6;j++){
            V q=p+V(.153f*(j%3)-.14f,.11f*(j%3-1),.137f*(j/3?1:-1));
            if(j!=2)ship(NEEDLE,q,m*rx(.41f*sinf(a*1.41f+j)),.61f);
        }
        crossing(1098,.37f);
        streams(1523);streams(1742,-1);blockade();station();wings();duel(182,.778f);
        float hit=a-2.91f;
        V ep=running(148.91f)+V(.11f,-.079f,-.13f);
        blast(ep,unit(V(-.2,1,.41)),V(.64f,.081f,-.129f),hit,.079f,4415,false);
        nudge(2.94f,.337f);
        break;}
    case 21:{
        V center=V(.39f,3.13f,.27f);
        V eye=center+V(1.37f-1.53f*u,1.232f-.383f*u,5.176f-.661f*u);
        camera(eye,center+V(.057f,.027f,-.304f),62.74f-7.63f*u,-6.753f-.862f*u,.849f,Y,.035f);
        float gain=env(a,.136f,.774f,3.3f,1.597f);
        V strike=center+Z*1.27f;
        shifts.push_back({strike,2.93f,gain,a*.738f,unit(V(-.19,1,.061)),VIOLET,0,gain});
        seam(strike+V(-4.11,-.687,-.18),strike+V(4.8,.837,.23),Y,VIOLET,.0031f,a,gain*.691f,916,1);
        burstRing(strike,Z,.961f,a-.461f,ICE,361,.371f);
        flash(strike,MILK,.427f,env(a,.331f,.23f,.626f,.516f));
        crossing(2651,.52f);
        streams(547);streams(681,-1);blockade();wings();duel(64,.7f);
        nudge(.453f,.346f);
        break;}
    case 22:{
        V center=mix(train(t),court(t).p,.592f);
        // Start on the copied signal. As the screen commits high,
        // widen to catch the cold flight travelling below it.
        float high=1.f-ramp(1.28f,5.42f,a);
        camera(V(-18.77f+7.79f*u,11.93f+7.627f*u,37.4f+21.678f*u),
            center+V(.2f,1.02f,-2.2f)+V(3.1f,9.19f,.33f)*high,
            55.86f+3.46f*u-22.f*high,-6.81f+3.7f*u,1.113f,Y,.011f);
        captain();arks(.689f);blockade();station();wings();
        streams(6400);streams(8192,-1);crossing(1624,.35f);
        spear(1.22f);duel(93,.24f);
        break;}
    case 23:case 24:{
        float b=t-165.291f;
        V p=V(10.682f,7.286f,-9.362f)+V(-.261f,.041f,.086f)*b;
        M m=flight(-5,199.34,-18.f+1.08f*b);
        // The second clock stays seated on Writ across the change of lens.
        V p2=p+V(-1.923f,.091f,-.416f);
        float e=t-171.338f;
        Body x{WRIT,{p2,flight(-4,168,21)}};x.clock=t;
        snap(x,e,212,V(-.064f,.11f,.013f),.59f);
        if(id==23){
            V eye=p+V(2.1f-1.78f*u,.284f-.54f*u,1.732f-.637f*u);
            float carry=ramp(2.25f,5.f,a);
            camera(eye,p+V(.057f-.148f*ease,.075f,.02)+V(-.548f,-.061f,-.069f)*carry,
                   53.f-5.3f*u+17.f*carry,-12.36f+5.6f*u+6.f*carry,1.091f,Y,.052f);
            for(int j=0;j<8;j++){
                float q=b-.086f*j;
                V at=p+V(1.386f*q,.129f+.072f*sinf(j*1.51f),.389f-.427f*q+.078f*j);
                ship(NEEDLE,at,flight(0,17,16.64f+3.77f*j+37.f*ease),.46f,1,j);
                seam(at,p+V(.131f,0,.16f),Y,ICE,.0034f,q,env(q,-1.67,.43,-.13,.093),123);
            }
            nudge(2.29f,.33f);
        }else{
            V q=V(-.103f,.029f,.085f);
            V eye=p+path(V(1.27f,.526f,.943f),V(.174f,.401f,.371f),q,V(-1.497f,-.869f,.384f),u);
            // Sight the valve through the torn boundary of Harrow,
            // then let the advancing edge uncover the discharge.
            eye+=V(.095f,-.023f,-.100f)*env(a,1.2f,1.5f,3.68f,1.45f);
            V aim=p+V(-1.07f-.851f*u,-.181f+.191f*u+.377f*ramp(168.21f,171.38f,t),-.851f+.434f*u);
            camera(eye,aim,75.42f,8.4f-21.46f*u,.829f,Y,.064f);
            vent(x,V(-.799791,.19088,.160447),V(-.50506,-.333731,.795951),e,.249f,692,true);
            chips(p+V(.28,.4,.18),unit(-X-Z),V(-.28,-.076,-.167),a-.573f,.264f,1190,402);
            nudge(3.312f,.371f);
        }
        clockRaid(b);
        Body z{THORN,{p,m}};z.light=1;z.thr=.816f;z.act=1.51f;z.clock=t;
        snap(z,b,4031,V(-.092,.112,-.082),.653f);
        vent(z,V(-.139075,.158607,-.0971499),V(-.0500695,.998746,0),b,.116f,571,true);
        vent(z,V(.190596,.134299,-.026196),V(.979963,-.199181,0),b-.651f,.065f,123);
        wings();blockade();station();conflict(795,.175f);duel(36,.143f);
        break;}
    case 25:{
        V p=train(t);
        camera(p+V(-21.57f+.149f*a,4.63f,22.68f-4.326f*u),p+V(.14f,1.35f,-.7f),
           39.38f-2.141f*u,-6.f+1.82f*u,.979f,Y,.014f);
        arks(.74f);captain();blockade();wings();station();
        Pose m=donor(t);ship(TENDER,m.p,m.r,.578f).temp=.42f;
        conflict(3440,1.06f);duel(239,1.21f);
        V o=carrier(t).p;
        for(int j=0;j<3;j++){
            float d=a-j*1.57f;
            V l=o+V(-.627f+j*.94f,-.136f,-1.02f);
            V g=train(t,j)+V(.025f,.475f,.36f);
            seam(l,g,X,ICE,.021f,t,.638f*env(d,.27f,.673f,3.71f,1.86f),131+j,1);
            flash(g,ICE,.191f,.217f);
        }
        break;}
    case 26:{
        Pose m=donor(t);
        float fracture=t-weir::release;
        V p=m.p;
        camera(m.at(V(1.77f-2.53f*u,1.06f-.28f*u,1.303f+1.68f*ease)),
           m.at(V(.31f-.601f*u,.049f,.212f)),56.19f+7.21f*u,7.1f-17.11f*ease,1.066f,m.r[1],.028f);
        Body h{TENDER,m};h.clock=t;h.thr=.498f;h.temp=.42f+1.1f*ramp(.214f,3.79f,a);
        snap(h,fracture,7871,V(-.058,.057,.134),.721f);
        V outer=m.at(V(-.256,.079,.493898));
        V feed=m.at(V(-.52001,.00675,-.52904));
        float heat=env(a,.314f,3.544f,4.236f,.566f);
        lamp(outer+Y*.133f,FLAME*(heat*3.37f),.546f,true);
        seam(train(t)+V(.76,.37,.46),feed,X,ICE,.016f,a,.721f*heat*ramp(2.941f,2.71f,a),78,1);
        vent(h,V(-.256,.079,.493898),Z,fracture,.268f,156,true);
        vent(h,V(.842,.02,.314822),Z,fracture-.714f,.139f,7142);
        vent(h,V(-.82,-.244385,-.05),V(.009865,-.999951,0),fracture-1.473f,.131f,9178);
        // Failure of the protected return. The automatic isolation follows
        // a second hit, well in advance of the thermal break.
        float struck=t-183.7f;
        V strike(-.473f,.17106f,.36306f);
        V focus=m.at(strike);
        seam(court(t).p,focus,Y,FLAME,.012f,t,env(struck,-.36f,.24f,-.01f,.161f),75,1);
        vent(h,strike,Y,struck,.093f,1177);
        nudge(2.7f,.163f);
        nudge(4.12f,.5f);nudge(4.82f,.197f);
        arks(.55f*(1-ramp(4.11,6.4,a)));wings(1,.68f);blockade();
        conflict(1492,.72f);duel(137,.64f);
        break;}
    case 27:{
        Pose c=court(t);
        V m=c.p;
        camera(m+V(-11.61f,6.27f-.489f*a,11.92f-5.492f*u),m+V(-.82f,.372f-.436f*u,.74f),
            55.2f-11.53f*u,-11.6f+8.9f*u,1.18f,Y,.014f);
        blockade();station();wings(1);
        for(int i=-1;i<=1;i+=2){
            float q=ease*3.83f+.786f;
            V p=m+V(-6.4f+.31f*i,.174f*i+q*i,6.31f);
            ship(WRIT,p,flight(-9,211,3.f-i*7*u),.45f,1,989+i);
        }
        duel(98,1.f-u);conflict(1702,.735f);
        float g=ramp(2.4,6.25,a);
        V d=c.at(V(1.484f,0,0));
        flash(d,FLAME,.35f,g*.361f);lamp(d,FLAME*1.13f*g,.891f);
        break;}
    }
}


inline void Stage::intake(){
    float ease=sc(u);
    switch(id){
    case 28:{
        Pose judge=court(t);
        V p=judge.at(V(1.42,0,0));
        V eye=judge.at(V(5.77f-1.47f*u,.683f-1.2f*u,2.156f-2.67f*u));
        camera(eye,p+judge.r*V(.13f,.051f,-.16f+.16f*ease),55.2f-14.61f*u,-11.41f+16.4f*u,
           .95f-.294f*ramp(2.f,6.3f,a),judge.r[1],.016f);
        blockade();station();wings(1,.47f);
        V lampPos=judge.at(V(1.61f,0,0));
        float fire=env(a,-.4,2.28,3.74,2.91);
        flash(lampPos,FLAME,.21f,fire*.62f);
        lamp(lampPos+judge.r[0]*.067f,FLAME*(fire*3.f+.31f),.693f);
        float scale=env(a,.32f,2.204f,3.97f,1.677f);
        shifts.push_back({lampPos,1.21f,scale,t,judge.r[1],FLAME,1,.31f*scale});
        if(a<4.52)for(int i=0;i<3;i++){
            burstRing(lampPos,judge.r[0],.39f,a-1.667f-.39f*i,BRASS,10*i,.84f);
        }
        intakeField(.77f);
        nudge(2.098f,.154f);nudge(5.55f,.21f);
        break;}
    case 29:{
        V p=throat(t);
        V eye=p+V(-1.767f+3.027f*u,2.614f-.476f*u,11.661f-1.75f*u);
        camera(eye,p+V(.95f-.132f*u,.111f,.517f),54.91f+8.7f*u,5.376f-2.13f*u,.927f,Y,.009f);
        blockade();station();intakeField(.81f);
        V origin=court(t).p;
        for(int j=0;j<4;j++){
            V q=origin+V(-4.46f+2.73f*j,-.867f*j-.231f*a,-4.21f);
            ship(WRIT,q,flight(-19,214,14-6*j),.424f);
        }
        conflict(1264,.74f);drift(433,11,.37f);
        break;}
    case 30:{
        V p=drop(t);
        V q=p+V(-2.62f+.121f*a,.97f+3.21f*ease,-2.041f-.37f*a);
        camera(p+V(-5.25f+4.5f*u,3.461f-.841f*u,12.39f-.621f*u),p+V(1.824f,-.794f,-.32f),
          54.2f+7.2f*u,-4.81f-4.2f*u,1.f);
        haul(false);
        auto &escort=ship(TENDER,q,flight(2.f+27.66f*ease,8+24*u,-32-107.f*ease),.48f+ease*.761f,1,993);
        escort.temp=.826f-.57f*ease;
        Pose z=cast[0].pose;
        V a1=z.at(V(-.52001,.00675,-.52904));
        V a2=escort.at(V(-.161,-.24586,.30160));
        float w=1-ramp(1.51f,4.051f,a);
        seam(a1,a2,X,ICE,.012f,t,w*.63f,751,1);
        V point=z.at(V(.53,.06,.49));
        bubbles(z.p,V(1.83,.68,.764),z.r,unit(point-z.p),a-.027f,.836f,.57f);
        intakeField();station();blockade();wings(1);
        arks(.623f);captain();
        conflict(1698,.61f);duel(68,.713f);
        for(int i=0;i<9;i++){
            V loc=p+V(.54f+.152f*i+.629f*a,1.6f-.477f*a,-.837f+.121f*i);
            ship(PICKET,loc,flight(-17,4,-7.f*i),.79f,1,i);
        }
        break;}
    case 31:{
        V p=drop(t);
        M r=flight(-4.f-21.f*ramp(215,232,t),-3.f-4.f*ramp(220,234,t),3.f-34.f*ramp(221,239,t));
        V eye=p+r*V(-2.15f+2.74f*u,.374f+.381f*u,1.31f+.517f*ease);
        camera(eye,p+r*V(-.567f+.894f*u,.057f,.278f),55.36f+4.671f*u,1.71f+4.1f*u,.942f,r[1],.025f);
        haul(false);intakeField();station();blockade();
        for(int i=0;i<4;i++){
            V pt=p+r*V(.651f-.389f*i,.121f,.397f);
            float age=a-1.774f-i*.921f;
            float peak=env(age,-.066f,.093f,.147f,.931f);
            if(peak>0){
                flash(pt,BRASS,.081f,peak*.79f);
                lamp(pt+Z*.06f,BRASS*peak*3.4f,.21f);
                seam(pt,pt-r[2]*.387f,r[1],BRASS,.0067f,a,peak,23*i,2);
            }
            chips(pt,unit(r[2]+r[1]*.531f),X*.061f,age,.156f,7432+i,114,.114f);
            nudge(1.774f+i*.921f,.079f);
        }
        bubbles(p,V(1.64,.509,.657),r,V(.74,.21,.82),a+.96f,1.f-ramp(1.91,5.1,a),.33f);
        nudge(5.596f,.127f);
        break;}
    case 32:{
        V p=drop(t);
        V eye=p+V(.77f-2.863f*u,2.34f+1.413f*u,4.47f+2.43f*u);
        camera(eye,p+V(.132f+.126f*u,-.16f-.41f*ease,.094f),54.21f+13.4f*u,7.4f-27.2f*u,.938f,Y,.011f);
        haul(false);station();intakeField();blockade();rubble(.51f);
        for(int i=0;i<8;i++){
            float age=a-1.136f*i+.92f;
            V center=drop(t)+V(.632f-.146f*i,.13,-.162);
            chips(center,unit(V(.5f,-.14f,.6f)+V(-.06f*i,.062f*i,0)),
                V(.17f,-.117f,.011f),age,.33f,778+i,89,.173f);
        }
        conflict(772,.38f);
        break;}
    case 33:{
        V p=mouth;
        V eye=p+V(-6.46f+4.31f*u,3.723f-1.771f*u,8.12f-1.471f*u);
        camera(eye,p+V(-1.31f+.687f*u,1.14f-.31f*u,-.063f),61.26f+3.46f*u,13.328f-13.1f*ease,.857f,Y,.013f);
        haul(false);intakeField(.87f);rubble(1.24f);
        station();blockade();
        for(int i=0;i<4;i++){
            float age=a-.621f*i+1.713f;
            chips(drop(233.42f)+V(-.071f*i,-.21f,.53f),unit(V(.71,-.4,.6)),
              V(.372f,-.117,.054),age,.64f,357+i,194,.147f);
        }
        for(int i=0;i<43;i++){
            Seed r(623+i);
            float dt=t-234.51f-i*.116f;
            V center=p+V(-4.07f+.94f*dt,2.641f-.29f*dt,-2.1f)+r.vec()*.381f;
            if(dt<3.17f)ship(NEEDLE,center,flight(-9,11,14.f*i),.672f,1,i).light=ramp(3.09f,1.31f,dt);
        }
        break;}
    case 34:{
        V eye=V(-20.18f+8.132f*u,13.43f-1.11f*u,58.78f-2.366f*u);
        camera(eye,V(23.19f,1.114f,-.048f),60.87f-1.65f*u,-.15f-2.7f*u,1.121f,Y,.004f);
        arks(.67f);captain();blockade();wings();station();intakeField();
        rubble(.917f);conflict(1741,.71f);duel(121,.869f);
        rockfall(V(-1,-6,8),V(.161,-.044,.04),245,20.4f,186,1.76f);
        break;}
    case 35:{
        V p=train(t,1);
        V eye=p+V(-1.92f+2.61f*u,-1.356f+.223f*u,2.826f+.16f*u);
        camera(eye,p+V(.13f+.174f*ease,-.237f,.043f),62.3f-6.8f*u,-5.3f+6.4f*u,.972f,Y,.012f);
        arks();
        float g=1-ramp(2.17f,5.88f,a);
        float f=1-ramp(.14f,4.62f,a);
        V dir=V(.732f,-.761f,1);
        if(g>0)
            bubbles(p,V(1.738f+.236f*f,.526f+.152f*f,.531f+.177f*f),I,dir,a+1.37f,1.133f*g,.881f);
        V origin=p+V(-.274f,-.424f,.417f);
        seam(origin,carrier(t).p+V(-.81,-.744,-.87),X,ICE,.0061f,t,f*.41f,871,1);
        flash(origin,ICE,.147f,env(a,3.86f,.21f,4.071f,.61f)*.147f);
        captain();wings(-1,.7f);blockade();intakeField(.63f);
        break;}
    case 36:{
        Pose z=carrier(t);
        V eye=z.at(V(-5.217f+1.183f*u,1.04f+4.33f*ease,5.97f+2.41f*u));
        camera(eye,z.at(V(.976f-.376f*u,.137f,-.217f)),60.131f+2.38f*u,2.71f+6.7f*u,1.013f,Y,.008f);
        captain();arks();wings();station();blockade();intakeField(.61f);
        drift(228,9.73f,.33f);
        break;}
    }
}


inline void Stage::exchange(){
    float ease=sc(u);
    switch(id){
    case 37:{
        Pose c=carrier(t);
        V eye=c.at(V(-1.744f+.211f*a,-.912f-.147f*u,1.039f+.176f*u));
        V aim=c.at(V(-1.515f+.23f*a,-.584f-.27f*ease,.521f));
        camera(eye,aim,64.7f+12.4f*u,-5.3f+4.19f*u,1.52f,c.r[1],.019f);
        captain();arks();station();blockade();intakeField(.53f);
        for(int i=0;i<8;i++){
            float age=a-2.88f-.748f*i;
            V o=c.at(V(-1.589f+.303425f*i,-.71f,.513f));
            lamp(o,BRASS*(.22f+1.081f*env(age,-.46f,.41f,.021f,.75f)),.316f,false);
        }
        break;}
    case 38:{
        Pose c=carrier(t);
        V eye=c.at(V(-2.97f-2.521f*u,-1.686f-.86f*u,3.717f+2.16f*u));
        camera(eye,c.at(V(-1.024f,-.783f-.156f*u,.026f)),55.6f+4.1f*u,-3.4f+3.63f*u,1.054f,c.r[1],.012f);
        captain();arks();station();blockade();intakeField();wings(1,.47f);
        drift(208,7.31f,.272f);
        break;}
    case 39:{
        Pose z=carrier(t);
        V eye=z.at(V(-5.91f-2.29f*ease,-.496f+1.014f*u,1.827f-2.74f*u));
        camera(eye,z.at(V(-3.593f,.018f,.126f)),66.64f-11.3f*u,-7.36f+14.7f*ease,.821f-.431f*ease,z.r[1],.018f);
        captain();arks();wings(1,.48f);intakeField();station();blockade();
        for(auto &bell:drive::mounts(tr,SOUND,2).bells){
            int i=DryBank::station(bell.lip);
            if(i<0)continue;
            float at=DryBank::cues[i]-279.f;
            V ignition=z.at(bell.lip);
            float heat=env(a,at,.238f,at+.267f,.751f);
            V glint(.61f,.824f,.948f);
            float r=bell.radius;
            flash(ignition,glint,r*.49f,heat*.086f);
            burstRing(ignition,-z.r[0],r*.73f,a-at,glint,211+i,.174f);
            lamp(ignition-z.r[0]*.071f,glint*heat*.185f,r,true);
            nudge(at,i<4?.053f:.21f);
        }
        lit.look.glow=.74f;
        break;}
    case 40:{
        // Keep the uncrewed carrier in silhouette against the upper
        // arc while its lighter contacts continue toward the arks.
        V eye(9.82f+1.54f*u,18.52f+1.47f*u,19.4f+.31f*u);
        camera(eye,V(26.f+.34f*u,-3.48f-.14f*u,-.1f),77.31f-1.43f*u,-16.2f+1.7f*u,1.027f,Y,.011f);
        captain();arks();station();blockade();intakeField();
        wings(-1,.7f);rubble(.78f);conflict(791,.561f);
        for(int j=0;j<5;j++){
            V start=train(t)+V(2.619f-.57f*j,2.76f+j*.19f,.774f*j-1.5f);
            V q=start+V(.114f,.313f,.057f)*a;
            ship(PICKET,q,flight(31.f,8.f,j*.16f),.72f,1,j+34);
        }
        break;}
    case 41:{
        Pose c=carrier(t);
        V center=c.p+c.r*V(1.18f,1.f,.17f);
        V p=center+V(-3.124f+1.39f*u,1.96f+.731f*u,9.91f-.51f*u);
        camera(p,center+V(.42f,.302f,-.364f),68.34f+6.08f*u,
           -22.5f+14.86f*ease,.882f,Y,.023f);
        captain();arks();blockade();station();wings(1,.61f);intakeField();
        float hit=a-1.49f;
        V wound=c.at(V(.41,1.312f,.99f));
        V leader=mix(wound,c.p+V(-2.36,4.174,1.857),ramp(2.35,6.13,a));
        V q=leader-wound;
        V carry=c.p+q;
        float contact=env(a,.31,.83,1.72,.657);
        V source=court(t).at(V(1.46,0,0));
        seam(source,leader,Y,FLAME,.027f,a,1.24f*contact,531,1);
        flash(leader,BRASS,.373f,contact*.61f);
        lamp(leader,ICE*contact*2.62f,.91f);
        float fade=1-ramp(3.45f,6.54f,a);
        if(fade>.001f){
            bubbles(carry,V(4.906,1.761,1.91),c.r,wound-c.p,hit,fade*.811f,.481f);
            shifts.push_back({leader,.991f,contact*.82f,t,c.r[1],ICE,1,contact*.47f});
        }
        for(int i=0;i<516;i++){
            Seed rnd(449+i);
            float phase=rnd.u()*TAU;
            V radial=c.r[0]*cosf(phase)+c.r[2]*sinf(phase);
            V y=leader+radial*(.611f+.094f*hit+.556f*rnd.u())+rnd.vec()*.263f;
            y+=q*(rnd.s()*.27f);
            V d=unit(V(-.77f,2.87f,.6f)+radial);
            smallcraft(y,d,1,t+i,fade*.374f+.43f,i,.91f);
            if(i%56==0)seam(y,leader,c.r[1],ICE,.0053f,a,env(a,2,1.26,3.63,1.15)*.263f,i,1);
        }
        nudge(1.49f,.236f);
        break;}
    case 42:{
        Pose c=carrier(t);
        V eye=c.at(V(1.29f+.357f*u,.891f-.071f*u,.476f-.413f*u));
        camera(eye,mouth+c.r*V(0,-.54f,.16f),76.f+5.7f*u,.91f-3.f*u,.781f-.143f*ease,c.r[1],.022f);
        haul(true);station();intakeField(.92f);rubble(.91f);
        float registered=env(t,306.873f,.127f,307.117f,.52f);
        V forward=c.at(V(4.114f,.121f,.51f));
        if(registered>0){
            burstRing(forward,c.r[0],.78f,t-306.99f,MILK,122);
            flash(forward,BRASS,.615f,.715f*registered);
            lamp(forward-c.r[0]*.177f,MILK*(registered*8.2f),1.342f);
        }
        for(int i=0;i<7;i++){
            float dt=a-6.11f-.219f*i;
            V center=c.at(V(3.522f-.27f*i,.362f,i%2?.507f:-.53f));
            chips(center,c.r[1],V(.24,-.58,.091),dt,.314f,965+i,77,.47f);
        }
        float noise=env(a,4.13f,1.54f,6.8f,1.262f);
        shifts.push_back({c.at(V(3.31,.21,.216)),1.12f,noise*.34f,t,c.r[1],V(1,.62,.167),1,noise*.36f});
        nudge(5.69f,.271f);nudge(6.93f,.318f);
        break;}
    case 43:{
        V eye=mouth+V(-.97f+2.36f*u,4.728f-2.526f*u,14.49f+.217f*u);
        V target=mouth+V(-1.62f+1.17f*u,2.047f-1.76f*ease,.32f);
        camera(eye,target,62.42f-6.45f*u,23.41f-7.53f*u,.818f-.088f*ease,Y,.011f);
        station();haul(true);intakeField(1.027f);rubble(1.06f);
        for(int j=0;j<17;j++){
            float birth=308.42f+j*.418f;
            float age=t-birth;
            V origin=carrier(birth).at(V(3.861f-j*.461f,.016f,j%2?.639f:-.67f));
            V d=unit(mouth-origin);
            chips(origin,unit(d+V(.61,.83,.47)),d*.38f,age,.76f,1987+j,178,.284f);
        }
        break;}
    case 44:{
        float quiet=ramp(317.61f,322.41f,t);
        V eye=V(-8.17f+3.16f*u,-3.1f+1.871f*u,38.14f+1.67f*u);
        camera(eye,V(32.37f,-.782f+.731f*u,-2.23f),63.718f-3.63f*u,-2.91f+1.123f*u,1.237f-.482f*quiet,Y,.007f);
        intakeField();station(quiet);arks();rubble(.61f);wings(1,.413f);blockade();
        for(int j=0;j<21;j++){
            float phase=ramp(318.051f+j*.136f,318.61f+j*.136f,t);
            V dir=rx(.33f*j)*Y;
            V position=anchor+dir*.83f-X*.41f;
            spray.line(position,position+dir*phase*9.63f,ICE*env(t,319,.37f,320.81f,.75f)*.24f,.017f,.56f);
        }
        break;}
    case 45:{
        float up=ramp(323,331.98,t);
        V eye=V(1.814f+20.51f*u,2.054f-1.541f*u,5.41f-6.91f*u);
        V target=mix(train(t)+V(-1.49f,-.313f,.236),anchor+V(.141,0,.936),up*.72f);
        camera(eye,target,62.37f+10.63f*u,-4.61f+5.76f*ease,1.013f-.404f*up,Y,.007f);
        station(1);
        for(int j=0;j<3;j++){
            V p=train(t,j);
            float s=p.x-anchor.x;
            float material=ramp(1.916f,.673f,s);
            M r=rx(.021f*t*(j==1?-1:1)+j*.831f);
            if(material>.005f){
                Body &b=ship(ARK,p,r,.592f,1,j);b.light=material;
            }
            V reflection=V(anchor.x+.167f,2*anchor.y-p.y,anchor.z*.54f-(p.z-anchor.z)*.74f);
            float g=ramp(-12.14f,-2.14f,s);
            if(g>.006f&&s<1.67f){
                V q=reflection+X*((-s+1.76f)*.473f);
                Body &mirror=ship(ARK,q,r*ry(PI),.32f,.64f+.22f*g,10+j);
                mirror.light=g*.39f;
            }
            V q=p-X*s;
            float hit=env(s,-2.94f,2.361f,.942f,1.93f);
            if(hit>.0f){
                flash(q,MILK,.913f,hit*1.46f);
                lamp(q-X*.423f,MILK*5.18f*hit,2.287f);
                burstRing(q,X,.872f,s*.417f+.317f,ICE,778+j,1.37f);
                shifts.push_back({q-X*.671f,3.48f,hit*.49f,t+j,Y,ICE,1,hit*.73f});
            }
        }
        float white=ramp(330.62f,331.97f,t);
        flash(anchor,MILK,5.78f,white*2.47f);
        break;}
    }
}


inline void Stage::receipt(){
    if(id==46){
        sky.arrival=true;
        sky.band=rx(-.42f)*ry(-.918f);
        sky.sun=unit(V(.47f,.145f,-1.f));
        sky.solar=V(1.676f,2.14f,2.819f);
        sky.starlight=.00052f;sky.day=1.09f;
        lit.look.sat=.831f;
        V eye=V(7.467f+.754f*a,1.134f-2.527f*u,-21.103f+.143f*u);
        V target=V(-4.937f+a*1.526f,1.804f+.27f*u,-2.63f);
        camera(eye,target,59.63f-1.47f*u,4.21f-2.9f*u,.571f+u*.152f,Y,.006f);
        anchor=V(-3.124f,1,-2.11);
        ship(GATE,anchor,I,0).act=.672f;
        float power=1-ramp(5.32f,10.78f,a);
        shifts.push_back({anchor,11.631f,power,t,X,V(.62,.76,1),2,power*.671f});
        spray.shell(anchor,X,11.9f,ICE*power,.081f,271);
        flash(anchor,MILK,8.81f,3.4f*expf(-1.738f*a));
        lamp(anchor,V(.866,.918,1)*power*1.24f,7.43f,false);
        for(int j=0;j<3;j++){
            V off=V(-1.73f*j,.11f,-.82f);
            off.y+=j==2?2.974f:j==1?-1.37f:.061f;
            off.z+=j==2?-2.981f:j==1?3.15f:.049f;
            V p=anchor+off+X*(a*1.597f-.55f);
            float q=p.x-anchor.x;
            if(q>-1.64f){
                Body &b=ship(ARK,p,rx(.021f*t*(j==1?-1:1)+j*.831f),.491f,1,j);
                b.light=ramp(-1.61,.92,q);
                float age=q/1.597f;
                V shoot=p-X*q;
                flash(shoot,MILK,1.042f,env(age,-.92f,.473f,.412f,1.142f));
                burstRing(shoot,X,.87f,age+.62f,ICE,875+j);
                if(age<4.f)lamp(shoot+X*.71f,ICE*1.37f*ramp(4,1,age),1.24f,false);
            }
        }
        drift(129,16,.161f);
    }else{
        Pose q=lifter(t,15);
        V p=q.p;
        V eye=p+V(.102f-.192f*u,.097f-.054f*u,.254f+.074f*u);
        camera(eye,p+V(-.044f+.021f*u,.002f,.008f),
             56.31f+5.78f*u,-2.341f-4.71f*u,1.19f,Y,.006f);
        evacuation();
        station();wings(0,.76f);blockade();
        // What remains of a screen reads as the same paired carrier code.
        Seed r(1666);
        for(int i=0;i<419;i++){
            V k=r.vec(),axis=r.dir();
            V loc=p+V(.614f,0,-1.61f)+k*V(2.48f,.978f,1.413f)+axis*(.043f*a);
            float scale=r.range(.011f,.17f);
            ship(i%4==0?SLIVER:SHARD,loc,rot(axis,t*r.range(.037,.129)),0,scale);
        }
        rockfall(p+V(-1.42f,.011f,-4.72f),V(-.012f,-.017f,.011f),144,3.48f,6174,.656f);
        drift(827,.81f,.448f);
    }
}


// Three pre-credit observations. Negative editorial times are confined to
// these shots. The first two cuts are separated by seventeen days.
inline void Stage::preface(){
    float f=sc(u);
    if(id==49){
        V p=cradle+V(-.611f+.341f*a,.78f,.016f);
        M m=rx(-.062f*a);
        V eye=cradle+V(-.915f+.076f*a,.923f+2.428f*u,1.178f+2.386f*u);
        camera(eye,p+V(.53f+.671f*u,.13f,.017f),62.36f+2.16f*f,-4.274f-2.316f*u,1.137f,Y,.009f);
        ship(CRADLE,cradle);ship(PACK,p,m,0).light=.316f;
        V eyelet=p+V(1.602f,0,0);
        ship(EYE,eyelet,m,.0f,.937f).light=.38f;
        for(float s:{1.f,-1.f}){
            V tug=p+V(3.23f,s*1.289f,-.081f);
            ship(WRIT,tug,flight(s*3.14f,8.17f,s*-7.23f),.298f).light=.733f;
            V cleat=tug+V(-.82f,.043f,.153f);
            seam(eyelet,cleat,Y,BRASS,.0054f,a,.517f,113+int(s),1);
            flash(eyelet,BRASS,.171f,.162f);
        }
        lamp(eyelet+V(.18,.124,.197),BRASS,.63f);
        lamp(p+V(-.6f,.283f,.449f),V(.36,.531,.68),1.97f,false);
        station();drift(476,2.193f,.521f);
    }else if(id==50){
        // 28 July. The lens is just above the ring gap. A glancing strike
        // sends the fast branch out on its six-day return.
        float hit=a-3.147f;
        V relative=V(.836528f,-11.731181f,-4.022750f);
        V eye=V(46.194f-7.383f*u,5.91f+2.33f*u,27.23f+1.586f*u);
        V start(104228.939f,-12344.965f,57674.845f);
        V vel(10.3783f,-4.35594f,-19.6879f);
        sky.center=-(start+eye+vel*hit)/60000.f;
        sky.rock=unit(V(-.138f,.28f,-.56f));sky.other=unit(V(-.487,-1,.371));
        V tangent=unit(V(.683,.282,-.702));
        // The moving ridges make contact for about 135 ms. The two
        // emission sites sit just outside the measured surface.
        V wound(5.474f,2.806f,-5.284f);
        V visitor=tangent*10.110f+relative*(hit-.035f);
        V target=V(1.47,1.396,-2.55)+V(1.82,-2.037,-1.261)*u;
        camera(eye,target,58.61f-6.54f*u,6.452f-4.3f*u,.934f-.417f*env(hit,-.024f,.171f,.93f,2.03f),sky.pole,.007f);
        ship(SHEPHERD,O,ry(.07f+.00021f*hit)*rx(.16f),0);
        ship(VISITOR,visitor,rx(.00038f*hit)*rz(.71f),0);
        // Thousands of bodies in the bright gap. The optically thin gaps
        // near the camera are resolved in depth instead of painted on a line.
        Seed r(23117);
        V dir=unit(vel),lateral=unit(start);
        for(int i=0;i<3046;i++){
            V q=lateral*r.range(-94,72)+dir*r.range(-68,68)+sky.pole*(r.s()*.82f);
            if(length(q)<9.39f)continue;
            q+=vel*hit*.00177f;
            float mass=.026f+1.52f*sq(sq(r.u()));
            if(i%5==1)ship(HAIL,q,rot(r.dir(),.12f*t),0,mass);
            else spray.point(q,MILK*(.34f*sq(r.u())),.026f*mass);
        }
        V vent=unit(tangent+unit(relative)*.342f);
        // A fast surface plume and a second, smaller grazing contact.
        // Cold debris continues on both trajectories after the flash.
        if(hit>=0)blast(wound,vent,vent*1.42f,hit,2.39f,22175,true,true,.095f);
        if(hit>=.07f)blast(V(5.64890f,1.94137f,-5.45662f),tangent+unit(relative)*.61f,
                           unit(relative)*2.471f,hit-.07f,1.183f,314,false,true,.095f);
        if(hit>0){
            chips(wound,unit(relative),relative*.78f,hit,1.87f,6228,1066,0,.115f);
            chips(wound,vent,tangent*.724f,hit,2.31f,539,1148,0,.115f);
            for(int i=0;i<627;i++){
                V d=unit(tangent+r.dir()*.872f);
                V q=wound+d*(hit*r.range(.794f,4.726f))+unit(relative)*hit*.868f;
                // A shallow contact shears off a thin surface layer.
                // Decametre clasts are rare in a much finer ejecta curtain.
                float qsize=r.u(),rad=.044f+.559f*sq(cube(qsize));
                auto &s=ship(i%3?SHARD:HAIL,q,rot(r.dir(),hit*r.range(-.94,.93)),0,rad);
                s.temp=1.51f*expf(-hit*.89f);
            }
        }
        nudge(3.23f,.163f);
    }else{
        // A look along one measured leading path, offset by fourteen km
        // from the aperture. The main return is still 4,789 km away.
        V origin=V(-6.95767195f,46.0199409f,42.848046f);
        V velocity=V(1.44951408f,-9.587488f,-8.926679f);
        V p=anchor+origin+velocity*a+V(-14.776f,1.261f,-.381f);
        V n=unit(velocity);
        M course=orient(n,Y);
        V eye=p+course*V(-.152f+.056f*u,.057f-.018f*u,-.048f-.063f*u);
        V aim=p+course*V(.214f,-.023f,.003f+.186f*u);
        camera(eye,aim,66.1f+5.91f*u,14.34f-21.6f*u,1.079f,Y,.014f);
        ship(VISITOR,p,rot(unit(V(.644,.051,.859)),.149f*a)*ry(.884f),0,.01673f);
        for(int j=0;j<1786;j++){
            Seed r(4151+j);
            V v=r.vec();
            float f=(j%3?.572f:6.19f)*(.31f+.926f*r.u());
            V q=p+course*V(.92f+3.27f*v.x,.671f*v.y,.937f*v.z)*f;
            q+=r.vec()*(a*.0277f+.16f);
            if(length2(q-eye)<.026f||length2(q-p)<.021f)continue;
            float radius=.012f+.596f*cube(r.u());
            if(j%3==0)ship(j%2?SHARD:HAIL,q,rot(r.dir(),.33f*t),0,radius);
            else spray.point(q,ICE*.41f,.00173f*radius);
        }
        station();arks();captain();wings(-1,.81f);
        ship(CRADLE,cradle);
    }
}
