#pragma once
#include "build.hpp"
#include "skin.hpp"
#include "gannet.inl"
#include "bay.inl"
#include "deck.inl"
#include "custody.inl"
#include "traction.inl"
#include "gallery.inl"
inline void Build::sounding(){
    // Continuous service keel. Outboard pressure casements keep a 48 m clear trench.
    loft(O,{{-481,0,0,48,92},{-399,0,0,56,101},{-196,0,0,53,79},{88,0,0,41,69},{233,3,0,39,64},{287,7,0,27,60}},IRON);
    block(V(-65,2,0),V(612,94,132),INK);
    for(int i=0;i<9;i++){
        float x=-403+79*i;
        block(V(x,0,0),V(61,103,152),pick(i==7?BONE:STEEL),I,.54);
        if(i<8)block(V(x+38,3,0),V(6,106,158),GRILLE,I,.63f);
    }
    // An exposed row of coupling collars between the forward housings
    cyl(V(231,2,0),35,165,BLACK,I,20);
    for(int i=0;i<7;i++)ring(V(189+i*17,2,0),42,9,8,i==5?COPPER:STEEL,I,24);
    cyl(V(313,2,0),30,5,SEAM,I,24);
    ring(V(317,2,0),25,3,6,COLD,I,32);
    for(float d:{-1.f,1.f}){
        M top=d>0?I:rx(PI);
        // Asymmetric docking forest. A damaged spar is marked in oxide.
        plate(V(-171,d*52,0),299,65,19,top,TITANIUM,7);
        yard(V(-131,d*62,0),166,47,9,top,3,12,STEEL);
        plate(V(52,53*d,0),94,61,12,top,BONE);
        yard(V(130,d*51,0),52,67,8,top,4,6,IRON);
        block(V(-371,d*55,0),V(178,23,159),INK,top,.52);
        grille(V(-379,67*d,0),V(116,6,60),top,20,RADIATOR,BLACK);
        for(int k=0;k<6;k++){
            float x=(k-2.5f)*105-98;
            for(float e:{-1.f,1.f}){
                plate(V(x,55*d,54*e),94,26,9,top,k%4==0?STEEL:IRON);
                box(V(x+4,d*60,54*e),V(36,1,2),k%2?ORANGE:SEAM);
                if(rich)stem(V(x-22,d*60,54*e),Y*d,12+9*r.u(),.57);
            }
        }
        gun(V(-202,d*68,0),top,1.72f,COLD,true);
        gun(V(45,d*60,0),top,1.32f,COLD,true);
        for(int i=0;i<3;i++)engine(V(-499,-20+20*i,66*d),10,BLUE);
    }
    engine(V(-501,0,0),32,BLUE,I,36);
    for(float s:{-1.f,1.f}){
        M side=rx(PI*.5f*s);
        // twin redoubt and prow. The long recessed slot is the real launch road.
        loft(V(0,0,s*85),{{-463,-3,15*s,43,37},{-380,0,21*s,58,48},{-299,-5,15*s,56,44},{-15,-7,2*s,37,29},{151,-3,-2*s,38,27},{228,-1,-5*s,51,38},{418,5,-14*s,43,32},{485,13,-20*s,34,28},{509,22,-22*s,19,17}},INK);
        // massive aft engine rooms
        block(V(-385,1,106*s),V(184,105,84),IRON,I,.58);
        plate(V(-369,3,145*s),181,68,13,side,BONE,5);
        yard(V(-387,1,152*s),134,56,6,side,4,15,STEEL);
        for(float y:{-24.f,24.f}){
            engine(V(-498,y,106*s),23,BLUE,I,24);
        }
        for(float d:{-1.f,1.f}){
            M top=d>0?I:rx(PI);
            // deep paired launch hoods along the long flank, a recognisable ragged edge
            loft(V(0,d*27,s*100),{{-316,4,d*s*6,19,37},{-272,6,d*s*3,22,38},{-109,6,-2*d*s,16,31},{121,0,-8*d*s,13,26},{195,0,-9*d*s,22,29}},pick(d>0?BONE:TITANIUM),top);
            plate(V(-233,52*d,98*s),125,59,17,top,STEEL,4);
            plate(V(-115,49*d,93*s),98,51,13,top,BONE,2);
            grille(V(-215,61*d,105*s),V(65,4,26),top,14,IRON);
            plate(V(-373,54*d,108*s),161,51,17,top,BONE,4);
            for(int j=0;j<6;j++){
                float x=-286+72*j;
                float zz=s*(130-j*2.27f);
                V p(x,d*(24-1.14f*j),zz);
                block(p,V(68,29,24),pick(j==1?BONE:j==4?TITANIUM:STEEL),I,.27);
                if(j==1||j==4)box(p+Z*(12.35f*s),V(19,26,.8),j==1?ORANGE:WHITE);
                yard(p+Z*(12.2f*s),48,16,3,side,2,5,STEEL);
                box(p+V(-5,-10*d,12.55f*s),V(43,1.2,1),j%4?SEAM:COLD);
                if(j<5&&rich)pipe({p+V(-32,11*d,7*s),p+V(-26,18*d,7*s),p+V(23,18*d,7*s),p+V(29,10*d,7*s)},1.6f,IRON);
            }
            yard(V(-18,d*44,86*s),202,42,8,top,3,15,STEEL);
            // stepped prow caps
            plate(V(204,47*d,78*s),127,70,20,top,TITANIUM,3);
            plate(V(301,48*d,77*s),59,61,17,top,BONE,3);
            plate(V(364,44*d+5,73*s),61,52,17,top,STEEL,3);
            plate(V(431,37*d+9,68*s),67,47,13,top,BONE,2);
            yard(V(199,d*58,80*s),102,54,7,top,4,13,IRON);
            yard(V(297,d*57,80*s),47,49,6,top,4,5,STEEL);
            if(d>0)gun(V(363,59,72*s),top,.85f,COLD,false);
            if(rich){
                for(int j=0;j<9;j++)stem(V(-330-j*8,62*d,91*s),Y*d,6+(j%4)*3,.43);
                for(int j=0;j<5;j++)rod(V(445,18*d+9+j*3,s*77),V(476,18*d+9+j*3,s*77),.88f,STEEL);
            }
        }
        // continuous aircraft recess and its moving shutters
        box(V(-84,0,112*s),V(409,16,11),SEAM);
        for(int i=0;i<12;i++){
            float x=-272+i*34;
            V p(x,0,(123-i*.82f)*s);
            box(p,V(31,13,5),BLACK);
            box(p+Z*(2.61f*s),V(23,9,.3),GRILLE);
            for(int d:{-1,1}){
                box(p+V(0,d*4.8f,3*s),V(25,.65,1.65),i%4==0?AMBER:COLD);
                if(rich)for(int j=0;j<4;j++)box(p+V(-12+j*7,d*5.1f,4.7f*s),V(.5,2.4,4),BONE);
            }
            box(p+V(-15.5,0,3*s),V(2.2,21,16),IRON);
        }
        // rolled armor layered over the long side of the forks, faded bands
        for(int j=0;j<3;j++){
            float x=197+j*92;
            V q(x,j*3,s*(113-j*5));
            plate(q,87,78-6*j,13,side,j?BONE:WHITE,4);
            if(j==0){
                box(q+V(-18,0,7.23f*s),V(13,66,1),ORANGE);
                box(q+V(-7,0,7.23f*s),V(3.2,66,1),ORANGE);
            }
            grille(q+V(15,-18.5,7.4f*s),V(34,2,7),side,9,IRON);
            if(j==1)gun(q+Z*(7.f*s),side,1.2f,COLD,true);
            if(j!=1)yard(q+Z*(7.f*s)+Y*9.f,32,26,4,side,3,5,STEEL);
        }
        plate(V(455,12,95*s),63,52,10,side,STEEL,4);
        box(V(457,18,100.4*s),V(39,1.3,1),COLD);
        box(V(493,24,63*s),V(14,17,35),BLACK);
        box(V(509.6,24,63*s),V(2,3,23),COLD);
        for(int k=0;k<4;k++){
            V d(501,8+k*8,64*s);
            block(d,V(24,6,37),k%2?TITANIUM:IRON);
            box(d+X*12.1f,V(1,1,28),k==1?COLD:SEAM);
        }
        for(int j=0;j<3;j++){
            V p(473,3+j*8,52*s);
            rod(p,p+X*(42.f+6*r.s()),1.24,STEEL);
        }
        // hanging spars with hot slats, visibly separated from the plate by a truss
        for(int i=0;i<2;i++){
            V a(-275+i*198,-46,119*s);
            M B=rx(.39f*s);
            bar(a+V(-44,17,-22*s),a+V(-32,-12.2f,31*s),6,6,STEEL);
            bar(a+V(44,17,-22*s),a+V(32,-12.2f,31*s),6,6,STEEL);
            V b=a+V(0,-12,31*s);
            truss(b,145,13,2.2,B,15);
            for(int k=0;k<12;k++){
                V c=b+B*V((k-5.5f)*12,-3,8*s);
                box(c,V(10,4,29),BLACK,B);
                box(c+B[2]*(s*14.5f),V(8,2,.67f),i?FURNACE:IRON,B);
                if(rich)grille(c+B[1]*2.f,V(9,.65f,23),B,6,IRON,RADIATOR);
            }
        }
        // evacuation rail, eight lifters per side
        for(int i=0;i<8;i++){
            V c(-185+i*37,-45,66*s);
            box(c,V(29,21,16),IRON);
            box(c-Y*11.f,V(18,2,6),COPPER);
        }
    }
    // offset navigation tower and clock comb
    for(int i=0;i<3;i++){
        plate(V(-285+i*6,66+i*7,26),79-i*17,31-i*7,9,I,i==2?BONE:IRON,3);
        yard(V(-278+i*6,67+i*7,42-i*3.5f),51-i*11,5,2,rx(PI*.5),1,7,TITANIUM);
    }
    for(int i=0;i<6;i++)stem(V(-295+6*i,81,24),Y,i%2?13:26,.95);
    for(auto c:{V(162,49,-28),V(227,45,42),V(404,42,-60)})stem(c,Y,24,1.47);
}
inline void Build::support(int id){
    bool heavy=id==TENDER; bool little=id==NEEDLE;
    // The fast family has a continuous chisel and two longer independent nacelles.
    loft(O,{{-430,10,0,39,72},{-270,9,0,69,100},{48,0,0,57,83},{320,4,0,31,47},{511,21,0,12,18}},little?TITANIUM:IRON);
    plate(V(-155,55,0),404,107,33,I,heavy?STEEL:BONE,7);
    plate(V(102,38,0),251,83,34,I,little?INK:TITANIUM,6);
    if(!little){
        yard(V(57,56,0),179,69,11,I,4,12);
        if(heavy)gun(V(-174,76,0),I,2.37,COLD,true);
        gun(V(221,48,0),I,1.45,COLD,false);
        for(int k=0;k<12;k++)stem(V(-296+k*6,73,-27),Y,12+22*r.u(),1);
    }
    engine(V(-450,0,0),41,BLUE);
    for(float s:{-1.f,1.f}){
        M side=rx(s*PI*.5f);
        if(little){
            loft(O,{{-524,-19,355*s,8,11},{-489,-10,312*s,23,47},{-150,9,192*s,43,102},{95,6,89*s,32,67},{263,-4,43*s,18,22}},IRON);
            loft(O,{{-493,18,218*s,28,49},{-214,22,209*s,34,54},{25,19,171*s,26,36},{211,32,89*s,13,26}},BONE);
            plate(V(-245,52,213*s),277,52,12,I,BLACK,3);
            if(rich)block(V(-345,61,213*s),V(16,7,44),ORANGE);
            else box(V(-345,61,213*s),V(16,7,44),ORANGE);
            engine(V(-504,13,219*s),31,BLUE,I,12);
            block(V(84,-49,87*s),V(399,18,33),IRON);
            box(V(245,-43,104*s),V(38,6,5),COLD);
            continue;
        }
        if(heavy){
            // Heat wings and clipped cargo blocks
            block(V(-128,-9,s*128),V(532,96,88),STEEL);
            for(int j=0;j<5;j++){
                V c(-338+j*102,7,s*147);
                plate(c,94,90,53,side,j%4==0?BONE:IRON,4);
                yard(c+side[1]*27.f,84,72,8,side,4,9,STEEL);
                plate(c+Y*57.f,96,50,21,I,j==1?ORANGE:TITANIUM);
                grille(c+Y*68.f,V(65,3,43),I,11,RADIATOR);
            }
            gun(V(-244,8,178*s),side,1.88,COLD,false);
            engine(V(-424,-6,s*118),41,BLUE);
        }else{
            loft(O,{{-412,-1,s*99,42,30},{-250,9,s*106,66,44},{125,8,s*86,32,26},{362,8,s*68,19,17},{488,20,s*57,12,10}},TITANIUM);
            engine(V(-425,0,s*96),26,BLUE);
            yard(V(-238,14,148*s),104,66,7,side,3,9,IRON);
            grille(V(-187,63,102*s),V(152,6,47),I,20,IRON);
        }
        for(int j=0;j<4;j++){
            V a(j*92-128,-36,72*s);block(a,V(78,57,66),pick(j==2?BONE:STEEL));
            if(!heavy||j==3)yard(a+Z*(s*33),72,44,6,side,3,7,IRON);
            grille(a-Y*30.f,V(57,6,45),rx(PI),12);
        }
        plate(V(289,8,54*s),205,51,24,side,BONE,5);
        box(V(255,6,67*s),V(24,43,3),ORANGE);
        box(V(369,8,67*s),V(30,2.3,3),COLD);
        for(int j=0;j<4;j++)stem(V(348,j*7,57*s),X,128-j*12,1.6);
    }
}
inline void Build::civilian(int id){
    if(id==POD){
        loft(O,{{-435,0,0,111,86,.7},{-302,0,0,150,152,.53},{192,0,0,146,157,.57},{399,-13,0,117,134,.38},{486,-39,0,68,66,.6}},BONE);
        for(int j=0;j<2;j++){
            float x=j?215:-241;
            block(V(x,0,0),V(69,313,327),j?ORANGE:INK,I,.57);
            block(V(x+22,0,0),V(7,317,332),AMBER,I,.57);
        }
        for(float d:{-1.f,1.f}){
            for(float e:{-1.f,1.f}){
                block(V(-274,74*d,126*e),V(381,109,96),IRON);
                engine(V(-488,74*d,123*e),42,EMBER,I,16);
            }
            V c(0,0,150*d);M side=rx(d*PI*.5f);
            plate(c,331,176,35,side,WHITE,3);
            box(c+V(54,-14,20*d),V(126,58,9),SEAM);
            box(c+V(54,-14,26*d),V(111,12,6),AMBER);
        }
        grille(V(0,152,0),V(265,23,102),I,20,IRON);
        cyl(V(431,-28,0),76,137,IRON,I,rich?48:12,.74);
        if(rich){
            // The forward repeater has an amber annulus around a recessed
            // lens. The steel lip still ends at station 504 on the nose.
            V p(0,-28,0);
            turn(p,I,48,{{476,57,BLACK},{478,66,TITANIUM},{486,66,BONE},
                {490,63,IRON},{490,56,INK},{499,56,STEEL},{503,52,COPPER},
                {504,49,TITANIUM},{504,43,BLACK},{500,40,AMBER},
                {500,23,BLACK},{502,22,IRON},{502,18,GLASS},
                {503,13,GLASS},{503.5f,6,AMBER}});
            cyl(p+X*503.f,6.1f,1.3f,AMBER,I,20);
            for(int j=0;j<8;j++){
                M A=rx((j+.5f)*TAU/8);
                box(p+A*V(496,54,0),V(15,8,8),j%2?STEEL:ORANGE,A);
                box(p+A*V(500.8f,32,0),V(1.8f,20,2.5f),INK,A);
            }
        }else cyl(V(500,-28,0),42,8,AMBER,I,12);
        return;
    }
    // Each transport is a train of three sealed bright districts surrounding a dark spine.
    cyl(O,59,980,INK,I,24);
    cyl(V(-400,0,0),88,142,IRON,I,16);
    for(int i=0;i<3;i++){
        float x=-234+230*i;
        cyl(V(x,0,0),126,187,STEEL,I,32);
        ring(V(x,0,0),145,25,93,WHITE,I,48);
        for(float dir:{-1.f,1.f}){
            ring(V(x+dir*96,0,0),118,28,21,IRON,I,40);
            ring(V(x+dir*87,0,0),130,21,6,ORANGE,I,48);
            ring(V(x+dir*72,0,0),140,23,15,BONE,I,48);
            ring(V(x+dir*60,0,0),143,19,8,BLACK,I,48);
            ring(V(x+dir*58.5,0,0),145,21,2.6,AMBER,I,64);
        }
        for(int j=0;j<20;j++){
            M b=rx(TAU*j/20);
            V p=b*V(x,141,0);
            if(j%5==0){
                block(p,V(178,21,39),INK,b);
                yard(p+b[1]*10.8f,160,35,6,b,3,11,STEEL,AMBER);
                box(p+b*V(-34,13.5,17),V(89,1.2,1.2),AMBER,b);
                box(p+b*V(0,15,-17),V(110,1.2,1.2),AMBER,b);
                continue;
            }
            plate(p,95,43,16,b,(i+j)%7?WHITE:BONE,3);
            for(float k:{-1.f,1.f}){
                plate(p+b[0]*k*68.f-b[1]*3.2f,23,41,11,b,(j%5==1)?ORANGE:WHITE,2);
                if(fine){
                    block(p+b*V(88*k,-11,0),V(18,11,29),pick(TITANIUM),b);
                    box(p+b*V(27*k,9.35,10),V(3,1,11),IRON,b);
                }
            }
            if(j%5==3){
                box(p+b[1]*8.8f,V(19,1.1,38),ORANGE,b);
                if(rich)yard(p+b[1]*9.3f,14,24,2,b,2,3,ORANGE,AMBER);
            }else if(j%3==0&&rich)grille(p+b*V(-21,9,-5),V(11,2,19),b,5,TITANIUM);
        }
        // The service bands turn slowly, independent of the sleeping blocks.
        if(fine)motor(i==1?COUNTER:COIL,i==1?-.042:.031,V(x,0,0));
        ring(V(x+112,0,0),107,35,13,BLACK,I,40);
        for(int j=0;j<12;j++){
            M b=rx(TAU*j/12);
            block(b*V(x+112,104,0),V(17,34,38),j%3?STEEL:TITANIUM,b);
            box(b*V(x+112,122,0),V(6,2,23),AMBER,b);
        }
        stat();
    }
    // Service and propulsion packages
    for(int j=0;j<8;j++){
        M a=rx(TAU*j/8);
        block(a*V(-406,88,0),V(154,66,60),TITANIUM,a);
        engine(a*V(-493,83,0),26,EMBER,a,16);
        grille(a*V(-411,122,0),V(99,5,44),a,11,RADIATOR);
        block(a*V(405,89,0),V(110,35,68),j%2?TITANIUM:WHITE,a);
        yard(a*V(398,108,0),80,58,8,a,3,7,STEEL,AMBER);
        if(j%2)stem(a*V(445,89,0),X,67,2.1f);
    }
    cyl(V(394,0,0),99,121,STEEL,I,24,.77);
    ring(V(435,0,0),93,18,16,WHITE,I,36);
    cyl(V(463,0,0),81,56,BONE,I,24,.73);
    ring(V(484,0,0),68,17,20,ORANGE,I,32);
    cyl(V(493,0,0),46,22,SEAM,I,24);
    ring(V(506,0,0),43,7,9,AMBER,I,32);
    engine(V(-506,0,0),47,BLUE,I,28);
}
inline void Build::tall(int id){
    bool judge=id==JUDGE;
    bool fighter=id==RAZOR;
    bool fast=id==THORN||fighter;
    int trim=fast?RUST:COPPER;
    // A forward-leaning array of black planes hangs from the field socket.
    for(float s:{-1.f,1.f}){
        M b=M(s*Y,-X,s*Z);
        if(judge){
            loft(O,{{78,-5,0,147,88,.48f},{146,15,0,181,112,.48f},{269,20,0,139,77,.31f},{401,-39,0,95,47,.32f},{507,-90,0,32,26,.65f}},BLACK,b);
            loft(O,{{165,-134,0,64,89},{230,-147,0,59,72},{359,-158,0,29,54},{464,-177,0,6,12}},INK,b);
            loft(O,{{106,172,0,36,38},{197,180,0,41,37},{293,154,0,16,18},{385,123,0,4,5}},IRON,b);
        }else if(id==WRIT){
            loft(O,{{30,-12,0,281,62},{137,-23,0,302,101},{260,-89,0,206,73},{356,-177,0,123,32},{414,-242,0,36,12}},IRON,b);
            loft(O,{{96,-235,0,82,80},{220,-257,0,83,61},{352,-292,0,49,48},{472,-314,0,12,26}},BLACK,b);
        }else if(id==THORN){
            loft(O,{{35,0,0,162,81},{120,-44,0,192,136},{184,-106,0,173,112},{322,-187,0,116,58},{511,-350,0,31,13}},BLACK,b);
            loft(O,{{45,83,0,167,93},{210,143,0,126,65},{299,172,0,24,21}},IRON,b);
        }else{
            loft(O,{{48,-25,0,246,132},{179,82,0,175,99},{415,132,0,74,38},{512,169,0,12,12}},IRON,b);
            loft(O,{{49,-209,0,95,88},{180,-257,0,89,56},{350,-347,0,31,22},{424,-390,0,7,4}},RUST,b);
        }
        for(float d:{-1.f,1.f}){
            M side=rx(d*.5f*PI);
            if(fighter){
                block(V(-69,114*s,106*d),V(381,62,63),BLACK);
                box(V(96,128*s,140*d),V(41,6,5),RED);
                continue;
            }
            // Fitted overhanging teeth leaving a black through-line to the socket
            float q=judge?1:id==WRIT?1.45f:1.06f;
            V p(-53*q,154*s,102*d);
            block(p,V(190*q,81,46),pick(IRON),I,.59);
            yard(p+Z*(23.2f*d),159*q,62,11,side,4,12,BLACK,RED);
            for(int i=0;i<(judge?6:4);i++){
                float x=(judge?(-98+i*12):id==WRIT?(-153+26*i):(-110+35*i));
                float h=222+i*41;
                float w=judge?92-10*i:109-12*i;
                V c(x,h*s,w*d);
                float l=(judge?268-i*29:id==WRIT?343-i*47:177-i*33);
                M A=rz(s*(.085f+i*.018f));
                // Swept armored book leaves
                loft(c,{{-.49f*l,0,0,14,8},{-.38f*l,0,0,20,14},{.26f*l,0,0,17,15},{.52f*l,5*s,0,9,8}},pick(i%5==0?IRON:INK,.18),A);
                if(fine){
                    plate(c+Z*(15*d),l*.52f,29,5,A*side,i==3?IRON:BLACK,4);
                    box(c+A*V(-l*.145f,16*s,14*d),V(l*.58f,2.1f,3.1f),i==0?trim:SEAM,A);
                    box(c+A*V(.173f*l,-17*s,16*d),V(l*.22,1.1,1.4),i==1?RED:trim,A);
                    if(i%2==0)yard(c+A*V(-.332f*l,0,13*d),l*.135f,24,5,A*side,3,3,GRILLE,RED);
                }
            }
            for(int k=0;k<3;k++){
                V c(judge?131+k*39:101+k*58,s*(judge?173:114),d*(73-k*6));
                block(c,V(39,judge?157:109,35),pick(k==1?trim:INK),I,.38f);
                grille(c+Z*(18*d),V(24,5,judge?139:95),side,4,IRON,k?BLACK:RADIATOR);
            }
            // thermal comb runs the full height of each vane. No hardware floats.
            for(int j=0;j<(judge?6:4);j++){
                float x=judge?-98+j*12:id==WRIT?-153+26*j:-110+35*j;
                V root(x,222+41*j,judge?92-10*j:109-12*j);
                root.y*=s; root.z*=d;
                bar(root,V(judge?6:100,root.y,0),21,21,IRON);
                if(j>0)bar(root,root+V(-14,-45*s,10*d),19,17,BLACK);
            }
            bar(V(196,154*s,0),V(168,117*s,0),65,48,INK);
            // cold shroud rails and point beacons
            if(judge){
                V u=V(11,389*s,40*d);
                pipe({u,u+V(37,32*s,-12*d),u+V(103,85*s,-19*d)},4.3,trim);
                box(u+V(103,85*s,-19*d),V(5,3,4),RED);
                for(int j=0;j<3;j++)stem(V(92+9*j,231*s,74*d),s*Y,71-11*j,1.65);
                gun(V(-36,196*s,136*d),side,1.4f,RED,judge&&d>0);
            }
        }
        if(!fighter){
            block(V(judge?-102:-128,s*158,0),V(judge?197:358,141,123),INK);
            for(int a=0;a<3;a++){
                V c(judge?-50+a*49:82+a*39,267*s,0);
                bar(c,c+V(51,132*s,0),54,14,COPPER,Z);
            }
            // Back of line propulsion faces. Forward-facing groups are bound to a common clock.
            for(int j=0;j<4;j++){
                float h=111+j*44;
                V p(judge?-203.f:id==WRIT?-318.f:-185.f,h*s,0);
                block(p+X*38.f,V(95,55,98),IRON);
                engine(p-Z*23.f,19,EMBER,I,16);
                engine(p+Z*23.f,19,EMBER,I,16);
            }
            for(int i=0;i<4;i++){
                V p((judge?177:206)+i*31,s*(121-i*13),0);
                block(p,V(47,65,147-i*22),i==2?trim:BLACK);
                yard(p-X*24.f,106-i*18,48,8,M(Z,-X,-Y),3,6,IRON,RED);
                if(rich)port(p+X*26.f,I,46,103-i*22,3.8f,trim,i%2?RED:RADIATOR,i==3?5:3);
                else box(p+X*24.f,V(4,40,99-i*22),i%2?RED:RADIATOR);
            }
            if(judge)for(int i=0;i<3;i++){
                plate(V(81+i*19,(439+i*21)*s,0),49,58-i*9,18,I,INK,2);
                box(V(107+i*19,(446+i*21)*s,0),V(9,2,47-i*9),i==1?RED:COPPER);
            }
        }
    }
    if(fighter){
        block(V(-36,0,0),V(676,173,272),BLACK,I,.68);
        block(V(210,0,0),V(518,77,123),COPPER);
        box(V(415,0,0),V(154,32,137),RED);
        for(float s:{-1.f,1.f})engine(V(-416,s*54,0),54,EMBER,I,12);
        return;
    }
    for(float d:{-1.f,1.f}){
        block(V(-136,0,d*78),V(244,192,69),INK,I,.6);
        block(V(-97,0,d*94),V(116,206,64),IRON,I,.48);
        yard(V(-101,0,d*126.5),101,185,13,rx(PI*.5f*d),8,10,BLACK,RED);
        if(judge)for(int j=0;j<4;j++)plate(V(-99,0,d*136)+X*(j*26.f-39),21,143,11,rx(PI*.5*d),j==2?COPPER:INK,2);
        engine(V(-274,0,d*65),39,EMBER);
    }
    block(V(-188,0,0),V(146,201,127),IRON);
    ring(V(34,0,0),125,35,246,IRON,I,40);
    ring(V(142,0,0),135,49,50,BLACK,I,64);
    cyl(V(-38,0,0),95,14,SEAM,I,48);
    ring(V(87,0,0),91,9,5,RED,I,48);
    cyl(V(-12,0,0),25,42,EMBER,I,20);
    for(int k=0;k<2;k++){
        if(fine)motor(k==0?COIL:COUNTER,k==0?.092:-.164,V(179+40*k,0,0));
        V c(179+40*k,0,0);
        ring(c,104-24*k,16,19,COPPER,I,60);
        ring(c+X*11.f,96-24*k,3,6,k?EMBER:RED,I,64);
        for(int i=0;i<16;i++){
            M b=rx(TAU*i/16);
            block(c+b[1]*(112.f-24.f*k),V(47,26,19),i%4==0?RUST:BLACK,b);
            box(c+b*V(24,113-24*k,0),V(1.6,16,3),RED,b);
        }
        stat();
    }
}

