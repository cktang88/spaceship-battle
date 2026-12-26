#include "fleet.hpp"
template<class T> void writev(ostream &f,const T&t){f.write((char*)&t,sizeof(T));}
template<class T> void writea(ostream &f,const vector<T> &ar){uint n=ar.size();writev(f,n);f.write((char*)ar.data(),sizeof(T)*n);}
int main(int argc,char** argv){
    ofstream palette("workshop/finishes.bin",ios::binary);writev(palette,finishes);
    for(int i=0;i<NHULL;i++)for(int d=0;d<=2;d++){
        HullData obj=Build(i,d).make(i);
        ofstream f("workshop/meshes/"+key(i)+to_string(d)+".dat",ios::binary);
        if(!f.good())return 1;
        writev(f,obj.sketchScale);writev(f,obj.sketchOrigin);
        uint n=obj.parts.size();writev(f,n);
        for(auto &m:obj.parts){
            writev(f,m.drive);writev(f,m.axle);writev(f,m.pivot);writev(f,m.speed);
            writea(f,m.p);writea(f,m.t);writea(f,m.col);
        }
        cerr<<key(i)<<d<<" "<<obj.count()<<" / "<<n<<"  "<<obj.sketchScale.x<<","<<obj.sketchScale.y<<","<<obj.sketchScale.z<<"\n";
    }
}
