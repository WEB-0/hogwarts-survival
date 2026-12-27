#include <metal_stdlib>
using namespace metal;
struct View {float4 eye,axis,r,u;};
struct State {float4 info,screen; View play; float4 fx,tip,shock,impact;};
constant float a=16./9.;
constant float pi=3.14159265359;
constexpr sampler linearS(coord::normalized,address::clamp_to_edge,filter::linear);
constexpr sampler pointS(coord::normalized,address::clamp_to_edge,filter::nearest);
constexpr sampler envS(coord::normalized,s_address::repeat,t_address::clamp_to_edge,filter::linear,mip_filter::linear);
constexpr sampler materialS(coord::normalized,address::repeat,filter::linear,mip_filter::linear,max_anisotropy(4));
constexpr sampler compareS(coord::normalized,address::clamp_to_edge,filter::linear,compare_func::less_equal);
float hash(float2 p){
 float3 v=fract(p.xyx*float3(.1031,.103,.0973));
 v+=dot(v,v.yzx+33.33);
 return fract((v.x+v.y)*v.z);
}
float noise(float2 p){
 float2 i=floor(p),f=fract(p);
 f=f*f*(3.-2.*f);
 return mix(mix(hash(i),hash(i+float2(1,0)),f.x),mix(hash(i+float2(0,1)),hash(i+1.),f.x),f.y);
}
float fbm(float2 p){
 float n=0., k=.5;
 for(int j=0;j<5;j++){
  n+=k*noise(p);k*=.52;p=float2(p.x*1.63-p.y*1.19,p.y*1.63+p.x*1.19)+9.77;
 }
 return n;
}
float3 colorize(float3 al,float sat){return mix(float3(dot(al,float3(.26,.61,.13))),al,sat);}
constexpr sampler mipS(coord::normalized,address::clamp_to_edge,filter::linear,mip_filter::linear);
float3 tone(float3 c){
  c=max(float3(.00001),c);
  float3 q=(c*(1.59*c+.109))/(c*(1.54*c+.961)+.235);
  float3 srgb=pow(saturate(q),float3(1./2.22));
  return colorize(srgb,.95);
}