inline void Build::gate(){
    // The aperture has three very different depths, plus the measuring arms.
    // Structural spokes are fixed. Only the balance drum and two fields turn.
    for(float s:{-1.f,1.f}){
        V o=X*(21.f*s);
        ring(o,448,13,8,INK,I,256);
        ring(o,450,4,9,TITANIUM,I,224);
        ring(o,438,2.4,10,AMBER,I,256);
        ring(o,417,6,11,STEEL,I,224);
        ring(o,411,1.5,9,HALO,I,256);
    }
    for(int i=0;i<24;i++){
        float t=i*TAU/24.f;
        M b=rx(t);
        bool tower=i%3==0;
        V center=b*V(0,441,0);
        float span=.107f;
        ring(O,474,tower?57:32,48,i%3?IRON:BLACK,I,12,t-span,t+span);
        ring(O,477,9,55,i%4?STEEL:BONE,I,12,t-span+.01f,t+span-.01f);
        for(float d:{-1.f,1.f}){
            V q=b*V(31*d,454,0);
            M B=b*rz(-d*PI*.5f);
            plate(q,37,81,12,B,(i+1)%3?TITANIUM:IRON,4);
            if(i%3==1||tower)yard(q+B[1]*6.f,31,69,6,B,6,4,IRON,AMBER);
            for(int k=0;k<5;k++){
                V a=b*V(5*d,436,18*k-36);
                box(a,V(44,35,9),pick(IRON),b);
                box(a+X*(23*d),V(3,19,5),k==0?AMBER:COPPER,b);
            }
            if(tower){
                V p=b*V(41*d,405,0);
                block(p,V(23,119,45),BLACK,b);
                block(p-b[1]*19.f,V(27,102,23),BONE,b);
                block(p-b[1]*70.f,V(23,21,25),STEEL,b);
                box(p-b[1]*81.f,V(19,4,18),ARC,b);
                for(float side:{-1.f,1.f})bar(p+b[2]*(38*side)+b[1]*37.f,p+b[2]*(8*side)-b[1]*36.f,5,7,STEEL,X);
                for(int k=0;k<3;k++)box(p+b*V(14*d,-23,k*7-7),V(2,35,2),k==1?COLD:COPPER,b);
            }
        }
        if(tower){
            block(center+b[1]*23.f,V(83,71,77),INK,b);
            block(center+b[1]*44.f,V(59,24,61),BONE,b);
            yard(center+b[1]*55.5f,50,55,9,b,5,5,IRON);
            for(int j=0;j<7;j++)stem(center+b*V(j*6-18,54,16),b[1],19+7*r.s(),.92);
        }else{
            for(float z:{-1.f,1.f})truss(center+b[1]*38.f+b[2]*(26*z),66,13,1.4f,b,10);
        }
        if(fine)for(int j=0;j<9;j++){
            V a=b*V((j%2?12:-12),393,10*j-40);
            bar(a,a+b[1]*36.f,5,5,STEEL,X);
        }
    }
    for(int k=0;k<2;k++){
        if(fine)motor(k?COUNTER:COIL,k?-.019:.013);
        V c=V(k?13:-13,0,0);
        float a=k?374:397;
        ring(c,a,8,8,INK,I,256);
        ring(c,a-5,2,9,k?ARC:AMBER,I,256);
        for(int j=0;j<96;j++){
            M b=rx(TAU*j/96+(k?.1:0));
            V p=c+b[1]*a;
            block(p,V(j%4?16:29,15,18),j%4?STEEL:BONE,b);
            box(p-b[1]*8.f,V(13,2,8),j%4?QUIET:ARC,b);
            if(j%4==0)box(p+b[1]*8.f,V(22,6,14),COPPER,b);
        }
        stat();
    }
}
inline void Build::dock(){
    // vacant ice yoke. Broken U hoop and a row of mechanical clamps
    for(float x:{-337.f,0.f,337.f}){
        ring(X*x,434,57,47,IRON,I,42,PI*.38f,PI*1.62f);
        ring(X*x,384,12,62,TITANIUM,I,42,PI*.38f,PI*1.62f);
        ring(X*x,431,11,63,ORANGE,I,42,PI*.4f,PI*1.6f);
        for(int i=0;i<13;i++){
            M b=rx(PI*(.4+.1*i));
            V p=b*V(x,418,0);
            block(p,V(104,58,77),i%2?STEEL:BONE,b);
            yard(p+b[1]*29.f,87,65,12,b,4,6);
            for(float d:{-1.f,1.f}){
                V q=p+X*(57*d);
                plate(q,65,48,15,b*rz(-d*PI*.5f),INK);
                box(q+X*(d*8.f),V(4,5,41),i%2?AMBER:STEEL,b);
            }
            if(i%3==0){
                block(p-b[1]*52.f,V(81,69,65),BLACK,b);
                block(p-b[1]*76.f,V(127,28,72),STEEL,b);
                grille(p-b[1]*92.f,V(111,6,67),b*rx(PI),18,BLACK);
                for(float d:{-1.f,1.f})box(p-b[1]*94.f+b[2]*d*34.f,V(119,2,3),AMBER,b);
            }
        }
    }
    for(float s:{-1.f,1.f}){
        M b=rx(s*PI*.42f);
        for(float d:{-1.f,1.f})truss(b*V(0,412,22*d),824,41,8,b,30);
        for(int j=0;j<4;j++){
            float x=-199+133*j;
            plate(b*V(x,443,0),104,64,32,b,STEEL,6);
            grille(b*V(x,460,0),V(72,7,52),b,14);
        }
        block(V(0,-417,71*s),V(819,55,63),STEEL);
        yard(V(0,-388,71*s),757,60,15,I,3,23,IRON);
    }
}
inline void Build::debris(int id){
    if(id==PACK||id==SHEPHERD||id==VISITOR)archive(id);else if(id>=SLAT0){
        int u=id-SLAT0;
        // Six tapered telescoping panels per radial cassette. Travel is real,
        // along separate planes. Their inner seam runs warm until the release.
        float z0=std::max(.7f,u*131.f);
        float z1=(u+1)*131.f;
        loft(O,{{-500,0,0,24,z0,.01f},{500,0,0,24,z1,.01f}},pick(BLACK,.21),rz(PI*.5f));
        for(float s:{-1.f,1.f}){
            V a=V(0,-489,s*(z0+3));
            V b=V(0,495,s*(z1-9));
            bar(a,b,10,67,IRON,Z);
            if(u>0)bar(a-X*31.f,b-X*31.f,4,.62f,SEAM,Z);
        }
        for(int j=0;j<5;j++){
            float f=(j+.5f)/5.f;
            float width=mix(z0,z1,f);
            V c=V(-26,1000*(f-.5f),0);
            block(c,V(5,182,1.81f*width),pick(INK),I,.18);
            if(fine){
                grille(c-X*3.1f,V(166,3,1.47f*width),M(Y,-X,Z),9,INK,GRILLE);
                bar(c+V(-3,95,width*.91),c+V(-3,95,-width*.91),7,5,TITANIUM,Z);
            }
        }
        float length=1.89f*z1;
        block(V(0,459,0),V(93,67,length),IRON);
        box(V(-48,459,0),V(4,14,length*.935f),u==3?COPPER:GRILLE);
        if(u==3||u==0)box(V(-50,459,0),V(4,4,length*.81f),AMBER);
        if(rich){
            for(int j=0;j<(u+1)*5;j++){
                V c(-47,465,r.range(-.38,.38)*length);
                box(c,V(4,61,5),STEEL);
            }
        }
    }else if(id==SHUTTER){
        // Shroud of the ballast berth. Clamped in vacuum, pulled vertically.
        block(O,V(67,473,981),IRON);
        M basis=M(Z,-X,-Y);
        for(int j=0;j<12;j++){
            float x=(j-5.5f)*81.1f;
            plate(V(-33,-5,x),79,459,7,basis,j%4?INK:IRON,5);
            for(int k=0;k<5;k++){
                V p(-41,(k-2)*86,x+3);
                plate(p,62,78,5,basis,(j+k)%7==1?STEEL:BLACK,3);
                if((j+k)%4==0)grille(p-X*4.f,V(51,3,62),basis,8,STEEL,GRILLE);
                if((j+2*k)%5==0)yard(p-X*3.f,48,58,4,basis,4,6,IRON,AMBER);
            }
            V c(-38,-205,x);
            block(c,V(35,49,64),j%3?STEEL:BONE);
            box(c-X*18.f,V(1.07f,25,49),ORANGE);
            box(c-X*19.1f,V(1.21f,1.8,40),AMBER);
        }
        for(float d:{-1.f,1.f})box(V(-41,5,d*481),V(24,438,17),BLACK);
    }else if(id==LIP){
        block(O,V(900,167,56),STEEL);
        M b=M(X,Z,-Y);
        plate(V(0,0,28),861,142,16,b,INK,7);
        for(float s:{-1.f,1.f})box(V(s*297,2,38),V(77,131,6),ORANGE);
        box(V(0,69,42),V(836,7,3),SEAM);
        grille(V(1,0,36),V(324,9,93),b,13,IRON);
    }else if(id==EYE){
        // Detachable tow eye. Two safety rings and insulated return blocks.
        for(int i=0;i<2;i++){
            if(fine)motor(i?COIL:COUNTER,i?.79f:-.51f,O);
            float x=i?231.f:-219.f;
            ring(X*x,491,72,141,STEEL,I,76);
            ring(X*x,413,22,99,COPPER,I,64);
            ring(X*x,407,11,119,AMBER,I,64);
            for(int j=0;j<16;j++){
                M b=rx(j*PI/8);
                V c=b*V(x,441,0);
                block(c,V(201,117,127),pick(INK),b);
                box(c+b*V(101,0,0),V(5,27,112),j%3?GRILLE:AMBER,b);
            }
            stat();
        }
        for(int j=0;j<8;j++){
            M b=rx(j*PI/4);
            V c=b*V(0,431,0);
            block(c,V(354,91,82),pick(IRON),b);
            box(c+b*V(0,49,0),V(367,5,43),COPPER,b);
        }
    }else if(id==RELAY){
        for(int i=0;i<3;i++){
            M a=rx(TAU*i/3);
            block(a*V(0,253,0),V(950,101,168),STEEL,a);
            box(a*V(0,306,0),V(612,36,156),BONE,a);
            engine(a*V(-438,260,0),56,EMBER,a,12);
        }
        cyl(O,104,709,IRON);ring(O,302,76,122,BLACK);cyl(V(337,0,0),64,93,AMBER);
    }else if(id==SLIVER){
        plate(O,991,255,88,I,STEEL,6);
        yard(Y*49.f,847,217,42,I,4,11,IRON,AMBER);
        for(int j=0;j<4;j++)bar(V(-500+j*66,0,-121),V(-609+j*59,-80,131),13,21,IRON);
    }else{
        int nx=rich?32:10,ny=rich?20:7;
        V a=r.dir(),b=r.dir();
        for(int i=0;i<=ny;++i)for(int j=0;j<nx;j++){
            float ph=PI*i/ny,th=TAU*j/nx;
            V n=V(cosf(th)*sinf(ph),cosf(ph),sinf(th)*sinf(ph));
            float rad=480+53*sinf(dot(n,a)*6)+37*cosf(dot(n,b)*8)+(i&&i<ny?31*r.s():0);
            V p=n*rad;
            m().push(p);
        }
        for(int i=0;i<ny;i++)for(int j=0;j<nx;j++){
            int a=i*nx+j,b=i*nx+(j+1)%nx;
            m().quad(a,a+nx,b+nx,b,pick(id==HAIL?FROST:STONE,.33));
        }
    }
}

