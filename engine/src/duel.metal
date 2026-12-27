vertex ObjectIn mesh(uint id [[vertex_id]],device const ObjectVertex* geo [[buffer(0)]],constant float4* rig [[buffer(3)]],constant State& s [[buffer(1)]]){
  ObjectVertex v=geo[id];float3 local=v.p.xyz;
  if(v.n.w>.5){
      float3x3 basis=float3x3(rig[1].xyz,rig[2].xyz,rig[3].xyz);
      v.p.xyz=rig[0].xyz+basis*local;v.n.xyz=normalize(basis*v.n.xyz);
  }
  if(v.n.w< -5.5){}else if(v.n.w< -2.5){
     bool first=v.n.w== -3. || v.n.w== -5.;
     bool second=v.n.w== -4. || v.n.w== -5.;
     float openness=(first?1.-smoothstep(.0,.021,s.info.z):0.)+(second?smoothstep(1.55,1.57079,s.info.z):0.);
     float base=round(v.p.z/7.2)*7.2;
     v.p.z=mix(v.p.z,base-.194,openness);
  }else if(v.n.w<-.5){
     float ang=s.info.z+(-v.n.w-1.)*1.57079632679;
     float c=cos(ang),u=sin(ang);
     float2x2 rotate=float2x2(float2(c,u),float2(-u,c));
     float2 pivot=float2(0.,-64.);
     v.p.xy=pivot+rotate*(v.p.xy-pivot);
     v.n.xy=rotate*v.n.xy;
  }
  if(v.p.w==68.){
     float f=v.c.w;
     v.p.y+=.31*f*sin(v.p.x*2.38+v.p.y*.5-s.info.y*3.1);
     v.p.z+=.126*f*sin(4.*v.p.x-s.info.y*4.9);
  }
  float3 display=v.p.xyz;
  if(s.info.w>.5)display.z=2.*s.info.x-display.z;
  float4 pos=localClip(display,s.play);
  if(v.n.w>.5)pos.z=pos.w*(.27+.19*pos.w);
  return {pos,v.p.xyz,v.n.xyz,v.c,v.p.w,v.n.w,local};
}
// The chest is the emitter. The falloff lights the stone, water's edge,
// and the robes of an enemy caught in the charge.
float3 wardLight(float3 p,float3 normal,float4 source,float remaining){
   if(source.w<=0.)return float3(0.);
   float3 d=source.xyz-p;
   float gain=smoothstep(.03,.43,source.w)*smoothstep(0.,.68,remaining);
   gain*=(.34+.66*saturate(dot(normal,normalize(d))))/(1.+dot(d,d)*1.75);
   return float3(.47,.89,1.47)*gain;
}
fragment half4 stagDepth(){return half4(0.);}
fragment half4 stagF(ObjectIn v [[stage_in]],constant State& s [[buffer(0)]]){
   float t=s.shock.w;
   float3 eye=s.play.eye.xyz;
   if(s.info.w>.5)eye.z=2.*s.info.x-eye.z;
   float3 V=normalize(eye-v.pos),N=normalize(v.n),q=v.col.xyz;
   float rim=1.-saturate(abs(dot(N,V)));
   float grazing=pow(rim,2.45);
   float up=saturate(.34+dot(N,normalize(float3(-.52,-.32,.86)))*.66);
   float3 silver=float3(.78,.908,1.04),blue=float3(.22,.52,.87);
   float2 uv=float2(q.x+.51*q.y,q.z+.21*q.y);
   float2 flow=uv*float2(3.,6.2)+float2(t*1.64,-t*.74);
   float drift=fbm(flow);
   float filaments=fbm(flow*2.14+2.94*drift);
   float veins=pow(max(0.,1.-abs(filaments-.52)*5.6),5.);
   float2 furUV=float2(uv.x-.56*uv.y,uv.y+.42*uv.x+.016*noise(uv*21.));
   float fur=noise(furUV*float2(73.,388.));
   float lum=.049+.42*up*up+.085*fur+.227*filaments*filaments+.13*veins;
   // Fine backlit fur and caustic threads are fixed to the bind pose.
   float2 comb=uv*float2(4.,17.)+float2(t*2.,0.);
   float streak=fbm(comb+float2(0.,2.74*drift));
   float threads=pow(saturate(1.-abs(.53-streak)*6.4),4.);
   lum+=.11*threads+.073*pow(fur,3.);
   float3 col=mix(blue,silver,.14+.73*up)*lum+silver*(grazing*1.99+.17*rim*rim);
   float alpha=.69+.21*rim+.05*drift;
   int part=int(round(v.col.w));
   if(part==1){
      float ridge=noise(float2(q.z*38.,(q.x+.72*q.z+abs(q.y))*191.));
      col=silver*(.19+.29*up+.19*ridge+1.03*rim+.62*smoothstep(1.96,2.62,q.z));
      alpha=.91;
   }else if(part==2||part==6){
      col=(.032+.174*up+.48*grazing)*mix(blue,silver,.6);
      alpha=.9;
   }else if(part==3){
      col=float3(.016,.04,.067);alpha=.96;
   }else if(part==4||part==5){
      col=part==4?float3(.83,1.88,2.71):float3(6.);alpha=1.;
   }else if(part==7){col*=.83;alpha*=.77;}
   if(part==0){
      float mask=smoothstep(.12,.34,abs(q.y));
      float face=smoothstep(.82,.96,q.x);
      float muzzle=smoothstep(1.115,1.208,q.x);
      float3 orbit=(float3(q.x,abs(q.y),q.z)-float3(.931,.116,1.734))*float3(13.,21.,18.);
      col*=1.-.24*face-.36*muzzle-.44*exp(-dot(orbit,orbit));
      alpha+=.19*face;
      col+=blue*(.09*mask*threads);
   }
   float rise=smoothstep(0.,.22,t);
   float end=1.-smoothstep(0.,.74,s.tip.w);
   float melt=.51*drift+.29*filaments+.20*smoothstep(-.73,1.16,q.x);
   float dissolve=smoothstep(-.27,.04,melt-1.24*end);
   col+=blue*(.44*(1.-rise)+.68*end+2.38*(1.-dissolve)*end);
   return half4(half3(col),half(alpha*rise*dissolve*(1.-end*end)));
}

