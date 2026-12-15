#pragma once
#include "Profile.h"
namespace apex {
inline U tint(U rgb,float k) {
    return (U(sat(((rgb>>16)&255)*k,0,255))<<16)|(U(sat(((rgb>>8)&255)*k,0,255))<<8)|U(sat((rgb&255)*k,0,255));
}
struct Pose {
    Vec pos,forward,right,up;
    Vec transform(Vec p)const{return pos+forward*p.x+right*p.y+up*p.z;}
};
inline Pose orient(Vec position,Vec dir){
    Vec r=Track::right(dir);
    return {position,dir,r,cross(dir,r).unit()};
}
inline Pose vehiclePose(const Track& t,const Car& c){
    Node n=t.at(c.local(t));
    Vec right=Track::right(n.dir);
    Vec dir=n.dir*cs(c.heading)+right*sn(c.heading);
    return orient(n.pos+right*c.lane+Vec{0,0,.053f+(c.pit?.105f:0)},dir);
}
inline Vec hub(int slot){
    bool front=slot>=2;
    return {front?1.63f:-1.81f,(slot%2?1.f:-1.f)*(1.04f-(front?.315f:.412f)*.5f),.363f};
}
inline Pose wheelPose(Pose chassis,int slot,const Car& c,bool display){
    const float steer=display||slot<2?0:c.steer;
    double rotation=c.s/.364;
    const float roll=display?0:float(rotation-int(rotation/tau)*double(tau));
    Vec f=chassis.forward*cs(steer)+chassis.right*sn(steer);
    Vec r=chassis.right*cs(steer)-chassis.forward*sn(steer);
    return {chassis.transform(hub(slot)),f*cs(roll)-chassis.up*sn(roll),r,f*sn(roll)+chassis.up*cs(roll)};
}
inline Pose suspended(Pose chassis,const Car& car){
    float dive=sat(car.ax*.00097f,-.017f,.012f);
    float roll=sat(car.ay*.00063f,-.021f,.021f);
    Vec f=(chassis.forward+chassis.up*dive).unit();
    Vec r=(chassis.right+chassis.up*roll).unit();
    Vec u=cross(f,r).unit();
    return {chassis.pos,f,cross(u,f).unit(),u};
}
struct Lens {Vec eye,focus;float hfov;};
inline Lens cameraFor(const Game& g){
    const Race& r=g.race;
    const Car& p=r.cars[0];
    if(g.page==Setup||g.page==Circuits||(g.page==Settings&&g.previous==Setup)||
        (g.page==Standings&&g.previous==Setup)||(g.page==Records&&g.previous==Setup)||g.page==ConfirmReset){
        float a=-.91f+.085f*sn(g.anim*.24f);
        Vec eye={6.75f*cs(a),6.75f*sn(a),1.57f+.16f*cs(g.anim*.29f)};
        Vec centre={0,0,.64f};
        Vec shift=Track::right(centre-eye)*-1.97f;
        return {eye+shift,centre+shift,67};
    }
    Pose car=vehiclePose(r.track,p);
    Vec up={0,0,1};
    float s=p.local(r.track);
    Vec ahead=r.track.at(s+sat(p.speed*.12f,3,12)).dir;
    Vec forward=lerp(car.forward,ahead,.26f).unit();
    if(g.opt().view==1)return {car.transform({.21f,0,1.13f}),car.pos+forward*22+up*.56f,89};
    if(g.opt().view==2)return {car.pos-forward*12.5f+up*5.1f,car.pos+forward*5-up*.05f,78};
    return {car.pos-forward*8.6f+up*2.32f,car.pos+forward*6.2f+up*.14f,76+sat(p.speed*.125f,0,12)+(p.boosting?3:0)};
}
inline bool showroom(const Game& g){
    return g.page==Setup||g.page==Circuits||g.page==ConfirmReset||
        ((g.page==Settings||g.page==Records||g.page==Standings)&&g.previous==Setup);
}
constexpr U black=0x11151e,carbon=0x232932,silver=0xa6afbf,white=0xedf3fb,scarlet=0xff3c3f;
template<class Sink> struct Builder {
    Sink& out;
    Pose basis=orient({0,0,0},{1,0,0});
    void face(Vec a,Vec b,Vec c,U col){
        Vec n=cross(b-a,c-a).unit();out.triangle(a,b,c,n,col);
    }
    void quad(Vec a,Vec b,Vec c,Vec d,U col){face(a,b,c,col);face(c,d,a,col);}
    void panel(Vec a,Vec b,Vec c,Vec d,U col){quad(basis.transform(a),basis.transform(b),basis.transform(c),basis.transform(d),col);}
    void box(Vec p,Vec size,U col){
        Vec s=size*.5f;
        Vec a=basis.transform(p-s);
        Vec x=basis.forward*size.x,y=basis.right*size.y,z=basis.up*size.z;
        quad(a+z,a+z+x,a+z+x+y,a+z+y,col);
        quad(a,a+y,a+y+x,a+x,col);
        quad(a,a+x,a+x+z,a+z,col);quad(a+y,a+y+z,a+y+z+x,a+y+x,col);
        quad(a,a+z,a+y+z,a+y,col);quad(a+x,a+x+y,a+x+y+z,a+x+z,col);
    }
    void tube(Vec a,Vec b,float ra,float rb,U col,int sides=8,bool caps=true){
        Vec d=(b-a).unit();
        Vec x=cross(d,absf(d.z)<.94f?Vec{0,0,1}:Vec{0,1,0}).unit(),y=cross(d,x);
        Vec prev=x;
        for(int j=1;j<=sides;j++){
            float f=tau*j/sides;
            Vec cur=x*cs(f)+y*sn(f);
            panel(a+prev*ra,a+cur*ra,b+cur*rb,b+prev*rb,col);
            if(caps){
                face(basis.transform(a),basis.transform(a+cur*ra),basis.transform(a+prev*ra),col);
                face(basis.transform(b),basis.transform(b+prev*rb),basis.transform(b+cur*rb),col);
            }
            prev=cur;
        }
    }
    void rod(Vec a,Vec b,float radius,U col,int sides=6){tube(a,b,radius,radius,col,sides,false);}
    void oval(float x,float y,float z,float rx,float ry,U col){
        for(int i=0;i<20;i++){
            float a=tau*i/20,b=tau*(i+1)/20;
            face(basis.transform({x,y,z}),basis.transform({x+rx*cs(a),y+ry*sn(a),z}),
                 basis.transform({x+rx*cs(b),y+ry*sn(b),z}),col);
        }
    }
    struct Slice {float x,z,w,h;};
    void hull(const Slice* rings,int count,float side,U col,int facets=12){
        for(int i=0;i<count-1;++i){
            auto point=[&](int j,int k){
                float a=tau*k/facets;
                return Vec{rings[j].x,side+rings[j].w*cs(a),rings[j].z+rings[j].h*sn(a)};
            };
            for(int k=0;k<facets;k++){
                panel(point(i,k),point(i,k+1),point(i+1,k+1),point(i+1,k),col);
            }
        }
    }
    void wheel(float x,float sign,float width,U color,bool detail){
        float y=sign*(1.04f-width*.5f);
        int n=detail?32:14;
        auto part=[&](float a,float b,float r1,float r2,U col,bool caps=false){
            tube({x,y+sign*a,.363f},{x,y+sign*b,.363f},r1,r2,col,n,caps);
        };
        float w=width/2;
        part(-w+.026f,w-.026f,.364f,.364f,0x1a1c22);
        part(w-.026f,w,.364f,.339f,0x20232c);
        part(-w,-w+.026f,.339f,.364f,0x1e2029,true);
        part(w,w+.004f,.339f,.223f,0x10131b,true);
        part(w+.006f,w+.009f,.31f,.297f,color);
        part(w+.01f,w+.015f,.234f,.22f,0x828894);
        part(w+.016f,w+.018f,.218f,.205f,0x272b34,true);
        part(w+.02f,w+.03f,.079f,.071f,0x161821,true);
        part(w+.031f,w+.032f,.041f,.031f,sign<0?0xff5055:0x39ccff,true);
        if(detail)for(int i=0;i<12;++i){
            float a=tau*i/12;
            rod({x+.08f*cs(a),y+sign*(w+.024f),.363f+.08f*sn(a)},
                {x+.20f*cs(a+.16f),y+sign*(w+.024f),.363f+.20f*sn(a+.16f)},.011f,0x5a6069,4);
        }
    }
    void separateWheel(int slot,int rubber){
        const Vec centre=hub(slot);
        basis=orient(centre*-1,{1,0,0});
        wheel(centre.x,slot%2?1.f:-1.f,slot>=2?.315f:.412f,compounds[rubber].colour,true);
    }
    void buildCar(int id,int rubber,bool detail,bool includeWheels=true){
        U paint=teams[id/2].paint,trim=teams[id/2].trim;
        oval(-.08f,0,-.004f,2.73f,1.05f,0x30333d);
        oval(-.12f,0,.001f,2.49f,.88f,0x1e222a);
        box({-.41f,0,.103f},{3.36f,1.78f,.066f},0x171b22);
        box({-1.94f,0,.177f},{.83f,1.33f,.105f},black);
        for(int q=-3;q<=3;q++)box({-2.07f,q*.165f,.213f},{.66f,.021f,.22f},carbon);
        Slice spine[]={{-2.18f,.37f,.002f,.005f},{-1.81f,.399f,.21f,.22f},
            {-1.24f,.50f,.315f,.35f},{-.8f,.535f,.35f,.419f},{-.45f,.51f,.384f,.305f},
            {.17f,.49f,.371f,.289f},{.62f,.47f,.325f,.258f},{1.22f,.406f,.23f,.192f},
            {1.96f,.342f,.158f,.128f},{2.54f,.244f,.114f,.075f},{2.64f,.228f,.044f,.043f},{2.655f,.225f,0,0}};
        hull(spine,12,0,paint,detail?16:10);
        Slice intake[]={{-1.85f,.61f,.01f,.01f},{-1.15f,.832f,.126f,.204f},
            {-.61f,.937f,.185f,.284f},{-.43f,1.04f,.146f,.174f},{-.401f,1.062f,0,0}};
        hull(intake,5,0,paint);
        tube({-.421f,0,1.07f},{-.398f,0,1.07f},.119f,.114f,black,12);
        box({-.59f,0,1.246f},{.17f,.31f,.045f},id%2?0xd4ff26:black);
        box({-.58f,0,1.19f},{.092f,.063f,.131f},black);
        oval(-.05f,0,.786f,.43f,.286f,black);
        // Original enclosed helmet, visor and cockpit halo.
        tube({-.109f,0,.766f},{-.109f,0,.957f},.156f,.143f,trim,12);
        tube({-.11f,0,.954f},{-.11f,0,1.016f},.143f,.075f,trim,12);
        tube({-.102f,0,.845f},{-.102f,0,.913f},.162f,.165f,0x102733,14);
        rod({.42f,0,.688f},{.3f,0,.997f},.029f,carbon);
        for(int i=0;i<12;++i){
            float a=pi*i/12,b=pi*(i+1)/12;
            rod({-.023f+.33f*sn(a),.298f*cs(a),.999f},{-.023f+.33f*sn(b),.298f*cs(b),.999f},.027f,black);
        }
        for(float side=-1;side<=1;side+=2){
            rod({-.027f,side*.298f,.999f},{-.418f,side*.274f,.795f},.031f,black);
            Slice pod[]={{-1.75f,.267f,.003f,.012f},{-1.25f,.32f,.146f,.136f},
                {-.65f,.38f,.251f,.20f},{-.29f,.411f,.316f,.233f},
                {.426f,.445f,.339f,.212f},{.662f,.459f,.284f,.173f},{.683f,.45f,0,0}};
            hull(pod,7,side*.52f,paint,10);
            box({.688f,side*.517f,.476f},{.043f,.476f,.166f},black);
            box({.702f,side*.523f,.578f},{.108f,.561f,.039f},trim);
            panel({-1.28f,.68f*side,.356f},{.471f,.871f*side,.461f},{.475f,.835f*side,.538f},{-.91f,.747f*side,.461f},trim);
            box({-.21f,side*.87f,.153f},{2.45f,.064f,.089f},carbon);
            rod({.439f,.29f*side,.617f},{.303f,.62f*side,.768f},.016f,carbon);
            box({.291f,.639f*side,.77f},{.089f,.24f,.091f},paint);
            box({.242f,.639f*side,.77f},{.012f,.191f,.067f},silver);
            for(int axle=0;axle<2;++axle){
                float x=axle?1.63f:-1.81f;
                float width=axle?.315f:.412f;
                oval(x,side*(1.04f-width*.5f),.002f,.49f,width*.58f,0x20232b);
                if(includeWheels)wheel(x,side,width,compounds[rubber].colour,detail);
                for(int a=0;a<2;++a){
                    float h=.205f+.236f*a;
                    rod({x+.389f,side*.145f,h},{x,side*.842f,h},.026f,black);
                    rod({x-.385f,side*.145f,h},{x,side*.842f,h},.026f,black);
                }
                rod({x-.24f,side*.164f,.571f},{x,side*.801f,.213f},.022f,silver);
            }
            for(int i=0;i<3;++i)
                box({2.557f-i*.153f,side*.532f,.121f+i*.062f},{.195f,1.037f,.045f},i==1?paint:black);
            box({2.386f,side*1.035f,.205f},{.582f,.035f,.247f},paint);
            box({2.38f,side*1.056f,.272f},{.566f,.013f,.036f},trim);
            box({-2.211f,side*.546f,.85f},{.451f,.043f,.43f},paint);
            box({-2.23f,side*.569f,.942f},{.376f,.014f,.05f},trim);
            rod({-1.972f,side*.183f,.303f},{-2.23f,side*.184f,.864f},.034f,black);
        }
        box({-2.154f,0,.86f},{.321f,1.117f,.091f},carbon);
        box({-2.332f,0,1.006f},{.216f,1.107f,.119f},paint);
        box({-2.445f,0,1.027f},{.016f,1.104f,.035f},trim);
        box({-2.366f,0,.349f},{.04f,.139f,.098f},0xff1734);
        for(int i=0;i<4;++i)box({-2.453f,.082f*i-.123f,.988f},{.015f,.041f,.03f},white);
        tube({-2.1f,0,.549f},{-2.372f,0,.549f},.081f,.072f,silver,10);
        tube({-2.378f,0,.549f},{-2.389f,0,.549f},.059f,.061f,black,10);
    }
};
}
