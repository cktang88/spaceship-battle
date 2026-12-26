// Integrate the existing sky as a cosine-weighted hemispheric field at the yard.
// Build from the project root. See Photometry.md for units and assumptions.
#include "heavens.inl"
#include <numbers>
using D = glm::dvec3;
double Y709(D x) { return dot(x, D(.2126,.7152,.0722)); }
struct Receiver {
    const char *label;
    V n;
    D disk{}, rings{};
    double lambert = 0;
};
struct Component {
    D energy{}, moment{};
    double total = 0;
    void add(D radiance,V d,double weight) {
        energy += weight*radiance;
        moment += D(d)*weight*Y709(radiance);
        total += weight*Y709(radiance);
    }
    void report(const char* label) const {
        D dir = normalize(moment);
        printf("%s sum(L*dOmega/pi) %.7f %.7f %.7f, centroid %.5f %.5f %.5f, mean cosine %.6f\n",
               label,energy.x,energy.y,energy.z,dir.x,dir.y,dir.z,length(moment)/total);
    }
};
int main(int argc,char **argv) {
    Sky sky;
    sky.load();
    // Fix a repeatable calibration point. Suppress both moons and celestial background.
    sky.sun=unit(V(-.38,.90,-.18));
    sky.solar=V(1.48,1.29,1.103);
    sky.rock=sky.other=O;
    sky.starlight=sky.day=0;
    const int count = argc>1 ? stoi(argv[1]) : 1000000;
    const float da = argc>2 ? stof(argv[2]) : .0004f;
    const float t = argc>3 ? stof(argv[3]) : 0;
    if(count<=0 || da<0 || !isfinite(da) || !isfinite(t))return 1;
    ofstream raw;
    if(argc>4) {
        raw.open(argv[4],ios::binary);
        if(!raw)throw runtime_error("Could not create sample file");
    }
    sky.spin=ry(PI+.31f+t*.000142f)*rz(.2f)*rx(.16f);
    Sky noDisk = sky;
    noDisk.giant=0;
    const V c = unit(sky.center);
    const double w = 4.0/count; // ΔΩ/π, equal solid angle samples over 4π
    Receiver receivers[]={{"center",c},{"away",-c},{"sun",sky.sun},{"anti",-sky.sun},
        {"+X",X},{"-X",-X},{"+Y",Y},{"-Y",-Y},{"+Z",Z},{"-Z",-Z},
        {"pole",sky.pole},{"-pole",-sky.pole}};
    Component disk, rings;
    double projected=0, daylit=0, isotropicRing=0, moonDelta=0;
    const float muStar = std::abs(dot(sky.sun,sky.pole));
    Sky withMoons=sky;
    withMoons.rock=unit(V(-.429,.077,-.88));
    withMoons.other=unit(V(.913,-.072,-.389));
    const float C2 = dot(sky.center,sky.center);
    const float pn = dot(sky.center,sky.pole);
    for(int i=0;i<count;i++) {
        const double y=1-2*(i+.5)/count;
        const double rr=sqrt(1-y*y);
        const double phi=i*(std::numbers::pi*(3-sqrt(5.)));
        V d=V(rr*cos(phi),y,rr*sin(phi));
        if(dot(d,withMoons.rock)>.996f || dot(d,withMoons.other)>.994f)
            moonDelta+=w*std::max(0.f,dot(d,c))*Y709(withMoons.view(d,da)-sky.view(d,da))/Y709(sky.solar);
        float pv=dot(sky.center,d);
        float b2=C2-pv*pv;
        bool planet=pv>0 && b2<=1;
        float hit=planet?pv-sqrtf(std::max(0.f,1.f-b2)):1e5f;
        double mu0 = 0;
        if(planet) {
            V N=unit(hit*d-sky.center);
            mu0=std::max(0.f,dot(N,sky.sun));
            projected+=w*dot(c,d);
            if(mu0>0)daylit+=w*dot(c,d);
        }
        // Compute transmittance only to subtract any photography black level
        // visible between the rings. Sky::view performs the actual transport.
        float ang=dot(d,sky.pole);
        float transmission=1;
        if(std::abs(ang)>1e-5f) {
            float k=pn/ang;
            if(k>0 && k<hit) {
                float mu=std::abs(ang);
                V q=k*d-sky.center;
                float tau=sky.density(length(q),da*.55f*k/(.15f+mu));
                transmission=expf(-tau/mu);
                // Independent, unit-albedo single scattering in a plane-parallel slab.
                // Limit this comparison to the star-facing oblique yard view.
                if(tau>0 && dot(sky.sun,sky.pole)*pn<0 &&
                    (dot(q,sky.sun)>=0 || length(cross(q,sky.sun))>=1.f))
                    isotropicRing+=w*std::max(0.f,dot(c,d))*.25*muStar/(mu+muStar)*
                                  (-std::expm1(-tau*(1./mu+1./muStar)));
            }
        }
        if(transmission==1 && !(pv>0 && b2<1.26f))continue;
        V L=sky.view(d,da);
        V R=noDisk.view(d,da);
        D ld=D(L-R);
        D lr=D(R-(planet?O:sky.night(d)*transmission));
        if(raw.is_open()) {
            // Nine native floats. The two RGB terms already contain the solid angle / π.
            static_assert(sizeof(V)==3*sizeof(float));
            V block[3]={d,ld*w,lr*w};
            raw.write(reinterpret_cast<const char*>(block),sizeof(block));
        }
        disk.add(ld,d,w);
        rings.add(lr,d,w);
        for(auto &rec:receivers) {
            double projectedWeight=w*std::max(0.f,dot(rec.n,d));
            rec.disk+=ld*projectedWeight;
            rec.rings+=lr*projectedWeight;
            rec.lambert+=mu0*projectedWeight;
        }
    }
    printf("samples %d, sky footprint %.8f rad, epoch %.1f s\n",count,da,t);
    printf("Projected Ω/π %.8f (exact %.8f), illuminated fraction %.6f, key luma %.6f\n",
           projected,1./C2,daylit/projected,Y709(sky.solar));
    printf("Center-facing isotropic ring/key %.8f, change from adding both moons %.8f\n",
           isotropicRing,moonDelta);
    disk.report("disk");
    rings.report("ring");
    printf("normal     lambert  disk/key  ring/key total/key | (disk + ring) coefficients in scene-linear RGB\n");
    for(const auto &rec:receivers) {
        D a=rec.disk+rec.rings;
        double denom=Y709(sky.solar);
        printf("%-7s %10.7f %9.6f %9.6f %9.6f | %.6f %.6f %.6f\n",
               rec.label,rec.lambert,Y709(rec.disk)/denom,Y709(rec.rings)/denom,Y709(a)/denom,a.x,a.y,a.z);
    }
    if(raw.is_open()) {
        raw.close();
        if(!raw)throw runtime_error("Could not finish sample file");
    }
    if(count>=500000 && std::abs(projected-1./C2)>2.e-4)
        throw runtime_error("Projected disk area differs from analytic value");
}
