#include "Race.h"
using namespace apex;
static Race r;
static float logData[1800];
extern "C" float* traceRun(int id){
    Options opt;opt.rivals=0;opt.track=id;r.start(opt);r.countdown=0;
    auto& c=r.cars[0];
    for(int j=0;j<180;++j){
        for(int k=0;k<24;++k)r.advance({1,0,0,false},Race::stepTime);
        int m=10*j;logData[m++]=float(c.s);logData[m++]=c.speed;logData[m++]=c.lane;
        logData[m++]=c.heading;logData[m++]=c.steer;logData[m++]=c.yaw;logData[m++]=c.sideSpeed;
        logData[m++]=r.track.at(c.local(r.track)).k;logData[m++]=r.suggested(c);logData[m++]=float(r.contacts);
    }
    return logData;
}
static float out[32];
extern "C" float* run(int id,int count,int rival,int mins){
    Options opt;
    opt.track=id;opt.rivals=rival;opt.mode=mins?Story:Practice;opt.minutes=mins?mins:5;
    opt.assist=2;
    r.start(opt);r.countdown=0;
    auto& c=r.cars[0];float vmax=0,high=0,low=100;int checks=0;
    for(int t=0;t<120*1250;++t){
        r.advance({1,0,0,false},Race::stepTime);
        if(c.laps>=count||r.finished)break;
        vmax=maxf(vmax,c.speed);
        high=maxf(high,absf(c.lane));low=minf(low,c.speed);
        if(count==2&&t==150) c.request=true;
        if(c.pit&&c.speed>r.track.limit()+.01f)checks++;
    }
    int i=0;out[i++]=float(r.elapsed);out[i++]=float(c.laps);out[i++]=c.best;out[i++]=float(r.contacts);
    out[i++]=high;out[i++]=c.wear;out[i++]=c.temp;out[i++]=vmax*3.6f;out[i++]=float(c.stops);out[i++]=float(checks);
    out[i++]=float(r.passes);out[i++]=float(c.rank);out[i++]=float(c.s);out[i++]=c.lastSector[0];out[i++]=c.lastSector[1];out[i++]=c.lastSector[2];
    int minLap=c.laps;for(int j=1;j<r.count;++j)if(r.cars[j].laps<minLap)minLap=r.cars[j].laps;
    out[i++]=float(minLap);
    return out;
}
#include "freestanding.h"

