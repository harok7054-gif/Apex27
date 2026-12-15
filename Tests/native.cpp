#include <initializer_list>
#include "Screens.h"
#include <cstdlib>
#include <cstdio>
#include <cassert>
#include <cstring>
#undef assert
#define assert(expr) do {if(!(expr)){std::printf("FAIL line %d: %s\n",__LINE__,#expr);std::exit(1);}} while(0)
using namespace apex;
struct GeometryCheck {
    int triangles=0;
    float extents=0;
    void triangle(Vec a,Vec b,Vec c,Vec n,U){
        ++triangles;
        for(auto p:{a,b,c,n}){
            assert(std::isfinite(p.x+p.y+p.z));
            extents=maxf(extents,p.size());
        }
    }
};
static Game game;
static Save backup;
static void testMechanics(){
    Vehicle soft,medium,hard;
    hard.tyre=2;medium.tyre=1;
    assert(soft.adhesion()>medium.adhesion()&&medium.adhesion()>hard.adhesion());
    float mu=soft.adhesion();
    for(int i=0;i<20000;i++){
        soft.thermal(.01f,58,2.3f,.5f,.11f);
        medium.thermal(.01f,58,2.3f,.5f,.11f);
        hard.thermal(.01f,58,2.3f,.5f,.11f);
    }
    assert(soft.wear>medium.wear&&medium.wear>hard.wear&&hard.temp>75&&soft.adhesion()<mu);
    soft.impact(17,805);
    assert(soft.damage>.25f&&soft.peakStress>48);
    soft.service(1);assert(!soft.damage&&!soft.wear&&soft.tyre==1);
    Vehicle normal,boosted;
    float x,y;Node n;
    normal.speed=boosted.speed=60;
    for(int i=0;i<600;i++){
        normal.drive({1,0,0,false},n,0,Race::stepTime,0,x,y);
        boosted.drive({1,0,0,true},n,0,Race::stepTime,0,x,y);
    }
    assert(boosted.speed>normal.speed&&boosted.energy<.7f);
    float before=boosted.energy;
    for(int i=0;i<200;i++)boosted.drive({0,1,0,false},n,0,Race::stepTime,0,x,y);
    assert(boosted.speed<60&&boosted.energy>before);
    Vehicle left,right;
    left.speed=right.speed=20;
    for(int i=0;i<25;i++){
        left.drive({0,0,-.9f,false},n,0,Race::stepTime,0,x,y);
        right.drive({0,0,.9f,false},n,0,Race::stepTime,0,x,y);
    }
    assert(left.yaw<0&&right.yaw>0);
}
static void testStorage(){
    game.sync();
    game.nickname("Raven");game.act(Mode2);
    for(int i=13;i>=1;i--){
        game.begin();game.race.score=78.f+i;game.finish();
    }
    for(int i=0;i<10;i++)assert(game.board().rows[i].ms==79000+i*1000);
    assert(game.highlight==0&&game.data.valid());
    backup=game.data;
    game.nickname("Nova");
    assert(game.data.valid()&&game.data.serial>backup.serial);
    Save broken=game.data;broken.boards[0][0].rows[0].ms=-1;
    assert(!broken.valid());
    game.restore(&broken,&backup);
    assert(game.warning==2&&!std::strcmp(game.data.nickname,"Raven"));
    broken=backup;broken.options.driverId=22;broken.checksum=broken.hash();
    assert(!broken.valid());
    game.act(Menu);game.act(LapsChoice);
    assert(!game.board().rows[0].ms);
    game.act(LapsChoice);game.act(TrackChoice+1);assert(!game.board().rows[0].ms);
    game.act(Mode1);
    for(int race=0;race<24;race++){
        game.begin();
        assert(game.race.count==22&&game.opt().track==race);
        game.finish();game.finish();game.act(Menu);
        assert(game.data.season.next==race+1&&game.data.valid());
    }
    int total=0;for(int points:game.data.season.points)total+=points;
    assert(total==24*101);
    game.act(ResetSeason);game.act(Confirm);assert(game.data.season.next==0);
}
static void testContacts(){
    Race& r=game.race;
    Options opt;r.start(opt);
    auto& a=r.cars[0];auto& b=r.cars[1];
    a.s=r.track.length-2;b.s=2;a.lane=b.lane=0;a.speed=61;b.speed=30;
    r.collide();
    assert(r.contacts==1&&a.damage>0&&b.damage>0&&b.speed>30&&a.speed<61);
    r.start(opt);a.s=500;b.s=510;a.speed=33;b.speed=50;a.lane=b.lane=0;
    r.pilot(1,.01f);
    b.s=488;r.pilot(1,.01f);
    assert(b.passing!=0);
}
static void testWorld(){
    GeometryCheck sink;
    World<GeometryCheck> world(sink);
    world.studio();world.buildCar(6,1,true);assert(sink.triangles>6000);
    for(int i=0;i<24;i++){
        game.race.track.build(i);
        auto& t=game.race.track;
        auto& c=t.info();
        assert(0<c.s1&&c.s1<c.s2&&c.s2<c.length);
        assert((t.at(0).pos-t.at(t.length).pos).size()<.001f);
        assert((t.at(-.01f).pos-t.at(.01f).pos).size()<.05f);
        GeometryCheck geo;World<GeometryCheck> b(geo);b.trackMesh(t);
        assert(geo.triangles>40000&&geo.triangles*3<850000);
    }
}
int main(){
    testMechanics();testStorage();testContacts();testWorld();
    std::puts("PASS: native physics, tyres, ERS, save recovery, rankings, 24-round progression, contacts, geometry");
}
