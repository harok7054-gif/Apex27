#pragma once
#include "Track.h"
namespace apex {
struct Rubber {const char* name; U colour; float grip,wear,optimum;};
inline constexpr Rubber compounds[3]={
    {"SOFT",0xff4353,1.12f,1.52f,92},{"MEDIUM",0xffd438,1,1,98},{"HARD",0xeaf2fd,.94f,.68f,103}
};
struct Command {float throttle=0,brake=0,steer=0;bool boost=false;};
struct Vehicle {
    float speed=0,sideSpeed=0,heading=0,yaw=0,steer=0;
    float temp=75,wear=0,damage=0,energy=1,ax=0,ay=0,peakStress=0;
    float rpm=2500,impactFlash=0;
    int tyre=0,gear=1;
    bool boosting=false;
    float adhesion()const{
        const Rubber& t=compounds[tyre];
        return 1.57f*t.grip*sat(1-.000135f*sq(temp-t.optimum),.64f,1)
               *(1-.49f*smooth((wear-.36f)/.64f));
    }
    void impact(float normalSpeed,float effectiveMass) {
        // Barrier / crash structure equivalent spring, followed by plastic work.
        constexpr float stiffness=440000,area=.0018f,yieldPa=48e6f;
        float energyIn=.5f*effectiveMass*sq(normalSpeed);
        float compression=root(2*energyIn/stiffness);
        float stress=stiffness*compression/area;
        peakStress=maxf(peakStress,stress/1e6f);
        float plastic=maxf(0,energyIn-sq(yieldPa*area)/(2*stiffness));
        damage=sat(damage+plastic/265000+.0025f*maxf(0,normalSpeed-1));
        if(normalSpeed>1.5f)impactFlash=.34f;
    }
    void thermal(float dt,float speedMS,float lateralG,float slip,float braking){
        // Lumped heat balance of the four tyre contact bands. Energy in J, heat capacity in J/K.
        const Rubber& t=compounds[tyre];
        float heat=speedMS*(245+110*absf(lateralG)+160*slip+braking*190);
        float cooling=(62+3.9f*speedMS)*(temp-27);
        temp=sat(temp+dt*(heat-cooling)/18900,27,175);
        wear=sat(wear+speedMS*dt/41200*t.wear*(1+.21f*sq(lateralG)+.72f*slip)
                         *(1+.012f*maxf(0,temp-110)));
    }
    void service(int compound){tyre=compound;temp=78;wear=0;damage=0;peakStress=0;}
    void drive(Command input,const Node& n,float offset,float dt,float draft,
               float& forward,float& across){
        constexpr float mass=805,gravity=9.81f,wheelbase=3.48f,inertia=1190;
        float v=speed,roadSpeed=maxf(5,v);
        float pedal=sat(input.throttle)*(1-sat(input.brake));
        boosting=input.boost && pedal>.1f && energy>.001f && v>4;
        float q=.5f*1.19f*v*v;
        float aero=q*3.98f*(1-.36f*damage)*(boosting?.92f:1);
        float drag=q*(boosting?.99f:1.22f)*(1-.21f*draft)*(1+.32f*damage+.19f*wear);
        float fz=mass*gravity+aero,grip=adhesion();
        float loadF=sat(.461f*fz-mass*ax*.31f/wheelbase,.31f*fz,.63f*fz);
        float loadR=fz-loadF;
        float power=(566000+(boosting?148000:0))*(1-.31f*damage);
        float limiter=(boosting?102.f:96.f)*(1-.23f*smooth((wear-.5f)*2))*(1-.14f*damage);
        float thrust=minf(12600,power/roadSpeed)*pedal*sat((limiter-v)/4);
        float brake=sat(input.brake)*minf(34000,.94f*grip*fz);
        float fxF=-brake*loadF/fz,fxR=thrust-brake*loadR/fz;
        float reserve=sat(maxf(absf(ay),absf(yaw*v))/(grip*fz/mass),0,.98f);
        fxR=sat(fxR,-loadR*grip*.97f,loadR*grip*.94f*root(1-reserve*reserve));
        float resistance=drag+minf(v,1)*117+mass*gravity*n.dir.z;
        float longForce=fxF+fxR-resistance;
        float steerMax=sat(4.3f/(9+v*.64f+v*v*.006f),.042f,.44f);
        steer=approach(steer,sat(input.steer,-1,1)*steerMax,dt*(.42f+steerMax*3));
        float lf=1.87f,lr=wheelbase-lf;
        float slipF=steer-(sideSpeed+lf*yaw)/roadSpeed;
        float slipR=-(sideSpeed-lr*yaw)/roadSpeed;
        float capF=root(maxf(0,sq(grip*loadF)-sq(fxF)));
        float capR=root(maxf(0,sq(grip*loadR)-sq(fxR)));
        float fyF=sat(slipF*loadF*15,-capF,capF);
        float fyR=sat(slipR*loadR*17,-capR,capR);
        ax=longForce/mass;
        ay=(fyF+fyR)/mass;
        speed=maxf(0,v+dt*(ax+sat(yaw*sideSpeed,-3,3)));
        // Low speed kinematic blend prevents the 1/v slip singularity at launch.
        float blend=smooth((v-4)/8);
        float yawTarget=sat(steer*v/wheelbase,-grip*fz/(mass*roadSpeed),grip*fz/(mass*roadSpeed));
        float yawAccel=(lf*fyF-lr*fyR)/inertia+(yawTarget-yaw)*19;
        sideSpeed=mix(yawTarget*lr,sat(sideSpeed+dt*(ay-yaw*v),-7,7),blend);
        float yawLimit=minf(2.2f,grip*fz/(mass*roadSpeed));
        yaw=mix(yawTarget,sat(yaw+dt*yawAccel,-yawLimit,yawLimit),blend);
        float along=speed*cs(heading)-sideSpeed*sn(heading);
        forward=maxf(0,along)/sat(1-n.k*offset,.62f,1.35f);
        across=speed*sn(heading)+sideSpeed*cs(heading);
        heading=sat(heading+(yaw-n.k*forward)*dt,-1.17f,1.17f);
        energy=sat(energy+dt*(boosting?-.084f:.004f+.077f*sat(brake*v/500000)));
        thermal(dt,v,ay/gravity,sat((absf(slipF)+absf(slipR))*2),input.brake);
        impactFlash=maxf(0,impactFlash-dt);
        gear=int(sat(1+(speed*3.6f-28)/37,1,8));
        rpm=sat(3000+speed*3.6f/(gear*36+29)*9400,2900,13000);
    }
};
}
