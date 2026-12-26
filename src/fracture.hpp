#pragma once
// Break planes are in the local ship frame. Clip triangles so even the through
// girders end at the new boundary. Exposed bays are whole three-dimensional
// assemblies rather than a glowing billboard on the cut surface.
inline void partialHull(HullData &data,int segment,V sz){
    float a[]={-.505f,-.326f,-.114f,.058f,.283f,.505f};
    float lo=a[segment-1]*sz.x,hi=a[segment]*sz.x;
    auto inside=[](V p,float x,bool lower){return lower?p.x>=x:p.x<=x;};
    auto clip=[&](V *src,V *dst,int n,float x,bool lower){
        int k=0;
        for(int i=0;i<n;i++){
            V a=src[i],b=src[(i+1)%n];
            bool s=inside(a,x,lower),t=inside(b,x,lower);
            if(s)dst[k++]=a;
            if(t!=s)dst[k++]=mix(a,b,(x-a.x)/(b.x-a.x));
        }
        return k;
    };
    Mesh bat;
    // Preserve the shared corners of every face clear of a break. A flat
    // triangle soup here would make round equipment change shape on rupture.
    for(auto &m:data.parts){
      if(m.drive!=FIXED){
        // Service heads stop tracking at loss of power.
        float stop=sz.x==bounds[TENDER].x?185.12f:sz.x==bounds[PICKET].x?89.51f:
                   sz.x==bounds[THORN].x?165.291f:sz.x==bounds[WRIT].x?171.338f:225.56f;
        float angle=m.speed*stop;
        if(m.drive==YAW)angle=sinf(angle+.6f*m.pivot.x)*.85f;
        M rotation=rot(m.axle,angle);
        for(V &q:m.p)q=m.pivot+rotation*(q-m.pivot);
      }
      vector<int> used(m.p.size(),-1);
      auto vert=[&](int v){
        int &k=used[v];
        if(k<0)k=bat.push(m.p[v]);
        return k;
      };
      for(int i=0;i<m.t.size();i++){
        auto t=m.t[i];V p[12]={m.p[t.a],m.p[t.b],m.p[t.c]},q[12];
        if(p[0].x>=lo&&p[0].x<=hi&&p[1].x>=lo&&p[1].x<=hi&&p[2].x>=lo&&p[2].x<=hi){
            int i0=vert(t.a),i1=vert(t.b),i2=vert(t.c);
            bat.tri(i0,i1,i2,m.col[i]);continue;
        }
        int n=clip(p,q,3,lo,true);n=clip(q,p,n,hi,false);if(n<3)continue;
        int j=bat.p.size();
        for(int v=0;v<n;v++)bat.push(p[v]);
        for(int v=2;v<n;v++)bat.tri(j,j+v-1,j+v,m.col[i]);
      }
    }
    auto plate=[&](V c,V d,int mat){
        int i=bat.p.size();V p=d*.5f;
        for(float t:{-1.f,1.f})for(int j=0;j<4;j++)
            bat.push(c+V(t*p.x,(j==1||j==2)?p.y:-p.y,(j>=2)?p.z:-p.z));
        bat.quad(i,i+3,i+2,i+1,mat);bat.quad(i+4,i+5,i+6,i+7,mat);
        for(int j=0;j<4;j++){int k=(j+1)%4;bat.quad(i+j,i+k,i+k+4,i+j+4,mat);}
    };
    Seed rand(45647*segment);
    for(float sign:{-1.f,1.f}){
        if(sign<0&&segment==1||sign>0&&segment==5)continue;
        float x=sign>0?hi:lo;
        float hh=sz.y*.55f,ww=sz.z*(x>0.f?.45f:.65f);
        V o(x,0,0);V away=X*sign;
        // The prow tapers. Buried equipment must clear the external keel
        // before either fragment moves, including the Weir's offset spine.
        if(sz.x==bounds[TENDER].x&&x>.22f*sz.x){
            o.y=-.04f;hh=.11f;ww=.17f;
        }else if(sz.x==bounds[TENDER].x){
            o.y=-.042f;hh=.164f;ww=.37f;
        }else if(sz.x==bounds[PICKET].x){
            o.y=-.019f;hh=.053f;ww=x>.2f*sz.x?.061f:.131f;
        }else if(sz.x==bounds[WRIT].x||sz.x==bounds[THORN].x){
            hh*=.39f;ww*=.45f;
        }
        plate(o-away*sz.x*.016f,V(.028f*sz.x,.65f*hh,.72f*ww),CHAR);
        for(int j=0;j<138;j++){
            float y=rand.s()*.45*hh,z=rand.s()*.46*ww;
            float e=rand.range(.003,.025)*sz.x;
            V p=o+V(0,y,z);
            plate(p-away*sz.x*.0128f,V(e,.094f*hh,.107f*ww),rand.u()<.4?IRON:BLACK);
            if(rand.u()<.55)plate(p+away*(e*.44f-sz.x*.012f),V(sz.x*.004f,.031f*hh,.069f*ww),rand.u()>.8?AMBER:FURNACE);
        }
    }
    bat.limits();data.parts.clear();data.parts.emplace_back(std::move(bat));
}
