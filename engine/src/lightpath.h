#pragma once
// A luminous ribbon drawn in the same depth pass as spells. Interpolate
// distance to the destination, so the pulses run forward even while walking.
namespace waylight {
inline float heightAt(const Game& g, P p, int via){
    if(via==5) return clamp((-p.y-39.f)/21.f,0.f,1.f)*7.2f+.245f;
    if(via>=3){
        int k=via-3;
        float a=kPi-(k+g.swing*g.swing*(3-2*g.swing))*kPi*.5f;
        float t=p.x*sinf(a)+(p.y+64.f)*cosf(a);
        return stair_surface(k,t)+.247f;
    }
    if(via>0)return 7.2f*via+.084f;
    if(p.x< -120 && p.y>=1 && p.y<=49)return outside_height(p.x,p.y)+.238f;
    return outside_height(p.x,p.y)+.087f;
}
inline void draw(Art& a,const Game& g,float t){
    auto &route=directions(g);
    if(route.goal<0)return;
    int end=route.wait>=0?route.wait:route.count-1;
    float walked=0;
    for(int j=1;j<=end && walked<48;j++){
        P A=point(route.path[j-1].p,0),B=point(route.path[j].p,0);
        int via=route.path[j].via;
        float length2=length(B-A);
        if(length2<.001f)continue;
        P dir=(B-A)/length2,side=cross(dir,Z);
        auto at=[&](float d){
            P p=A+dir*d;
            return p+Z*heightAt(g,p,via);
        };
        int n=int(ceil(length2*7.5));
        auto edge=[&](float d,float offset){
            a.fx.vertex(at(d)+side*offset,vec(offset,walked+d-route.metres,walked+d),ivory,18);
        };
        for(int k=0;k<n;k++){
            float u=length2*k/n,v=length2*(k+1)/n;
            edge(u,-.74);edge(v,-.74);edge(v,.74);
            edge(u,-.74);edge(v,.74);edge(u,.74);
        }
        // Drifting gold dust peels off the luminous core and dies in the air.
        float anchor=route.metres-walked;
        for(int i=int(floor((anchor-length2+t*1.9f)*5));i<=(anchor+t*1.9f)*5;i++){
            float d=anchor+t*1.9f-i*.2f;
            if(d<0||d>=length2||walked+d<.9f||walked+d>36)continue;
            float phase=i*4.165f+t*3.3f;
            float strength=sq(.5f+.5f*cosf(phase));
            P q=at(d)+side*(.27f*sinf(phase*.43f))+
                  Z*(.032f+.29f*dice(i+1)*(.5f+.5f*sinf(phase)));
            a.glow(q,.061f+.102f*dice(i+4),vec(4.2,2.18,.46)*strength);
            if(i%4==0)a.glow(q,.78f,vec(.52,.206,.025)*strength);
        }
        walked+=length2;
    }
    if(end>=0 && walked<36){
        auto mark=route.path[end];
        P p=point(mark.p,0);
        p.z=heightAt(g,p,mark.via)+.025f;
        float b=.5f+.5f*sinf(3*t);
        a.glow(p+Z*.12,1.36,vec(1.31,.61,.115)*(.39f+.28f*b));
        if(route.wait>=0)a.fx.ring(p,X*.57,Y*.57,.026,vec(2.3,1.26,.24),LUMEN);
    }
}
}
