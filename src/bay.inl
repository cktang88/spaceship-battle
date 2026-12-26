#pragma once

// The lower edge of each twin service gallery is a 558 m bridge. The bay
// alignment comes from the launch rails. Model the fittings in metres and
// transform them back into sketch space, preserving the existing ship datum.
inline void Build::apron(int id){
    // Exterior material families use the existing shader indices. A BONE
    // panel is a pale SiC face. INK and BLACK mark carbon composite backs
    // and labyrinths. STEEL and TITANIUM indicate the darker cermet edging
    // and bearing liners. Exposed moving parts stay local to release and
    // optical guidance. The bulk energy store and working coolant remain
    // inside. These fittings take no credit in the main radiator budget.
    if(!rich||(id!=SOUND&&id!=LIP))return;
    stat();
    V low(1e10f),high(-1e10f);
    for(auto &mesh:out.parts){
        mesh.limits();
        low=glm::min(low,mesh.lo);
        high=glm::max(high,mesh.hi);
    }
    V mid=(low+high)*.5f,factor=bounds[id]*1000.f/(high-low);
    size_t start=m().p.size();
    Seed pr(272511);
    auto metal=[&](int mat,float span=.17f){return Paint(mat,1+pr.s()*span);};
    // An extruded lip with sloped ends and narrow lands on both sides.
    // Unlike a solid panel, it catches a highlight above a deep black return.
    auto seal=[&](V p,float w,float h,float depth,float rim,int mat){
        float a=w*.5f,b=h*.5f,c=std::min(b*.52f,rim*1.2f);
        int old=-1;
        auto loop=[&](float inset,float z,int paint){
            int k=m().p.size();
            float x=a-inset,y=b-inset;
            float q=std::min(y*.42f,c*.73f);
            for(V2 pt:{V2(-x+q,-y),V2(x-q,-y),V2(x,-y+q),V2(x,y-q),V2(x-q,y),V2(-x+q,y),V2(-x,y-q),V2(-x,-y+q)})
                m().push(p+V(pt.x,pt.y,z));
            if(old>=0)for(int i=0;i<8;++i){int j=(i+1)%8;m().quad(old+i,old+j,k+j,k+i,paint);}
            old=k;
        };
        loop(0,-depth,IRON);
        loop(0,-rim*.21f,IRON);
        loop(rim*.25f,0,mat);
        loop(rim*.78f,0,mat);
        loop(rim,-depth*.48f,STEEL);
        loop(rim,-depth,INK);
    };
    auto vent=[&](V p,float w,float h,float depth,int n,bool vertical,int finish){
        float rim=std::min(h,w)*.083f;
        box(p-Z*(depth*.68f),V(w*.96f,h*.96f,depth*.57f),SEAM);
        seal(p,w,h,depth,rim,finish);
        float length=(vertical?h:w)-rim*1.62f;
        float pitch=((vertical?w:h)-rim*2)/n;
        M axis=(vertical?rz(.5f*PI):I)*rx(vertical?.48f:-.48f);
        for(int j=0;j<n;j++){
            V pos=p+(vertical?X:Y)*((j+.5f-.5f*n)*pitch)-Z*(depth*.23f);
            box(pos,V(length,.16f*pitch,.62f*depth),metal(j%4?IRON:STEEL),axis);
            if(j%2==0)box(pos+axis[2]*(.294f*depth),V(length,.19f*pitch,.043f*depth),metal(STEEL),axis);
        }
        if(w>40)box(p+Z*.12f,V(.017f*w,h,depth*.18f),TITANIUM);
    };
    // The sockets on the field locks have a stepped ceramic dust seal.
    auto hub=[&](V p,float d,M basis,int n,int finish){
        turn(p,basis,n,{{-d*.74f,d*.89f,INK},{-d*.17f,d,STEEL},{0,d,finish},
            {d*.15f,d*.83f,finish},{d*.15f,d*.67f,IRON},{d*.09f,d*.62f,SEAM},
            {d*.09f,d*.49f,TITANIUM},{d*.21f,d*.42f,IRON},{d*.21f,d*.11f,INK}});
    };
    M outboard=M(Z,X,Y);
    // Lightweight standoff shell. The four-metre apparent edge is the
    // folded return over an empty gap. Its core is clear of the underlying
    // bearing. The two skins are separated by black, vented carbon webs.
    auto visor=[&](V p,float w,float h,float sweep,float depth,M B,Paint face){
        constexpr int n=8;
        int prev=-1;
        auto loop=[&](float x,float y,float rise,float taper,int paint){
            float c=std::min(.24f*y,.25f*x);
            int k=m().p.size();
            for(V2 a:{V2(-x+c,-y),V2(x-c,-y),V2(x,-y+c),V2(x,y-c),
                      V2(x-c,y),V2(-x+c,y),V2(-x,y-c),V2(-x,-y+c)}){
                // A bevel on the leading corner allows the adjacent section
                // to come away independently after a local hit.
                float l=a.x*(1.f-taper*sat(-a.y/y));
                float z=rise+.5f*depth*(a.y/y);
                m().push(p+B*V(l+sweep*a.y/y,a.y,z));
            }
            if(prev>=0)for(int i=0;i<n;i++){
                int j=(i+1)%n;
                m().quad(prev+i,prev+j,k+j,k+i,paint);
            }
            prev=k;
        };
        loop(w*.48f,h*.47f,-depth,.13f,INK);
        loop(w*.50f,h*.5f,-depth*.33f,.08f,INK);
        loop(w*.49f,h*.477f,.0f,.07f,STEEL);
        loop(w*.46f,h*.409f,depth*.23f,.046f,face.m);
        for(int j=1;j<n-1;j++)m().tri(prev,prev+j,prev+j+1,face);
    };
    if(id==LIP){
        // Folding leaf. Preserve both mating planes and the guide rail
        // envelope. Recess the inner casting to accept three real vent banks.
        for(V &v:m().p){
            float u=(v.z-low.z)/(high.z-low.z);
            v.z=low.z+u*(high.z-low.z)*.664f;
        }
        block(V(0,0,2.32),V(185,33.1,3.15),IRON,I,.48f);
        seal(V(0,0,5.94),187.8f,34.4f,4.35f,1.63f,STEEL);
        vent(V(0,0,6.12f),77.2f,21.6f,2.9f,21,true,STEEL);
        for(float d:{-1.f,1.f}){
            vent(V(63*d,0,5.52f),25,17.7f,2.4f,8,true,IRON);
            block(V(44.1f*d,0,4.75f),V(8.9,25,2.1),d>0?RUST:TITANIUM);
            for(float e:{-1.f,1.f}){
                hub(V(d*44.2f,e*8.45f,5.7f),1.89f,outboard,8,STEEL);
                box(V(1.3f,e*14.29f,5.1f),V(164.2,1.88,1.3),BLACK);
                for(int k=0;k<10;k++)
                    box(V((k-4.5f)*16.5f,e*14.29f,5.94f),V(11.42,.77f,.77f),TITANIUM);
                for(int k=0;k<15;k++){
                    V p=V((k-7.f)*11.7f,e*16.44f,6.17f);
                    cyl(p,.46f,.47f,BLACK,outboard,6);
                }
            }
            // Sloped, interlocking leaf guards. The centre groove remains
            // visible only from a low angle above the release plane.
            visor(V(d*43.f,-.8f,6.78f),87.8f,19.16f,d*4.2f,1.84f,I,metal(IRON));
            visor(V(d*42.7f,2.18f,7.71f),83.6f,14.55f,d*4.7f,1.77f,I,metal(d>0?STEEL:TITANIUM));
            box(V(d*45.f,3.f,8.34f),V(54,1.3,.81f),INK);
            // Buried reluctance pivots. Only capped bearing ends and the
            // contactless guides are exposed between the laminated cheeks.
            V c(d*83.48f,0,4.73f);
            hub(c,5.42f,outboard,18,STEEL);
            visor(c+Z*1.02f,13.8f,12.52f,.51f,.68f,I,metal(INK));
            for(float e:{1.f,-1.f}){
                visor(V(d*22.1f,10.72f*e,5.52f),43,3.76f,d*.88f,.81f,I,metal(INK));
                visor(V(d*62.f,10.72f*e,5.53f),31,4.51f,d*.84f,.90f,I,metal(STEEL));
            }
            for(int j=0;j<6;j++)cyl(c+V(3.95f*sinf(TAU*j/6),3.95f*cosf(TAU*j/6),.85),.59f,.87f,IRON,outboard,6);
            for(float e:{-1.f,1.f}){
                V p=V(d*91.73f,e*12.f,5.07f);
                bar(p,c,1.55f,3.02f,metal(IRON),Y);
                hub(p,2.36f,outboard,9,TITANIUM);
                box(V(d*88.12f,e*15.84f,5.87f),V(3.51,1.54,1.26),STEEL);
                cyl(V(d*62.f,e*10.86f,5.17f),.463f,27.8f,metal(COPPER),I,7);
            }
        }
    }else{
        // Both galleries share one template. Reverse the winding on the far
        // flank to keep the exterior surface normals and rolled edges intact.
        for(float side:{1.f,-1.f}){
            size_t begin=m().p.size(),tri=m().t.size();
            constexpr float pitch=278.854f;
            for(int lane=0;lane<12;lane++){
                float x=-2302.f+pitch*lane;
                // Each door sweeps ±95 m by ±84 m. The shielded guide drives
                // run on the outside of this box, never across the launch axis.
                for(float s:{-1.f,1.f}){
                    V a=V(x+112.8f*s,0,1179.7f);
                    V b=V(x+101.9f*s,0,1196.4f);
                    block(a,V(24,151,44),metal(IRON),I,.46f);
                    block(b,V(8.5,134,11.6),metal(STEEL),I,.39f);
                    V rail=b-X*(s*3.66f)+Z*4.f;
                    rod(rail-Y*62.f,rail+Y*62.f,1.625f,TITANIUM,10);
                    rod(b+V(5.f*s,-70.f,4.8f),b+V(5.f*s,70.f,4.8f),2.25f,IRON,8);
                    for(int j=0;j<7;j++){
                        float y=(j-3)*17.8f;
                        box(b+V(-2.15f*s,y,5.6f),V(3.6,15,1.36),INK);
                        box(b+V(-2.15f*s,y,6.44f),V(1.35,12.5,.47),j==3?COLD:QUIET);
                        box(b+V(4.f*s,y-7.5f,6),V(10,1.3,3.1),metal(TITANIUM));
                    }
                    V shaft=a+V(3.4f*s,0,23.8f);
                    // Lateral standoff walls frame the narrow optical tracks.
                    // The shutter has 95 m of half span, ending short of the
                    // outer walls even where the shallow bevel turns inward.
                    for(float d:{-1.f,1.f}){
                        V skin=shaft+V(s*4.31f,d*41.17f,21.48f);
                        visor(skin,85.1f,26.3f,2.54f,12.14f,M(Y,-X,Z),metal(STEEL));
                        visor(skin+V(s*5.f,d*.97f,7.2f),76,15.56f,3.1f,6.77f,M(Y,-X,Z),metal(INK));
                    }
                    cyl(shaft,4.76f,151.f,BLACK,M(Y,Z,X),9);
                    for(float e:{-1.f,1.f}){
                        V stop=shaft+Y*(e*52.f);
                        cyl(stop,5.39f,31.f,metal(STEEL),M(Y,Z,X),10);
                        for(int k:{-1,1})cyl(stop+Y*(k*13.2f),6.33f,2.5f,k>0?TITANIUM:IRON,M(Y,Z,X),10);
                        V root(x+124.f*s,e*86.f,1151.f);
                        V hinge=shaft+V(0,e*73.f,4.7f);
                        M arm=orient(hinge-root,X);
                        block((root+hinge)*.5f,V(length(root-hinge),11,16),metal(STEEL),arm,.45f);
                        bar(shaft+V(0,e*68.f,10.f),root-Y*(e*34.f),5.4f,6.1f,IRON,X);
                        hub(hinge+Z*3.4f,8.73f,outboard,12,s>0?BONE:STEEL);
                        hub(a+V(.9f*s,e*8.52f,29.6f),6.7f,outboard,10,STEEL);
                        // The moving guide has to see both leaf edges. The
                        // drive and its field taps sit behind replaceable
                        // cheek guards. The central groove stays open.
                        V guard=shaft+V(3.34f*s,e*35.f,13.2f);
                        visor(guard,23.5f,54.f,1.63f*s,5.f,I,metal((lane%5==2)?BONE:STEEL));
                        visor(guard+Y*e*25.7f,22,9,1.18f*s,4.6f,I,metal(INK));
                        visor(hinge+Z*8.3f,17.7f,11.61f,.7f*s,3.8f,I,metal(IRON));
                        V returnTurn=shaft+X*(s*8.12f);
                        pipe({stop+X*(s*2.9f),returnTurn+Y*(e*39.f)+Z*4.f,
                              returnTurn+Y*(e*20.f)+Z*6.5f,returnTurn+Y*(e*9.f)-Z*11.f},1.12f,BLACK,6);
                    }
                }
                for(float e:{-1.f,1.f}){
                    // Box truss carrying the torsion shafts. A backed lattice
                    // leaves daylight through the cooling and access slots.
                    V top(x,e*96.9f,1171.f);
                    block(top-Z*32.f,V(248,23,74),metal(INK),I,.44f);
                    box(top+Z*8.9f,V(246.1,16.3,3.5),SEAM);
                    for(float d:{-1.f,1.f}){
                        box(top+V(0,8*d,10),V(248,2.6,11),metal(STEEL));
                        box(top+V(0,8*d,15.7f),V(248,.79f,1.34f),d>0?BONE:TITANIUM);
                    }
                    for(int k=0;k<19;k++){
                        V root=top+V((k-9.5f)*12.9f,(k%2?.5f:-.5f)*13.72f,11.79f);
                        V other=root+V(12.9f,(k%2?-1.f:1.f)*13.72f,0);
                        bar(root,other,3.27f,1.6f,metal(k%4?STEEL:IRON),Y);
                        if(k%3==1)cyl(root+Z*2.58f,1.47f,2.f,INK,outboard,6);
                    }
                    // Scalloped composite shield over the arc and launch
                    // locks. The folded section rises above the cleared
                    // door travel before it crosses the launch axis.
                    M pitchGuard=e>0?I:M(-X,-Y,Z);
                    V line=top+Z*40.8f;
                    visor(line,260.5f,20.9f,5.1f,13.54f,pitchGuard,metal(IRON));
                    visor(line+V(-19.1f*e,1.61f*e,8.81f),220.6f,17.56f,7.1f,
                          10.23f,pitchGuard,metal(STEEL));
                    V left=line+V(47.2f*e,1.07f*e,13.41f);
                    visor(left,128,13,6.74f,5.72f,pitchGuard,metal(INK));
                    // A rolled cheek meets the launcher field bridge.
                    for(float s:{1.f,-1.f}){
                        V corner=top+V(113*s,-e*3,18.3f);
                        V toe=corner+V(-s*36,e*2,-25);
                        block((toe+corner)*.5f,V(length(corner-toe),12,7),metal(TITANIUM),orient(corner-toe,Y),.47f);
                    }
                }
            }
            // Twin ceramic cowls bridge the two wells. Each smooth press
            // surface has its own rolled leading edge. Across a section the
            // outer leaf folds back to the black, stand-off inner lining.
            // The space open to a radiator is deliberately more restricted
            // than the outer field of view of a guide on the cheek.
            auto cowl=[&](float x,int pair,bool upper){
                float sign=upper?1.f:-1.f;
                auto point=[&](float u,float v,float offset){
                    float g=std::abs(u);
                    float fold=ramp(.71f,1.f,g);
                    float wrap=powf(g,9.f);
                    if(upper){
                        // Flush forward glacis with a narrow radius into the
                        // inclined back. Cross-bay bellows below the arris
                        // see differential expansion, not the ceramic face.
                        float t=v-.423f;
                        float arc=sqrtf(sq(t)+.0025f);
                        float bend=.5f*(arc+t);
                        float slope=.5f*(1.f+t/arc);
                        float w=273.4f-10.8f*bend;
                        float skew=2.6f*u+1.3f*sq(u);
                        float y=229.2f+118.f*v-38.f*bend-4.3f*wrap+skew;
                        float z=1256.f-10.9f*v-256.6f*bend-1.41f*sq(g)
                               -12.3f*wrap-8.7f*ramp(.925f,.998f,g);
                        V n(.011f*u+.39f*u*powf(g,8.f),10.9f+256.6f*slope,118.f-38.f*slope);
                        n.x*=length(V2(n.y,n.z));
                        return V(x+u*w,y,z)+offset*unit(n);
                    }
                    float course=v*.97f;
                    float w=267.f+v*2.4f;
                    float inset=8.f*g*g+wrap*22.f;
                    float z=1200.6f-inset+92.f*(1.f-cosf(course));
                    float y=187.f+6.f*fold-(97.f+6.f*wrap)*sinf(course);
                    V n(atanf(4.f*wrap)*u,sinf(course),cosf(course));
                    return V(x+u*w,y,z)+offset*unit(n);
                };
                auto patch=[&](float a,float b,float c,float d,float offset,float hr,int n,int rows,Paint finish){
                    // Narrow tip returns cast real contact shadows. A buried
                    // backing plate hides the isolated fasteners and adhesive.
                    int start=m().p.size();
                    for(int row=0;row<=rows;row++)for(int j=0;j<=n;j++){
                        float u=mix(a,b,float(j)/n),v=mix(c,d,float(row)/rows);
                        V p=point(u,v,offset+hr*(1.f-float(row)/rows));
                        m().push(p);
                    }
                    auto at=[&](int i,int j){return start+(n+1)*i+j;};
                    auto quad=[&](int i,int j,int k,int l,Paint mat){
                        if(upper)m().quad(i,j,k,l,mat);
                        else m().quad(l,k,j,i,mat);
                    };
                    for(int i=0;i<rows;i++)for(int j=0;j<n;j++)
                        quad(at(i,j),at(i,j+1),at(i+1,j+1),at(i+1,j),finish);
                    auto fold=[&](int i,int j){
                        V p=m().p[i],q=m().p[j];
                        V del=V(0,-.21f*sign,-1.f)*std::max(1.08f,hr+offset+.85f);
                        int p0=m().push(p+del),q0=m().push(q+del);
                        quad(i,p0,q0,j,IRON);
                    };
                    if(offset<0)return;
                    for(int j=0;j<n;j++){
                        fold(at(0,j),at(0,j+1));
                        fold(at(rows,j+1),at(rows,j));
                    }
                    for(int i=0;i<rows;i++){
                        fold(at(i+1,0),at(i,0));
                        fold(at(i,n),at(i+1,n));
                    }
                };
                // Only the lip and peripheral return penetrate the exterior
                // coating. A floating skin bridges the ten separate cartridges.
                // The thermal gap and arresting back are completely internal.
                patch(-1.f,1.f,0,1.03f,-.78f,0,46,upper?15:10,INK);
                if(upper){
                    // The two shadowed side returns expose the lifting sled,
                    // the optical index and the lip, leaving the cover flush.
                    patch(-.946f,.946f,.083f,.936f,.65f,0,80,40,
                          Paint(IRON,1.52f+.065f*rnd(pair+5)));
                    patch(-.991f,.991f,.008f,.061f,.38f,0,68,3,Paint(IRON,.88f));
                    patch(-.965f,.965f,.962f,1.f,.49f,0,68,3,Paint(IRON,.78f));
                    for(float d:{-1.f,1.f}){
                        patch(.964f*d,.999f*d,.073f,.946f,.52f,0,3,28,Paint(IRON,1.08f));
                        for(float v:{.12f,.46f,.805f}){
                            patch(.934f*d,.978f*d,v,v+.044f,1.27f,0,5,2,Paint(INK,1.15f));
                            patch(.949f*d,.974f*d,v+.013f,v+.023f,1.51f,0,3,2,Paint(TITANIUM,.86f));
                        }
                        patch(.688f*d,.769f*d,.117f,.135f,1.01f,0,5,2,Paint(INK,1.12f));
                        patch(.722f*d,.760f*d,.145f,.153f,1.01f,0,4,1,Paint(TITANIUM,.90f));
                    }
                }else patch(-1.f,1.f,0,1.0f,.65f,0,76,23,Paint(IRON,1.15f));
                // Rolled coupling under the blade edge. The underside and
                // the mounting carrier are visible through the slot.
                int old=-1;
                for(int j=0;j<=68;j++){
                    float u=2.f*j/68.f-1.f;
                    V p=point(u,0,0);
                    int k=m().p.size();
                    for(V2 xy:{V2(.4f,2.f),V2(-1.5f,1.2f),V2(-2.5f,-1.6f),V2(-2.5f,-7.f),V2(1.f,-10.f),V2(3.f,-22.f)})
                        m().push(p+V(0,sign*xy.x,xy.y));
                    if(old>=0)for(int t=0;t<5;t++){
                        int paint=t==0?TITANIUM:t==1?STEEL:t==3?INK:IRON;
                        if(upper)m().quad(old+t,old+t+1,k+t+1,k+t,paint);
                        else m().quad(k+t,k+t+1,old+t+1,old+t,paint);
                    }
                    old=k;
                }
                // The side silhouette is also a shell. A thick return
                // obscures the root of the heat stack in three-quarter view.
                for(float d:{-1.f,1.f}){
                    V previous=point(d,0,0);
                    for(int j=1;j<=19;j++){
                        V p=point(d,j/19.f,0);
                        V a=previous-Z*75.f-X*d*12.f,b=p-Z*75.f-X*d*12.f;
                        face(previous,a,b,p,metal(IRON));
                        previous=p;
                    }
                }
            };
            for(int k=0;k<6;k++){
                float x=-2302.f+pitch*(2*k+.5f);
                // Ten exchange cassettes per arch. The metallic liners sit
                // on independent, isolated secondary loops. A hit on any one
                // of the array's segments cannot drain the working manifold.
                V a(x,212.8f,1120.6f);
                block(a-Z*92.f,V(495,174,224),INK,I,.33f);
                V sleeve=a+V(0,-3,23.4f);
                for(int j=0;j<10;j++){
                    float u=(j-4.5f)*47.8f;
                    V p=sleeve+X*u;
                    cyl(p,26.42f,46.9f,IRON,I,18);
                    for(float d:{-1.f,1.f}){
                        cyl(p+X*d*21.6f,28.26f,2.36f,STEEL,I,20);
                        block(p+V(d*22.4f,-3,31),V(2.9f,48,62),INK);
                    }
                    // Alternating tilted faces and carbon baffles. Gaps
                    // between cassettes show the shielded radial junctions.
                    V stack=p+Z*40.f;
                    box(stack,V(46.77f,50,7.5f),SEAM);
                    M B=rz(-.327f);
                    for(int blade=0;blade<8;blade++){
                        V q=stack+X*((blade-3.5f)*5.39f)+Z*5.61f;
                        box(q,V(2.58f,49.5f,10.55f),metal(IRON),B*ry(-.21f));
                        box(q+V(-1.29f,0,5.34f),V(.66f,48.02f,1.21f),
                            metal((blade==0||blade==7)?TITANIUM:COPPER,.21f),B);
                    }
                    for(float d:{-1.f,1.f})
                        bar(stack+V(-22.f,d*23,13),stack+V(22.f,d*23,13),4.5f,2.65f,STEEL);
                    // Deep return under the upper cowl, with concealed
                    // isolation collars and replaceable braids at the roots.
                    for(float d:{-1.f,1.f}){
                        V pipeRoot=p+V(d*14,18,-5);
                        pipe({pipeRoot,pipeRoot+V(0,28,0),pipeRoot+V(0,46,-17),pipeRoot+V(0,46,-91)},4.2f,INK,8);
                        cyl(pipeRoot+Y*19.f,6.f,8,STEEL,M(Y,Z,X),9);
                    }
                }
                // Retain the arch load paths behind the stand-off armour.
                for(float d:{-1.f,1.f}){
                    V c=a+X*167.f*d;
                    float lo=d>0?-.5f*PI:0.f,hi=lo+.5f*PI;
                    ring(c,96,13,33,IRON,M(Z,Y,-X),18,lo,hi);
                    block(c+V(d*88.f,-52.f,0),V(14,105,53),metal(IRON));
                    hub(c+V(d*88,-27,39),8,outboard,11,STEEL);
                    bar(c+V(d*89,-65,20),c+V(d*87,-82,-107),11,10,INK);
                }
                box(a+Y*89.5f,V(339,13,31),IRON);
                cowl(x,k,true);cowl(x,k,false);
                if(k<5){
                    // Recessed expansion joint shared by two neighbouring
                    // shields. Keep the optically black throat behind the lip.
                    float cx=x+pitch;
                    int old=-1;
                    for(int step=0;step<=30;++step){
                        float v=step/30.f,t=v-.423f;
                        float bend=.5f*(sqrtf(t*t+.0025f)+t);
                        V p(cx,226.6f+118.f*v-38.f*bend,1230.f-10.9f*v-256.6f*bend);
                        int now=m().p.size();
                        for(V2 q:{V2(-21,2),V2(-17,4),V2(-14,4),V2(-12,-3),V2(-9,-15),
                                  V2(9,-15),V2(12,-3),V2(14,4),V2(17,4),V2(21,2)})
                            m().push(p+V(q.x,0,q.y));
                        if(old>=0)for(int i=0;i<9;i++)
                            m().quad(old+i,old+i+1,now+i+1,now+i,i==4?SEAM:i==1||i==7?STEEL:INK);
                        old=now;
                    }
                }
                // Central service separator and two boresight windows.
                for(float d:{-1.f,1.f}){
                    // A smooth split web carries a pair of short, shielded
                    // baseline sensors. The tip nests under the arch.
                    V q=a+V(d*(pitch-6.9f),-2.f,15);
                    M B(Y,Z,X);
                    loft(q,{{-111,0,0,32,4.2,.66},{-98,3,0,43.9,6.8,.60},
                            {-68,2,0,44.8,6.8,.6},{12,1.3,0,46,6.8,.67},
                            {48,-1,0,44,6.6,.74},{61,-4,0,41,6.1,.64},
                            {73,-9,0,35,5,.76},{84,-16,0,22,3,.73},
                            {85,-18,0,19,2,.72}},metal(TITANIUM,.04f),B);
                    box(q+V(0,-8,47.4f),V(3.6,109,3.23),BLACK);
                    port(q+V(0,-20,50.4),M(Z,Y,-X),13.f,3.6f,3.71f,IRON,QUIET);
                    port(q+V(0,36,49.4),M(Z,Y,-X),6.6f,3.5f,3.11f,INK,GLASS);
                }
                // Lower field bridge. Angular skins protect the release
                // carriages at either end of their protected travel.
                for(float d:{-1.f,1.f}){
                    V q=V(x+pitch*d*.5f,110.1f,1221.4f);
                    visor(q,277.5f,29,6,19.f,I,metal(STEEL));
                    visor(q+V(9.f,5.f,8.f),247,24,9,13.f,I,metal(TITANIUM));
                    for(int seg=0;seg<3;seg++){
                        V pt=q+V((seg-1)*83.4f,1.37f,15.f);
                        visor(pt,84.5f,14.1f,6.3f,6.81f,I,metal(seg?STEEL:TITANIUM));
                    }
                }
                // The lower mounting rail carries the two cold returns.
                // An oblique skin protects each segment of the paired runs.
                V root(x,-127.f,1062.f);
                block(root-Z*48.f,V(546,53,136),metal(IRON),I,.48f);
                for(int j=0;j<9;j++){
                    V q=root+V((j-4)*59,-2,28);
                    block(q,V(56.5f,46.f,19.f),metal(j%3?STEEL:TITANIUM),I,.29f);
                    if(j%3==0)vent(q+Z*13.7f,49,33,6,9,true,IRON);
                    if(j%3==1)hub(q+Z*14.3f,11.63f,outboard,13,STEEL);
                    if(j%3==2)box(q+Z*10.7f,V(31.2,2.6,2.78),j==5?ORANGE:IRON);
                }
                for(float d:{-1.f,1.f}){
                    V p=root+V(0,19.8f*d,41.65f+d*1.6f);
                    for(int j=0;j<6;j++)
                        visor(p+V((j-2.5f)*81,0,8),85,11.4f,-4.f*d,5.36f,I,metal(IRON));
                    pipe({p+V(-268,0,-88),p+V(-268,-14*d,0),p-X*156.f,p+X*148.f,
                          p+V(263,-14*d,0),p+V(263,0,-95)},2.72f,d>0?IRON:STEEL,8);
                    for(int i=0;i<7;i++)cyl(p+X*((i-3)*51.7f),3.78f,4.f,metal(TITANIUM),I,7);
                }
            }
            for(size_t j=begin;j<m().p.size();++j){
                m().p[j].y-=74.872f;
                m().p[j].z*=side;
            }
            if(side<0)for(size_t j=tri;j<m().t.size();j++)std::swap(m().t[j].a,m().t[j].b);
        }
    }
    if(id==LIP){
        // Hold the back at -6.5 m and restore the forward limit at +6.5 m.
        // One set of guide footprints therefore works for both leaf models.
        float zmax=0.f;
        for(size_t j=start;j<m().p.size();++j)zmax=std::max(zmax,m().p[j].z);
        for(size_t j=start;j<m().p.size();++j)m().p[j].z*=6.5f/zmax;
    }
    // Keep the surveyed LOD 2 fit. The body and gallery share the exact
    // same scale used by the measured optical and launch paths.
    for(size_t j=start;j<m().p.size();++j){
        V q=mid+m().p[j]/factor;
        if(glm::any(glm::lessThan(q,low-V(.0001f)))||glm::any(glm::greaterThan(q,high+V(.0001f))))
            throw runtime_error("Apron outside the surveyed "+key(id)+" envelope at vertex "+to_string(j));
        m().p[j]=q;
    }
}
