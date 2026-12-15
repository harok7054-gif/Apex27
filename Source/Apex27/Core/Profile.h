#pragma once
#include "Race.h"
namespace apex {
struct Text {
    char str[112]{};
    int n=0;
    Text(const char* s=""){add(s);}
    Text& add(const char* s){while(*s&&n<111)str[n++]=*s++;str[n]=0;return *this;}
    Text& num(int value,int digits=1){
        char temp[16];int count=0;
        if(value<0){add("-");value=-value;}
        do{temp[count++]=char('0'+value%10);value/=10;}while(value);
        while(count<digits&&count<15)temp[count++]='0';
        while(count&&n<111)str[n++]=temp[--count];
        str[n]=0;return *this;
    }
    Text& ms(int value){
        if(value<=0)return add("--:--.---");
        return num(value/60000).add(":").num(value/1000%60,2).add(".").num(value%1000,3);
    }
    Text& time(float seconds){return ms(int(seconds*1000+.5f));}
    operator const char*()const{return str;}
};
// UTF-8, safe for native text widgets and canvas. Never persisted as executable text.
inline bool checkName(const char* s){
    int len=0;bool nonspace=false;
    while(len<32&&s[len]){
        unsigned char a=(unsigned char)s[len++];
        if(a<32||a==127)return false;
        if(a>32)nonspace=true;
        if(a<128)continue;
        if(a<194||a>244)return false;
        int extra=a<224?1:a<240?2:3;
        if(len+extra>=32)return false;
        unsigned char b=(unsigned char)s[len];
        if((a==224&&b<160)||(a==237&&b>=160)||(a==240&&b<144)||(a==244&&b>143))return false;
        while(extra-->0)if(((unsigned char)s[len++]&192)!=128)return false;
    }
    return nonspace&&len<32;
}
struct Record {int ms=0,id=0,tyre=0;char nickname[32]{};};
struct Board {
    Record rows[10];
    int insert(const Record& line){
        for(int i=0;i<10;++i)if(rows[i].ms==0||rows[i].ms>line.ms){
            for(int j=9;j>i;--j)rows[j]=rows[j-1];
            rows[i]=line;return i;
        }
        return -1;
    }
};
inline constexpr int pointsFor[23]={0,25,18,15,12,10,8,6,4,2,1};
struct Career {
    int next=0,pilot=0,level=0,points[22]{},lastPlace[24]{};
    int place(int id)const{
        int r=1;
        for(int j=0;j<22;++j)if(points[j]>points[id]||(points[j]==points[id]&&j<id))r++;
        return r;
    }
    int byRank(int r)const{for(int i=0;i<22;++i)if(place(i)==r)return i;return 0;}
    void finish(const Race& race){
        if(next>=24||race.opt.track!=next)return;
        pilot=race.opt.driverId;level=race.opt.difficulty;
        for(int i=0;i<22;i++)points[race.cars[i].id]+=pointsFor[race.cars[i].rank];
        lastPlace[next++]=race.cars[0].rank;
    }
};
struct Save {
    U magic=0x41505832,version=3,serial=0;
    Options options;
    Career season;
    char nickname[32]="Rookie";
    Board boards[24][2];
    U checksum=0;
    U hash()const{
        const unsigned char* p=(const unsigned char*)this;
        U h=2166136261u;
        for(unsigned i=0;i<sizeof(Save)-4;++i){h^=p[i];h*=16777619u;}
        return h;
    }
    bool valid()const{
        if(magic!=0x41505832||version!=3||checksum!=hash()||!checkName(nickname)||!options.valid())return false;
        if(season.next<0||season.next>24||season.pilot<0||season.pilot>=22||season.level<0||season.level>2)return false;
        for(int v:season.points)if(v<0||v>600)return false;
        for(int v:season.lastPlace)if(v<0||v>22)return false;
        for(const auto& trackBoards:boards)for(const auto& board:trackBoards){
            int previous=0;
            for(const auto& row:board.rows){
                if(!row.ms){previous=2147483647;continue;}
                if(row.ms<previous||row.ms<1000||row.ms>86400000||row.id<0||row.id>=22||
                   row.tyre<0||row.tyre>2||!checkName(row.nickname))return false;
                previous=row.ms;
            }
        }
        return true;
    }
};
static_assert(sizeof(Record)==44 && sizeof(Options)==52 && sizeof(Save)==21416,"Disk format mismatch");
enum Page { Setup, Driving, Paused, Result, Records, Standings, ConfirmReset, Settings, Circuits };
enum Action { NoAction=0, Mode0, Mode1, Mode2, Begin, Menu, Retry, Next, Resume, Pause, Scores,
    Table, ResetSeason, Confirm, Back, EditName, TogglePit, TyrePlan, Camera, Calibrate,
    Sound, OpenSettings, Dismiss, Routes, PreviousPage, NextPage, HideControls, Language, Online,
    TrackChoice=100, TeamChoice=102, DriverChoice=104, LevelChoice=106, TyreChoice=108,
    TrafficChoice=110, MinChoice=112, LapsChoice=114, ControlChoice=116, AssistChoice=118,
    SelectTrack=200 };
struct Game {
    Race race;
    Save data;
    Page page=Setup,previous=Setup;
    int highlight=-1,warning=0,subpage=0;
    bool openLobby=false,leaveRace=false;
    bool dirty=false,edit=false,calibrate=false,touch=false,pressedGas=false,pressedBrake=false;
    float steering=0,anim=0,flash=0;
    const Options& opt()const{return data.options;}
    bool locked()const{return opt().mode==Story&&data.season.next>0;}
    void sync(){
        if(locked()){data.options.driverId=data.season.pilot;data.options.difficulty=data.season.level;}
        if(opt().mode==Story)data.options.track=data.season.next<24?data.season.next:23;
        if(!race.track.length||race.track.id!=opt().track)race.track.build(opt().track);
    }
    void restore(const Save* a,const Save* b){
        bool av=a&&a->valid(),bv=b&&b->valid();
        if(av||bv)data=av&&(!bv||a->serial>b->serial)?*a:*b;
        if((a&&!av)||(b&&!bv))warning=av||bv?2:1;
        sync();
    }
    void save(){dirty=true;++data.serial;data.checksum=data.hash();}
    Board& board(){return data.boards[opt().track][opt().target==3];}
    void nickname(const char* s){
        edit=false;
        if(!s||!checkName(s)){flash=2;return;}
        for(int i=0;i<32;++i){data.nickname[i]=s[i];if(!s[i])break;}
        save();
    }
    void begin(){
        if(opt().mode==Story&&data.season.next==24){page=Standings;subpage=0;return;}
        sync();race.start(opt());highlight=-1;page=Driving;
        calibrate=true;edit=false;save();
    }
    void finish(){
        if(page!=Driving)return;
        page=Result;
        if(opt().mode==Attack&&race.validRun){
            Record r;
            r.id=opt().driverId;r.tyre=opt().tyre;r.ms=int(race.score*1000+.5f);
            for(int i=0;i<32;++i)r.nickname[i]=data.nickname[i];
            if(r.ms>=1000&&r.ms<=86400000)highlight=board().insert(r);
        }
        if(opt().mode==Story)data.season.finish(race);
        save();
    }
    void tick(float dt,Command input){
        anim+=dt;flash=maxf(0,flash-dt);
        if(page!=Driving)return;
        steering=input.steer;pressedGas=input.throttle>0;pressedBrake=input.brake>0;
        if(race.online){
            race.inputs[0]=input;
            if(!race.guest)race.update(dt,input);
            return;
        }
        race.update(dt,input);
        if(race.finished)finish();
    }
    void act(int action){
        Options& o=data.options;
        Car& p=race.cars[0];
        if(race.online){
            if(action==Pause)leaveRace=true;
            if(action!=Camera&&action!=Calibrate&&action!=Sound&&action!=TogglePit&&
               action!=TyrePlan&&action!=Language)return;
        }
        if(action>=SelectTrack&&action<SelectTrack+24){
            if(o.mode!=Story)o.track=action-SelectTrack;
            page=Setup;sync();highlight=-1;save();return;
        }
        if(action>=TrackChoice&&action<=AssistChoice+1){
            int dir=action%2?1:-1;
            switch(action&~1){
            case TrackChoice:if(o.mode!=Story)o.track=mod(o.track+dir,24);break;
            case TeamChoice:if(!locked())o.driverId=mod(o.driverId+dir*2,22);break;
            case DriverChoice:if(!locked())o.driverId^=1;break;
            case LevelChoice:if(!locked())o.difficulty=mod(o.difficulty+dir,3);break;
            case TyreChoice:o.tyre=mod(o.tyre+dir,3);break;
            case TrafficChoice:{constexpr int ai[4]={0,5,11,21};int n=o.rivals==0?0:o.rivals==5?1:o.rivals==11?2:3;o.rivals=ai[mod(n+dir,4)];break;}
            case MinChoice:{int n=o.minutes==5?0:o.minutes==10?1:2;o.minutes=5<<mod(n+dir,3);break;}
            case LapsChoice:o.target=4-o.target;break;
            case ControlChoice:o.control=mod(o.control+dir,3);calibrate=true;break;
            case AssistChoice:o.assist=mod(o.assist+dir,3);race.opt.assist=o.assist;break;
            }
            sync();save();highlight=-1;return;
        }
        switch(action){
        case Online:if(page==Setup)openLobby=true;break;
        case Mode0:case Mode1:case Mode2:o.mode=action-Mode0;sync();save();highlight=-1;break;
        case Begin:case Retry:begin();break;
        case Next:case Menu:page=Setup;edit=false;sync();save();break;
        case Pause:if(page==Driving)page=Paused;break;
        case Resume:if(page==Paused)page=Driving;break;
        case Scores:previous=page;page=Records;break;
        case Table:previous=page;page=Standings;subpage=0;break;
        case ResetSeason:page=ConfirmReset;break;
        case Confirm:data.season=Career{};page=Setup;sync();save();break;
        case Back:page=previous;break;
        case EditName:edit=true;break;
        case TogglePit:if(!p.pit)p.request=!p.request;break;
        case TyrePlan:if(p.pit<2)p.planned=mod(p.planned+1,3);break;
        case Camera:o.view=mod(o.view+1,3);save();break;
        case Calibrate:calibrate=true;break;
        case Sound:o.sound=1-o.sound;save();break;
        case OpenSettings:previous=page;page=Settings;break;
        case Dismiss:warning=0;break;
        case Routes:page=Circuits;subpage=o.track/12;break;
        case PreviousPage:case NextPage:subpage=1-subpage;break;
        case HideControls:touch=!touch;break;
        case Language:o.ko=1-o.ko;save();break;
        default:break;
        }
    }
};
}
