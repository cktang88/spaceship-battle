// Extract the renderer's actual angle-weighted corner normals before conversion
// to metres, material sorting or tint splits. Integer fields are little-endian.
#include "../src/trace.hpp"

int main(int argc,char **argv){
    if(argc<3)return 1;
    HullData h=loadMesh(hullid(argv[1]),stoi(argv[2]));
    size_t turned=0,glass=0;
    for(const Mesh &m:h.parts){
        NormalMap c;
        c.init(m);
        vector<uint> ids;
        for(uint i=0;i<c.offset.size();i++){
            if(c.offset[i])ids.push_back(i);
        }
        assert(c.smooth.size()==ids.size());
        const uint n=ids.size();
        turned+=n;
        for(auto &p:m.col)glass+=p.m==GLASS;
        if(argc==3){
            static_assert(sizeof(uint)==4 && sizeof(V)==12 && sizeof(array<V,3>)==36);
            cout.write((char*)&n,4);
            if(n){
                cout.write((char*)ids.data(),n*4);
                cout.write((char*)c.smooth.data(),n*36);
            }
        }
    }
    if(argc>3)cout<<argv[1]<<" "<<argv[2]<<" "<<h.count()<<" "<<turned<<" "<<glass<<endl;
    return 0;
}
