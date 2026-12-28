import {racks,smooth} from './scene.js';
const {sin,cos,PI,abs}=Math;
export function map(canvas,g,path,t,mini=false){
 const C=canvas.getContext('2d'),W=canvas.width,H=canvas.height;
 const far=g.flying&&!mini,zoom=mini?(g.flying?1.8:7.8):far?1.59:3.17;
 const cx=mini?g.x:far?-43:-65,cy=mini?g.y:far?-24:15;
 C.setTransform(1,0,0,1,0,0);C.clearRect(0,0,W,H);
 C.fillStyle='#0c2031';C.fillRect(0,0,W,H);
 C.translate(W/2,H/2);C.scale(zoom,-zoom);C.translate(-cx,-cy);
 function pathLine(points,col,w,dash=false){
    C.beginPath();C.lineCap='round';C.lineJoin='round';C.lineWidth=w;C.strokeStyle=col;
    if(dash)C.setLineDash([2,2]);for(const p of points)C.lineTo(...p);C.stroke();C.setLineDash([]);
 }
 function shape(x,y,w,h,color,edge='#9d9880',curve=false){
   C.beginPath();if(curve)C.ellipse(x,y,w,h,0,0,PI*2);else C.rect(x-w,y-h,w*2,h*2);
   C.fillStyle=color;C.fill();if(edge){C.lineWidth=1.7/zoom;C.strokeStyle=edge;C.stroke()}
 }
 function dot(x,y,r,c,edge){shape(x,y,r/zoom,r/zoom,c,edge,true)}
 function label(x,y,text,col='#f7dfb6',s=22){
   C.save();C.translate(x,y);C.scale(1/zoom,-1/zoom);C.font='600 '+s+'px sans-serif';C.textAlign='center';C.textBaseline='middle';
   C.lineWidth=6;C.strokeStyle='#081621';C.strokeText(text,0,0);C.fillStyle=col;C.fillText(text,0,0);C.restore();
 }
 for(let k=-400;k<=400;k+=20){
  pathLine([[k,-400],[k,400]],'#254155',.8/zoom);
  pathLine([[-400,k],[400,k]],'#254155',.8/zoom);
 }
 const stone='#374651',grass='#1c4541',brass='#aba078';
 if(far)shape(-20,-41,239,172,'#183d42','#517372',true);
 shape(-128,-46.5,10.5,47.7,stone);
 shape(-149,-35,15.5,2.5,stone);shape(-160,-35,4.5,5.2,stone);shape(-146,-64,7.5,2.5,stone);
 pathLine([[-128,0],[-128,72],[-100,72]],brass,7.8);pathLine([[-128,0],[-128,72],[-100,72]],stone,6.6);
 shape(-46,-45,17.3,28.25,grass);
 for(let y of [-35,-64]){
  shape(-91,y,28,3,stone);shape(-4,y,y===-35?31:21,2.4,stone);
  for(let k=0;k<24;k++)pathLine([[-65-k*2.25,y-2.6],[-65-k*2.25,y+2.6]],brass,.19);
 }
 shape(-91,-49.5,2.66,14.8,stone);shape(-25,-49.5,2.51,17,stone);
 shape(25,-49.5,2.51,17,stone);shape(20.8,-64,6.71,2.36,stone);
 shape(0,-37,3.38,12,stone);shape(0,0,8,25,stone);
 if(g.layer===2)shape(0,-37.3,8.5,9.5,stone);
 shape(0,-64,15.5,15.5,stone);shape(0,-64,10,10,'#0b1720');
 for(let i=0;i<2;i++){
   let a=PI-(i+smooth(g.swing))*PI/2,x=11*sin(a),y=11*cos(a);
   pathLine([[-x,-64-y],[x,-64+y]],i===g.stair?'#f9da95':'#9c8a69',2.5);
 }
 const road=[[-46,-17],[-72,12],[-72,23]];
 pathLine(road,'#938e7b',7.8);pathLine(road,stone,6.8);
 shape(-72,72,29.56,53.45,grass,'#cbad78',true);
 pathLine([[-101,72],[-43,72]],brass,.5);shape(-72,72,9,9,grass,brass,true);
 for(let side of [-1,1])for(let k of [-1,0,1])dot(-72+k*6,72+side*41,3,'#e8ba78',null);
 if(!mini){
   const places=[[16,30,t.zones[0]],[31,-29,g.layer===2?t.library:t.zones[1]],
     [-165,-15,t.lake],[-72,88,t.zones[12]]];
   if(!far)places.push([5,-88,t.zones[2]],[-46,-51,t.zones[7]],[-145,-48,t.dock]);
   for(const [x,y,name] of places)label(x,y,name);
   if(g.level<10)label(-72,56,t.unlock,'#a8c5d7',18);
 }
 if(path&&path.goal>=0)pathLine(path.points.slice(0,path.count).map(p=>[p.x,p.y]),'#ffc860',mini?.45:1.35,true);
 if(g.level>=10&&!g.owns)for(let [x,y] of racks){
   dot(x,y,mini?13:19,'#5f4422','#ffda82');
   C.save();C.translate(x,y);C.scale((mini?.66:1)/zoom,(mini?.66:1)/zoom);
   pathLine([[-5,-5],[11,11]],'#ffd57c',3.3);pathLine([[-10,-10],[-5,-5]],'#ffda83',8);C.restore();
   if(!mini)label(x-15,y-8,t.broom,'#ffd57c',18);
 }
 if(mini)for(let a of g.drops)if(a.worth>0)dot(a.x,a.y,2.5,'#7cd9cb',null);
 for(let e of g.enemy)if(e.hp>0&&(g.flying||abs(e.z-g.ground)<8))dot(e.x,e.y,e.kind>=3?9:5,e.kind>=3?'#d497ff':'#ff7e6b','#431b24');
 if(g.nova>0)dot(g.stag.x,g.stag.y,7,'#e0f6ff','#6abdfb');
 C.save();C.translate(g.x,g.y);C.rotate(-g.yaw);C.scale(1/zoom,1/zoom);
 C.beginPath();C.moveTo(0,17);C.lineTo(-11,-12);C.lineTo(0,-7);C.lineTo(11,-12);C.closePath();
 C.fillStyle='#faffff';C.shadowColor='#47cfff';C.shadowBlur=11;C.fill();C.restore();
 if(mini)label(cx,cy+119/zoom,'N','#edd7a9',21);
 else{label(cx+W*.43/zoom,cy+H*.4/zoom,'N ↑','#ecce93',24);label(cx-W*.4/zoom,cy+H*.4/zoom,far?t.flight:t.floor(g.layer+1),'#ecce93',22)}
}
