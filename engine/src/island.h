// The rear and east shores are visible when circling the spires by broom.
void island(){
 // Granite shelves extend down past the water plane beneath the historic skyline.
 P c=vec(67,-68,0);
 auto rim=[&](int k,int j){
   float a=tau*k/192,ca=cosf(a),sa=sinf(a);
   float t=j/9.f;
   float u=copysignf(powf(fabsf(ca),.46f),ca),v=copysignf(powf(fabsf(sa),.46f),sa);
   float f=sin(a*7+.52)*.38+.30*sin(a*17)+.15*sin(29*a)+.15*cos(48*a);
   float rough=dice(k%192+73*j)*2.1;
   float reach=(u<0?94.f:114.f)+(u<0?1:7)*f;
   float x=c.x+u*(reach+rough+19*t);
   float y=c.y+v*(151+f*7+rough+24*t);
   if(y> -85 && y<23)x=max(x,-27.38f);
   float z=9.48-33*t+(j?rough*1.72+1.82*sinf(a*32+j):0.);
   return vec(x,y,z);
 };
 // Where the west facade replaces the cliff, split the rock strips at
 // the jambs. The courtyard foundation already seals the space below them.
 auto shelf=[&](P a,P b,P c,P d){
    if(min(a.x,b.x)>-20.f || max(a.y,d.y)<-67.15f || min(b.y,c.y)>-31.85f){
       m.quad(a,b,c,d,ivory,CRAG);return;
    }
    // Along this edge the perimeter runs from north to south.
    auto at=[](P from,P to,float y){
       return lerp(from,to,clamp((from.y-y)/(from.y-to.y),0.f,1.f));
    };
    for(V interval:{V{max(a.y,d.y),-31.85f},V{-38.15f,-60.85f},V{-67.15f,min(b.y,c.y)}}){
       if(max(a.y,d.y)<=interval.y||min(b.y,c.y)>=interval.x)continue;
       m.quad(at(a,b,interval.x),at(a,b,interval.y),
              at(d,c,interval.y),at(d,c,interval.x),ivory,CRAG);
    }
 };
 for(int k=0;k<192;k++){
    P p=rim(k,0),q=rim(k+1,0);
    m.tri(c+Z*9.48,p,q,ivory,72);
    for(int j=0;j<9;j++)
        shelf(rim(k,j),rim(k+1,j),rim(k+1,j+1),rim(k,j+1));
    for(int j=0;j<3;j++){
       auto a=rim(k,3+j*2);
       if(a.x< -23&&a.y> -102&&a.y<32)continue;
       m.ell(a-Z*3,vec(3+4*dice(k+j),4.35,5.51),ivory,CRAG,8,5);
    }
    if(p.x> -12 && k%2==0){
       P o=lerp(p,c,.02+.062*dice(k*5));
       o.z=8.9;
       pine(o,5+9*dice(k+42),1923+k);
    }
 }
 // Plant the open eastern and southern lawns. Use short whorled spruce meshes
 // for distant canopies, with a winding clear strip along the old footpaths.
 for(int k=0;k<3100;k++){
    float x=-17+191*dice(k+157),y=-214+283*dice(3*k+17);
    if(x<93 && y> -184 && y<12)continue;
    if(fabs(x-109)<5||fabs(y+123)<5||fabs(y-23)<4||fabs(x-156)<4)continue;
    if(x<92&&y< -190&&x<25)continue;
    float density=.56+.34*cosf(x*.157)*sinf(y*.073);
    if(dice(k+97)>density)continue;
    P root=vec(x,y,9.25);
    float h=4.6+10*dice(31*k+90);
    m.cone(root,root+Z*(h*.37),.15,.104,ivory,EBONY,5);
    for(int j=0;j<7;j++){
       float f=j/7.f,width=h*(.188-.121*f);
       P base=root+Z*(h*(.25+.66*f));
       for(int n=0;n<5;n++){
          float a=k*9.28f+j*2.163f+n*tau/5;
          P end=base+rot(a)*width-Z*(.098*h);
          P edge=normalize(cross(rot(a),Z)+Z*(.71f*cosf(a+j)))*width*.86;
          P tip=base+Z*(.17*h);
          P normal=normalize(cross(tip-end,edge));
          auto leaf=[&](float x,float y){m.vertex(lerp(end,tip,y)+edge*(2*x-1),normal,vec(x,y,.42+.65*f),65);};
          leaf(0,0);leaf(1,0);leaf(1,1);leaf(0,0);leaf(1,1);leaf(0,1);
       }
    }
 }
 for(int j=0;j<11;j++){
   P p=vec(112,-25-j*17,9.54);
   for(float x:{-6.f,0.f}){
      P q=p+X*x;
      m.cone(q,q+Z*3.6,.127,.113,brass,26,6);
      m.ell(q+Z*3.73,vec(.28,.28,.36),ivory,60);
   }
 }
 // Low rocky banks under the raised spectator stands.
 for(int k=0;k<108;k++){
    float a=k*tau/108;
    P q=vec(-72+37*cosf(a),72+61*sinf(a),-11);
    if(q.y<24||fabsf(q.y-72)<6||q.x> -36)continue;
    m.ell(q,vec(5.,5.5,10.9+2*dice(k)),ivory,CRAG,9,5);
 }
}
