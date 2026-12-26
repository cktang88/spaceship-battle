#pragma once
#include <algorithm>
#include <cstdint>
#include <vector>
#include <cmath>
// Private log curve over camera-linear RGB. Planes use H.264 identity
// order (G,B,R). No print curve, display clipping, lens flare or grain.
namespace negative {
constexpr float scale=256.f, steps=1023.f, ceiling=256.f;
inline uint16_t encode(float v){
    float x=std::clamp(v,0.f,ceiling);
    return static_cast<uint16_t>(.5f+std::log1p(x*scale)*(steps/std::log1p(ceiling*scale)));
}
inline float decode(int v){
    return std::expm1(v*(std::log1p(ceiling*scale)/steps))/scale;
}
template<class Pixels>
std::vector<uint16_t> scan(const Pixels& p,float exposure){
    const size_t n=p.size();
    std::vector<uint16_t> out(3*n);
    #pragma omp parallel for
    for(size_t i=0;i<n;i++){
        auto c=p[i]*exposure;
        out[i]=encode(c.g);out[n+i]=encode(c.b);out[n*2+i]=encode(c.r);
    }
    return out;
}
}
