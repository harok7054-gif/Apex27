#pragma once
#include "Physics.h"
namespace apex {
enum Mode { Practice, Story, Attack };
struct Options {
    int mode=Practice,track=0,driverId=6,difficulty=0,tyre=1,minutes=5,rivals=5;
    int target=1,control=0,assist=2,view=0,sound=1,ko=0;
    bool valid()const{
        return mode>=0&&mode<3&&track>=0&&track<24&&driverId>=0&&driverId<22&&
         difficulty>=0&&difficulty<3&&tyre>=0&&tyre<3&&(minutes==5||minutes==10||minutes==20)&&
         (rivals==0||rivals==5||rivals==11||rivals==21)&&(target==1||target==3)&&
         control>=0&&control<3&&assist>=0&&assist<3&&view>=0&&view<3&&sound>=0&&sound<2&&ko>=0&&ko<2;
    }
};
struct Car : Vehicle {
    int id=0,laps=0,nextGate=0,stops=0,pit=0,planned=0,rank=1;
    double s=0,lapStart=0,gateTime=0;
    float lane=0,wanted=0,clock=0,last=0,best=0,sector[3]{},lastSector[3]{},pb[3]{};
    float pitClock=0,duration=0,entryLane=0,notice=0,passCooldown=0,crashCooldown=0;
    float pace=1;
    int passing=0;
    bool retired=false;
    bool request=false,invalid=false,clean=true;
    // d is measured along the pit straight relative to the finish line.
    float d=0;
    float local(const Track& t)const{return float(s-int(s/t.length)*double(t.length));}
    float progress(const Track& t)const{return wrap(local(t),t.length);}
    void timing(const Track& t,double oldS,double now,float dt){
        double gate=double(laps)*t.length;
        if(nextGate==1)gate+=t.info().s1;
        if(nextGate==2)gate+=t.info().s2;
        if(nextGate==3)gate+=t.length;
        if(s>=gate && oldS<=gate && s>oldS){
            double stamp=now-dt+dt*((gate-oldS)/(s-oldS));
            if(nextGate==0){lapStart=stamp;gateTime=stamp;nextGate=1;invalid=pit!=0;}
            else{
                const int j=nextGate-1;
                sector[j]=float(stamp-gateTime);gateTime=stamp;
                notice=3;
                if(nextGate==3){
                    ++laps;
                    last=float(stamp-lapStart);
                    clean=!invalid;
                    if(clean&&(best==0||last<best))best=last;
                    for(int k=0;k<3;++k){
                        lastSector[k]=sector[k];
                        if(clean&&(!pb[k]||sector[k]<pb[k]))pb[k]=sector[k];
                        sector[k]=0;
                    }
                    lapStart=stamp;nextGate=1;invalid=pit!=0;
                } else ++nextGate;
            }
        }
        clock=nextGate?float(now-lapStart):0;
        notice=maxf(0,notice-dt);
    }
};
struct Race {
    static constexpr float stepTime=1.f/120;
    Track track;
    Options opt;
    Car cars[22];
    int count=1,passes=0,contacts=0;
    double elapsed=0,accumulator=0,firstCross=0;
    float countdown=3,score=0;
    bool finished=false,validRun=true;
    // Volatile multiplayer state. Host simulates human input for each slot.
    bool online=false,guest=false;
    Command inputs[6]{};
    char names[6][32]{};
    void start(const Options& options){
        online=guest=false;
        opt=options.valid()?options:Options{};
        track.build(opt.track);
        count=opt.mode==Story?22:opt.mode==Attack?1:1+opt.rivals;
        elapsed=0;accumulator=0;firstCross=0;countdown=3;finished=false;validRun=true;
        passes=0;contacts=0;score=0;
        int slot=count/2;
        for(int i=0;i<count;++i){
            Car& c=cars[i];c=Car{};
            int place=mod(i+slot,count);
            c.rank=place+1;
            c.id=mod(opt.driverId+7*i,22);
            c.s=-6-8*place;c.lane=count==1?0:(place%2?2.1f:-2.1f);
            if(opt.mode==Attack){c.s=-100;c.speed=31;}
            c.tyre=i==0?opt.tyre:(i+1)%3;c.planned=(c.tyre+1)%3;
            c.pace=(.792f+.086f*opt.difficulty)*(.935f+.008f*((i*13+3)%11));
        }
    }
    int order(int rank)const{for(int i=0;i<count;i++)if(cars[i].rank==rank)return i;return 0;}
    float suggested(const Car& c)const{
        float u=c.local(track);
        float speed=track.at(u+c.speed*.16f).speed;
        return speed*sat(root(c.adhesion()/1.5f),.68f,1.05f)*(1-.19f*c.damage);
    }
    float steerTo(const Car& c,float desired)const{
        float v=c.speed;
        float look=sat(4+v*.18f,5,21);
        float u=c.local(track);
        // Pure pursuit in the road frame with a curvature feed-forward term.
        Node here=track.at(u),ahead=track.at(u+.58f*look);
        float k=here.k*.32f+ahead.k*.68f;
        float desiredYaw=v*k;
        float cmd=k*(3.52f+.00022f*v*v)
            +sat(desired-c.lane,-3,3)*3.1f/(look*look)
            -(c.heading+.15f*c.sideSpeed/maxf(v,10))*6.1f/look
            +(desiredYaw-c.yaw)*.058f;
        return sat(cmd/sat(4.3f/(9+v*.64f+v*v*.006f),.042f,.44f),-1,1);
    }
    Command pilot(int i,float dt){
        Car& c=cars[i];
        float u=c.local(track),bestGap=1000,nearSpeed=100;
        float aim=sn(.92f*i)*.68f-track.at(u+24).k*39;
        aim=sat(aim,-1.5f,1.5f);
        c.passCooldown=maxf(0,c.passCooldown-dt);
        if(!c.passCooldown)c.passing=0;
        float left=90,right=90;
        for(int j=0;j<count;j++)if(j!=i&&!cars[j].pit&&!cars[j].retired){
            const Car& other=cars[j];
            float gap=delta(other.local(track)-u,track.length);
            if(gap>-6&&gap<30){
                if(other.lane<=c.lane)left=minf(left,absf(gap));
                if(other.lane>=c.lane)right=minf(right,absf(gap));
            }
            if(gap>0&&gap<bestGap&&absf(other.lane-c.lane)<2.65f){
                bestGap=gap;nearSpeed=other.speed;
                if(gap<3.5f)aim=other.lane+(other.lane<c.lane?2.65f:-2.65f);
            }
        }
        float goal=suggested(c)*c.pace;
        if(bestGap<10+c.speed*.42f && !c.passing && nearSpeed<goal+3){
            c.passing=(left>right? -1:1);
            if(c.lane>2.7f)c.passing=-1;
            if(c.lane<-2.7f)c.passing=1;
            c.passCooldown=2.7f;
        }
        if(c.passing)aim=c.passing*(track.width-2);
        if(bestGap<6+c.speed*.24f)goal=minf(goal,maxf(2,nearSpeed+(bestGap-7)*1.45f));
        c.wanted=approach(c.wanted,aim,dt*3);
        if(c.wear>.71f||c.damage>.51f)c.request=true;
        return {sat((goal-c.speed)*.48f),sat((c.speed-goal)*.35f),steerTo(c,c.wanted),
            c.energy>.26f&&c.speed>32&&((bestGap<38&&bestGap>11)||absf(track.at(u).k)<.0009f)};
    }
    void pitStep(Car& c,float dt){
        c.boosting=false;
        float v=track.limit();
        if(c.pit==1){
            c.speed=minf(v,approach(c.speed,minf(v,root(maxf(0,-19*c.d))),12*dt));
            if(c.d>-.15f){c.speed=0;c.pit=2;c.pitClock=c.duration=2.6f+4.2f*c.damage;}
        }else if(c.pit==2){
            c.pitClock-=dt;c.speed=0;
            if(c.pitClock<=0){c.service(c.planned);c.pit=3;++c.stops;c.pitClock=0;}
        }else c.speed=approach(c.speed,v,7*dt);
        float ds=c.speed*dt;
        if(c.pit==1) ds=minf(ds,-c.d);
        c.d+=ds;c.s+=ds;
        float factor=smooth((track.span+c.d)/(track.span*.44f));
        c.lane=track.pitLane(c.d)+(1-factor)*c.entryLane;
        c.heading=(track.pitLane(c.d+.5f)-track.pitLane(c.d-.5f));
        c.sideSpeed=c.yaw=c.steer=0;c.rpm=3000+220*c.speed;c.gear=1;
        c.thermal(dt,c.speed,0,0,0);
        if(c.d>=track.span){c.pit=0;c.lane=c.heading=c.wanted=0;c.notice=2;}
    }
    void move(int i,Command input,float dt){
        Car& c=cars[i];double old=c.s;
        float u=c.local(track),along=0,across=0;
        const Node n=track.at(u);
        c.crashCooldown=maxf(0,c.crashCooldown-dt);
        if(c.pit)pitStep(c,dt);
        else{
            float draft=0;
            for(int j=0;j<count;++j)if(j!=i&&!cars[j].pit&&!cars[j].retired){
                float gap=delta(cars[j].local(track)-u,track.length);
                if(gap>4&&gap<43)draft=maxf(draft,(1-gap/43)*sat(1-absf(cars[j].lane-c.lane)/3));
            }
            if((i==0||online)&&opt.assist>0){
                float factor=opt.assist==2?1.f:.49f;
                float guidance=steerTo(c,opt.assist==2?sat(input.steer,-1,1)*(track.width-1.55f):c.lane);
                input.steer=mix(input.steer,guidance,factor);
                if(opt.assist==2){
                    float excess=c.speed-suggested(c)*.95f;
                    input.brake=maxf(input.brake,sat(excess*.31f));
                    input.throttle*=sat(1-excess*.42f);
                }
            }
            float d=delta(u,track.length);
            if(c.request&&d< -track.span&&d> -track.span-335){
                float v=track.limit();
                float excess=c.speed-root(v*v+maxf(0,-track.span-d)*24);
                input.brake=maxf(input.brake,sat(excess*.25f));
                input.throttle*=sat(1-excess);input.boost=false;
            }
            c.drive(input,n,c.lane,dt,draft,along,across);
            c.s+=along*dt;c.lane+=across*dt;
            float edge=track.width-.74f;
            if(absf(c.lane)>edge){
                int sign=c.lane>0?1:-1;
                c.lane=sign*(edge-.04f);
                if(sign*across>0){
                    if(c.crashCooldown<=0){
                        c.impact(absf(across),805);
                        c.speed*=.84f;c.crashCooldown=.41f;
                        if(i==0||online){++contacts;if(absf(across)>5)c.invalid=true;}
                    }
                    c.heading=-sign*.038f;c.sideSpeed=-sign*.48f;c.yaw=0;
                }
            }
            if(c.request&&d<=-track.span&&d+along*dt>=-track.span){
                c.pit=1;c.d=d+along*dt;c.entryLane=c.lane;c.request=false;
                c.speed=minf(c.speed,track.limit());c.invalid=true;
            }
        }
        int before=c.laps,gate=c.nextGate;
        c.timing(track,old,elapsed,dt);
        if(i==0){
            if(!gate&&c.nextGate)firstCross=c.lapStart;
            if(c.laps>before){
                if(!c.clean)validRun=false;
                if(opt.mode==Attack&&c.laps>=opt.target){
                    finished=true;score=float(c.lapStart-firstCross);
                }
            }
        }
    }
    void collide(){
        for(int i=0;i<count;++i)for(int j=i+1;j<count;++j){
            Car &a=cars[i],&b=cars[j];
            if(a.pit||b.pit||a.retired||b.retired)continue;
            float gap=delta(float(b.s-a.s),track.length),dy=b.lane-a.lane;
            if(absf(gap)>=5.14f||absf(dy)>=2.02f)continue;
            Car &trailing=gap>0?a:b, &leading=gap>0?b:a;
            float impactV=maxf(0,trailing.speed-leading.speed);
            if(absf(gap)>3.45f&&impactV>.01f){
                trailing.speed=maxf(0,trailing.speed-.68f*impactV);
                leading.speed+=.32f*impactV;
            }else{
                float sep=(2.04f-absf(dy))*.5f*(dy>=0?1:-1);
                float edge=track.width-.74f;
                a.lane=sat(a.lane-sep,-edge,edge);b.lane=sat(b.lane+sep,-edge,edge);
                impactV=minf(10,absf(a.sideSpeed-b.sideSpeed)+absf(sep)*6);
                a.sideSpeed-=sep*1.8f;b.sideSpeed+=sep*1.8f;
            }
            if(a.crashCooldown<=0&&b.crashCooldown<=0&&impactV>.75f){
                a.impact(impactV,403);b.impact(impactV,403);a.crashCooldown=b.crashCooldown=.39f;
                if(i==0)++contacts;
            }
        }
    }
    void advance(Command player,float dt,bool demo=false){
        if(finished)return;
        if(countdown>0){countdown=maxf(0,countdown-dt);return;}
        elapsed+=dt;
        for(int i=0;i<count;++i)if(!cars[i].retired)
            move(i,(i==0&&!demo)?player:online?inputs[i]:pilot(i,dt),dt);
        collide();
        int old=cars[0].rank;
        for(int i=0;i<count;i++){
            int r=1;
            for(int j=0;j<count;j++)if(cars[j].retired!=cars[i].retired ? cars[i].retired :
                cars[j].s>cars[i].s||(cars[j].s==cars[i].s&&j<i))++r;
            cars[i].rank=r;
        }
        if(cars[0].rank<old)passes+=old-cars[0].rank;
        if((opt.mode==Story||online)&&elapsed+1e-6>=60*opt.minutes){elapsed=60*opt.minutes;finished=true;}
    }
    void update(float dt,Command input){
        accumulator+=sat(dt,0,.5f);
        while(accumulator>=stepTime&&!finished){
            advance(input,stepTime);accumulator-=stepTime;
        }
    }
};
}
