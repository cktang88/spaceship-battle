// Optional repair for the three M34 tier 1 Compact meshes. Keep this in a
// separate translation unit so optimization cannot disturb the flight build.
#include "build.hpp"
#include "gallery.inl"
#include "trace.hpp"

namespace fs = std::filesystem;

// Binary layout in model.cpp and trace.hpp. Emit a complete replacement
// for each affected hull, including every unmodified joint and paint index.
template<class T> static void writev(ostream &f,const T &v){
    f.write(reinterpret_cast<const char*>(&v),sizeof(T));
}
template<class T> static void writea(ostream &f,const vector<T> &v){
    uint n=v.size();
    writev(f,n);
    f.write(reinterpret_cast<const char*>(v.data()),sizeof(T)*n);
}
static void save(const fs::path &path,const HullData &obj){
    ofstream f;
    f.exceptions(ios::badbit|ios::failbit);
    f.open(path,ios::binary);
    writev(f,obj.sketchScale);writev(f,obj.sketchOrigin);
    uint n=obj.parts.size();
    writev(f,n);
    for(const auto &m:obj.parts){
        writev(f,m.drive);writev(f,m.axle);writev(f,m.pivot);writev(f,m.speed);
        writea(f,m.p);writea(f,m.t);writea(f,m.col);
    }
    f.close();
}

static void clearWheels(HullData &obj){
    V s=obj.sketchScale;
    for(auto &wheel:obj.parts)if(wheel.drive==COIL||wheel.drive==COUNTER){
        // Same two 16-sided bores as custody.inl, now relative to the
        // existing pivots at X = 179 and 219 in modelling coordinates.
        bool front=wheel.drive==COUNTER;
        float a=(front?-12.63f:-9.69f)*s.x,b=(front?26.98f:27.41f)*s.x;
        float r=(front?106.8f:130.8f)*s.y;
        gallery::Channel hole{wheel.pivot,M(Y,Z,X),r*1.025f,r*1.025f,0,0,a,0,0};
        array<gallery::Plane,18> cuts;
        cuts[0]={Z,-a};cuts[1]={-Z,b};
        for(int j=0;j<16;j++){
            float t=j*TAU/16;
            cuts[2+j]={V(cosf(t),sinf(t),0),r};
        }
        gallery::subtract(obj.parts[0],hole,cuts);
        // Round the fitted running surface in metres. Shorten the 47-unit
        // shoes aft of the pivot only. The forward lights retain their X.
        for(V &p:wheel.p){
            p.z*=s.y/s.z;
            if(p.x<wheel.pivot.x)p.x=wheel.pivot.x+(p.x-wheel.pivot.x)*(8.8f/23.5f);
        }
    }
}

static void checkStock(const HullData &obj,int id){
    const auto &parts=obj.parts;
    if(parts.size()!=(id==JUDGE?5u:3u)||parts.front().drive!=FIXED)
        throw runtime_error("Unexpected part layout on "+key(id));
    for(int i=0;i<2;i++){
        const auto &m=parts[parts.size()-2+i];
        if(m.drive!=(i?COUNTER:COIL)||m.axle!=X||m.pivot.y!=0||m.pivot.z!=0)
            throw runtime_error("Unexpected wheel axis on "+key(id));
        float back=0;
        for(V p:m.p)back=std::max(back,m.pivot.x-p.x);
        if(fabsf(back/obj.sketchScale.x-23.5f)>.001f)
            throw runtime_error("Expected original 47-unit shoes on "+key(id));
    }
}

int main(int argc,char **argv)try{
    if(argc!=2)throw runtime_error("Usage: wheels EMPTY_OUTPUT_DIRECTORY (input via TARE_MESH_DIR)");
    fs::path out=argv[1];
    if(!fs::is_directory(out)||!fs::is_empty(out))
        throw runtime_error("Choose an empty output directory");
    for(int id:{JUDGE,WRIT,THORN}){
        HullData obj=loadMesh(id,1);
        checkStock(obj,id);
        clearWheels(obj);
        save(out/(key(id)+"1.dat"),obj);
    }
    return 0;
}catch(const exception &e){
    cerr<<e.what()<<"\n";
    return 1;
}