// Production hardware in the original sketch coordinates. These fittings
// bridge existing assemblies. Build them after the plate layout, so neither
// fasteners nor curved glass inherit another layer of randomly sized armor.
inline void Build::fittings(int id){
    stat();
    if(id==SOUND)for(float s:{-1.f,1.f}){
        // A pair of supply and return pipes follow the step in the forward
        // deck, held on saddles above an open girder inside each fork.
        for(int j=0;j<2;j++){
            float z=s*(46+j*3.7f);
            pipe({V(204,52,z),V(214,61,z),V(365,61,z),V(383,56,z),
                V(438,56,z),V(446,50,z)},j?1.03f:1.44f,j?STEEL:TITANIUM,12);
        }
        for(int j=0;j<9;j++){
            float x=220+j*24.f,y=j<7?61:56;
            if(j==6)continue;
            block(V(x,y-2.7f,48*s),V(3.5,6.6,9),j==3?ORANGE:IRON);
            box(V(x,y+1.46f,48*s),V(2.8,1.1,8),STEEL);
        }
        truss(V(307,43,44*s),186,11,1.45f,I,17,STEEL);
        truss(V(359,21,32*s),146,13,1.32f,I,14,TITANIUM);
        for(int j=0;j<5;j++){
            V u(218+j*45,43,44*s);
            bar(u,u+V(0,-9,15*s),3,4,IRON);
            bar(u,u+V(0,10,6*s),2,2,TITANIUM);
            if(j>1){
                bar(u,u+V(0,-28,-12*s),2.5,2.5,STEEL);
                box(u+V(0,-23,-12.6f*s),V(8,1,1.6),QUIET);
            }
        }
        // The ranging head has a recessed optic, an off-axis feed and a
        // triangulated stand. It sits outside the projector's travel.
        V mast(316,56.5f,94*s);
        cyl(mast+Y*2.f,5.25f,6,IRON,orient(Y),20,.81f);
        cyl(mast+Y*6.f,3.4f,8,STEEL,orient(Y),16,.8f);
        for(float side:{-1.f,1.f})rod(mast+V(6*side,-1,0),mast+Y*9.f,.61f,TITANIUM,10);
        V head=mast+Y*12.4f;
        M A=orient(s>0?V(.68,.51,.63):V(.96,.18,-.12));
        turn(head,A,28,{{-4.2,1.2,BLACK},{-3.7,4.5,IRON},{-1.3,6.3,BONE},
            {.7,7.2,TITANIUM},{1.05,7.2,STEEL},{1.05,6.55,IRON},
            {-.31,5.85,GLASS},{-1.19,4.54,GLASS},{-1.96,2.67,BLACK},{-2.1,.5,STEEL}});
        cyl(head+A[0]*2.5f,.58f,9,TITANIUM,A,10);
        cyl(head+A[0]*6.7f,1.26f,1.87f,INK,A,14,.8f);
        for(int j=0;j<3;j++){
            M B=A*rx(j*TAU/3);
            rod(head+B*V(.76,6.79,0),head+A[0]*6.4f,.17f,STEEL);
        }
        // Spine power bus below the line of the masts. The crossovers
        // disappear into the shoulders instead of ending in open space.
        for(int j=0;j<4;j++){
            float x=-355+105*j;
            pipe({V(x,j>1?38:53,71*s),V(x+6,64,71*s),V(x+19,66,68*s),
                  V(x+80,66,68*s),V(x+87,58,72*s),V(x+88,j>1?37:46,72*s)},1.65f,STEEL,12);
            for(int i=0;i<4;i++){
                V q(x+21+18*i,63,68*s);
                block(q,V(3,9,8),i==3?TITANIUM:IRON);
                bar(q,q-V(0,8,8*s),2.6,2.6,STEEL);
            }
        }
        truss(V(-14,48,106*s),161,8.9f,1.3f,I,16,TITANIUM);
        for(int j=0;j<2;j++){
            float z=(104+3.8f*j)*s;
            pipe({V(-99,45,z),V(-82,56,z),V(56,56,z),V(74,38,z)},
                j?1.12f:1.48f,j?COPPER:TITANIUM,10);
        }
        for(int k=0;k<7;k++){
            V p(-77+21*k,51,106*s);
            block(p,V(3.3,12.7,8.3),k==3?ORANGE:STEEL);
            bar(p,p+V(-4,-12,-6*s),2.2,2.6,IRON);
        }
        // Feed lines tie the isolated rings of engines to the aft bulkhead.
        for(float d:{-1.f,1.f}){
            pipe({V(-475,37*d,105*s),V(-488,44*d,93*s),V(-489,44*d,49*s),
                V(-485,33*d,29*s),V(-475,26*d,29*s)},2.49f,TITANIUM,12);
            truss(V(-484,37*d,65*s),48,8.5f,1.15f,M(Z,Y,-X),7);
        }
    }
    if(id==TENDER)for(float s:{-1.f,1.f}){
        // Header along the outer edges of the five heat exchangers, with
        // flexible risers at the ends. Each hot bank is isolated on two
        // journals. Light can pass through the spaces below the upper faces.
        pipe({V(-385,24,159*s),V(-374,51,182*s),V(109,51,182*s),
            V(119,24,162*s)},3.18f,STEEL,14);
        for(int j=0;j<5;j++){
            float x=-338+j*102;
            for(float d:{-1.f,1.f}){
                V p(x+37.5f*d,51,171*s);
                cyl(p+Z*(6*s),6.5f,15,IRON,orient(s*Z),16);
                cyl(p+Z*(14*s),4.35f,3.4f,TITANIUM,orient(s*Z),12);
                pipe({p+V(0,0,12*s),p+V(0,18,12*s),p+V(0,27,-1*s),
                      p+V(0,27,-41*s),p+V(0,18,-46*s)},1.7f,d>0?TITANIUM:COPPER,10);
                bar(p+V(-17*d,-12,4*s),p+V(0,14,4*s),4,5,STEEL);
                box(p+V(0,25,-24*s),V(7,4.5,6),IRON);
            }
            for(int k=0;k<2;k++){
                V q(x,77.4f,(138+19*k)*s);
                box(q,V(70,1.23,1.31),INK);
            }
            truss(V(x,62.4f,173*s),68,12,1.7f,I,6,STEEL);
            for(int k=0;k<3;k++)
                box(V(x+21*k-21,51,182*s),V(4,9,8),k?INK:ORANGE);
        }
    }
    if(id==NEEDLE)gannetFittings();
    if(id==POD)for(float s:{-1.f,1.f}){
        M side(s*Z,Y,-X*s);
        // Split thermal shutters protect the two bar repeaters. The strips
        // themselves retain their original size, color and blink clock.
        port(V(54,-14,178.8f*s),side,59,132,7,STEEL);
        for(int j=0;j<4;j++){
            V q(-8+41*j,-14,174*s);
            for(float d:{-1.f,1.f})box(q+Y*(19*d),V(5,18,7),j%3?IRON:BONE);
        }
        // Recessed ranging optics in each sloping cheek.
        M b=orient(V(.114f,0,s));
        port(V(321,4,152*s),b,49,97,12,TITANIUM,GLASS,1);
        for(float d:{-1.f,1.f}){
            V a(215,78*d,158*s);
            block(a,V(24,38,24),d>0?STEEL:IRON);
            pipe({a,a+V(29,0,7*s),V(359,57*d-10,144*s),V(389,43*d-14,122*s)},4.4f,STEEL,10);
            rod(V(-178,90*d,141*s),V(195,90*d,141*s),4.1f,INK,10);
        }
    }
    if(id==POD){
        // The conical shoulder joins the octagonal pressure hull to the
        // circular repeater casting. Leave the pilot lamp clear at its center.
        turn(-Y*27.f,I,48,{{427,100,IRON},{435,110,STEEL},{442,110,BONE},
            {449,106,BONE},{470,90,TITANIUM},{477,85,IRON},
            {482,79,BLACK},{482,63,STEEL}});
        for(int j=0;j<8;j++){
            M A=rx(j*TAU/8);
            V q=-Y*27.f+A*V(454,102,0);
            box(q,V(23,5,14),j%2?IRON:STEEL,A*rz(-.59f));
        }
    }
    if(id==ARK)for(int i=0;i<3;i++){
        float x=-234+230*i;
        for(int j=0;j<20;j++){
            M A=rx(j*TAU/20);
            if(j%5==0){
                // Open service spines separate neighboring pressure sectors.
                for(float d:{-1.f,1.f}){
                    V p=A*V(x,154,14*d);
                    rod(p-X*79.f,p+X*79.f,1.04f,TITANIUM,10);
                    for(int k=0;k<5;k++)
                        box(p+X*(37.f*(k-2)),V(3,5.6,4),k%2?STEEL:INK,A);
                }
            }else{
                // The amber circuit passes through insulated clamps at the
                // ends of each ceramic jacket. Its course remains continuous.
                for(float d:{-1.f,1.f}){
                    V u=A*V(x+d*58.5f,145.5f,(j%2?12:-12));
                    box(u,V(14,4.9,4.3),INK,A);
                    cover(u+A[1]*2.5f,V(8,1.8,5),j%4?STEEL:TITANIUM,A);
                }
            }
            if(j%5==2||j%5==4){
                // Individual dark panes interrupt the broad ceramic jacket.
                // Small warm sources are staggered in the return jamb.
                V p=A*V(x+3,151.6f,-9);
                port(p,M(A[1],X,-A[2]),61,6.8f,3.5f,STEEL,GLASS,7);
                for(int k=0;k<8;k++)if((k+i+j)%3==0)
                    box(p+A*V(7.34f*(k-3.5f),-.99,1.9f),V(3.9,.77,.59),AMBER,A);
            }
        }
    }
    if(id==JUDGE||id==WRIT||id==THORN){
        // The twin irises spin independently. All the metalwork attached
        // to a wheel lives on that same mesh and follows its existing axle.
        turn(O,I,96,{{150,132,IRON},{160,132,COPPER},{167,129,STEEL},
            {169,127,INK},{169,123,BLACK},{166,121,RUST}});
        for(int k=0;k<2;k++){
            part=int(out.parts.size())-2+k;
            float r=112-24*k;
            V p(179+40*k,0,0);
            for(int j=0;j<16;j++){
                M b=rx(j*TAU/16);
                V q=p+b[1]*r;
                for(float d:{-1.f,1.f}){
                    V c=q+b*V(22,0,d*6.4f);
                    cyl(c,1.83f,4.8f,STEEL,b,12,.83f);
                    cyl(c+X*2.5f,1.07f,.62f,SEAM,b,8);
                    box(q+b*V(8,13,d*6),V(19,2,3),j%4?IRON:COPPER,b);
                }
                V u=q+b*V(0,12,0);
                pipe({u-X*15.f,u-X*7.f+b[1]*3.3f,u+X*8.f+b[1]*3.3f,u+X*16.f},1.35f,COPPER,8);
            }
        }
        stat();
    }
}

