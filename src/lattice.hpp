#pragma once
#include "core.hpp"
// Evaluate core.hpp's scalar cell at four or eight adjacent corners.
// Keep the same order of float operations during interpolation.
#if defined(__AVX2__) && !defined(TARE_SCALAR_CELLS)
#include <immintrin.h>
#endif
// Scalar fallback reads the same x-fastest vertex order.
inline void lattice8(float (&v)[8],int x,int y,int z){
#if defined(__AVX2__) && !defined(TARE_SCALAR_CELLS)
    constexpr unsigned X=132517u,Y=7191773u,Z=195328593u;
    __m256i a=_mm256_set1_epi32(int(x*X+y*Y+z*Z));
    a=_mm256_add_epi32(a,_mm256_setr_epi32(0,X,Y,X+Y,Z,X+Z,Y+Z,X+Y+Z));
    a=_mm256_xor_si256(a,_mm256_srli_epi32(a,16));
    a=_mm256_mullo_epi32(a,_mm256_set1_epi32(0x7feb352du));
    a=_mm256_xor_si256(a,_mm256_srli_epi32(a,15));
    a=_mm256_mullo_epi32(a,_mm256_set1_epi32(int(0x846ca68bu)));
    a=_mm256_xor_si256(a,_mm256_srli_epi32(a,16));
    auto f=_mm256_cvtepi32_ps(_mm256_srli_epi32(a,8));
    _mm256_storeu_ps(v,_mm256_mul_ps(f,_mm256_set1_ps(1.f/16777216.f)));
#else
    for(int i=0;i<8;i++)v[i]=cell(x+(i&1),y+((i>>1)&1),z+(i>>2));
#endif
}
inline void lattice4(float (&v)[4],int x,int y){
#if defined(__AVX2__) && !defined(TARE_SCALAR_CELLS)
    constexpr unsigned X=132517u,Y=7191773u;
    __m128i a=_mm_set1_epi32(int(x*X+y*Y));
    a=_mm_add_epi32(a,_mm_setr_epi32(0,X,Y,X+Y));
    a=_mm_xor_si128(a,_mm_srli_epi32(a,16));
    a=_mm_mullo_epi32(a,_mm_set1_epi32(0x7feb352du));
    a=_mm_xor_si128(a,_mm_srli_epi32(a,15));
    a=_mm_mullo_epi32(a,_mm_set1_epi32(int(0x846ca68bu)));
    a=_mm_xor_si128(a,_mm_srli_epi32(a,16));
    auto f=_mm_cvtepi32_ps(_mm_srli_epi32(a,8));
    _mm_storeu_ps(v,_mm_mul_ps(f,_mm_set1_ps(1.f/16777216.f)));
#else
    for(int i=0;i<4;i++)v[i]=cell(x+(i&1),y+(i>>1));
#endif
}
