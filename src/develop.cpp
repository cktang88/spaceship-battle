// Stream camera RGB negatives to the monitor before or after optical printing.
// Each byte pair in the incoming planar buffer is one 10-bit log code.
// RGB output is interleaved little-endian. Range log, then display transfer,
// then text and delivery conversion (separate steps).
#include "core.hpp"
#include "negative.hpp"
#include <omp.h>
struct Camera { float exposure=1; };
struct FilmLook { float glow=1,grain=1,flare=1,sat=1; };
#include "develop.inl"
#include "print.inl"
struct Lab{
    int width=1920,height=804,shot=0,first=0,count=0,threads=1;
    bool eight=false,print=false;
    float exposure=1,glow=.044f,falloff=.089f,grain=.83f,satGain=.94f;
    string type;
    explicit Lab(int argc,char** argv){
        for(int i=1;i<argc;i++){
            string a=argv[i];
            auto arg=[&](){if(++i==argc)throw runtime_error("Value missing for "+a);return string(argv[i]);};
            if(a=="--w")width=stoi(arg());
            else if(a=="--h")height=stoi(arg());
            else if(a=="--shot")shot=stoi(arg());
            else if(a=="--first")first=stoi(arg());
            else if(a=="--cpu")threads=stoi(arg());
            else if(a=="--expect")count=stoi(arg());
            else if(a=="--ev")exposure=exp2f(stof(arg()));
            else if(a=="--8")eight=true;
            else if(a=="--print")print=true;
            else if(a=="--titles")type=arg();
            else if(a=="--glow")glow=stof(arg());
            else if(a=="--grain")grain=stof(arg());
            else if(a=="--sat")satGain=stof(arg());
            else if(a=="--falloff")falloff=stof(arg());
            else throw runtime_error(a);
        }
        if(!type.empty()&&(width!=1920||height!=804))throw runtime_error("Title reel needs a 1920 x 804 gate");
        if(width<4||height<4||threads<=0)throw runtime_error("Invalid processor settings");
    }
    void scan(){
        ios::sync_with_stdio(false);
        cin.tie(nullptr);
        omp_set_num_threads(threads);
        const size_t n=size_t(width)*height;
        vector<uint16_t> log(3*n),rgb(eight?0:3*n);
        vector<uint8_t> mon(eight?3*n:0);
        float lin[1024],view[1024];
        for(int j=0;j<1024;j++){
            lin[j]=negative::decode(j)*exposure;
            view[j]=monitor(lin[j]);
        }
        auto write=[&](int i,V signal){
            for(int j=0;j<3;j++){
                if(eight)mon[i*3+j]=uint8_t(sat(signal[j])*255.f+.5f);
                else rgb[i*3+j]=uint16_t(sat(signal[j])*65535.f+.5f);
            }
        };
        int seq=0;
        printlab::Finishing film(width,height,shot);
        printlab::Titles screen;
        if(!type.empty())screen.open(type);
        film.glare=glow;film.grain=grain;film.saturation=satGain;film.falloff=falloff;
        Image image;
        if(print)image=Image(width,height);
        while(true){
            cin.read((char*)log.data(),log.size()*2);
            if(cin.gcount()==0&&cin.eof())break;
            if(cin.gcount()!=long(log.size()*2))throw runtime_error("Truncated camera frame");
            int bad=0;
            #pragma omp parallel for reduction(|:bad)
            for(size_t i=0;i<n;i++){
                int g=log[i],b=log[n+i],r=log[n*2+i];
                if((r|g|b)>1023){bad=1;continue;}
                if(print)image.p[i]=V(lin[r],lin[g],lin[b]);
                else write(i,V(view[r],view[g],view[b]));
            }
            if(bad)throw runtime_error("Camera sample outside 10-bit range");
            if(print){
                int frame=first+seq;
                film.scatter(image);
                const uint seed=h32(frame+57413u);
                #pragma omp parallel for
                for(int y=0;y<height;y++)for(int x=0;x<width;x++){
                    int i=y*width+x;
                    write(i,film.develop(image,i,x,y,seed));
                }
            }
            if(!type.empty()){
                if(eight)screen.apply(mon.data(),first+seq);
                else screen.apply(rgb.data(),first+seq);
            }
            if(eight)cout.write((char*)mon.data(),mon.size());
            else cout.write((char*)rgb.data(),rgb.size()*2);
            if(!cout)throw runtime_error("Display stream closed");
            seq++;
        }
        if(!seq||(count&&seq!=count))throw runtime_error("Unexpected frame count "+to_string(seq));
    }
};
int main(int argc,char** argv)try{
    Lab l(argc,argv);l.scan();return 0;
}catch(std::exception &e){cerr<<e.what()<<endl;return 1;}
