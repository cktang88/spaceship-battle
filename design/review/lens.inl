
// Use the highest-detail parent meshes. A launch test follows sampled points
// along the moving child's box, in the frame of its moving carrier.
int pathTest(Trace &tracer,const vector<Shot>&shots,Sky &sky,Textures &textures,Bending &bending){
    cout<<"type,slot,model_time_s,guide_length_s,samples,center_hits,corner_hits,first_hit_age_s\n";
    for(int side:{1,-1,0}){
        int count=side==1?24:side==-1?64:16;
        int parent=side==-1?JUDGE:SOUND;
        int child=side==1?NEEDLE:side==-1?RAZOR:POD;
        int samples=side==0?96:40;
        for(int i=0;i<count;i++){
            auto release=launchOf(side,i);
            float launch=side==0?podCue(i):release.utc;
            float length_s=side==0?2.0f:side==1?.40f:.40f;
            Stage s(sky,textures,tracer,bending,1920,804,shots[15],launch,0);
            Body mother{parent,{O,I}};
            mother.clock=launch;
            tracer.add(mother,2);
            tracer.end();
            V prev[9];
            int centers=0,corners=0;
            float earliest=1e9;
            for(int n=0;n<=samples;n++){
                float age=n*length_s/samples;
                s.t=launch+age;
                Pose p=side==-1?s.court(s.t,release.parent):s.carrier(s.t);
                Pose m;
                if(side==0)m=s.lifter(s.t,i);
                else{
                    V loc,aim;float thrust,roll;
                    s.fitMotion(i,side,loc,aim,thrust,roll,release);
                    m={loc,orient(aim)*rx(roll)};
                }
                for(int k=0;k<9;k++){
                    V corner=k==8?O:.5f*bounds[child]*V(k&1?1:-1,k&2?1:-1,k&4?1:-1);
                    V now=transpose(p.r)*(m.at(corner)-p.p);
                    if(n){
                        V d=now-prev[k];
                        if(length2(d)>1e-12f&&tracer.shadow(prev[k],unit(d),length(d),.000001f)){
                            if(k==8)centers++;
                            else corners++;
                            earliest=std::min(earliest,age);
                        }
                    }
                    prev[k]=now;
                }
            }
            cout<<key(child)<<','<<i<<','<<launch<<','<<length_s<<','<<samples<<','<<centers<<','<<corners<<',';
            if(earliest<1e6f)cout<<earliest;
            cout<<"\n";
        }
    }
    return 0;
}
int lensTest(Trace &tracer,const vector<Shot>&shots,Sky &sky,Textures &textures,Bending &bending){
    cout<<"frame,screen_s,local_s,leader,grid_rays,leader_hits,carrier_hits,other_drone_hits,leader_center_occluded,nearest_carrier_m\n";
    auto shot=shots[15];
    for(int j=0;j<24*(shot.end-shot.start);j++){
        float screen=shot.start+(j+.5f)/24.f;
        Stage s(sky,textures,tracer,bending,1920,804,shot,screen,0);
        s.action();
        auto leader=std::find_if(s.cast.begin(),s.cast.end(),[](const Body &b){return b.h==NEEDLE;});
        if(leader==s.cast.end())throw runtime_error("No leader");
        int n=leader->number;
        for(auto &b:s.cast)if(b.h==SOUND||b.h==LIP||(b.h==NEEDLE&&length2(b.pose.p-s.cam.p)<.2f*.2f))
            tracer.add(b,2);
        tracer.end();
        int hero=0,hull=0,other=0;
        float depth=1e9f;
        constexpr int w=160,h=67;
        for(int y=0;y<h;y++)for(int x=0;x<w;x++){
            V ray=s.cam.ray((x+.5f)*s.cam.W/w,(y+.5f)*s.cam.H/h);
            Hit hit;
            if(tracer.trace(s.cam.p,ray,hit)){
                const auto &actor=tracer.bodies[tracer.items[hit.inst].body];
                if(actor.h==SOUND||actor.h==LIP){hull++;depth=std::min(depth,hit.t);}
                else if(actor.number==n)hero++;
                else other++;
            }
        }
        V aim=leader->pose.p-s.cam.p;
        Hit mid;
        bool blocked=false;
        if(tracer.trace(s.cam.p,unit(aim),mid)&&mid.t<length(aim)){
            const auto &actor=tracer.bodies[tracer.items[mid.inst].body];
            blocked=actor.h!=NEEDLE||actor.number!=n;
        }
        cout<<j<<','<<screen<<','<<s.t<<','<<n<<','<<w*h<<','<<hero<<','<<hull<<','<<other<<','<<int(blocked)<<',';
        if(depth<1e6f)cout<<1000*depth;
        cout<<"\n";
    }
    return 0;
}

