#pragma once
// Smooth around turned shells and small bevels only. The face normal remains
// authoritative for side tests, intersection offsets and hard shadow rays.
// There is one entry per corner. Normals are weighted by corner angle so a
// single long triangle cannot tilt the shading on an entire pipe.
// Intersection normals and face cross products have units km². Applying
// the direction-vector cutoff would snap centimetre hardware to the X axis.
// Keep that higher tolerance for the dimensionless camera and flight axes.
inline V faceUnit(V a) {
    float q=dot(a,a);
    return q>1.e-36f ? a*(1.f/sqrtf(q)) : X;
}
struct NormalMap {
    vector<uint> offset;
    vector<array<V,3>> smooth;
    void init(const Mesh &m) {
        if (m.t.empty()) return;
        const int n=m.t.size();
        vector<int> head(m.p.size(),-1),next(n*3);
        vector<V> ng(n);
        auto index=[](const Tri &t,int j){return j==0?t.a:j==1?t.b:t.c;};
        for(int i=0;i<n;i++){
            auto &t=m.t[i];
            ng[i]=faceUnit(cross(m.p[t.b]-m.p[t.a],m.p[t.c]-m.p[t.a]));
            for(int k=0;k<3;k++){
                uint vertex=index(t,k);
                next[3*i+k]=head[vertex];head[vertex]=3*i+k;
            }
        }
        offset.assign(n,0);
        for(int i=0;i<n;i++){
            auto &t=m.t[i];
            array<V,3> corner;
            bool bend=false;
            for(int j=0;j<3;j++){
                uint vi=index(t,j);V v=m.p[vi];
                V sum(0);
                bool curved=false;
                for(int k=head[vi];k>=0;k=next[k]){
                    V N=ng[k/3];float similarity=dot(N,ng[i]);
                    if(similarity>.81915f&&similarity<.999997f){curved=true;break;}
                }
                if(!curved){corner[j]=ng[i];continue;}
                bend=true;
                for(int k=head[vi];k>=0;k=next[k]){
                    int at=k/3;
                    V N=ng[at];
                    if(dot(N,ng[i])<=.81915f)continue;
                    auto &f=m.t[at];
                    V u=m.p[index(f,(k+1)%3)]-v,w=m.p[index(f,(k+2)%3)]-v;
                    sum+=N*atan2f(length(cross(u,w)),dot(u,w));
                }
                corner[j]=unit(sum,ng[i]);
            }
            if(bend){smooth.push_back(corner);offset[i]=int(smooth.size());}
        }
        if(smooth.empty())offset.clear();
    }
    V sample(uint tri,V2 bary,V fallback)const{
        uint k=offset.empty()?0:offset[tri];
        if(!k)return fallback;
        auto &v=smooth[k-1];
        return unit(v[0]+(v[1]-v[0])*bary.x+(v[2]-v[0])*bary.y,fallback);
    }
};
