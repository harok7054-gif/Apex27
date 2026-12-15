#pragma once
#include "World.h"
#include "Language.h"
namespace apex {
struct Hotspot {int id;float x,y,w,h;};
struct Layout {
    Hotspot hot[80];int count=0;
    float mx=-1,my=-1;
    int hit(float x,float y)const{
        for(int j=count-1;j>=0;j--){
            const Hotspot& a=hot[j];
            if(x>=a.x&&x<=a.x+a.w&&y>=a.y&&y<=a.y+a.h)return a.id;
        }
        return 0;
    }
    bool area(int id,float x,float y,float w,float h){
        if(!id||count>=80)return false;
        hot[count++]={id,x,y,w,h};return mx>=x&&mx<=x+w&&my>=y&&my<=y+h;
    }
};
struct Fingers {
    float x[10]{},y[10]{};bool down[10]{};
    void reset(){for(int i=0;i<10;i++)down[i]=false;}
    Command read(int mode,float tilt)const{
        Command c;
        c.steer=mode==2?tilt:0;
        for(int i=0;i<10;i++)if(down[i]){
            float a=x[i],b=y[i];
            if(b>556&&a<353)c.steer=mode==0?sat((a-175)/86,-1,1):(a<176?-1.f:1.f);
            if(a>1018&&b>566){
                if(a>=1186)c.throttle=1;else c.brake=1;
            }
            if(a>1111&&b>=455&&b<=557){c.boost=true;c.throttle=1;}
        }
        return c;
    }
};
inline constexpr U ink=0x080d16,panelColor=0x171f2e,muted=0xabbaCD,bright=0xf5f7fa,
    red=0xfa3749,mint=0x4df2ca,gold=0xffcc46,purple=0xd783ff;
inline constexpr const char* modes[]={"PRACTICE","STORY","TIME ATTACK"};
inline constexpr const char* levels[]={"Club","Sport","Pro"};
inline constexpr const char* controls[]={"Joystick","Arrows","Tilt"};
inline constexpr const char* assists[]={"Manual","Steering","Steer + brake"};
inline constexpr const char* views[]={"Chase","Onboard","High chase"};
inline constexpr const char* chapters[]={"First lights","Find your rhythm","Road to Europe","Summer charge","The turning point","Title pressure","Final push","Last chance"};
inline U brand(int id){const auto& t=teams[id/2];return id/2==0||id/2==2||id/2==10?t.trim:t.paint;}
// UI coordinates are in a 1360 x 768 safe frame. Text anchors use vertical centre.
template<class S>struct Screens {
    Game& g;Layout& l;S& o;
    void rect(float x,float y,float w,float h,U col,float a=1){if(w>0&&h>0)o.rect(x,y,w,h,col,a);}
    void line(float x,float y,float b,float d,float w,U col,float a=1){o.line(x,y,b,d,w,col,a);}
    void label(const char* s,float x,float y,float size,U col=bright,int align=0,int style=0,float maxWidth=0){
        o.text(g.opt().ko?korean(s):s,x,y,size,col,align,style,maxWidth);
    }
    void dot(float x,float y,float r,U col){
        for(int j=0;j<14;j++)line(x+r*cs(j*tau/14),y+r*sn(j*tau/14),x+r*cs((j+1)*tau/14),y+r*sn((j+1)*tau/14),maxf(1,r*.38f),col);
    }
    void button(int id,const char* s,float x,float y,float w,float h,bool primary=false,float fs=17,U fg=bright){
        bool over=l.area(id,x,y,w,h);
        rect(x,y,w,h,primary?(over?0xff5966:red):(over?0x364359:0x1f2a3e),.97f);
        if(primary)line(x+w-28,y+h-12,x+w-16,y+12,4,bright);
        label(s,x+w*.5f-(primary?6:0),y+h*.5f,fs,fg,1,primary?2:1,w-(primary?46:12));
    }
    void arrow(int action,float x,float y,bool next){
        bool hover=l.area(action,x-22,y-22,44,44);
        if(hover)rect(x-20,y-18,40,36,0x38435a);
        float d=next?4:-4;line(x-d,y-7,x+d,y,2.7f,bright);line(x+d,y,x-d,y+7,2.7f,bright);
    }
    void choice(float y,const char* caption,const char* value,int action,U color=bright,float x=36,float width=444){
        float end=x+width;
        rect(x,y-23,width,46,panelColor,.89f);
        label(caption,x+15,y,15,muted,0,1,117);
        if(action){
            arrow(action,x+160,y,false);arrow(action+1,end-24,y,true);
            l.area(action+1,x+183,y-22,width-232,44);
        }
        label(value,(x+160+end-24)*.5f,y,20,color,1,0,width-232);
    }
    void map(float x,float y,float width,float height,bool live){
        const Track& t=g.race.track;
        float scale=minf(width/maxf(1,t.maxX-t.minX),height/maxf(1,t.maxY-t.minY));
        float bx=x+width/2-(t.maxX+t.minX)*.5f*scale,by=y+height/2-(t.maxY+t.minY)*.5f*scale;
        auto at=[&](Vec p){return Vec{bx+p.x*scale,by+p.y*scale,0};};
        for(int pass=0;pass<2;++pass)for(int i=0;i<N;i+=4){
            float s=i*t.step;
            U color=s<t.info().s1?0x49d9fe:s<t.info().s2?0xc993ff:0xff6574;
            Vec a=at(t.get(i).pos),b=at(t.get(i+4).pos);
            line(a.x,a.y,b.x,b.y,pass?3.5f:7,pass?color:ink);
        }
        rect(bx-4,by-4,8,8,bright);
        if(live)for(int i=g.race.count-1;i>=0;--i){
            if(g.race.cars[i].retired)continue;
            Vec p=at(t.point(g.race.cars[i].local(t)));
            float k=i?3:5;
            rect(p.x-k-1,p.y-k-1,k*2+2,k*2+2,ink);
            rect(p.x-k,p.y-k,k*2,k*2,i?brand(g.race.cars[i].id):bright);
            if(!i)dot(p.x,p.y,9,white);
        }
    }
    void logo(){
        for(int j=0;j<3;j++)line(40+12*j,72,60+12*j,34,8,j?red:bright);
        label("APEX",95,53,41,bright,0,2,120);
        label("27",218,53,41,red,0,2,80);
    }
    void setup(){
        const auto& a=g.opt();const auto& t=calendar[a.track];const Team& team=teams[a.driverId/2];
        rect(-300,-200,810,1200,ink,.975f);
        for(int k=0;k<24;k++)rect(510+k*6,-100,6.2f,1000,ink,.83f*(1-float(k)/24));
        logo();
        label("WORLD SERIES     /     2027",477,55,14,muted,2,1,183);
        for(int j=0;j<3;++j){
            float x=36+j*113.f;
            bool over=l.area(Mode0+j,x,104,110,51);
            rect(x,104,110,51,a.mode==j?bright:over?0x384259:panelColor);
            label(modes[j],x+55,130,15,a.mode==j?ink:muted,1,1,102);
            if(a.mode==j)rect(x,153,110,4,red);
        }
        button(Online,"PvP",375,104,105,51,false,19,mint);
        rect(375,153,105,4,mint);
        rect(36,175,444,103,panelColor);
        rect(36,175,4,103,brand(a.driverId));
        l.area(Routes,40,175,380,103);
        label(Text(a.ko?"라운드  ":"ROUND  ").num(a.track+1,2).add("  /  24     ").add(a.ko?(t.sprint?"스프린트":"그랑프리"):(t.sprint?"SPRINT":"GRAND PRIX")),56,196,13,muted,0,1,245);
        label(t.venue,55,229,30,bright,0,2,234);
        label(t.name,56,258,15,muted,0,0,230);
        map(300,193,117,66,false);
        if(a.mode!=Story){arrow(TrackChoice,455,199,false);arrow(TrackChoice+1,455,251,true);}
        else label("GP",451,227,16,red,1,2);
        const bool lock=g.locked();
        choice(313,"TEAM",team.name,lock?0:TeamChoice,brand(a.driverId));
        choice(364,"DRIVER",driver(a.driverId),lock?0:DriverChoice);
        choice(415,"TYRES",compounds[a.tyre].name,TyreChoice,compounds[a.tyre].colour);
        if(a.mode==Attack){
            choice(466,"CHALLENGE",a.target==1?"Fastest lap":"3 laps total",LapsChoice);
            rect(36,494,444,46,panelColor);
            label("NICKNAME",51,517,15,muted,0,1);
            o.text(g.data.nickname,298,517,20,bright,1,0,177);
            button(EditName,"EDIT",403,499,69,36,false,14);
            button(Scores,"LOCAL TOP 10",36,548,444,42,false,15,mint);
        }else{
            choice(466,"DIFFICULTY",levels[a.difficulty],lock?0:LevelChoice);
            if(a.mode==Story){
                choice(517,"RACE TIME",Text().num(a.minutes).add(" min"),MinChoice);
                button(Table,"STANDINGS",36,548,216,42,false,15);
                button(ResetSeason,"RESET SEASON",258,548,222,42,false,15);
            }else{
                choice(517,"GRID",a.rivals?Text().num(a.rivals).add(" rivals"):Text("Solo"),TrafficChoice);
                choice(568,"ASSISTS",assists[a.assist],AssistChoice);
            }
        }
        bool complete=a.mode==Story&&g.data.season.next==24;
        button(complete?Table:Begin,complete?"FINAL STANDINGS":a.mode==Story?"RACE WEEKEND":a.mode==Attack?"START TIME ATTACK":"START PRACTICE",36,615,444,66,true,22);
        label("ENTER   Start      /      WASD   Drive      /      P   Pit",38,719,15,muted,0,0,439);
        button(OpenSettings,"SETTINGS",1160,30,162,46);
        button(Language,a.ko?"EN":"한국어",878,30,111,46,false,16);
        button(Sound,a.sound?"SOUND ON":"MUTED",998,30,153,46,false,15);
        rect(567,47,9,9,mint);
        label(a.mode==Story?chapters[a.track/3]:"TEAM GARAGE",590,52,15,bright,0,1,350);
        rect(562,111,7,80,brand(a.driverId));
        label(team.name,587,137,58,bright,0,2,605);
        label(driver(a.driverId),590,185,22,bright,0,1,465);
        rect(557,643,762,93,ink,.81f);
        label("LOCAL RACE START",577,666,13,muted,0,1);
        label(t.local,577,704,22,bright,0,3,259);
        label("LENGTH",876,666,13,muted,0,1);
        label(Text().num(t.length/1000).add(".").num(t.length%1000,3).add(" km"),875,704,23,bright,0,3);
        label("SECTOR GATES",1063,666,13,muted,0,1);
        label(Text().num(t.s1).add(" / ").num(t.s2).add(" m"),1063,704,21,bright,0,3,241);
    }
    void modal(const char* title,float x,float y,float w,float h){
        rect(-300,-200,2000,1250,0x05080e,.74f);
        rect(x,y,w,h,ink,.98f);rect(x,y,w,5,red);
        label(title,x+30,y+49,33,bright,0,2,w-60);
    }
    void settings(){
        modal("DRIVING SETTINGS",388,89,584,589);
        const auto& a=g.opt();
        choice(205,"STEERING",controls[a.control],ControlChoice,bright,420,520);
        choice(263,"ASSISTS",assists[a.assist],AssistChoice,bright,420,520);
        button(Camera,Text("VIEW   /   ").add(views[a.view]),420,305,251,49);
        button(Sound,a.sound?"SOUND ON":"SOUND OFF",683,305,257,49);
        button(HideControls,g.touch?"TOUCH   ON":"TOUCH   OFF",420,367,251,49);
        button(Calibrate,"CENTRE TILT",683,367,257,49);
        label("A D  /  ARROWS     Steer                     W S     Gas & brake",423,462,17,muted,0,0,510);
        label("SPACE     Boost          P     Pit call          T     Next tyre",423,498,17,muted,0,0,510);
        label("C     Camera               ESC     Pause       R     Retry",423,534,17,muted,0,0,510);
        button(Back,"DONE",420,582,520,59,true,20);
    }
    void showRecords(){
        const auto& a=g.opt();const auto& b=g.board();
        modal("TIME ATTACK   /   TOP 10",218,38,924,694);
        label(Text(a.ko?korean(calendar[a.track].venue):calendar[a.track].venue).add(a.ko?(a.target==1?"   /   1랩":"   /   3랩"):(a.target==1?"   /   1 LAP":"   /   3 LAPS")),1108,90,20,muted,2,1,394);
        const char* headers[]={"POS","NICKNAME","TIME","TYRE","CAR"};
        int xx[]={262,343,566,766,918};
        for(int i=0;i<5;i++)label(headers[i],float(xx[i]),146,14,muted,0,1);
        for(int i=0;i<10;++i){
            const auto& e=b.rows[i];
            float y=190.f+i*42.4f;
            bool hi=i==g.highlight;
            rect(247,y-19,867,38,hi?0x125243:i%2?panelColor:0x121a27);
            label(Text().num(i+1,2),264,y,19,hi?mint:bright,0,3);
            o.text(e.ms?e.nickname:"--",344,y,18,bright,0,0,201);
            label(Text().ms(e.ms),566,y,20,hi?mint:bright,0,3);
            if(e.ms){
                label(compounds[e.tyre].name,766,y,16,compounds[e.tyre].colour,0,1);
                label(Text(teams[e.id/2].name).add("  ").add(code(e.id)),918,y,17,bright,0,0,184);
            }
        }
        if(g.page==Result){
            label(!g.race.validRun?"INVALID RUN":g.highlight>=0?"NEW TOP 10":"RUN COMPLETE",249,622,20,!g.race.validRun?red:mint,0,1);
            label(Text().time(g.race.score),1104,622,23,bright,2,3);
            button(Menu,"GARAGE",248,659,323,51);
            button(Retry,"RETRY",581,659,532,51,true,20);
        }else button(Back,"BACK",249,653,863,53,true);
    }
    void table(){
        const auto& s=g.data.season;
        modal(s.next==24?"FINAL STANDINGS":"DRIVERS' CHAMPIONSHIP",215,38,930,694);
        label(Text("GP  ").num(s.next).add(" / 24"),1110,89,20,muted,2,1);
        for(int i=0;i<11;i++){
            int r=g.subpage*11+i+1,id=s.byRank(r);
            float y=149+i*42.f;
            rect(244,y-18,869,37,s.next&&id==s.pilot?0x155347:panelColor);
            rect(314,y-13,6,26,brand(id));
            label(Text().num(r,2),260,y,17,bright,0,3);
            label(driver(id),347,y,19,bright,0,0,333);
            label(teams[id/2].name,684,y,17,muted,0,1,230);
            label(Text().num(s.points[id]).add(g.opt().ko?"  점":"  PTS"),1087,y,19,mint,2,3);
        }
        button(NextPage,g.subpage?"01 - 11":"12 - 22",245,619,254,65);
        button(Back,"BACK",511,619,603,65,true);
    }
    void routeList(){
        modal("2027   /   GRAND PRIX CALENDAR",134,40,1092,688);
        for(int i=0;i<12;i++){
            int k=i+12*g.subpage;
            float x=164+(i/6)*520.f,y=129+(i%6)*78.f;
            const auto& c=calendar[k];bool active=k==g.opt().track;
            bool hover=l.area(SelectTrack+k,x,y,509,69);
            rect(x,y,509,69,active?0x174f48:hover?0x354054:panelColor);
            label(Text().num(k+1,2),x+17,y+34,24,active?mint:muted,0,3);
            label(c.venue,x+71,y+22,20,bright,0,1,253);
            label(c.name,x+71,y+47,15,muted,0,0,248);
            label(c.local+5,x+490,y+34,17,bright,2,3);
        }
        button(NextPage,g.subpage?"ROUNDS   01 - 12":"ROUNDS   13 - 24",164,621,506,64);
        button(Menu,"BACK",684,621,509,64,true);
    }
    void driving(){
        auto& r=g.race;const auto& c=r.cars[0];const Options& a=g.opt();
        if(c.impactFlash>0)rect(-100,-100,1600,1000,red,c.impactFlash*.53f);
        rect(23,21,253,64,ink,.94f);rect(23,21,5,64,red);
        label(Text("P").num(c.rank),39,54,36,bright,0,2,75);
        label(Text("/ ").num(r.count),118,60,18,muted,0,1);
        label(Text(a.ko?"랩 ":"LAP ").num(c.laps+1),260,53,21,bright,2,1);
        if(r.count>1){
            int begin=int(sat(float(c.rank-1),1,maxf(1,r.count-2)));
            for(int j=0;j<3&&j<r.count;++j){
                auto& other=r.cars[r.order(begin+j)];float y=105+j*30.f;
                rect(23,y-14,253,28,other.rank==c.rank?0xe4e9f2:ink,.88f);
                U col=c.rank==other.rank?ink:bright;
                label(Text().num(other.rank,2),38,y,16,col,0,3);
                rect(75,y-9,4,18,brand(other.id));o.text(r.online?r.names[r.order(begin+j)]:code(other.id),90,y,16,col,0,1,92);
                label(other.retired?Text("DNF"):other.rank==c.rank?Text("YOU"):Text(other.s>c.s?"+":"-").num(int(absf(float(other.s-c.s)))).add(" m"),262,y,15,col,2,3);
            }
        }
        rect(1071,21,265,153,ink,.91f);
        label("LAP",1089,46,14,muted,0,1);
        label(Text().time(c.clock),1318,48,26,bright,2,3);
        label("BEST",1089,84,14,muted,0,1);
        label(Text().time(c.best),1318,84,20,purple,2,3);
        for(int i=0;i<3;i++){
            float x=1089+i*79.f;
            float stamp=c.sector[i]?c.sector[i]:c.lastSector[i];
            U color=stamp>0?(stamp<=c.pb[i]||!c.pb[i]?mint:gold):muted;
            rect(x,107,71,4,color);
            label(Text("S").num(i+1),x+35,126,13,color,1,1);
            if(stamp)label(Text().num(int(stamp)).add(".").num(int(stamp*100)%100,2),x+35,150,15,bright,1,3);
        }
        rect(490,22,380,56,ink,.87f);
        if(a.mode==Story||r.online){
            int rem=int(r.opt.minutes*60-r.elapsed+.999);
            label(Text(r.online?"PvP  /  R":"R").num(r.opt.track+1,2).add("  ").add(a.ko?korean(calendar[r.opt.track].venue):calendar[r.opt.track].venue),506,51,18,bright,0,1,201);
            label(Text().num(rem/60,2).add(":").num(rem%60,2),848,51,27,rem<31?red:mint,2,3);
        }else{
            label(a.mode==Attack?Text(a.ko?"타임어택   /   ":"TIME ATTACK   /   ").num(c.laps+1).add(" / ").num(a.target):
                Text(a.ko?"연습    /    ":"PRACTICE    /    ").add(a.ko?korean(calendar[a.track].venue):calendar[a.track].venue),680,51,19,bright,1,1,352);
        }
        button(Pause,r.online?"EXIT":"II",952,22,93,56,false,r.online?17:23);
        float lightsY=c.request?233.f:207.f;
        if(r.countdown>0){
            rect(503,lightsY-38,354,77,ink,.92f);
            for(int i=0;i<5;i++){
                float x=546+67.f*i;U col=(3-r.countdown)*2>=i?red:0x566074;
                dot(x,lightsY,19,col);dot(x,lightsY,12,col);dot(x,lightsY,6,col);rect(x-4,lightsY-4,8,8,col);
            }
        }else if(r.elapsed<1.36)label("GO",680,lightsY,65,mint,1,2);
        if(c.pit||c.request){
            rect(429,93,502,85,ink,.94f);
            Text msg;
            if(c.pit==2)msg.add(a.ko?"타이어 교체 · 수리    /    ":"TYRES + REPAIR    /    ").num(int(c.pitClock)).add(".").num(int(c.pitClock*10)%10).add(" s");
            else if(c.pit)msg.add(a.ko?(c.pit==1?"피트 진입   ":"피트 출구   "):(c.pit==1?"PIT ENTRY   ":"PIT EXIT   ")).num(int(r.track.limit()*3.6f+.5f)).add(" km/h");
            else msg.add(a.ko?"피트 진입까지   /   ":"PIT ENTRY IN   /   ").num(int(wrap(-r.track.span-c.local(r.track),r.track.length))).add(" m");
            label(msg,680,124,22,mint,1,1,480);
            if(c.pit==2){rect(458,150,444,8,panelColor);rect(458,150,444*(1-c.pitClock/c.duration),8,mint);}
            else label(Text(a.ko?"교체   /   ":"NEXT   /   ").add(a.ko?korean(compounds[c.planned].name):compounds[c.planned].name),680,157,15,compounds[c.planned].colour,1,1);
        }else if(c.notice>0&&c.laps&&c.nextGate==1){
            rect(525,92,310,38,ink,.9f);label(Text(c.clean?(a.ko?"직전 랩   ":"LAST   "):(a.ko?"무효 랩   ":"INVALID   ")).time(c.last),680,111,18,c.clean?mint:red,1,3);
        }else if(!c.pit&&c.wear>.7f){
            rect(530,94,300,36,ink,.9f);label("TYRE WEAR   /   PIT SOON",680,112,16,gold,1,1);
        }
        if(!c.pit&&r.countdown==0){
            float target=r.suggested(c);
            if(target+1.3f<c.speed||c.invalid){
                rect(597,495,166,35,ink,.9f);label(c.invalid?"LAP INVALID":"BRAKE",680,512,18,c.invalid?gold:red,1,1);
            }
        }
        float my=g.touch?347.f:555.f;
        rect(23,my,267,183,ink,.78f);map(47,my+21,216,128,true);
        label("S1",87,my+164,14,0x49d9fe,1,1);label("S2",156,my+164,14,0xc993ff,1,1);label("S3",224,my+164,14,0xff6574,1,1);
        float ty=g.touch?206.f:554.f;
        rect(1059,ty,277,184,ink,.91f);
        auto& comp=compounds[c.tyre];
        label(comp.name,1076,ty+26,19,comp.colour,0,1);
        label(Text().num(int(c.temp)).add(" C"),1225,ty+26,17,muted,2,3);
        label(Text().num(int((1-c.wear)*100+.5f)).add("%"),1319,ty+26,20,bright,2,3);
        rect(1077,ty+44,242,7,panelColor);rect(1077,ty+44,242*(1-c.wear),7,c.wear>.7f?red:comp.colour);
        label(Text(a.ko?"손상    ":"DAMAGE    ").num(int(c.damage*100)).add("%"),1077,ty+73,15,c.damage>.28f?red:muted,0,1);
        button(TogglePit,c.pit?"PIT LOCK":c.request?"CANCEL":"PIT  [P]",1074,ty+102,111,64,false,16,c.request?gold:bright);
        button(TyrePlan,compounds[c.planned].name,1192,ty+102,129,64,false,16,compounds[c.planned].colour);
        rect(505,575,350,163,ink,.935f);
        for(int i=0;i<18;i++)rect(524+i*17.6f,590,14,7,i<c.rpm/740.f?(i<8?mint:i<14?red:purple):0x354051);
        label(Text().num(int(c.speed*3.6f+.5f)),667,645,65,bright,2,2,148);
        label("KM/H",675,664,14,muted,0,1);
        rect(755,613,78,62,0x293447);
        label(Text().num(c.gear),794,645,43,bright,1,2);
        label(c.boosting?"BOOST":"ERS",525,709,15,mint,0,1);
        rect(592,703,178,10,panelColor);rect(592,703,178*c.energy,10,mint);
        label(Text().num(int(100*c.energy)).add("%"),834,708,17,mint,2,3);
        if(g.touch){
            if(a.control==0){
                rect(28,566,293,171,ink,.68f);dot(175,651,68,muted);
                dot(175+g.steering*78,651,30,mint);dot(175+g.steering*78,651,19,mint);
            }else{
                rect(26,573,142,163,ink,.72f);rect(182,573,142,163,ink,.72f);
                label("<",97,650,62,g.steering<0?mint:bright,1,1);
                label(">",253,650,62,g.steering>0?mint:bright,1,1);
                if(a.control==2)button(Calibrate,"CENTRE",108,535,137,38,false,14);
            }
            rect(1031,573,145,163,g.pressedBrake?red:ink,.83f);rect(1190,573,146,163,g.pressedGas?0x128173:ink,.83f);
            label("BRAKE",1104,653,23,bright,1,2);label("GAS",1262,653,26,bright,1,2);
            rect(1116,459,219,91,c.boosting?0x167f6a:ink,.87f);label("BOOST",1226,505,24,mint,1,2);
            button(Camera,"CAM",918,676,86,59,false,16);
        }
    }
    void display(){
        l.count=0;
        switch(g.page){
        case Setup:setup();break;
        case Settings:settings();break;
        case Driving:driving();break;
        case Circuits:routeList();break;
        case Standings:table();break;
        case Records:showRecords();break;
        case ConfirmReset:
            modal("RESET CHAMPIONSHIP?",367,224,626,314);
            label("This clears season points and round results.",400,345,19,muted);
            button(Menu,"KEEP",398,421,263,63);
            button(Confirm,"RESET",675,421,283,63,true);break;
        case Paused:
            modal("SESSION PAUSED",425,124,510,517);
            button(Resume,"RESUME",457,219,446,65,true,20);
            button(OpenSettings,"SETTINGS",457,302,446,64);
            button(Retry,"RESTART",457,384,446,64);
            button(Menu,"GARAGE",457,466,446,64);
            label(Text(g.opt().ko?"최고 랩    ":"BEST    ").time(g.race.cars[0].best),680,587,20,mint,1,3);break;
        case Result:{
            if(g.opt().mode==Attack){showRecords();break;}
            const auto& s=g.data.season;const auto& c=g.race.cars[0];
            modal("CHEQUERED FLAG",342,86,676,596);
            label(Text("P").num(c.rank),384,240,77,bright,0,2);
            label(Text("+").num(pointsFor[c.rank]).add(g.opt().ko?" 점":" PTS"),975,241,43,mint,2,2);
            label(Text(g.opt().ko?"최고 랩   ":"BEST   ").time(c.best),386,332,21,muted,0,3);
            label(Text(g.opt().ko?"완주 랩   ":"LAPS   ").num(c.laps),976,332,21,muted,2,3);
            label(Text(g.opt().ko?"시즌 순위     P":"CHAMPIONSHIP     P").num(s.place(s.pilot)).add("      /      ").num(s.points[s.pilot]).add(g.opt().ko?" 점":" PTS"),388,409,21,bright,0,1);
            label(s.next<24?Text(g.opt().ko?"다음 경기    ":"NEXT    ").add(g.opt().ko?korean(calendar[s.next].venue):calendar[s.next].venue):Text("SEASON COMPLETE"),387,475,22,mint,0,1);
            button(Table,"STANDINGS",383,556,259,71);
            button(Menu,s.next<24?"NEXT ROUND":"GARAGE",652,556,324,71,true);break;
        }
        }
        if(g.warning||g.flash>0){
            const char* text=g.flash>0?"Use a name of 1 to 31 UTF-8 bytes":g.warning==1?"Save damaged. Using defaults.":g.warning==2?"Backup save loaded":"Storage unavailable. Session only.";
            button(Dismiss,text,415,4,530,41,false,16,gold);
        }
    }
};
}
