// Original indexed castle geometry. Share the same perspective, depth and planar reflections.
vertex ObjectIn skyline(uint id [[vertex_id]], device const float4* points [[buffer(0)]],
   device const uint* packed [[buffer(2)]],constant State& s [[buffer(1)]]){
   float4 p=points[id];uint bits=packed[id];
   float3 n=float3(uint3(bits,bits>>10,bits>>20)&1023u)/511.-1.;
   float3 a=p.xyz;
   if(s.info.w>.5)a.z=2.*s.info.x-a.z;
   return {localClip(a,s.play),p.xyz,n,float4(.72,.7,.64,0.),p.w+80.,-6.,p.xyz};
}
float3 night(float3 d,float t,texture2d<float> sky){
    float elev=atan2(max(.00001,d.z)*1.79,length(d.xy))*2./pi;
    float2 uv=float2(.464+atan2(d.x,-d.y)/(2.*pi)+.00047*t,1.-elev);
    float3 cloud=min(sky.sample(envS,uv,level(1.39)).rgb,1.31);
    float3 color=pow(max(cloud,.001),float3(1.36))*float3(.148,.211,.272);
    float3 moon=normalize(float3(-.94,.32,.278));
    float halo=saturate(dot(d,moon));
    color+=float3(.174,.281,.398)*(.96*pow(halo,23.)+2.1*pow(halo,358.));
    color+=float3(2.65,3.4,4.6)*smoothstep(.99924,.99936,halo)*(.97-.67*cloud.r);
    return mix(color,float3(.16,.232,.314),.68*exp(-6.*max(d.z,0.)));
}
int district(float3 p){
    int3 cell=clamp(int3((p+float3(172.,100.,20.))*.25),int3(0),int3(51,59,13));
    return (cell.x+52*cell.y+3120*cell.z)*6;
}
float3 fogBank(float3 color,float dist,float z,float3 dir){
    float fog=(.00176+.0023*exp(-abs(z+19.)*.117));
    float3 air=mix(float3(.105,.154,.233),float3(.035,.066,.117),smoothstep(.09,.66,dir.z));
    return mix(color,air,1.-exp(-fog*dist));
}
float3 lakeLight(float3 p,float3 D,float t,float2 pixel,texture2d<float> sky,texture2d<float> mirror){
    float2 q=p.xy*float2(.76,1.71);
    float wave=fbm(q*.48+float2(-.34,.19)*t);
    float swell=fbm(q*1.19+float2(.11,-.27)*t);
    float2 da=float2(wave-.51,swell-.52);
    float2 small=float2(noise(q*4.6+wave*4.7-t*.64),noise(q*6.7+swell*3.+t*.44))-.5;
    float3 n=normalize(float3(da*.29+small*.069,1.));
    float3 r=reflect(-D,n);
    float grazing=1.-saturate(dot(D,n));
    float2 offset=float2(.069,.142)*(da+.27*small);
    float3 a=mirror.sample(mipS,pixel+offset,level(1.08+1.21*swell)).rgb;
    float3 b=night(r,t,sky);
    float3 col=mix(a,b,.136);
    float caustic=pow(saturate(dot(r,normalize(float3(-.94,.32,.278)))),570.);
    float foam=(1.-smoothstep(.0,.64,abs(p.x+140.27+wave*.91)))*smoothstep(.51,.72,swell);
    foam*=smoothstep(-102.,-89.,p.y)*(1.-smoothstep(-6.,3.,p.y));
    return mix(float3(.009,.032,.044),col,.29+.66*pow(grazing,3.))+
       float3(.617,.914,1.42)*caustic*.83+foam*float3(.24,.41,.48);
}
float3 distantStone(float3 p,float3 n,int m,float3 D,float dist,texture2d_array<float> img){
   if(m==101){
      float high=smoothstep(-19.,187.,p.z);
      float rough=noise(p.xy*.046+p.z*.009);
      float lit=dot(n,normalize(float3(-.73,.36,.59)));
      float3 hill=float3(.027,.052,.087)*(.64+.86*rough+.48*lit);
      hill+=float3(.26,.349,.41)*smoothstep(.52,.92,high*.76+.34*rough)*smoothstep(.32,.71,n.z);
      return mix(hill,float3(.129,.182,.248),.29+.41*smoothstep(520.,2100.,dist));
   }
   bool roof=m==83;
   float2 uv=abs(n.z)>.58?p.xy:abs(n.x)>.61?p.yz:p.xz;
   float3 raw=img.sample(materialS,uv*float2(.184,-.184),roof?3u:m==80?0u:1u).rgb;
   float light=saturate(dot(n,normalize(float3(-.8,.35,.61))));
   float3 al=raw*raw*(roof?float3(.51,.66,.9):m==82?float3(.27,.29,.36):float3(1.1,1.09,1.03));
   float3 col=al*(float3(.069,.106,.181)+float3(.249,.323,.46)*light);
   if(m==87||m==88||m==102||m==109){
     float lit=hash(floor(p.xy*.27)+floor(p.z*.29));
     col=m==88||lit>.65?float3(1.84,.742,.168)*(.36+lit):float3(.037,.063,.089);
   }
   if(m==86)col=float3(.221,.138,.063)*(.49+light);
   return fogBank(col,dist,p.z,-D);
}
