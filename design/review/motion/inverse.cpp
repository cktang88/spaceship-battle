// Primary-ray registration, with finite depth and independent directions.
#include "../../../src/production.inl"
#include "../../../src/effects.inl"
#include "../../../src/blocking.inl"
#include "../../../src/direction.inl"
int main(){
    Sky sky;
    Textures tex;
    Trace tr(1);Bending bend;
    int total=0,used=0,culled=0,weighted=0,changed=0,inside=0,witness=0;
    float maxError=0.f,maxShift=0.f;
    auto shots=edit(true);
    for(auto id:{7,11,12,15,16,17,18,19,20,23,28,40,44,45}){
        auto &cut=shots[id-1];
        int n=int(round(24*(cut.end-cut.start)));
        for(int j=0;j<n;j+=3){
            Stage s(sky,tex,tr,bend,1920,804,cut,cut.start+(j+.5f)/24.f,2);
            s.action();
            if(s.shifts.empty())continue;
            auto &cam=s.cam;
            for(auto &body:s.cast){
                if(body.h>RAZOR)continue;
                for(auto &mount:drive::mounts(tr,body.h,0).bells){
                    V pos=body.at(mount.lip);
                    V uv=cam.proj(pos);
                    if(uv.z<.006f||uv.x<0||uv.y<0||uv.x>1920||uv.y>804)continue;
                    ++total;
                    auto result=deflection::apparent(cam,pos,s.shifts);
                    V direct=unit(pos-cam.p),from=unit(result.world-cam.p);
                    V d=from,colour=O;
                    float t=length(pos-cam.p);
                    for(auto &f:s.shifts)f.apply(cam.p,d,t,colour,cam.px);
                    float pixels=length((d-direct)/cam.px);

                    float shift=length((from-direct)/cam.px);
                    if(shift>.15f)++changed;
                    if(result.weight==0){++culled;continue;}
                    if(result.weight<1)++weighted;
                    if(id==18&&j==138&&body.h==PICKET&&body.number==123&&shift>10.f){
                        auto where=cam.proj(result.world);
                        cout<<"18/138 "<<key(body.h)<<" #"<<body.number<<"   "<<uv.x<<" "<<uv.y
                            <<"   registered "<<where.x<<" "<<where.y<<"   error "<<pixels<<"\n";
                        ++witness;
                    }
                    maxError=std::max(maxError,pixels);
                    maxShift=std::max(maxShift,shift);
                    ++used;
                }
            }
        }
    }
    Camera c;
    c.lens(O,X,55);
    vector<Distortion> front{{X*5.f,1.f,.78f,.33f,Y,V(1),0,1}};
    for(int j=-80;j<=80;j++){
        V q=c.ray(c.W*.5f+j,c.H*.5f)*3.f;
        auto a=deflection::apparent(c,q,front);
        if(a.world!=q||a.weight!=1)return 1;
        ++inside;
    }
    cout<<"mouths "<<total<<"   accepted "<<used<<"   refracted "<<changed<<"   fade "<<weighted<<"   unresolved "<<culled
        <<"   nearest "<<inside<<"   max error px "<<maxError<<"   max shift px "<<maxShift<<endl;
    if(witness!=3||total<200||changed<5||maxError>1.41f||used<.9*total)return 1;
}
