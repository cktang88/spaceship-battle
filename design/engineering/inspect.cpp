// A physical orthographic camera for scaled side elevations and a pointed macro
// inspection. The light, materials, fit and geometry come from the movie.
// Build and examples in Exterior.md. Grid units are metres, eye is a direction.
#include "../../src/trace.hpp"
#include "../../src/shading.inl"
#include "../../src/develop.inl"
struct Instrument {
    Sky sky;Textures tex;Trace scene;
    int width,height,passes;
    string directory;
    Instrument(int w,int h,int n,int cpus,string path):scene(cpus),width(w),height(h),passes(n),directory(path){
        omp_set_num_threads(cpus);sky.load();tex.load();filesystem::create_directories(path);
    }
    static V xyz(const string& s){
        auto row=split(s,',');
        if(row.size()!=3)throw runtime_error("Expected three coordinates. Received "+s);
        return V(stof(row[0]),stof(row[1]),stof(row[2]));
    }
    void capture(vector<string> row){
        if(row.size()!=12)throw runtime_error("Expected 12 columns");
        int id=hullid(row.at(0));
        V center=xyz(row[2])*.001f;
        float W=.001f*stof(row[3]); // field width at the target
        V shaft=unit(xyz(row[4]));
        float fov=stof(row[5]);
        V vertical=std::abs(shaft.y)>.98f?-Z:Y;
        V across=unit(cross(vertical,shaft)),up=cross(shaft,across);
        float distance=fov>0?.5f*W/tanf(fov*DEG*.5f):1.03f*length(bounds[id]);
        V eye=center+shaft*distance;
        sky.sun=unit(xyz(row[6]));
        float ev=stof(row[7]),time=stof(row[8]);
        Body obj{id,{O,I}};
        obj.clock=time;obj.thr=stof(row[9]);obj.temp=stof(row[10]);obj.light=stof(row[11]);
        scene.begin();
        scene.add(obj,2);
        if(id==SOUND)for(int j=0;j<12;j++)for(float s:{-1.f,1.f})for(float a:{-1.f,1.f}){
            V p(-2.302f+.278854f*j,-.074872f+.018f*a,1.184f*s);
            scene.add({LIP,{p,s<0?rx(PI):I}},2);
        }
        scene.end();
        Lighting lit{sky,tex,scene};
        lit.px=W/(float(width)*distance);lit.quality=2;lit.setSun();
        float step=W/width;
        vector<unsigned char> pixels(width*height*3);
        Watch watch;
        uint64_t hits=0;
        double lumen=0;
        #pragma omp parallel for schedule(dynamic,4) reduction(+:hits,lumen)
        for(int y=0;y<height;y++){
            for(int x=0;x<width;x++){
                V s=O;int k=y*width+x;
                float r0=cell(x,y,96),r1=cell(x,y,108);
                for(int i=0;i<passes;i++){
                    float u=fract(.5f+.75487767f*i),v=fract(.5f+.56984029f*i);
                    V dx=step*((x+u-.5f*width)*across+(.5f*height-y-v)*up);
                    V p=fov>0?eye:eye+dx,d=fov>0?unit(center+dx-eye):-shaft;
                    Hit hit;
                    if(!scene.trace(p,d,hit))continue;
                    ++hits;
                    float phase=fract(r0+.81917251f*i),angle=fract(r1+.61803399f*i);
                    s+=lit.shade(p,d,hit,phase,angle);
                }
                lumen+=luma(s);
                V c=neutral(s*(exp2f(ev)/passes));
                for(int a=0;a<3;a++)pixels[3*k+a]=int(255.f*sat(c[a])+.5f);
            }
        }
        string name=directory+"/"+row[1]+".ppm";
        ofstream out(name,ios::binary);out<<"P6\n"<<width<<" "<<height<<"\n255\n";
        out.write((char*)pixels.data(),pixels.size());
        if(!out.good())throw runtime_error("Failed to write "+name);
        cout<<row[1]<<","<<row[0]<<","<<setprecision(7)<<step*1000<<","<<fov<<","<<hits<<","<<passes*width*height
            <<","<<8625.*lumen/std::max(uint64_t(1),hits)<<","<<watch.elapsed()<<endl;
    }
};
int main(int argc,char**argv){
    if(argc<3||argc>7){
        cerr<<"inspect FILE.psv DIRECTORY [width=1080] [height=700] [samples=4] [threads=1]\n";
        return 1;
    }
    ifstream f(argv[1]);string row;if(!getline(f,row))throw runtime_error("Missing schedule");
    Instrument bench(argc>3?stoi(argv[3]):1080,argc>4?stoi(argv[4]):700,argc>5?stoi(argv[5]):4,argc>6?stoi(argv[6]):1,argv[2]);
    cout<<"view,hull,nominal_metres_per_pixel,fov_deg,hit_rays,rays,mean_luminance_cd_m2,elapsed_s\n";
    while(getline(f,row))if(row.size()>2&&row[0]!='#')bench.capture(split(row));
}
