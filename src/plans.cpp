#include "trace.hpp"
// Orthographic line tests. Contours use changes in depth and normal. There is no
// camera projection distortion, so the plates can double as proportion studies.
struct Draft{V n=O;float depth=0,ink=1;int mat=-1;};
void draw(Trace &scene,int id,string tag,V ray,V up,int dim,int mode){
    V r=unit(cross(ray,up));up=cross(r,ray);
    V lo(1e10),hi(-1e10);
    for(auto &m:scene.data[id*3+2].parts)for(V q:m.p){
        V v(dot(q,r),dot(q,up),dot(q,ray));
        lo=glm::min(lo,v);hi=glm::max(hi,v);
    }
    float L=maxi(bounds[id]),px=std::max(hi.x-lo.x,hi.y-lo.y)/(dim*.946f);
    int w=ceil((hi.x-lo.x)/px)+dim*.054f,h=ceil((hi.y-lo.y)/px)+dim*.054f;
    V mid=r*((lo.x+hi.x)*.5f)+up*((lo.y+hi.y)*.5f)-ray*(L*1.8f);
    vector<Draft> a(w*h);
    vector<unsigned char> pixels(w*h*3);
    V sun=unit(.77f*up-.29f*ray-.53f*r);
    #pragma omp parallel for schedule(dynamic,4)
    for(int j=0;j<h;j++)for(int i=0;i<w;i++){
        V o=mid+px*((i-w*.5f)*r-(j-h*.5f)*up);Hit t;
        if(!scene.trace(o,ray,t))continue;
        auto& b=a[i+j*w];
        const auto &inst=scene.items[t.inst];
        auto paint=inst.geo->mesh->col[t.prim];auto &s=finishes[paint.m];
        b.mat=paint.m;b.depth=t.t;b.n=normal(inst,t,ray);
        float dl=std::max(dot(sun,b.n),0.f);
        if(dl>0&&scene.shadow(o+ray*t.t+b.n*L*1e-5f,sun,2*L,L*1e-5f))dl*=.18f;
        b.ink=(.45f+.39f*dl+.06f*dot(up,b.n))*(.62f+.64f*luma(hex(s.color))*paint.v());
    }
    V paper=mode?V(.034,.065,.083):V(.93,.925,.904), ink=mode?V(.87,.93,.925):V(.07,.103,.113);
    #pragma omp parallel for
    for(int j=0;j<h;j++)for(int i=0;i<w;i++){
        int index=i+j*w;auto &b=a[index];
        V q=paper;
        if(b.mat>=0){
            float ed=0;bool edge=false;
            for(int k:{-1,1,-w,w}){
                auto &z=a[index+k];if(z.mat<0){edge=true;continue;}
                float x=std::abs(z.depth-b.depth)/px;
                ed=std::max(ed,std::max((1.f-dot(z.n,b.n))*.65f,ramp(1.2f,6.f,x)*.6f));
                if(z.mat!=b.mat)ed=std::max(ed,.39f);
            }
            float hash=((i+2*j)%9==0)?.088f:0.f;
            V accent=V(.93,.32,.1);
            float wgt=mode?(.063f+b.ink*.21f+ed*.68f):sat(1.15f-1.02f*b.ink+hash+.64f*ed);
            q=mix(paper,ink,edge?1.f:sat(wgt));
            if(b.mat>=COLD||b.mat==ORANGE||b.mat==COPPER)q=mix(q,accent,b.mat>=COLD?.95f:.52f);
        }
        for(int c=0;c<3;c++)pixels[3*index+c]=uint8_t(255*sat(q[c])+.5f);
    }
    ofstream file("workshop/drafts/"+key(id)+"-"+tag+".ppm",ios::binary);
    file<<"P6\n"<<w<<' '<<h<<"\n255\n";file.write((char*)pixels.data(),pixels.size());
}
int main(int argc,char** argv){
    int n=argc>1?atoi(argv[1]):1900;
    int cpus=argc>3?std::clamp(atoi(argv[3]),1,32):4;
    Trace t(cpus);omp_set_num_threads(cpus);
    for(int i=0;i<=CRADLE;i++){
        if(argc>2&&key(i)!=argv[2]&&string(argv[2])!="all")continue;
        t.begin();t.add({i,{O,I}});t.end();
        draw(t,i,"side",-Z,Y,n,1);
        draw(t,i,"top",-Y,-Z,n,1);
        draw(t,i,"fore",-X,Y,n*.5,1);
        draw(t,i,"study",unit(V(i==GATE?-1.55:-.71,-.52,-1)),Y,n,0);
    }
}
