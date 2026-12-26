#pragma once
#include <algorithm>

// A failed shear connection applies equal and opposite impulses to two
// surviving assemblies. The five mesh sections still locate damage sites.
// Positions in km, angles in radians, times in s. Mass is normalized to one.
namespace rupture {
constexpr float duration = .27f;
constexpr float opening = .046f;   // relative axial speed
constexpr float offset = .015f;    // y at which the impulse acts
constexpr float depth = .117f;     // equivalent rectangular mass distribution
constexpr float aft = .386f;       // station 2 at -0.114 of overall length
constexpr float fore = 1.f-aft;
struct State {
    float mass, pivot, velocity, omega, distance, angle;
};
inline float elapsed(float t){
    const float u=std::clamp(t/duration,0.f,1.f);
    // Integral of 3u² - 2u³ across release and a constant after release.
    return duration*u*u*u*(1.f-.5f*u)+std::max(0.f,t-duration);
}
inline State shoal(int section,float length,float time){
    const bool front=section>2;
    const float mass=front?fore:aft;
    const float span=mass*length;
    const float pivot=.5f*length*(front?aft:-fore);
    const float v=opening*(front?aft:-fore);
    const float w=-12.f*offset*v/(span*span+depth*depth);
    const float s=elapsed(time);
    return {mass,pivot,v,w,s*v,s*w};
}
}
