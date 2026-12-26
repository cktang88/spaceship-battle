// Studio data extractor, launched from the project root by build.py.
// This uses the film's compiled timing code. It produces no video frames.
#include "../src/production.inl"
#include "../src/effects.inl"
#include "../src/blocking.inl"
#include "../src/direction.inl"

void meters(V v) {
    cout << '[' << v.x*1000.0 << ',' << v.y*1000.0 << ',' << v.z*1000.0 << ']';
}
int main() {
    Trace tr(1);
    Sky sky;
    Textures tiles;
    Bending bend;
    Stage stage(sky,tiles,tr,bend,1024,440,edit().front(),120.f,0);
    cout << setprecision(10) << '{';
    for(int side : {1,-1}) {
        int total = side==1 ? 6400 : 8192;
        int nLanes = side==1 ? 24 : 64;
        cout << (side==1 ? "\"needle\":[" : "\"razor\":[");
        for(int k=0;k<nLanes;k++) {
            Release b=launchOf(side,k);
            if(k)cout << ',';
            cout << "{\"slot\":" << b.slot << ",\"hull\":" << b.parent << ",\"branch\":" << b.branch;
            cout << ",\"p\":";
            meters(b.p);
            cout << ",\"v\":";
            meters(b.v);
            cout << ",\"a\":";
            meters(b.a);
            cout << ",\"open\":" << doorOpen(side,b.slot) << ",\"coast\":" << b.coast << ",\"departures\":[";
            for(int j=k;j<total;j+=nLanes){
                auto q=launchOf(side,j);
                assert(q.p==b.p && q.slot==b.slot && q.parent==b.parent && q.v==b.v && q.a==b.a && q.coast==b.coast);
                assert(q.utc>=doorOpen(side,q.slot));
                if(j>k)cout << ',';
                cout << q.utc;
            }
            cout << "]}";
        }
        cout << "],";
    }
    cout << "\"pod\":[";
    // Sample the relative pose on each release in the instantaneous carrier
    // frame. Sample 0 is the physical clamp, independent of body orientation.
    for(int i=0;i<16;i++) {
        if(i)cout << ',';
        float cue=podCue(i);
        cout << "{\"slot\":" << i << ",\"p\":";
        meters(podSlot(i));
        cout << ",\"cue\":" << cue << ",\"rate\":20,\"samples\":[";
        for(int j=0;j<=200;j++) {
            if(j)cout << ',';
            float t=cue+j*.05f;
            auto a=stage.carrier(t),b=stage.lifter(t,i);
            V rel=transpose(a.r)*(b.p-a.p);
            glm::quat q=normalize(quat_cast(transpose(a.r)*b.r));
            if(j==0)assert(length(rel-podSlot(i))<.00001f);
            cout << '[';
            meters(rel);
            cout << ",[" << q.x << ',' << q.y << ',' << q.z << ',' << q.w << "]]";
        }
        cout << "]}";
    }
    cout << "]}\n";
}
