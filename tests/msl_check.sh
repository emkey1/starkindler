#!/bin/bash
# Type-checks the Metal shader source with plain clang by faking metal_stdlib.
cd "$(dirname "$0")/.."
SRCDIR=$(pwd); cat > /tmp/msl_dump.cpp <<'E2'
#include "SRCDIR/src/shaders.h"
#include <cstdio>
int main(){ fputs(SH_MSL_HEAD,stdout); fputs(SH_COMMON,stdout); fputs(SH_MSL_MAIN,stdout); }
E2
sed -i "s#SRCDIR#$SRCDIR#" /tmp/msl_dump.cpp; g++ -w -o /tmp/msl_dump /tmp/msl_dump.cpp && /tmp/msl_dump | sed 's/#include <metal_stdlib>/#include "fake_metal.h"/' > /tmp/check.cpp
cat > /tmp/fake_metal.h <<'E2'
#pragma once
typedef float float2 __attribute__((ext_vector_type(2))); typedef float float3 __attribute__((ext_vector_type(3))); typedef float float4 __attribute__((ext_vector_type(4)));
typedef unsigned int uint; typedef unsigned char uchar; typedef unsigned char uchar4 __attribute__((ext_vector_type(4))); typedef signed char char3 __attribute__((ext_vector_type(3)));
#define constant const
#define device
#define thread
#define vertex
#define fragment
struct packed_float3 { float x,y,z; operator float3() const { return (float3){x,y,z}; } }; struct packed_float2 { float x,y; operator float2() const { return (float2){x,y}; } }; struct packed_uchar4 { uchar x,y,z,w; operator uchar4() const { return (uchar4){x,y,z,w}; } }; struct packed_char3 { signed char x,y,z; operator char3() const { return (char3){x,y,z}; } };
namespace metal {
struct float4x4 { float4 c[4]; float4 operator[](int i) const { return c[i]; } }; float4 operator*(const float4x4&, float4);
#define G(T) T fract(T); T floor(T); T sin(T); T cos(T); T exp(T); T sqrt(T); T acos(T); T abs(T); T pow(T,T); T min(T,T); T max(T,T); T clamp(T,T,T); T mix(T,T,T); T step(T,T); T smoothstep(T,T,T); T fwidth(T); T dfdx(T); T dfdy(T);
G(float) G(float2) G(float3) G(float4)
#define M(T) T mix(T,T,float); T clamp(T,float,float); T max(T,float);  T min(T,float); float dot(T,T); float length(T); T cross(T,T); T normalize(T); T reflect(T,T);
M(float2) M(float3) M(float4)
namespace coord { struct A{}; constexpr A normalized; } namespace address { struct A{}; constexpr A clamp_to_edge, repeat; } namespace filter { struct A{}; constexpr A linear; } namespace compare_func { struct A{}; constexpr A less_equal; } namespace mag_filter { struct A{}; constexpr A nearest; } namespace min_filter { struct A{}; constexpr A linear; } namespace mip_filter { struct A{}; constexpr A linear; }
struct max_anisotropy { constexpr max_anisotropy(int){} };
struct sampler { template<class... T> constexpr sampler(T...){} };
struct level { level(float); }; template<class T> struct texture2d { float4 sample(sampler, float2) const; float4 sample(sampler, float2, level) const; }; template<class T> struct texture2d_array { float4 sample(sampler, float2, uint) const; }; template<class T> struct depth2d { float sample_compare(sampler, float2, float) const; };
void discard_fragment();
}
E2
# constructors like float3(a, b) become overloaded helper calls so clang can check them
python3 - <<'E2'
import re
s=open('/tmp/check.cpp').read()
s=s.replace('#define vec2 float2','').replace('#define vec3 float3','').replace('#define vec4 float4','').replace('#define mat4 float4x4','')
s=re.sub(r'\[\[[^\]]*\]\]','',s)
s=re.sub(r'\bvec([234])\s*\(',r'mk\1(',s); s=re.sub(r'\bvec([234])\b',r'float\1',s); s=s.replace('mat4','float4x4'); s=re.sub(r'\bchar3\(',r'(char3)(',s); s=re.sub(r'\buchar4\(',r'(uchar4)(',s)
s=re.sub(r'\b(vertex|fragment)\b','',s)
helpers='''
template<class A> float2 mk2(A a){ if constexpr(__is_same(A,packed_float2)) return a; else { float2 r=(float)a; return r; } } inline float2 mk2(float a,float b){ return (float2){a,b}; }
inline float3 mk3(float a){ float3 r=a; return r; } inline float3 mk3(packed_float3 a){ return a; } inline float3 mk3(float a,float b,float c){ return (float3){a,b,c}; } inline float3 mk3(float2 a,float b){ return (float3){a.x,a.y,b}; } inline float3 mk3(char3 a){ return __builtin_convertvector(a,float3); }
inline float4 mk4(float a){ float4 r=a; return r; } inline float4 mk4(uchar4 a){ return __builtin_convertvector(a,float4); } inline float4 mk4(float3 a,float b){ return (float4){a.x,a.y,a.z,b}; } inline float4 mk4(float2 a,float b,float c){ return (float4){a.x,a.y,b,c}; } inline float4 mk4(float a,float b,float c,float d){ return (float4){a,b,c,d}; }
'''
s=s.replace('using namespace metal;','using namespace metal;'+helpers,1)
open('/tmp/check.cpp','w').write(s)
E2
clang++ -std=c++17 -fsyntax-only -I/tmp -Wno-everything /tmp/check.cpp && echo "Metal shaders type-check OK"