fragment half4 surface(ObjectIn v [[stage_in]],device const float4* lights [[buffer(3)]],constant float4* shadows [[buffer(1)]],constant int& count [[buffer(2)]],constant State& s [[buffer(0)]],texture2d_array<float> img [[texture(0)]],texture2d_array<float> bumps [[texture(1)]],texture2d<float> sky [[texture(2)]],texture2d<float> reflected [[texture(3)]]){
  int m=int(v.material+.5);
  float3 p=v.pos,al=v.col.rgb,n=normalize(v.n);
  float3 E=s.play.eye.xyz,D=normalize(E-p),L=normalize(float3(-.62,.52,.51));
  if(m>=20){
    if(s.info.w>.5){E.z=2.*s.info.x-E.z;D=normalize(E-p);}
    if(dot(n,D)<0.)n=-n;
    float depth=length(E-p);
    float time=s.info.y;
    int material=m-20;
    bool floorTile=material==10;
    if(s.info.w>.5&&(floorTile||p.z<s.info.x-.01))discard_fragment();
    bool outside=v.arm< -5.5;
    if((m==64||m==72)&&s.play.eye.x> -28.23 && s.play.eye.z<9.6)discard_fragment();
    if(m==64||m==72){
      float3 rock=img.sample(materialS,p.xy*.097,8u).rgb;
      float lawn=fbm(.044*p.xy);
      float3 slab=rock*rock*float3(.05,.13,.084)+float3(.008,.015,.011)*lawn;
      float path=min(abs(p.x-109.),abs(p.y+123.));
      slab=mix(slab,rock*rock*float3(.13,.133,.154),.85*(1.-smoothstep(2.1,2.8,path)));
      return half4(half3(fogBank(slab,depth,p.z,-D)),1.);
    }
    if(m==65){
       float4 sprig=img.sample(materialS,al.xy,10u);
       if(sprig.a<.245)discard_fragment();
       float lit=.18+.57*saturate(dot(n,normalize(float3(-.73,.39,.54))));
       float3 foliage=(sprig.rgb/max(.32,sprig.a))*float3(.095,.212,.181)*lit*al.b;
       float3 lamp=lights[district(p)].xyz-p;
       foliage+=float3(.207,.107,.018)*al.b/(1.+dot(lamp,lamp));
       return half4(half3(fogBank(foliage,depth,p.z,-D)),1.);
    }
    if(m==55)return half4(half3(night(-D,time,sky)),1.);
    if(m==54){
      if(s.info.w>.5)discard_fragment();
      return half4(half3(lakeLight(p,D,time,v.clip.xy/s.screen.zw,sky,reflected)),1.);
    }
    if(m>=80)return half4(half3(distantStone(p,n,m,D,depth,img)),1.);
    if(m==60){
       float2 uv=float2(abs(n.x)>.61?p.y:p.x,p.z)*float2(4.,2.8);
       float pat=1.-.77*smoothstep(.41,.5,max(abs(fract(uv.x)-.5),abs(fract(uv.y)-.5)));
       float lit=hash(floor(p.xy*.44)+floor(p.z*.22));
       return half4(half3((lit>.19?float3(1.97,.746,.153)*(.49+.34*lit):float3(.073,.163,.24))*pat),1.);
    }
    if(material==30){
        float2 uv=float2(abs(n.x)>.68?p.y:p.x,p.z);
        float2 lead=abs(fract(float2(uv.x+uv.y,uv.x-uv.y)*1.76)-.5);
        float seam=smoothstep(.444,.495,max(lead.x,lead.y));
        float complexity=noise(uv*12.4)+.2*noise(uv*63.);
        float3 glass=al*(.486+.518*complexity)*(.966-.68*seam);
        return half4(half3(glass),1.);
    }
    bool stone=material<4, oak=material==4||material==5,metallic=material==6||material==26||material==23;
    bool window=material==22;
    float3 warm=float3(1.,.411,.108),cool=float3(.265,.53,.94);
    float2 colDist=abs(float2(abs(p.x)-4.12,p.y-10.5*clamp(round(p.y/10.5),-1.,1.)));
    float post=length(colDist);
    float nearest=5.7*clamp(floor(p.y/5.7)+.5,-4.5,4.5);
    float hearth=p.y<0.?-11.4:11.4;
    float side=p.x<0.?-1.:1.;
    float candle=clamp(round((p.y+1.)/3.3-.5),-6.,5.)*3.3+.65;
    float3 toCandle=float3(side*8.08,candle,1.54)-p;
    float3 torch=float3(side*8.77,nearest,4.77)-p;
    float3 toFire=float3(side*8.43,hearth,1.02)-p;
    float powTorch=(.96+.087*sin(9.8*time+nearest)+.041*cos(19.7*time))*9.3/(1.41+dot(torch,torch));
    float powFire=(.97+.083*sin(13.*time+side)+.041*cos(21.*time)) *9./(1.+dot(toFire,toFire));
    float powCandle=(.986+.095*sin(9.*time+candle))*1.16/(.163+dot(toCandle,toCandle));
    float3 chair=float3(clamp(round(p.x/1.69),-4.,4.)*1.69,22.58,2.35)-p;
    float powChair=1.24/(.248+dot(chair,chair));
    if(material==12||material==28)return half4(half3((material==12?float3(7.2,3.02,.63):float3(3.,.62,.05))*(.94+.059*sin(time*14.+p.x*31.+p.z*12.))),1.);
    if(window||material==24){
       float2 coord=p.xy*.0125+.5+float2(.004*time,0.);
       float3 clouds=sky.sample(envS,coord,level(1.7)).rgb;
       if(!window){
         return half4(half3(clouds*cool*.52),1.);
       }
       float2 uv=float2((abs(p.x)>9.9?p.y:p.x)*3.65,p.z*3.65);
       float2 lead=abs(fract(float2(uv.x+uv.y,uv.x-uv.y)*.58)-.5);
       float line=smoothstep(.47,.5,max(lead.x,lead.y));
       float blue=.76+.26*hash(floor(uv));
       float3 light=blue*float3(.168,.325,.642)*(.57+.067*p.z)*(1.-.59*line)+clouds*.21;
       return half4(half3(light),1.);
    }
    float2 uv=abs(n.z)>.59?p.xy:(abs(n.x)>.65?p.yz:p.xz)*float2(1.,-1.);
    float2 tile=uv/(floorTile?4.1:oak?2.48:material==0?5.64:2.89);
    uint layer=floorTile?5:oak?4:material==0?0:material==1?1:2;
    float3 base=img.sample(materialS,tile,layer).rgb;
    float4 relief=bumps.sample(materialS,tile,layer);
    float2 gradient=(relief.xy-.5)*(floorTile?.67:oak?.74:1.);
    float ambient=1.,smoothness=.033,sharp=31.;
    if(stone||oak||floorTile){
      n=normalize(n+(abs(n.z)>.59?float3(gradient,0.):abs(n.x)>.65?float3(0.,gradient):float3(gradient.x,0.,gradient.y)));
      al=base*base*(floorTile?.73:material==0?1.09:material==1?1.13:material==2?.66:material==5?.12:.42);
      if(oak)al*=float3(.92,.56,.31);
      if(floorTile){
         ambient*=.12+.88*smoothstep(.38,1.73,post);
         ambient*=.31+.69*smoothstep(.1,2.,abs(abs(p.x)-8.08));
         ambient*=.45+.55*smoothstep(.0,1.3,abs(p.y-20.97));
         smoothness=.32;sharp=52.;
      }else ambient*=.31+.69*smoothstep(0.,1.27,p.z);
    }else if(metallic){al=material==6?float3(.71,.342,.067):material==26?float3(.35,.37,.42):float3(.039,.029,.019);smoothness=.64;sharp=58.;}
    else if(material>=13&&material<=16){
      al=material==13?float3(.33,.01,.018):material==14?float3(.003,.179,.111):material==15?float3(.012,.052,.16):float3(.69,.297,.019);
      float2 embroider=uv*4.26;
      al*=.66+.34*pow(abs(cos(embroider.x+embroider.y)*sin(embroider.x-embroider.y)),3.);
    }else al=material==11?float3(.84,.61,.32):float3(.018,.017,.016);
    if(material==31){al=v.col.rgb*(.74+.23*noise(uv*58.));smoothness=.12;}
    if(material==32){
       float2 braid=float2(uv.x+uv.y,uv.x-uv.y);
       float diamond=pow(abs(sin(braid.x*5.4)*sin(braid.y*5.4)),6.);
       al=v.col.rgb*(.69+.32*noise(uv*94.)+.38*diamond);
       smoothness=.022;
    }
    float3 moon=normalize(float3(.28,.68,.88));
    float facing=.16+.85*saturate(dot(n,moon));
    float3 fill=cool*(.084+.37*facing)+float3(.105,.057,.039);
    float diffuse=powTorch*(.123+.863*saturate(dot(n,normalize(torch))))+powFire*(.1+.94*saturate(dot(n,normalize(toFire))))+powCandle*(.146+.84*saturate(dot(n,normalize(toCandle))))+powChair*(.16+.96*saturate(dot(n,normalize(chair))));
    float3 halfvec=normalize(D+normalize(torch));
    float3 spec=warm*(powTorch*pow(saturate(dot(halfvec,n)),sharp)+powCandle*pow(saturate(dot(normalize(normalize(toCandle)+D),n)),sharp));
    float3 tip=s.tip.xyz-p;
    float3 blue=float3(.1,.76,1.47)*(.95+1.63*s.fx.w)/(1.4+dot(tip,tip));
    float3 color=al*(fill+warm*diffuse+blue*(.27+saturate(dot(n,normalize(tip)))))*ambient;
    color+=smoothness*(spec+cool*pow(saturate(dot(normalize(moon+D),n)),sharp)+blue*pow(saturate(dot(normalize(normalize(tip)+D),n)),sharp));
    if(p.y< -25.2||outside){
       int address=district(p);
       float lit=0.,specular=0.;
       for(int i=0;i<6;i++){
          float4 light=lights[address+i];
          float3 delta=light.xyz-p;
          float d2=dot(delta,delta);
          float3 l=delta*rsqrt(.0005+d2);
          float power=(1.-smoothstep(12.,66.,d2))*(4.42*light.w*light.w)/(.62+d2);
          power*=.98+.053*sin(time*10.5+light.x+light.z);
          lit+=power*(.122+saturate(dot(n,l)));
          specular+=power*pow(saturate(dot(n,normalize(l+D))),sharp);
       }
       bool shaft=p.y< -48.&&abs(p.x)<16.1;
       float3 beam=normalize(float3(-.35,-.62,.79));
       float focus=saturate(dot(n,beam));
       float shaftGlow=.5+.5*sin(.7*p.x-.52*p.z+.15*p.y);
       if(p.x< -21.7&&p.y< -26.)lit*=.51;
       float3 cold=shaft?float3(.39,.65,1.):float3(.351,.555,.87);
       float3 ambientLight=float3(.048,.071,.116)+cold*(.099+.312*focus+.23*shaftGlow*focus);
       if(p.x< -21.7&&p.y< -26.)ambientLight+=float3(.036,.145,.274)*(1.+focus);
       if(shaft)ambientLight+=cold*float3(.3,.4,.61)*saturate(dot(n,float3(0.,-.77,.61)));
       if(material==32)ambientLight*=1.22;
       if(outside){
          float3 dir=normalize(float3(-.89,.38,.57));
          float nl=saturate(dot(n,dir));
          ambientLight=float3(.085,.135,.198)+float3(.341,.496,.707)*nl;
          lit*=1.93;
          if(m==53||m==56||m==57||m==59||m==61||m==62){
            float2 st=uv*(m==61?float2(.53,.131):m==62?.244:.218);
            uint idx=m==53?3u:m==61?4u:m==56?6u:m==62?9u:7u;
            float3 texel=img.sample(materialS,st,idx).rgb;
            al=texel*texel*(m==53?float3(.49,.59,.77):m==61?float3(.52,.284,.145):m==57?float3(.25,.49,.12):float3(.54,.58,.619));
            if(m==62){
              float grass=smoothstep(1.1,4.6,abs(p.x+128.5)+2.9*noise(p.xy*.56))*smoothstep(2.4,5.1,min(abs(p.y+35.),abs(p.y+64.)));
              al*=mix(float3(1.11,.976,.84),float3(.44,.61,.27),grass)*(.39+.96*fbm(p.xy*3.6));
              al*=.56+.46*smoothstep(-139.,-136.,p.x);
            }
            smoothness=m==61?.136:.066;
          }
          if(m==66){
            float2 b=p.xy+float2(72.,-72.);
            float field=length(b/float2(26.4,48.));
            float blades=noise(float2(31.,56.)*b),mow=cos(b.y*1.07);
            float rough=fbm(b*.79);
            float3 turf=mix(float3(.052,.157,.049),float3(.164,.329,.084),rough);
            al=turf*(.62+.47*blades+.104*mow+.16*noise(b*9.));
            float rail=abs(field-1.)*29.;
            float line=min(rail,abs(length(b)-6.18));
            if(field<1.)line=min(line,abs(b.y));
            line=min(line,abs(length((abs(b)-float2(0.,39.))*float2(.75,1.))-7.92));
            line=min(line,max(0.,length(b)-.29));
            float edge=min(.19,.69*fwidth(line));
            float chalk=1.-smoothstep(.086-edge,.15+edge,line+.018*blades);
            al=mix(al,float3(.798,.771,.585)*(.66+.39*blades),chalk);
            ambientLight+=float3(.084,.127,.163);
            ambient=.64+.36*(1.-smoothstep(.78,1.17,field));
            for(int k=-1;k<=1;k++){
               float2 diff=float2(b.x-6.*k,abs(b.y)-41.);
               ambient*=.23+.77*smoothstep(.28,1.5,length(diff));
            }
            smoothness=.009;
          }
          if(m==67||m==68){
             al=v.col.rgb*(.79+.21*noise(uv*56.));
             ambientLight+=float3(.359,.339,.274)*(.81+.13*cos(uv.x*8.7));
             smoothness=.037;
          }
          if(m==70){
             al=float3(.94,.517,.093);
             ambientLight+=float3(.45,.314,.134);
             smoothness=.74;specular+=.21*pow(1.-saturate(dot(n,D)),2.);
          }
          if(m==71){al=v.col.rgb;ambientLight+=float3(.224,.27,.207);smoothness=.01;}
          if(m==58){al=v.col.rgb*(.57+.54*noise(uv*41.));smoothness=.011;}
          if(floorTile) {
            smoothness=.21;
            float2 hedge=abs(p.xy+float2(46.,36.))-float2(9.,12.);
            ambient=.31+.69*smoothstep(1.9,4.71,length(hedge));
          }
          if(m==26){al*=.71;smoothness=.39;}
          if(m==20||m==21||m==22)ambientLight*=.79;
       }
       float3 key=ambientLight+float3(1.,.41,.113)*lit+blue*(.21+.61*saturate(dot(n,normalize(tip))));
       float acc=1.;
       if(!floorTile&&!outside)acc=.62+.38*smoothstep(0.,1.,p.z);
       float3 shine=warm*specular+cold*pow(saturate(dot(normalize(beam+D),n)),sharp);
       if(material==6)shine+=al*.52*pow(1.-saturate(dot(n,D)),2.);
       color=al*key*acc+smoothness*shine;
       if(material==6)color*=float3(.76,.71,.74);
       if(material==30)color*=.75;
       if(!outside)ambient=1.;
    }
    if(floorTile||m==62||m==61||m==66){
       float occlusion=0.;
       for(int j=0;j<count;j++){
         float2 q=(p.xy-shadows[j].xy)/shadows[j].z;
         occlusion+=exp(-dot(q,q)*.79);
       }
       float2 coord=v.clip.xy/s.screen.zw+gradient*.068;
       float3 mirror=reflected.sample(mipS,coord,level(1.74+1.04*relief.w)).rgb;
       float intensity=(.074+.33*pow(1.-saturate(dot(n,D)),3.))*(1.02-.78*relief.w);
       if(m!=66)color+=mirror*intensity*ambient*(1.-smoothstep(.1,1.,abs(p.z-s.info.x)));
       color*=1.-.72*saturate(occlusion);
    }
    color+=wardLight(p,n,s.shock,s.tip.w)*(.27+al*.51);
    if(outside)return half4(half3(fogBank(color*ambient,depth,p.z,-D)),1.);
    color=mix(color,float3(.087,.139,.218),1.-exp(-.0049*depth));
    return half4(half3(color),1.);
  }
  if(dot(n,D)<0.)n=-n;
  float rim=pow(1.-saturate(dot(n,D)),3.);
  if(m==9||m==11)return half4(half3(al),1.);
  float3 tip=s.tip.xyz-p;
  float dist=length(p-E);
  float fiber=noise(float2(p.x+p.y,p.z)*136.);
  float3 moon=float3(.43,.621,.915);
  float reflectivity=.055,shine=18.,extra=0.;
  if(m==3){reflectivity=.57;shine=62.;al*=.63+.31*fiber;}
  if(m==4){reflectivity=.27;shine=49.;}
  if(m==5){al*=.53+.37*fiber;reflectivity=.037;shine=11.;}
  if(m==6){reflectivity=.066;shine=33.;}
  if(m==7||m==8){
     float streaks=fbm(float2(p.x*.81+p.y*.57,p.z*.212)*23.);
     al*=.52+.66*streaks+.19*fiber;
     reflectivity=m==7?.073:.135;
     shine=m==7?14.:42.;
     rim*=3.17;
  }
  if(m==12&&v.arm<.5){
    al*=.72+.29*noise(float2(p.x+p.y,p.z)*87.);
    reflectivity=.13;shine=50.;
  }
  if(v.arm>.5){
    float3 vq=v.local;
    float2 uvw=float2(vq.x+.7*vq.y,vq.z-.32*vq.y);
    float details=noise(uvw*1.57);
    float grainMask=fbm(uvw*.145);
    float3 noiseN=float3(details,noise(vq.yz*1.91),noise(vq.zx*1.32))-.5;
    n=normalize(n+noiseN*(m==6?.28:.112));
    if(m==12){
       float radial=atan2(vq.z,vq.x);
       float y=vq.y;
       float2 uv=float2(10.*cos(radial)+5.3*sin(radial)+.008*y,y*.048);
       float figure=fbm(.41*uv)+.23*noise(uv*2.3);
       float grain=sin(uv.x*4.71+figure*14.+1.7*sin(.059*y+2.*radial));
       float pore=noise(float2(17.*uv.x,1.34*y));
       float ring=pow(.5+.5*grain,5.);
       float tone=saturate(.19+.83*figure+.19*pore-.31*ring);
       al=mix(float3(.021,.0047,.0019),float3(.222,.064,.014),tone*tone)*(al.r/.255);
       al*=.91+.1*sin(3.*radial+y*.081);
       reflectivity=.021+.039*tone;shine=43.;
       n=normalize(n+noiseN*.14*ring);
    }
    if(m==3){
       al*=.52+.69*grainMask+.13*details;reflectivity=.38;shine=81.;
    }
    if(m==6){
       float2 localKnuckle=float2(vq.y+.31*vq.z,vq.z);
       float folds=sin(vq.z*1.12+.47*vq.y+noise(localKnuckle*.42)*2.);
       float crease=pow(.5+.5*folds,5.)*exp(-abs(vq.z+7.)*.095);
       al*=.42+grainMask*.83+.23*details-.29*crease;
       reflectivity=.139;shine=36.;
    }
  }
  float phi=floor(atan2(p.y,p.x)*6./pi)+.5;
  float3 lamp=float3(p.x<0.?-8.77:8.77,5.7*(floor(p.y/5.7)+.5),4.78)-p;
  if(p.y< -25.2){
     lamp=lights[district(p)].xyz-p;
  }
  float lampR=length(lamp);
  float3 amb=m==7?float3(.069,.108,.169):float3(.106,.166,.245);
  float3 shade=wardLight(p,n,s.shock,s.tip.w)*1.87+amb+moon*(.047+.693*saturate(dot(n,L)));
  float3 H=normalize(L+D);
  float wet=pow(saturate(dot(n,H)),shine);
  float3 glint=moon*(wet+.39*rim);
  float3 torch=float3(1.,.346,.081)*(9.4/(1.+lampR*lampR))*(.97+.043*sin(s.info.y*11.+phi));
  shade+=torch*(.17+.95*saturate(dot(n,normalize(lamp))));
  glint+=torch*pow(saturate(dot(n,normalize(normalize(lamp)+D))),shine);
  float3 wandLight=float3(.12,.79,1.49)*(.98+s.fx.w*1.13)/(1.+dot(tip,tip)*4.);
  shade+=wandLight*(.18+.74*saturate(dot(n,normalize(tip))));
  glint+=wandLight*pow(saturate(dot(n,normalize(normalize(tip)+D))),shine);
  if(v.arm>.5){
    if(m==12)shade*=float3(.73,.41,.263);
    float3 key=normalize(-s.play.r.xyz*.37+s.play.u.xyz*.8-s.play.axis.xyz*.44);
    shade+=float3(.91,.61,.32)*(.17+saturate(dot(n,key)));
    glint+=float3(.77,.54,.35)*pow(saturate(dot(n,normalize(key+D))),shine);
    if(m==3 || m==4){
       float3 refl=reflect(-D,n);
       float z=dot(s.play.u.xyz,refl);
       float sky=smoothstep(.18,.29,z);
       float strip=pow(saturate(1.-abs(z-.32)),13.);
       shade*=.47+sky*.43;
       glint+=al*(.079+.77*sky+1.96*strip+1.3*pow(saturate(1.-abs(z+.5)),23.));
    }
    glint+=float3(.41,.26,.125)*rim;
  }
  if(v.arm>.5&&m==5){
     float2 twill=float2(v.local.y*.89+v.local.x*.46,v.local.z+.27*v.local.x);
     float weave=.84+.16*noise(twill*1.34);
     float nap=pow(1.-saturate(dot(n,D)),3.);
     float key=saturate(dot(n,normalize(s.play.u.xyz*.9-s.play.r.xyz*.62-s.play.axis.xyz*.32)));
     float3 cloth=al*weave*(.52+1.56*key+.19*shade);
     cloth+=float3(.052,.056,.065)*(.14+key)*nap*weave;
     cloth+=.012*glint;
     return half4(half3(cloth),1.);
  }
  if(v.arm>.5&&m==6){
     shade*=float3(.66,.71,.74);glint*=float3(.49,.5,.54);
     float backlit=pow(1.-saturate(dot(n,D)),2.);
     glint+=float3(.062,.071,.079)*backlit;
  }
  float3 color=al*shade+glint*reflectivity+extra*moon;
  if(m==14||m==15){
     float key=saturate(dot(n,normalize(-s.play.r.xyz*.52+s.play.u.xyz*.81-s.play.axis.xyz*.38)));
     float3 spec=normalize(normalize(-s.play.r.xyz*.52+s.play.u.xyz*.81-s.play.axis.xyz*.38)+D);
     float gloss=pow(saturate(dot(n,spec)),m==15?39.:65.);
     float3 strip=float3(1.,.68,.4)*gloss;
     if(m==14){
        float3 coords=p-E;
        float2 st=float2(dot(coords,s.play.axis.xyz),dot(coords,s.play.u.xyz)*.8+dot(coords,s.play.r.xyz));
        float grain=fbm(st*float2(9.,125.));
        float ridge=pow(.5+.5*sin(243.*st.y+grain*14.+st.x*11.),3.);
        color=al*(.27+.68*key)*(.44+.69*grain+.16*fiber+.26*ridge)+.46*strip+glint*.049+rim*float3(.083,.036,.017);
     }else{
        color=al*(.29+.98*key+.37*rim)+strip*1.65+glint*.35;
     }
  }
  if(m==7){
     float3 moonDir=normalize(s.play.u.xyz*.85-s.play.r.xyz*.81+s.play.axis.xyz*.25);
     float scatter=saturate(dot(n,moonDir));
     float sheen=pow(saturate(dot(n,normalize(moonDir+D))),26.);
     float contour=pow(1.-saturate(dot(n,D)),3.65);
     float3 velvet=float3(.47,.69,.86)*(.21+.79*fiber);
     float threads=fbm(float2(p.x+p.y*.41,p.z*.32)*91.);
     color=al*(.061+.89*scatter*scatter+.26*shade+.21*torch)+torch*rim*.046+velvet*(.117*sheen+.063*contour+.016*scatter+.081*pow(scatter,8.));
     color*=.34+.92*threads+.26*fiber;
     float3 key=normalize(-s.play.r.xyz-.65*s.play.axis.xyz+.48*s.play.u.xyz);
     color+=al*(.17+1.26*saturate(dot(n,key)))*(.21+.79*threads);
     color+=pow(saturate(dot(n,normalize(key+D))),21.)*float3(.021,.037,.051)*threads;
  }
  if(m==8){
     float mottling=fbm(float2(p.x*.8+p.y*.52,p.z)*102.);
     float3 loam=mix(float3(.5,.38,.26),float3(.81,.83,.79),mottling);
     color=loam*al*(.041+.93*shade+.69*saturate(dot(n,normalize(s.play.u.xyz-s.play.r.xyz-s.play.axis.xyz*.48))))+.112*glint;
     color*=.63+.6*fiber;
  }
  color=mix(color,float3(.084,.128,.208),clamp((dist-5.)*.008,0.,.36));
  if(v.col.w<0.){
    float dissolve=fbm(float2(p.x*.79+p.y*.83,p.z*.63)*7.6)+.08*fiber+1.34*v.col.w;
    if(dissolve<0.)discard_fragment();
    color+=float3(.123,1.44,2.01)*(.036+.882*exp(-16.*dissolve))*(.34+rim);
  }else color+=v.col.w*float3(.093,.346,.55)*(.32+rim);
  return half4(half3(max(color,0.)),1.);
}
struct HazeIn{float4 clip [[position]];float2 uv;float4 c;};
struct Halo{float4 p,c;};
vertex HazeIn glowV(uint vid [[vertex_id]],uint iid [[instance_id]],device const Halo* flares [[buffer(0)]],constant State& s [[buffer(1)]]){
  constexpr float2 coords[6]={{-1,-1},{1,-1},{1,1},{1,1},{-1,1},{-1,-1}};
  float2 uv=coords[vid];Halo q=flares[iid];float4 p=localClip(q.p.xyz,s.play);
  p.xy+=uv*float2(1./s.play.axis.w,1.)*s.play.eye.w*q.p.w;
  p.z-=.043*min(.9,q.p.w/max(.06,p.w));
  return {p,uv,q.c};
}
fragment half4 glowF(HazeIn v [[stage_in]]){
  float n=dot(v.uv,v.uv);
  float f=exp(-n*5.31)*.153+exp(-n*26.)*.29+exp(-n*119.)*.56;
  return half4(half3(v.c.rgb*f),0.);
}
fragment half4 arcF(ObjectIn v [[stage_in]],constant State& s [[buffer(0)]]){
  if(v.material==19.){
     float x=v.n.x,y=v.n.y,k=v.n.z;
     float2 u=float2(y*6.-s.shock.w*3.4,x*1.3+k);
     float w=noise(u)*.48+noise(3.2*u)*.18;
     float v0=x-.64*(w-.33);
     float channel=.086*exp(-6.*x*x)*w+.167*exp(-57.*v0*v0);
     channel+=.38*exp(-v0*v0*2270.)+.088*exp(-970.*pow(abs(v0-.18*cos(u.x)),2.));
     return half4(half3(v.col.rgb*channel*smoothstep(.0,.12,y)*(1.-smoothstep(.13,1.,y))),0.);
  }
  if(v.material!=18.)return half4(half3(v.col.rgb),0.);
  float x=v.n.x,y=v.n.y,d=v.n.z,t=s.info.y;
  float fade=smoothstep(.45,1.75,d)*(1.-smoothstep(32.,46.,d));
  float q=x-.105*sin(y*1.72-t*2.46)-.042*sin(y*4.19-t*5.2);
  float w=min(.079,.019+.37*fwidth(q));
  float fl=pow(.5+.5*cos(y*1.92-t*6.24),5.);
  float veil=exp(-q*q*8.6);
  float core=exp(-q*q/(w*w));
  float f=q+.147*cos(y*2.86-t*4.84);
  float fil=exp(-f*f/(w*w*.42));
  float feather=fract((y-t*2.05+.69*abs(x))/4.55)-.5;
  float a=exp(-feather*feather*3200.)*(1.-smoothstep(.11,.38,abs(x)));
  float3 amber=float3(1.86,.772,.135), pale=float3(2.44,1.66,.55);
  float3 light=amber*(.089*veil+.19*exp(-q*q*148.)+.36*fil)+pale*core*(.29+.92*fl)+pale*a*.97;
  return half4(half3(light*fade),0.);
}
kernel void grade(uint2 gid [[thread_position_in_grid]],constant State& s [[buffer(0)]],texture2d<float> film [[texture(0)]],texture2d<float,access::write> result [[texture(1)]],texture2d<float> hud [[texture(2)]]){
  float2 uv=(float2(gid)+.5)/s.screen.zw;
  float2 off=uv-.5;
  float3 p=film.sample(mipS,uv,level(0.)).rgb;
  float3 low=film.sample(mipS,uv,level(1.43)).rgb;
  float3 bloom=0.;
  for(int j=0;j<5;j++){
    float3 c=film.sample(mipS,uv,level(2.1+j*1.21)).rgb;
    bloom+=max(c-.22,0.)*.092;
  }
  float2 px=1./s.screen.xy;
  float3 n0=film.sample(mipS,uv+px*float2(.63,0.),level(0.)).rgb;
  float3 n1=film.sample(mipS,uv-px*float2(.63,0.),level(0.)).rgb;
  float3 n2=film.sample(mipS,uv+px*float2(0.,.63),level(0.)).rgb;
  float3 n3=film.sample(mipS,uv-px*float2(0.,.63),level(0.)).rgb;
  float3 avg=(n0+n1+n2+n3)*.25;
  float3 col=max(mix(p,avg,.63)+(p-low)*.061,0.)+bloom;
  float vign=dot(off,off);
  col=tone(col*(1.24-.96*vign));
  col=(col-.246)*1.077+.246;
  col+=float3(.011,.023,.039)*(1.-col);
  col+=vign*(s.fx.x*float3(1.5,-.24,-.24)+s.fx.y*float3(.08,.28,.66)+s.fx.z*float3(.056,.33,.27));
  // Cold, inward travelling veils only on physical contact. Keep the
  // centre and the HUD readable, even if a second enemy arrives.
  if(s.impact.x>0.){
     float hit=s.impact.x;
     float r=length(off);
     float2 u=off/max(.001,r);
     float facing=dot(u,normalize(float2(s.impact.y,-s.impact.z)+.0001));
     float f=smoothstep(.16,.62,r)*hit*(.75+.36*facing);
     float smoke=noise(u*11.+float2(r*3.+s.info.y*4.,0.))*.7+noise(u*39.+r*9.+s.info.y*6.)*.3;
     float tendril=smoothstep(.56,.92,smoke);
     col=mix(col,float3(.012,.034,.062),saturate(f*(.48+.61*smoke)));
     col+=float3(.19,.46,.56)*f*tendril;
  }
  if(s.impact.w>.59)col+=float3(.14,.68,.61)*vign*(s.impact.w-.59);
  col+=.007*(hash(float2(gid))-.5);
  float4 ui=hud.sample(linearS,uv);
  result.write(float4(ui.rgb+col*(1.-ui.a),1.),gid);
}
