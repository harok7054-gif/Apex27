#define APEX_WEB_TRACK 1
#include "Screens.h"
#include "freestanding.h"
using namespace apex;
extern "C" void uiBox(float,float,float,float,U,float);
extern "C" void uiLine(float,float,float,float,float,U,float);
extern "C" void uiText(const char*,float,float,float,U,int,int,float);
struct BrowserCanvas {
    void rect(float x,float y,float w,float h,U col,float a){uiBox(x,y,w,h,col,a);}
    void line(float x,float y,float b,float d,float w,U col,float a){uiLine(x,y,b,d,w,col,a);}
    void text(const char* s,float x,float y,float size,U col,int align,int style,float maxWidth){uiText(s,x,y,size,col,align,style,maxWidth);}
};
struct Vertex {Vec p,n;U color;};
struct VertexBuffer {
    Vertex v[850000];
    int count;
    static U pack(U col){
        return ((col&255)<<16)|(col&0xff00)|((col>>16)&255)|((col>>24)?(col&0xff000000):0xff000000);
    }
    // Ground ribbons reuse the normal slot for distance, lateral offset and rubber line.
    void ribbon(Vec a,Vec b,Vec c,Vec d,Vec uv0,Vec uv1,float farLane,U col,U end){
        if(count>849994){count=850001;return;}
        Vertex x={a,uv0,pack(col)},y={b,uv1,pack(end)};
        uv0.y=uv1.y=farLane;
        Vertex z={c,uv1,pack(end)},l={d,uv0,pack(col)};
        v[count++]=x;v[count++]=y;v[count++]=z;
        v[count++]=z;v[count++]=l;v[count++]=x;
    }
    void triangle(Vec a,Vec b,Vec c,Vec n,U col){
        U packed=pack(col);
        if(count>849997){count=850001;return;}
        v[count++]={a,n,packed};v[count++]={b,n,packed};v[count++]={c,n,packed};
    }
};
static VertexBuffer buf;
static Game game;
static Layout layout;
static Fingers fingers;
static BrowserCanvas surface;
static Save slots[2];
static float feed[40+22*16+4*12];
static float visuals[8+22*2+9];
static char nameInput[32];
#include "Multiplayer.inl"
extern "C" {
int bytes(){return sizeof(Save);}
float* lighting(){return visuals;}
Save* slot(int i){return &slots[i];}
void initGame(int mask,int isTouch){
    game=Game{};game.restore(mask&1?&slots[0]:nullptr,mask&2?&slots[1]:nullptr);
    game.touch=isTouch!=0;
}
Save* pending(){return game.dirty?&game.data:nullptr;}
void stored(int ok){game.dirty=false;if(!ok)game.warning=3;}
void tap(int x,int y){game.act(layout.hit(float(x),float(y)));}
void call(int action){game.act(action);}
void keyboard(int key){
    bool active=game.page==Driving;
    if(key==27){
        if(active)game.act(Pause);
        else if(game.page==Paused)game.act(Resume);
        else if(game.page==Records||game.page==Standings||game.page==Settings)game.act(Back);
        else game.act(Menu);
    }else if(key==13){
        if(game.page==Setup)game.act(Begin);
        else if(game.page==Paused)game.act(Resume);
        else if(game.page==Result)game.act(game.opt().mode==Attack?Retry:Menu);
    }else if(key==82&&(active||game.page==Paused||(game.page==Result&&game.opt().mode==Attack)))game.act(Retry);
    else if(active){
        if(key==80)game.act(TogglePit);
        if(key==84)game.act(TyrePlan);
        if(key==67)game.act(Camera);
    }else if(game.page==Setup){
        if(key==37||key==39)game.act(TrackChoice+(key==39));
        if(key==52)game.act(Online);
        if(key>=49&&key<=51)game.act(Mode0+key-49);
    }
}
int hover(float x,float y){layout.mx=x;layout.my=y;return layout.hit(x,y);}
void touchAt(int i,float x,float y,int down){
    if(i<0||i>=10)return;
    fingers.down[i]=down!=0;fingers.x[i]=x;fingers.y[i]=y;
}
char* nick(){return nameInput;}
const char* currentNick(){return game.edit?game.data.nickname:nullptr;}
void setNick(int ok){if(ok)game.nickname(nameInput);game.edit=false;}
int shouldCalibrate(){bool c=game.calibrate;game.calibrate=false;return c;}
void menuDraw(){Screens<BrowserCanvas>{game,layout,surface}.display();}
Vertex* mesh(){return buf.v;}
int makeMesh(int model,int id,int tyre,int detail){
    buf.count=0;
    World<VertexBuffer> world(buf);
    if(model==0)world.studio();
    if(model==1)world.trackMesh(game.race.track);
    if(model==2)world.buildCar(id,tyre,detail!=0,detail==0);
    if(model==3)world.separateWheel(id,tyre);
    if(model==4)world.farCar(id);
    return buf.count;
}
float* frame(float dt,float steer,float gas,float brake,float boost,float tilt){
    Command input=fingers.read(game.opt().control,tilt);
    if(steer!=0)input.steer=steer;
    input.throttle=maxf(gas,input.throttle);input.brake=maxf(brake,input.brake);
    input.boost|=boost!=0;
    game.tick(dt,input);
    const auto& r=game.race;
    const auto& c=r.cars[0];
    const auto& a=game.opt();
    bool studio=showroom(game);
    Lens lens=cameraFor(game);
    int idx=0;
    auto vec=[&](Vec p){feed[idx++]=p.x;feed[idx++]=p.y;feed[idx++]=p.z;};
    vec(lens.eye);vec(lens.focus);feed[idx++]=lens.hfov;
    feed[7]=studio?-1.f:float(r.track.id);feed[8]=float(r.track.info().theme);
    feed[9]=studio?1.f:float(r.count);feed[10]=float(game.page);
    feed[11]=float(a.sound);feed[12]=c.rpm;feed[13]=c.speed;feed[14]=c.boosting?1:0;
    feed[15]=c.impactFlash;feed[16]=float(a.control);feed[17]=float(r.countdown);
    feed[18]=float(a.mode);feed[19]=float(c.laps);feed[20]=c.best;feed[21]=float(c.rank);
    feed[22]=c.wear;feed[23]=float(c.pit);feed[24]=float(game.highlight);feed[25]=float(a.track);
    feed[26]=float(c.tyre);feed[27]=float(c.nextGate);feed[28]=float(game.data.season.next);
    feed[29]=float(a.target);feed[30]=float(a.assist);feed[31]=float(c.request);
    feed[32]=float(game.warning);feed[33]=float(c.stops);feed[34]=float(r.elapsed);
    feed[35]=float(a.minutes);feed[36]=c.energy;feed[37]=float(a.rivals);
    feed[38]=float(c.damage);feed[39]=float(game.touch);
    const auto& t=r.track;
    visuals[0]=(t.minX+t.maxX)*.5f;visuals[1]=(t.minY+t.maxY)*.5f;
    visuals[2]=t.maxX-t.minX+520;visuals[3]=t.maxY-t.minY+520;
    visuals[4]=t.width;visuals[5]=t.step;visuals[6]=t.length;visuals[7]=c.ay;
    // Match the floodlight spacing and pit-straight override used by the static mesh.
    const float lampArc=c.progress(t)/t.step;
    int base=int(lampArc/18+.5f);
    for(int k=-1;k<=1;k++){
        int index=mod(base+k,(N+17)/18)*18;
        float s=t.step*index,side=index%36==0?1.f:-1.f;
        if(absf(delta(s,t.length))<t.span)side=-float(t.info().side);
        Vec p=t.point(s,side*(t.width+6.84f),13.5f);
        int j=52+3*(k+1);visuals[j]=p.x;visuals[j+1]=p.y;visuals[j+2]=p.z;
    }
    for(int i=0;i<int(feed[9]);++i){
        idx=40+i*16;
        const Car& car=r.cars[i];
        visuals[8+i*2]=car.ax;visuals[9+i*2]=car.speed;
        Pose p=studio?orient({0,0,0},{1,0,0}):vehiclePose(r.track,car);
        if(i==0){
            int saveIdx=idx;idx=40+22*16;
            for(int k=0;k<4;++k){
                Pose wheel=wheelPose(p,k,car,studio);
                vec(wheel.pos);vec(wheel.forward);vec(wheel.right);vec(wheel.up);
            }
            idx=saveIdx;
            if(!studio)p=suspended(p,car);
        }
        vec(p.pos);vec(p.forward);vec(p.right);vec(p.up);
        feed[idx++]=float(studio?a.driverId:car.id);
        feed[idx++]=float(studio?a.tyre:car.tyre);
        feed[idx++]=float(car.retired?0:car.rank);feed[idx++]=float(car.s);
    }
    return feed;
}
}
