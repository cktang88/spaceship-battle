#include "../../src/core.hpp"
struct Image {
    int w,h;
    vector<V> p;
    Image(int w,int h):w(w),h(h),p(w*h,O){}
};
#include "../../src/capture.inl"
int main(){
    for(int w:{120,128,144,152,160,168,184,192}){
        int h=int(.5f+w/2.39f);
        Image a(w,h);
        for(int j=0;j<h;j++)for(int i=0;i<w;i++)
            a.p[i+w*j]=V(.003483f,i==w/2?256.f:0.f,.00001f+2*i+.03f*j);
        auto old=a.p;
        capture::conform(a,192,80);
        for(int y=0;y<80;y++)for(int x=0;x<192;x++){
            V q=a.p[x+y*192];
            assert(abs(q.x-.003483f)<1.e-7f);
            assert(q.y>=0&&q.y<=256.f);
            if(abs((x+.5)*w/192.-.5-w/2)>1.01)assert(q.y==0);
            if(x>0)assert(a.p[x+y*192-1].z<=q.z);
        }
        if(w==192)assert(a.p==old);
    }
    cout<<"8 gates, monotone ramps, linear highlights, flat field and 1:1 bypass passed\n";
}
