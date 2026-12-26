#pragma once
// A common, continuous fracture profile for both sides of each opening.
// Everything is measured in the fitted local hull frame, in kilometres.
// The sheet is linear between adjacent knots in u, its oblique transverse
// coordinate. Cut the source triangle into those strips FIRST. Clipping a
// long face against the displacement at its three corners alone opens gaps.
namespace breach {
constexpr float station[]={-.505f,-.326f,-.114f,.058f,.283f,.505f};
constexpr float stripPitch=.048f;
struct Sheet {
    V axis;
    float x,length;
    int seed;
    Sheet(V size,int i):x(size.x*station[i]),length(size.x),seed(313*i+int(size.x*1000+.5f)){
        float a=1.096f*seed;
        axis=V(0,cosf(a),sinf(a))/size;
    }
    float knot(int j)const{
        float k=j*stripPitch;
        // Form the phase in double so FMA choices in different inlined
        // callers cannot change the 8.4 kilometre profile by millimetres.
        float macro=.0078f*float(sin(5.31*double(k)+seed))+
                    .007f*float(sin(11.46*double(k)+.15*double(seed)));
        return x+length*(macro+.0051f*(2.f*cell(seed,j)-1));
    }
    float at(V p)const{
        float k=dot(axis,p)/stripPitch;
        int j=int(floorf(k));
        return mix(knot(j),knot(j+1),k-j);
    }
};
inline float face(V size,int i,V p){return Sheet(size,i).at(p);}
inline int fragment(V size,V p){
    for(int i=1;i<=4;i++)if(p.x<face(size,i,p))return i;
    return 5;
}
struct Bay {float y,z,h,w;};
inline vector<Bay> bays(V s,int i){
    // Bounds of the protected webs, full height and width in metres.
    // Secondary collectors and the forks of the bow have open axes.
    vector<Bay> b;
    if(s.x==bounds[SOUND].x){
        if(i==4)for(float sign:{-1.f,1.f})b.push_back({-65,sign*550,215,315});
        else if(i==1)b.push_back({-35,0,425,840});
        else b={{107,0,140,725},{-237,0,110,725}};
    }else if(s.x==bounds[TENDER].x){
        b.push_back({-45,0,i==4?75.f:143.f,i==4?140.f:275.f});
    }else if(s.x==bounds[PICKET].x){
        b.push_back({i==4?-3.f:-10.f,0,i==4?19.f:i==3?46.f:58.f,i==4?30.f:64.f});
    }else if(s.x==bounds[THORN].x){
        if(i==1)b.push_back({0,0,70,70});
        else for(float sign:{-1.f,1.f})b.push_back({sign*(i==4?149.f:86.f),0,40,i==4?70.f:112.f});
    }else if(s.x==bounds[WRIT].x){
        if(i==1)b.push_back({0,0,190,138});
        else for(float sign:{-1.f,1.f})b.push_back({sign*(i==4?304.f:280.f),0,i==4?120.f:144.f,i==4?136.f:170.f});
    }
    return b;
}
// Axial webs, paired utility return trunks and interrupted collector foils.
// x is the signed distance behind the tear. Skew each small cross section
// to the local break, recess the backplane and leave the tube bores dark.
inline void innards(Mesh &m,V size,int i,int sign){
    Sheet sheet(size,i);
    Seed random(sheet.seed*751+sign);
    for(Bay b:bays(size,i)){
        V o=V(0,b.y,b.z)*.001f;
        V scale(size.x*.014f,.001f*b.h,.001f*b.w);
        auto point=[&](float x,float y,float z){
            V p=o+scale*V(0,y,z);
            return p+X*(sheet.at(p)-sign*scale.x*x);
        };
        auto quad=[&](V a,V b,V c,V d,int mat){
            int j=m.push(a);m.push(b);m.push(c);m.push(d);
            m.quad(j,j+1,j+2,j+3,mat);
        };
        // Beam from one bearing seat to the next.
        auto web=[&](float y,float z,float h,float w,float depth,int finish){
            const int ny=1+int(ceilf(h*scale.y/size.y*62.f));
            const int nz=1+int(ceilf(w*scale.z/size.z*62.f));
            auto v=[&](int a,int c,float d){return point(d,y+h*(float(a)/ny-.5f),z+w*(float(c)/nz-.5f));};
            for(int a=0;a<ny;a++)for(int c=0;c<nz;c++){
                V p=v(a,c,depth),q=v(a+1,c,depth),r=v(a+1,c+1,depth),s=v(a,c+1,depth);
                quad(p,q,r,s,finish);
                if(a==0)quad(p,s,v(a,c+1,1),v(a,c,1),BLACK);
                if(c==0)quad(p,q,v(a+1,c,1),v(a,c,1),IRON);
                if(a==ny-1)quad(q,r,v(a+1,c+1,1),v(a+1,c,1),CHAR);
                if(c==nz-1)quad(s,r,v(a+1,c+1,1),v(a,c+1,1),BLACK);
            }
        };
        web(0,0,.98f,.98f,.976f,SEAM);
        for(float s:{-1.f,1.f}){
            web(s*.442f,0,.042f,.965f,.247f,IRON);
            web(s*.423f,0,.009f,.953f,.222f,STEEL);
            web(0,s*.443f,.87f,.034f,.236f,IRON);
            web(0,s*.419f,.871f,.006f,.212f,GRILLE);
            web(s*.168f,0,.036f,.887f,.365f,CHAR);
            web(s*.165f,0,.009f,.88f,.333f,STEEL);
        }
        for(int j=-3;j<=3;j++){
            float z=.11f*j;
            web(0,z,.845f,.014f,random.range(.13f,.287f),j?IRON:STEEL);
            for(float s:{-1.f,1.f}){
                if(j==3)continue;
                float d=random.range(.36f,.68f);
                for(int k=0;k<6;k++){
                    float y=(.205f+.034f*k)*s;
                    float w=random.range(.066f,.091f);
                    web(y,z+.055f,.018f,w,d+random.range(-.065f,.066f),
                        random.u()<.109f?FURNACE:(k%3==1?IRON:BLACK));
                }
            }
        }
        for(int j=-4;j<4;j++){
            float z=(j+.5f)*.11f,depth=random.range(.12f,.45f);
            float r=std::min(.041f*scale.z,.113f*scale.y);
            auto bore=[&](int k,float radius,float d){
                float phi=TAU*k/18;
                return point(d,radius*r*cosf(phi)/scale.y,z+radius*r*sinf(phi)/scale.z);
            };
            for(int k=0;k<18;k++){
                auto lip=[&](int n){return depth+.072f*(cell(j,n%18,i)-.5f);};
                V p=bore(k,1,lip(k)),q=bore(k+1,1,lip(k+1));
                V a=bore(k,.76f,lip(k)),c=bore(k+1,.76f,lip(k+1));
                quad(p,q,c,a,j==-3||j==1?FURNACE:k%3?STEEL:IRON);
                quad(p,q,bore(k+1,1,.98f),bore(k,1,.98f),IRON);
                quad(c,a,bore(k,.76f,.952f),bore(k+1,.76f,.952f),CHAR);
            }
        }
    }
}
template<class Distance> inline int clip(const V *src,V *dst,int n,Distance dist){
    int k=0;
    for(int i=0;i<n;i++){
        V a=src[i],b=src[(i+1)%n];
        float s=dist(a),t=dist(b);
        if(s>=0)dst[k++]=a;
        if(s*t<0){
            if(s<0){swap(a,b);swap(s,t);}
            dst[k++]=a+(b-a)*(s/(s-t));
        }
    }
    return k;
}
} // namespace breach

