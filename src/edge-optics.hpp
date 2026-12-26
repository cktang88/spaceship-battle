#pragma once
// The optical radius belongs to the continuous coating. Measure the two
// sides of actual bends in the interceptor skin once per mesh. A flat sheet
// cannot acquire a seam simply because it was tessellated into triangles.
// Positions are in km. Corner-to-corner identity is tested to 25 microns.
struct FoldOptics {
    struct Roll {
        V toward;
        float altitude,depth;
    };
    struct Face { Roll side[3]{}; };
    vector<int> index;
    vector<Face> folds;
    static bool skin(int m){
        return m==STEEL||m==IRON||m==INK||m==BLACK||m==CHAR;
    }
    void init(const Mesh &mesh){
        struct Segment {unsigned tri;int corner;V n;float alt;};
        using Pair=array<int,6>;
        map<Pair,Segment> lines;
        index.assign(mesh.t.size(),-1);
        auto add=[&](Segment s,V toward,float radius){
            int &k=index[s.tri];
            if(k<0){k=int(folds.size());folds.push_back({});}
            folds[k].side[s.corner]={toward,s.alt,radius};
        };
        auto address=[](V p){
            return array<int,3>{int(roundf(p.x*4.e7f)),int(roundf(p.y*4.e7f)),int(roundf(p.z*4.e7f))};
        };
        for(unsigned i=0;i<mesh.t.size();i++){
            if(!skin(mesh.col[i].m))continue;
            auto tri=mesh.t[i];
            V v[3]={mesh.p[tri.a],mesh.p[tri.b],mesh.p[tri.c]};
            V ng=cross(v[1]-v[0],v[2]-v[0]);
            float area=length(ng);
            if(area<2.2e-8f)continue;
            V n=ng/area;
            for(int j=0;j<3;j++){
                V a=v[(j+1)%3],b=v[(j+2)%3];
                float len=length(a-b);
                if(len<.00032f)continue;
                auto p=address(a),q=address(b);
                if(q<p)swap(p,q);
                Pair line={p[0],p[1],p[2],q[0],q[1],q[2]};
                Segment e{i,j,n,area/len};
                auto [it,first]=lines.emplace(line,e);
                if(first)continue;
                auto other=it->second;
                // The two halves of a ruled quad are never a fold.
                auto tmp=mesh.t[other.tri];
                bool diagonal=tri.a==tmp.c&&tri.c==tmp.a;
                if(diagonal)continue;
                float c=dot(other.n,e.n);
                if(std::abs(c)>.99955f||std::abs(c)<.115f)continue;
                float bend=sqrtf(.5f*(1-std::abs(c)));
                float radius=std::min(.19f*std::min(e.alt,other.alt),.000009f+.000073f*bend);
                if(radius<.000001f)continue;
                add(e,c<0?-other.n:other.n,radius);
                add(other,c<0?-e.n:e.n,radius);
            }
        }
    }
    void apply(uint face,V2 bary,const M &frame,float footprint,V &n,float &rough)const{
        if(index.empty()||index[face]<0||footprint>.00022f)return;
        auto &f=folds[index[face]];
        float dist[3]={1.f-bary.x-bary.y,bary.x,bary.y};
        for(int j=0;j<3;j++){
            auto &r=f.side[j];
            if(!r.depth)continue;
            float d=dist[j]*r.altitude;
            float w=std::max(r.depth,footprint*.48f);
            if(d>=w*2.15f)continue;
            // Feather an unresolved return by its projected coverage.
            float a=r.depth/w;
            float t=.5f*sq(sat(1.f-d/w))*a;
            V toward=frame*r.toward;
            if(dot(n,toward)<0)toward=-toward;
            n=unit(mix(n,toward,t));
            rough=std::max(.22f,rough-.079f*a*ramp(2.15f*w,.21f*w,d));
        }
    }
};