// These attachments refer to measured firing corridors in metres, after
// the artistic hull has been fitted. The deployed covers are separate actors.
inline void Build::hardpoints(int id){
    stat();
    int start=m().p.size();
    if(id==SOUND){
        for(float s:{-1.f,1.f}){
            M side=rx(PI*.5f*s);
            for(int j=0;j<12;j++){
                float x=-2302+278.854f*j;
                V center(x,-74.872f,s*1001.f);
                block(center,V(255,152,321),pick(IRON),I,.18f);
                for(float v:{-1.f,1.f}){
                    block(center+V(0,v*63.f,s*151.f),V(237,36,40),pick(j%4==0?BONE:STEEL),I,.21f);
                    block(center+V(118.f*v,0,s*146.f),V(16,116,46),pick(TITANIUM),I,.14f);
                    if(fine){
                        V p=center+V(0,v*63.f,s*172.f);
                        plate(p,188,22,4,side,j%5==0?RUST:INK,5);
                        box(p+Z*(s*2.29f),V(74,.91,2),v>0&&j%5==0?COLD:GRILLE);
                    }
                }
                V exit=center+Z*(s*162.f);
                box(exit,V(213,91,5),BLACK);
                if(rich){
                    // Dark recessed cradle, with nested throat, anchored
                    // roller paths and high-contrast alignment bars.
                    box(exit+Z*(s*3.5f),V(189,1,71),Paint(SEAM,.36f),side);
                    for(int r=0;r<3;r++){
                        float x0=85.f+3.8f*r,y0=28.f+r*3.41f;
                        V c=exit+Z*(s*(4.6f+2.72f*r));
                        for(float d:{-1.f,1.f}){
                            V h=c+V(0,y0*d,0);
                            box(h,V(2.f*(x0-5.4f),1.4f,4.9f),r==2?IRON:BLACK);
                            box(c+V(d*x0,0,0),V(1.52f,2.f*(y0-5.4f),4.9f),r==2?STEEL:BLACK);
                            for(float e:{-1.f,1.f}){
                                V a=c+V(x0*e,(y0-6.4f)*d,0);
                                V b=c+V((x0-6.4f)*e,y0*d,0);
                                bar(a,b,4.8f,1.35f,STEEL,Z);
                                box(h+V(e*39.f,0,1.04f*s),V(4.7f,2.f,3.86f),COPPER);
                            }
                        }
                    }
                    for(int k:{-1,1})for(int f=0;f<3;f++){
                        V base=exit+V((k*36.f)+(f-1)*5.28f,-28.f,6.72f*s);
                        box(base,V(2.32f,1.57f,12.7f),f==1?ORANGE:STEEL);
                    }
                }else grille(exit+Z*5.f*s,V(189,5,71),side,12,GRILLE,SEAM);
                if(fine)for(float v:{-1.f,1.f}){
                    box(exit+V(v*95.f,0,9*s),V(1.39,65,2),AMBER);
                    for(int a=0;a<4;a++)
                        box(exit+V(-79.f+a*49.f,v*36.f,9*s),V(34,1.34,1),j%2?COLD:TITANIUM);
                }
            }
            for(int j=0;j<8;j++){
                V p(-1589.f+303.425f*j,-491.f,507.f*s);
                block(p,V(94,57,49),BLACK);
                for(float e:{-1.f,1.f}){
                    block(p+X*(36.f*e),V(18,61,62),COPPER);
                    box(p+V(36.f*e,-30,32*s),V(8,1.21,2),AMBER);
                }
            }
        }
    }else{
        for(int i=0;i<16;i++){
            int j=i/2;float side=i%2?1.f:-1.f;
            float y=side*(823+199*j);
            V c(1661,y,0);
            block(c,V(223,164,257),pick(BLACK));
            bar(V(721.f,y+side*134,0),c-X*48.f,76,48,INK,Z);
            bar(V(593,y,0),c-X*63.f,94,64,IRON,Z);
            for(float s:{-1.f,1.f}){
                V slot(1773,y,s*82);
                box(slot,V(7,117,73),GRILLE);
                for(float e:{-1.f,1.f})
                    box(slot+V(5.f,e*51.f,0),V(2,3.6,69),j%3?RUST:RED);
                if(fine){
                    for(int k=0;k<7;k++)box(slot+V(5,-44.f+k*14.6f,0),V(1.7,9,63),BLACK);
                    box(slot+V(-41,0,s*46),V(79,101,5),j%3?INK:COPPER);
                }
            }
        }
    }
    for(int i=start;i<int(m().p.size());i++)m().p[i]*=.001f;
    m().limits();
}

