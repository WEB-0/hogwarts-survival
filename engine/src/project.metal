struct ObjectVertex {float4 p,n,c;};
struct ObjectIn {float4 clip [[position]];float3 pos;float3 n;float4 col;float material [[flat]];float arm [[flat]];float3 local;};
float4 localClip(float3 p,constant View& v){
  float3 q=p-v.eye.xyz;
  float z=dot(v.axis.xyz,q);
  return float4(float2(dot(q,v.r.xyz)/v.axis.w,dot(q,v.u.xyz))*v.eye.w,z-.043,z);
}
