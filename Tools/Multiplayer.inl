// C ABI included in Web.cpp. Index zero is always this screen's car.
// Network slots stay stable for the duration of a round, even on disconnect.
static constexpr int stride=44, header=4;
static int localPlayer;
static float packet[header+stride*6],netAxes[4];
static int localSlot(int seat){return seat==0?localPlayer:seat==localPlayer?0:seat;}
extern "C" {
int menuRequest(){
    int action=game.openLobby?1:game.leaveRace?2:0;
    game.openLobby=game.leaveRace=false;return action;
}
int locale(){return game.opt().ko;}
void localize(int ko){if(ko!=locale())game.act(Language);}
const char* mapName(int id){return id>=0&&id<24?(locale()?korean(calendar[id].venue):calendar[id].venue):"";}
const char* teamName(int id){return id>=0&&id<22?teams[id/2].name:"";}
const char* driverName(int id){return id>=0&&id<22?driver(id):"";}
const char* playerName(){return game.data.nickname;}
int chosenDriver(){return game.opt().driverId;}
int chosenTyre(){return game.opt().tyre;}
int chosenTrack(){return game.opt().track;}
void netExit(){
    game.race.online=game.race.guest=false;
    game.page=Setup;game.sync();
    game.leaveRace=false;fingers=Fingers{};
}
int netStart(int track,int minutes,int count,int seat){
    if(count<2||count>6||seat<0||seat>=count)return 0;
    Options o=game.opt();o.mode=Practice;o.track=track;o.minutes=minutes;o.rivals=5;o.assist=2;
    if(!o.valid())return 0;
    Race& r=game.race;
    r.start(o);r.online=true;r.guest=seat!=0;r.count=count;
    localPlayer=seat;game.page=Driving;
    game.leaveRace=false;fingers=Fingers{};
    for(int i=0;i<count;i++){r.inputs[i]={};r.names[i][0]=0;}
    return 1;
}
int netCar(int seat,int id,int tyre){
    auto& r=game.race;
    if(!r.online||seat<0||seat>=r.count||id<0||id>=22||tyre<0||tyre>2||!checkName(nameInput))return 0;
    int i=localSlot(seat);
    for(int j=0;j<32;j++)r.names[i][j]=nameInput[j];
    Car& c=r.cars[i];
    c=Car{};c.id=id;c.tyre=tyre;c.planned=(tyre+1)%3;c.rank=seat+1;
    c.s=-6-8*(seat/2)-3*(seat%2);c.lane=seat%2?2.1f:-2.1f;
    return 1;
}
void netDrop(int seat){
    auto& r=game.race;
    if(r.online&&!r.guest&&seat>0&&seat<r.count)r.cars[seat].retired=true;
}
void netControl(int seat,float gas,float brake,float steer,int boost,int event){
    auto& r=game.race;
    if(!r.online||r.guest||seat<1||seat>=r.count||r.cars[seat].retired)return;
    r.inputs[seat]={sat(gas),sat(brake),sat(steer,-1,1),boost==1};
    Car& c=r.cars[seat];
    if(event==TogglePit&&!c.pit)c.request=!c.request;
    if(event==TyrePlan&&c.pit<2)c.planned=mod(c.planned+1,3);
}
float* netKeys(){
    Command c=game.race.inputs[0];
    netAxes[0]=c.throttle;netAxes[1]=c.brake;netAxes[2]=c.steer;netAxes[3]=float(c.boost);
    return netAxes;
}
int netSize(){return game.race.online?header+stride*game.race.count:0;}
float* netPacket(){return packet;}
float* netWrite(){
    const auto& r=game.race;
    if(!r.online||r.guest)return nullptr;
    packet[0]=float(r.elapsed);packet[1]=r.countdown;packet[2]=float(r.finished);packet[3]=float(r.count);
    for(int i=0;i<r.count;i++){
        const auto& c=r.cars[i];
        float* a=packet+header+i*stride;
        a[0]=float(c.s);a[1]=c.lane;a[2]=c.speed;a[3]=c.heading;a[4]=c.steer;
        a[5]=c.rpm;a[6]=float(c.gear);a[7]=float(c.rank);a[8]=c.energy;a[9]=c.temp;
        a[10]=c.wear;a[11]=c.damage;a[12]=float(c.tyre);a[13]=c.clock;a[14]=c.last;
        a[15]=c.best;a[16]=float(c.laps);a[17]=float(c.nextGate);a[18]=float(c.pit);
        a[19]=float(c.planned);a[20]=float(c.request);a[21]=float(c.boosting);
        a[22]=c.pitClock;a[23]=c.duration;a[24]=float(c.stops);a[25]=c.notice;
        a[26]=c.impactFlash;a[27]=float(c.invalid);a[28]=float(c.clean);
        a[29]=c.ax;a[30]=c.ay;a[31]=float(c.retired);
        for(int j=0;j<3;j++){a[32+j]=c.sector[j];a[35+j]=c.lastSector[j];a[38+j]=c.pb[j];}
    }
    return packet;
}
int netRead(){
    auto& r=game.race;
    if(!r.online||!r.guest||packet[3]!=r.count)return 0;
    for(int i=0;i<netSize();i++)if(!(absf(packet[i])<=250000))return 0;
    for(int j=0;j<r.count;j++){
        const float* a=packet+header+j*stride;
        if(a[7]<1||a[7]>r.count||a[12]<0||a[12]>2||a[19]<0||a[19]>2||
           a[18]<0||a[18]>3||(a[18]==2&&a[23]<.1f)||absf(a[1])>40||
           a[2]<0||a[2]>160||absf(a[3])>4||absf(a[4])>2)return 0;
    }
    r.elapsed=sat(packet[0],0,float(r.opt.minutes*60));r.countdown=sat(packet[1],0,3);r.finished=packet[2]!=0;
    for(int seat=0;seat<r.count;seat++){
        auto& c=r.cars[localSlot(seat)];
        const float* a=packet+header+seat*stride;
        c.s=a[0];c.lane=a[1];c.speed=a[2];c.heading=a[3];c.steer=a[4];
        c.rpm=sat(a[5],0,16000);c.gear=int(sat(a[6],1,8));c.rank=int(a[7]);
        c.energy=sat(a[8]);c.temp=sat(a[9],0,200);c.wear=sat(a[10]);c.damage=sat(a[11]);
        c.tyre=int(a[12]);c.clock=a[13];c.last=a[14];c.best=a[15];c.laps=int(a[16]);
        c.nextGate=int(sat(a[17],0,3));c.pit=int(a[18]);c.planned=int(a[19]);
        c.request=a[20]!=0;c.boosting=a[21]!=0;c.pitClock=a[22];c.duration=maxf(.1f,a[23]);
        c.stops=int(a[24]);c.notice=a[25];c.impactFlash=sat(a[26]);c.invalid=a[27]!=0;
        c.clean=a[28]!=0;c.ax=a[29];c.ay=a[30];c.retired=a[31]!=0;
        for(int j=0;j<3;j++){c.sector[j]=a[32+j];c.lastSector[j]=a[35+j];c.pb[j]=a[38+j];}
    }
    return 1;
}
}