#include "noise.hpp"
// The reserve is a single cold frame. A two-point-four kilometre column
// sits inside an insulated conductor with a single bronze towing eye.
inline void Build::archive(int id){
    if(id==PACK){
        cyl(O,82.673f,2400,FROST,I,rich?144:58);
        for(float s:{1.f,-1.f}){
            M e=s==1?I:ry(PI);
            cyl(X*s*1245.f,138,86,INK,e,64,.879f);
            ring(X*s*1204.f,161,43,39,IRON,e,72);
            cyl(X*s*1311.f,83,79,STEEL,e,56,.66f);
            cyl(X*s*1372.f,76,53,BLACK,e,56);
            ring(X*s*1414.f,67,38,41,COPPER,e,52);
            ring(X*s*1437.f,49,8,41,AMBER,e,52);
            for(int i=0;i<19;i++){
                M ang=rx(i*TAU/19.f);
                V c=ang*Y;
                bar(c*97.f+X*(s*1296),c*55.f+X*(s*1399),15,18,IRON,c);
            }
        }
        for(int j=0;j<13;j++){
            V p=X*((j-6)*197.f);
            bool heavy=(j%3==0);
            float radius=heavy?189.5f:135.f;
            ring(p,radius,heavy?66:18,heavy?36:19,IRON,I,64);
            ring(p,radius+1,7,heavy?13:6,heavy?TITANIUM:COPPER,I,64);
            ring(p,radius-30,12,26,STEEL,I,64);
            ring(p,103,28,47,BLACK,I,64);
            for(int i=0;i<16;i++){
                M m=rx(i*TAU/16.f);
                V c=p+m[1]*102.f;
                block(c,V(28,64,21),pick(STEEL),m);
                if(heavy&&fine){
                    V q=p+m[1]*164.f;
                    block(q,V(89,43,43),pick(i%3?INK:BONE),m);
                    box(q+m[1]*22.1f,V(67,2,19),RUST,m);
                    if(i%2==0)box(q+m[1]*23.15f,V(44,2,3),AMBER,m);
                }
            }
        }
        for(int j=0;j<12;++j){
            M b=rx(j*PI/6.f);
            V u=b[1];
            bar(u*143.f-X*1228.f,u*143.f+X*1228.f,8.4f,19,IRON,u);
            for(int k=0;k<24;k++){
                V p=u*148.f+X*((k-11.5f)*99.f);
                box(p,V(89,9,11),pick(TITANIUM),b);
                if(j%2==0)box(p+b[1]*6.f,V(61,2,3),j%4==0?QUIET:COPPER,b);
                if(fine){
                    M a=rx((j+1)*PI/6.f);
                    V end=a[1]*143.f+X*((k-11.f)*99.f);
                    bar(p-X*51.f,end,3.52f,4.2f,STEEL,Y);
                }
            }
        }
        return;
    }
    // An impact-scarred small moon and an oblique visitor. Each pit has a
    // raised rim, interior slope and buried floor. Sample true surface relief.
    int nx=rich?448:fine?208:72,ny=nx/2;
    struct Pit{V n;float l,w,d;};
    vector<Pit> pits;
    for(int j=0;j<146;j++){
        float radius=.013f+.184f*cube(r.u());
        pits.push_back({r.dir(),radius,r.range(.07,.23),r.range(.11,.36)});
    }
    V shift=r.vec()*71.f;
    bool rough=id==VISITOR;
    for(int i=0;i<=ny;i++)for(int j=0;j<nx;j++){
        float ph=PI*i/ny,th=TAU*j/nx;
        V n=V(cosf(th)*sinf(ph),cosf(ph),sinf(th)*sinf(ph));
        float rad=1+(rough?.28f:.183f)*(fb3(n*2.79f+shift,5)+.344f*fb3(n*14.7f+shift,3));
        for(auto &e:pits){
            float d=length2(n-e.n);
            if(d>2.13f*sq(e.l))continue;
            float f=sqrtf(d)/e.l;
            rad+=e.l*(.064f*expf(-sq((f-.962f)/e.w))-e.d*ramp(.91f,.286f,f));
        }
        m().push(n*(rad*500.f));
    }
    for(int i=0;i<ny;i++)for(int j=0;j<nx;j++){
        int k=i*nx+j,l=i*nx+(j+1)%nx;
        float frost=n3(m().p[k]*.014f);
        int color=frost>.736f?FROST:STONE;
        m().quad(k,k+nx,l+nx,l,Paint(color,(.62f+.71f*frost)*r.range(.933,1.064)));
    }
}

