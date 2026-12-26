// Compare the old eye-origin query with the clipped query on the same
// directions. No lighting, colour, image output or camera supersampling.
// -DTARE_BLOCKING='"path/to/blocking.inl"' replays earlier front timings.
#include "../../../src/production.inl"
#include "../../../src/effects.inl"
#ifdef TARE_BLOCKING
#include TARE_BLOCKING
#else
#include "../../../src/blocking.inl"
#endif
#ifdef TARE_DIRECTION
#include TARE_DIRECTION
#else
#include "../../../src/direction.inl"
#endif

// Isolate the leading craft. Project actual vertices and sample the seven
// millimetre guides down their centre lines, independent of brightness.
int guides(Trace &tr,Stage &s,int frame){
    auto &cam=s.cam;
    auto &body=tr.bodies.at(0);
    auto &mesh=*tr.items.at(0).geo->mesh;
    V lo(1.e7f),hi(-1.e7f);
    for(auto p:mesh.p){
        V q=cam.proj(body.at(p));
        lo=glm::min(lo,q);hi=glm::max(hi,q);
    }
    cout<<frame<<","<<lo.x<<","<<1920-hi.x<<","<<lo.y<<","<<804-hi.y;
    for(float side:{-1.f,1.f}){
        int seen=0,low=0,high=0;
        auto visible=[&](float y,float z){
            V p=body.at(V(-16.66f,y,side*z)*.001f);
            V d=p-cam.p;
            Hit h;
            return tr.trace(cam.p,unit(d),h)&&mesh.col.at(h.prim).m==BLUE&&std::abs(h.t-length(d))<.00001f;
        };
        for(int i=0;i<72;++i){
            float z=.5f+6.25f*i/72+.0145f;
            for(int k=0;k<32;++k)
                seen+=visible(-.935f+1.061f*(k+.5f)/32,z);
            low+=visible(-1.194f,z);
            high+=visible(.474f,z);
        }
        cout<<","<<seen<<","<<low<<","<<high;
    }
    cout<<endl;
    return lo.z<=0||lo.x<0||lo.y<0||hi.x>1920||hi.y>804;
}

int main(int argc,char **argv){
    const bool oldEye=argc>1&&string_view(argv[1])=="--early-guides";
    const bool isolated=oldEye||(argc>1&&string_view(argv[1])=="--guides");
    const int stride=argc>1&&!isolated?std::stoi(argv[1]):0;
    const int first=argc>2?std::stoi(argv[2]):0,last=argc>3?std::stoi(argv[3]):144;
    if(first<0||first>=last||last>144||stride<0)return 2;
    Sky sky;Textures tex;Trace tr(1);Bending bend;
    auto cut=edit().at(17);
    if(cut.id!=18||cut.end-cut.start!=6.f)return 2;
    int witnesses=0,failed=0;
    if(isolated)cout<<"frame,left,right,top,bottom,L_guides,L_lower,L_upper,R_guides,R_lower,R_upper\n";
    else cout<<"frame,fronts,rays,direct,redirected,old_echo,new_echo,near_change,other_clip,min_x,min_y,max_x,max_y\n";
    // Default crop is [740,987) × [479,655). A positive stride checks
    // the full raster at the requested horizontal and vertical spacing.
    int x0=stride?0:740,y0=stride?0:479,x1=stride?1920:987,y1=stride?804:655;
    const int step=std::max(1,stride);
    for(int j=first;j<last;++j){
        Stage s(sky,tex,tr,bend,1920,804,cut,cut.start+(j+.5f)/24.f,2);
        s.action();
        if(isolated){
            if(s.cast.empty()||s.cast.front().h!=NEEDLE)return 2;
            // Reproduce the eye used in the first pursuit negative.
            if(oldEye){
                auto &b=s.cast.front();
                float u=s.u;
                V eye=b.at(V(-.0394f-.0014f*u,.0164f-.0012f*u,.0252f+.0022f*u));
                s.camera(eye,b.at(V(-.006f,-.0033f,-.001f)),58.6f-1.19f*u,5.61f-12.3f*u,1.046f,b.pose.r[1],.031f);
                s.nudge(2.51f,.247f);
            }
            tr.add(s.cast.front(),2);tr.end();
            failed+=guides(tr,s,j);
            continue;
        }
        s.finish();
        auto &cam=s.cam;
        if(tr.bodies.empty()||tr.bodies[0].h!=NEEDLE)return 2;
        auto leader=[&](const Hit& h){return h.t<1.e7f&&tr.items[h.inst].body==0;};
        int tests=0,direct=0,bent=0,old=0,now=0,changed=0,other=0;
        int xmin=x1,ymin=y1,xmax=-1,ymax=-1;
        for(int y=y0;y<y1;y+=step)for(int x=x0;x<x1;x+=step){
            V d=cam.ray(x+.5f,y+.5f),q=d,add=O;
            Hit h;
            tr.trace(cam.p,d,h);
            bool foreground=leader(h);
            ++tests;direct+=foreground;
            float start=1.e7f;
            for(auto &f:s.shifts)
                start=std::min(start,f.redirect(cam.p,q,h.t,add,cam.px));
            if(length2(q-d)<=1.e-14f)continue;
            ++bent;
            Hit b,c=h;
            tr.trace(cam.p,q,b);
            if(start<1.e7f){
                c.t=1.e7f;
                tr.trace(cam.p,q,c,start);
            }
            if(foreground){changed+=!leader(c);continue;}
            if(leader(b)){
                ++old;
                xmin=std::min(x,xmin);xmax=std::max(x,xmax);
                ymin=std::min(y,ymin);ymax=std::max(y,ymax);
            }else if(b.t<start&&start<1.e7f)++other;
            now+=leader(c);
        }
        if(old==0)xmin=ymin=-1;
        cout<<j<<","<<s.shifts.size()<<","<<tests<<","<<direct<<","<<bent<<","<<old<<","<<now<<","<<changed<<","<<other<<","<<xmin<<","<<ymin<<","<<xmax<<","<<ymax<<endl;
        witnesses+=old;failed+=now+changed;
    }
    if(!isolated)cerr<<"Old echoes "<<witnesses<<", violations after clipping "<<failed<<"\n";
    return failed?1:0;
}