// Look inwards from just beyond the projected child. Report the minimum
// outward shift required to put the child's vertices outside the parent.
int offsetTest(Trace &tracer,const vector<Shot>&shots,Sky &sky,Textures &textures,Bending &bending){
    cout<<"type,slot,model_time_s,old_normal_m,hull_surface_m,mesh_min_shift_m,box_min_shift_m,mesh_worst_age_s,box_worst_age_s\n";
    for(int side:{1,0}){
        int count=side==1?24:16;
        int child=side==1?NEEDLE:POD;
        auto geometry=loadMesh(child,2);
        for(int i=0;i<count;i++){
            auto release=launchOf(side,i);
            float launch=side==0?podCue(i):release.utc;
            Stage s(sky,textures,tracer,bending,1920,804,shots[15],launch,0);
            Body mother{SOUND,{O,I}};
            mother.clock=launch;
            tracer.add(mother,2);
            tracer.end();
            V out=side==1?unit(release.v):-Y;
            V start=side==1?release.p:podSlot(i);
            float offset=dot(out,start);
            float worst[2]={-1e9f,-1e9f},age[2]={0,0};
            float surface=-1e9f;
            for(int n=0;n<=5;n++){
                float when=n*.05f;
                s.t=launch+when;
                Pose p=s.carrier(s.t),m;
                if(side==0)m=s.lifter(s.t,i);
                else{
                    V loc,aim;float thrust,roll;
                    s.fitMotion(i,side,loc,aim,thrust,roll,release);
                    m={loc,orient(aim)*rx(roll)};
                }
                auto cast=[&](V vertex,int k){
                    V now=transpose(p.r)*(m.at(vertex)-p.p);
                    Hit hit;
                    hit.t=.8f;
                    if(tracer.trace(now+.31f*out,-out,hit)){
                        float diff=.31f-hit.t;
                        if(n==0)surface=std::max(surface,dot(now,out)+diff);
                        if(diff>worst[k]){worst[k]=diff;age[k]=when;}
                    }
                };
                for(auto &part:geometry.parts)for(V v:part.p)cast(v,0);
                for(int x=-12;x<=12;x++)for(int z=-12;z<=12;z++){
                    float a=x/12.f,b=z/12.f;
                    if(side==1)cast(.5f*bounds[child]*V(-1,a,b),1);
                    else cast(.5f*bounds[child]*V(a,1,b),1);
                }
            }
            cout<<key(child)<<','<<i<<','<<launch<<','<<1000*offset<<','<<1000*surface<<','<<1000*worst[0]<<','<<1000*worst[1]<<','<<age[0]<<','<<age[1]<<'\n';
        }
    }
    return 0;
}

// Door leaves are checked in a rectangle that includes closed, travelling
// and open states. Their possible parenthood by a separate object is ignored.
int doorTest(Trace &tracer){
    Body mother{SOUND,{O,I}};
    mother.clock=117.49f;
    tracer.begin();tracer.add(mother,2);tracer.end();
    cout<<"slot,leaf,center_m,parent_max_m,required_center_m,minimum_margin_m\n";
    for(int i=0;i<24;i++){
        auto rel=launchOf(1,i);
        V out=unit(rel.v);
        for(int leaf:{-1,1}){
            float surface=0;
            for(int x=-95;x<=95;x++)for(int y=0;y<=84;y++){
                V start=rel.p+X*(x*.001f)+Y*(leaf*y*.001f);
                V origin=start+out*.5f;
                Hit h;
                if(tracer.trace(origin,-out,h))surface=std::max(surface,dot(origin,out)-h.t);
            }
            float center=dot(rel.p,out)*1000,required=surface*1000+67.f+6.5f;
            cout<<i<<','<<leaf<<','<<center<<','<<surface*1000<<','<<required<<','<<center-required<<'\n';
        }
    }
    return 0;
}