inline void partialHull(HullData &data,int segment,V sz,float lateStop=0){
    using namespace breach;
    int lower=segment-1,upper=segment;
    Mesh bat;
    for(auto &m:data.parts){
        if(m.drive!=FIXED){
            float stop=sz.x==bounds[SOUND].x?308.66f:sz.x==bounds[TENDER].x?(lateStop?lateStop:185.12f):
                sz.x==bounds[PICKET].x?89.51f:sz.x==bounds[THORN].x?165.291f:171.338f;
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
        auto emit=[&](V *p,int n,Paint color){
            if(n<3)return;
            int j=bat.p.size();
            for(int a=0;a<n;a++)bat.push(p[a]);
            for(int a=2;a<n;a++)bat.tri(j,j+a-1,j+a,color);
        };
        for(int i=0;i<m.t.size();i++){
            auto t=m.t[i];V p[12]={m.p[t.a],m.p[t.b],m.p[t.c]},q[12];
            float a=std::min({p[0].x,p[1].x,p[2].x}),b=std::max({p[0].x,p[1].x,p[2].x});
            float lo=sz.x*station[lower],hi=sz.x*station[upper],pad=.022f*sz.x;
            if((lower&&b<lo-pad)||(upper<5&&a>hi+pad))continue;
            bool left=lower&&a<=lo+pad,right=upper<5&&b>=hi-pad;
            if(!left&&!right){
                int i0=vert(t.a),i1=vert(t.b),i2=vert(t.c);
                bat.tri(i0,i1,i2,m.col[i]);continue;
            }
            // A long source face can meet two boundaries. Partition at the
            // midpoint; each half is crossed by at most one profile.
            for(int side=0;side<2;side++){
                if(side==0?!left:!right)continue;
                float sign=side?1.f:-1.f;
                Sheet sheet(sz,side?upper:lower);
                int n=3;
                if(left&&right)n=clip(p,q,n,[&](V v){return sign*(v.x-.5f*(lo+hi));});
                else copy(p,p+n,q);
                if(n<3)continue;
                float u0=1.e5f,u1=-1.e5f;
                for(int k=0;k<n;k++){
                    float u=dot(q[k],sheet.axis)/stripPitch;
                    u0=std::min(u0,u);u1=std::max(u1,u);
                }
                int begin=int(floorf(u0)),end=int(floorf(u1));
                for(int j=begin;j<=end;j++){
                    V v[12],w[12];float l=sheet.knot(j),r=sheet.knot(j+1);
                    int k=clip(q,v,n,[&](V p){return dot(p,sheet.axis)-j*stripPitch;});
                    k=clip(v,w,k,[&](V p){return (j+1)*stripPitch-dot(p,sheet.axis);});
                    if(k<3)continue;
                    auto depth=[&](V p){return sign*(mix(l,r,dot(p,sheet.axis)/stripPitch-j)-p.x);};
                    k=clip(w,v,k,depth);
                    if(k<3)continue;
                    // Shoal opens at one joint. Its other sections stay
                    // attached and have neither scorch marks nor exposed webs.
                    if(sz.x==bounds[PICKET].x && (side?upper:lower)!=2){
                        emit(v,k,m.col[i]); continue;
                    }
                    // Reuse the actual clipped outer surface for the scar.
                    // No detached decal, coplanar shell or light beyond a lip.
                    float rim=sz.x*(.00038f+.00116f*cell(j,sheet.seed));
                    int count=clip(v,w,k,[&](V p){return depth(p)-rim;});
                    emit(w,count,m.col[i]);
                    count=clip(v,w,k,[&](V p){return rim-depth(p);});
                    emit(w,count,Paint(cell(sheet.seed+313,j)<.084f?FURNACE:CHAR));
                }
            }
        }
    }
    if(lower&&(sz.x!=bounds[PICKET].x||lower==2))innards(bat,sz,lower,-1);
    if(upper<5&&(sz.x!=bounds[PICKET].x||upper==2))innards(bat,sz,upper,1);
    bat.limits();data.parts.clear();data.parts.emplace_back(std::move(bat));
}
