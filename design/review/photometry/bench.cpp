// Build instructions in ../Photometry.md. No scene construction or film render.
#include "trace.hpp"
#include "shading.inl"
#include "negative.hpp"
using D = glm::dvec3;
const D luma709(.2126,.7152,.0722);
constexpr double unitY=8625.;
const double pi64=std::acos(-1.);

struct Test {
    Sky sky;
    // Integrate normal-incidence equivalent white by deterministic angular quadrature.
    // Set both catalog and stellar disk to zero, preserving direct illumination on clouds.
    void skyFlux(const char* label, int count=131072, const string &file="") {
        ofstream out;
        if(!file.empty()) out.open(file,ios::binary);
        D skyI[6]{};
        V c=unit(sky.center), s=sky.sun;
        const V normals[]={c,-c,s,-s,sky.pole,-sky.pole};
        for(int i=0;i<count;i++){
            double x=(i+.5)/count, a=(2.-.6180339887498948482)*2.*pi64*i;
            double y=1.-2.*x,r=std::sqrt(1.-y*y);
            V d=V(r*cos(a),y,r*sin(a));
            D light=D(sky.view(d,.0004f))*(4./count);
            if(out.is_open()){
                V samples[]={d,V(light)};
                out.write(reinterpret_cast<const char*>(samples),sizeof samples);
            }
            for(int j=0;j<6;j++) skyI[j]+=light*std::max(0.,(double)dot(d,normals[j]));
        }
        cout<<label<<" indirect illuminance [lx] planet, opposite, star, opposite, pole, opposite\n";
        for(int j=0;j<6;j++){
            bool july=!sky.arrival&&length2(sky.center)<5;
            V fit=sky.arrival?O:openSky(normals[j],july);
            V initial=july?V(.015f)*sat(dot(normals[j],c)):fit;
            cout<<j<<" integrated "<<dot(skyI[j],luma709)*pi64*unitY
                <<" initial "<<luma(initial)*pi64*unitY<<" current "<<luma(fit)*pi64*unitY<<"\n";
        }
    }
    void checkSkies(const string &file) {
        sky.load();
        sky.day=sky.starlight=0;
        cout<<"Yard stellar radius "<<sky.starRadius()<<endl;
        skyFlux("Yard");
        V start(104228.939f,-12344.965f,57674.845f);
        V velocity(10.3783f,-4.35594f,-19.6879f);
        sky.rock=unit(V(-.138f,.28f,-.56f));
        sky.other=unit(V(-.487,-1,.371));
        for(float a: {0.f,3.147f,8.f}){
            float u=a/8;
            V eye=V(46.194f-7.383f*u,5.91f+2.33f*u,27.23f+1.586f*u);
            sky.center=-(start+eye+velocity*(a-3.147f))/60000.f;
            sky.spin=ry(PI+.31f+(a-16)*.000142f)*rz(.2f)*rx(.16f);
            cout<<"seconds "<<a<<'\n';
            skyFlux("July encounter",262144,a==3.147f?file:"");
        }
        sky.arrival=true;
        sky.sun=unit(V(.47f,.145f,-1.f));
        sky.solar=V(1.676f,2.14f,2.819f);
        sky.center=unit(V(.975,.092,-.227));
        cout<<"Sirius stellar radius "<<sky.starRadius()<<endl;
        skyFlux("Sirius");
    }
};
// For each tested view, compute total reflected fraction under uniform illumination.
// Integrate the diffuse term in cosine-weighted directions and the specular term
// in GGX-distributed half vectors. Both use the same evaluator as production.
void furnace(bool worst=false,bool legacy=false) {
    const int count=8192;
    for(int m:{BLACK,IRON,STEEL,TITANIUM,GOLD,GLASS,WHITE,SEAM,RADIATOR,FROST}){
        if(worst&&m!=WHITE)continue;
        auto a=finishes[m];
        if(worst)a.rough=.188f;
        Coating c(m,worst?V(.94f):srgb(a.color),a.rough,a.metal);
        if(legacy)c.diffuse=V(.94f);
        Coating spec=c;spec.diffuse=O;
        cout<<"material "<<m<<" max reflected fraction at view cosines 1, .5, .2, .05, .01\n";
        for(float nv:{1.f,.5f,.2f,.05f,.01f}){
            V v(sqrtf(1.f-nv*nv),0,nv);
            double a2=sq(sq(a.rough))+2.87e-6;
            D total(0);
            for(int i=0;i<count;i++){
                float q=(i+.5f)/count;
                double phi=i*2*pi64*.618033988749894848;
                V basis=V(cos(phi),sin(phi),0.);
                V l=sqrtf(q)*basis+sqrtf(1.f-q)*Z;
                total+=D(c.eval(Z,v,l,ONE,2.87e-6f,0))/double(l.z);
                double t=a2*q/(1.-q);
                V h=unit(float(std::sqrt(t))*basis+Z);
                float vh=dot(v,h);
                if(vh<=0)continue;
                V wi=reflect(-v,h);
                if(wi.z<=0)continue;
                double Dhat=a2/std::pow(1.+(a2-1.)*h.z*h.z,2);
                total+=D(spec.eval(Z,v,wi,ONE,2.87e-6f))*(4.*vh/(Dhat*h.z));
            }
            cout<<glm::compMax(total)/count<<' ';
        }
        cout<<'\n';
    }
}
void fixtures() {
    Trace scene(1);
    Sky sky;Textures data;
    Lighting light{sky,data,scene};
    for(int m:{COLD,LAMP,RED,BLUE,EMBER}){
        Body b{(m==RED||m==EMBER)?JUDGE:SOUND,{O,I}};
        double L=unitY*luma(light.radiator(b,m,O));
        cout<<"fixture "<<m<<" unit activity, phase zero, cd/m² "<<L
            <<" 1 m² sample at 10 m, lx "<<L/(100.+1./pi64)<<'\n';
    }
    // The field rectangle is largely empty. Use the centre of a real
    // 7 mm vertical land in cell 36 of the high-detail starboard slot.
    // That point is x = −16.66 m, z = .5 + 36 × 6.25 / 72 + .0145 m.
    // The low and high pursuit throttles are .033 and .129.
    Body g{NEEDLE,{O,I}};
    V slot(-.01666f,-.00036f,.0036395f);
    g.clock=-475.f*slot.y/5.f;
    for(float thr:{0.f,.033f,.129f,.47f,1.f}){
        g.thr=thr;
        double L=unitY*luma(light.radiator(g,BLUE,slot));
        cout<<"Gannet at central guide, phase zero, throttle "<<thr<<" Y cd/m² "<<L
            <<" 1 m² sample at 10 m, lx "<<L/(100.+1./pi64)<<'\n';
    }
}
int main(int argc, char **argv){
    cout<<std::fixed<<setprecision(6);
    furnace();
    cout<<"Legacy white (.94, roughness .188)\n";
    furnace(true,true);
    cout<<"Limiter, white (.94, roughness .188)\n";
    furnace(true);
    for(float k:{916.667f,1200.f,1320.f,1338.182f,1400.f,1570.f})
        cout<<"K "<<k<<" Y cd/m² "<<unitY*luma(incandescence(k))<<'\n';
    cout<<"Log code 1 "<<negative::decode(1)<<" half code cd/m² at unity exposure "<<unitY*negative::decode(1)/2<<'\n';
    fixtures();
    if(argc>1&&string(argv[1])=="--fixtures")return 0;
    Test t;
    t.checkSkies(argc>1?string(argv[1]):"");
}
