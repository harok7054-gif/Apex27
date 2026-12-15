#pragma once
#include "Mesh.h"
namespace apex {
template<class Sink>struct World:Builder<Sink>{
    using B=Builder<Sink>;using B::face;
    using B::basis;using B::quad;using B::panel;using B::box;using B::rod;using B::tube;
    World(Sink& sink):B{sink}{}
    U seed=42;
    float rand01(){seed=seed*1664525u+1013904223u;return float(seed>>8)/16777216.f;}
#ifdef APEX_WEB_TRACK
#include "Scenery.inl"
#else
    static U surface(U rgb,int){return rgb;}
#endif
    void studio(){
        // A studio pit garage with inlaid turntable, backlit fins and overhead light strips.
        basis=orient({0,0,-.012f},{1,0,0});
        box({0,0,-.13f},{60,60,.22f},0x343b46);
        tube({0,0,-.033f},{0,0,.001f},4.14f,4.14f,0x626b77,96);
        tube({0,0,.002f},{0,0,.007f},4.06f,4.06f,0x252934,96);
        tube({0,0,.008f},{0,0,.01f},3.69f,3.69f,0x414955,96);
        for(int i=0;i<100;++i){
            float a=tau*i/100;
            Vec d={cs(a),sn(a),0};
            basis=orient(d*3.868f,d);
            box({0,0,-.003f},{i%5==0?.26f:.086f,.025f,.005f},i%5==0?white:0x888e99);
        }
        basis=orient({-5.42f,6.87f,0},{.618f,-.786f,0});
        box({0,0,3.8f},{.38f,52,9},0x171e29);
        for(int i=-28;i<=28;i++){
            box({.244f,i*.48f,3.05f},{.16f,.36f,6.22f},i%2?0x303844:0x29323c);
            if(i>=-16&&i<14){
                float y=.67f*i;
                panel({.352f,y,1.03f},{.352f,y+.232f,1.03f},{.352f,y+2.341f,5.826f},{.352f,y+2.11f,5.826f},
                      (i%9<3&&i>=0)?0xff3936:0x445261);
            }
        }
        box({.437f,0,.32f},{.35f,42,.663f},0x11141c);
        box({.616f,0,.632f},{.04f,42,.059f},0xfafcff);
        box({.632f,0,.132f},{.026f,42,.062f},0xff3335);
        box({.4f,0,1.35f},{.103f,42,.2f},0x090e16);
        box({.461f,0,1.35f},{.044f,42,.064f},0xff4032);
        for(int i=0;i<9;i++){
            box({1+i*1.35f,0,4.84f},{1.29f,40,.16f},carbon);
            box({1+i*1.35f,0,4.74f},{.206f,40,.037f},0xedf9ff);
        }
        for(int j=-6;j<=6;j++)box({7.f,2.48f*j,-.029f},{31,.028f,.006f},0x191f29);
    }
    void stands(float side){
        for(int k=0;k<6;k++){
            float z=1.45f+k*.941f;
            box({0,side*(k*1.32f),z},{35,1.44f,.82f},k%2?0x687184:0x545e6f);
#ifdef APEX_WEB_TRACK
            // A sloped, textured crowd replaces 198 boxes per stand.
            float y=side*(k*1.32f);
            panel({-17.45f,y-side*.61f,z+.58f},{17.45f,y-side*.61f,z+.58f},
                  {17.45f,y+side*.71f,z+1.61f},{-17.45f,y+side*.71f,z+1.61f},surface(0xb0b8ce,10));
            for(int j=-1;j<=1;++j)box({j*12.f,y,z+1.1f},{.93f,1.31f,.23f},0xbdbab0);
#else
            for(int i=-16;i<=16;i++){
                U palette[6]={0xd1d9df,0xb71f32,0x202537,0x2f4687,0xeca832,0xe46538};
                float size=.49f+rand01()*.37f;
                box({float(i),side*(k*1.32f),z+.41f+size*.5f},{.78f,.53f,size},palette[int(6*rand01())]);
            }
#endif
        }
#ifdef APEX_WEB_TRACK
        for(int i=-2;i<=2;i++){
            rod({i*7.42f,side*7.9f,8.92f},{i*7.42f,-2.f*side,9.75f},.094f,silver,4);
            rod({i*7.42f,side*7.9f,8.92f},{i*7.42f,7.96f*side,5.23f},.137f,silver,4);
        }
        box({0,-2.27f*side,9.127f},{35.8f,.132f,.135f},surface(0xfff4dc,9));
#endif
        box({0,3*side,9.88f},{35.8f,11,.43f},0xc2c9d2);
        box({0,-2.31f*side,9.46f},{35.8f,.31f,.57f},scarlet);
        for(int i=-1;i<=1;i++)box({16.7f*i,side*7.3f,5},{.44f,.54f,10},carbon);
    }
    void paddock(int index,float sign){
        box({0,0,3.16f},{14.3f,9,6.32f},0x8591a0);
        box({0,-4.54f*sign,1.7f},{13.67f,.25f,3.31f},0x212634);
        for(int i=-1;i<=1;i++)box({i*4.45f,-4.7f*sign,1.58f},{4.09f,.14f,2.93f},0x3f4955);
        box({0,-4.71f*sign,3.5f},{14.5f,.74f,.461f},teams[index%11].paint);
        box({0,-4.47f*sign,5.23f},{14.27f,.48f,1.683f},surface(0x334963,8));
        box({0,0,6.55f},{14.5f,11,.44f},0xe0e5eb);
        for(int j=-2;j<=2;j++)box({j*3.33f,-4.73f*sign,5.16f},{.093f,.135f,1.97f},white);
    }
    void arch(float half,U col,bool start){
        for(float side=-1;side<=1;side+=2){
            box({0,side*half,3.63f},{.825f,.71f,7.26f},carbon);
            box({-.46f,side*half,3.63f},{.1f,.35f,7.26f},col);
        }
        box({0,0,7.11f},{.84f,2*half+1,2.21f},col);
        box({-.494f,0,6.16f},{.18f,2*half+1,.26f},carbon);
#ifdef APEX_WEB_TRACK
        if(start){
            U banner=surface(white,23);
            this->out.ribbon(basis.transform({-.448f,-half,6.34f}),basis.transform({-.448f,-half,8.05f}),
                basis.transform({-.448f,half,8.05f}),basis.transform({-.448f,half,6.34f}),
                {0,-1,0},{1,-1,0},1,banner,banner);
        }else
#endif
        for(int i=-5;i<=5;++i){
            float y=i*1.31f;
            panel({-.434f,y-.501f,6.52f},{-.434f,y+.19f,6.52f},{-.434f,y+.881f,7.82f},{-.434f,y+.191f,7.82f},i%3==0?black:white);
        }
        if(start){
            box({-.04f,0,5.57f},{.6f,4.75f,1.17f},black);
            for(int j=-2;j<=2;++j)box({-.375f,j*.876f,5.57f},{.13f,.507f,.59f},0x661528);
        }
    }
    void trackMesh(const Track& t){
        const auto& c=t.info();float w=t.width,side=float(c.side);
        U ground[]={0xc59c6e,0x373f50,0x639251,0x4d823e,0x77868e};
        U accent[]={0xee393b,0x2ddadc,0xee3043,0x3997dc,0xe8b242};
        U grass=ground[c.theme],mark=accent[c.theme];
#ifdef APEX_WEB_TRACK
        const auto& site=venues[t.id];
        grass=site.ground;mark=site.accent;
        LineData paths[N];
        for(int i=0;i<N;i++)paths[i]=racingLine(t,i);
#endif
        seed=4571+t.id*59;
        basis=orient({0,0,0},{1,0,0});
        box({0,0,-42.f},{8000,8000,2},grass);
        for(int i=0;i<N;++i){
            const Node& a=t.get(i);const Node& b=t.get(i+1);
            float s=i*t.step,d=delta(s,t.length),d2=d+t.step;
            Vec r0=Track::right(a.dir),r1=Track::right(b.dir);
            auto ribbon=[&](float v,float u,float z,float h,U col,int kind=0){
                Vec v1=a.pos+r0*v+Vec{0,0,z},v2=b.pos+r1*v+Vec{0,0,z};
                Vec v3=b.pos+r1*u+Vec{0,0,h},v4=a.pos+r0*u+Vec{0,0,h};
#ifdef APEX_WEB_TRACK
                if(kind){
                    const LineData& p=paths[i];const LineData& q=paths[(i+1)%N];
                    U start=kind==1?U(p.load*255)<<16:col;
                    U end=kind==1?U(q.load*255)<<16:col;
                    this->out.ribbon(v1,v2,v3,v4,{s,v,p.line},{s+t.step,v,q.line},u,
                                     surface(start,kind),surface(end,kind));return;
                }
#else
                (void)kind;
#endif
                if(u>=v)quad(v1,v2,v3,v4,col);else quad(v4,v3,v2,v1,col);
            };
            ribbon(-w,w,0,0,0x454851,1);
            for(float sign=-1;sign<=1;sign+=2){
                bool pitSide=side==sign&&absf(d)<t.span+12;
                float border=sign*w;
                ribbon(border,border-sign*.173f,.022f,.022f,0xf1f0eb);
#ifdef APEX_WEB_TRACK
                bool gravel=!pitSide&&site.runoff&&paths[i].load>.22f&&paths[i].turn*sign<0;
                ribbon(border,border+.74f*sign,.006f,.083f,i%2?0xf2eeee:0xd6353b,2);
                ribbon(border+.74f*sign,border+1.02f*sign,.083f,.017f,i%2?0xf2eeee:0xd6353b,2);
                ribbon(border+1.02f*sign,border+1.81f*sign,.017f,0,site.edge,5);
                bool apron=pitSide||site.urban||(!site.runoff&&site.palms);
                ribbon(border+1.81f*sign,border+6.45f*sign,0,-.07f,
                    gravel?0xc8ad89:apron?0x696f79:grass,gravel?4:apron?5:3);
#else
                ribbon(border*.44f,border*.62f,.009f,.009f,0x40444c);
                ribbon(border,border+.97f*sign,0,.056f,i%2?0xf2eeee:0xd6353b);
                ribbon(border+.97f*sign,border+2.6f*sign,.056f,-.02f,0x317f75);
                ribbon(border+2.6f*sign,border+6.45f*sign,-.02f,-.07f,0x656c74);
#endif
                bool bridge=t.id==3&&absf(s-4894)<100;
                if(!bridge){
                    ribbon(border+6.45f*sign,border+27*sign,-.07f,-.39f,grass,3);
                    ribbon(border+27*sign,border+58*sign,-.39f,-7,grass);
                    ribbon(border+58*sign,border+148*sign,-7,-42,grass);
                }
                float wall=border+sign*(pitSide?10.f:5.2f);
                ribbon(wall,wall,-.25f,1.06f,i%10<5?0xdbe1e8:mark,6);
                ribbon(wall,wall+.41f*sign,1.06f,1.08f,0xedeff1);
                if((c.theme==4||c.theme==1||absf(d)<265||i%67<16)&&!pitSide){
#ifdef APEX_WEB_TRACK
                    ribbon(wall,wall,1.08f,3.84f,0x54616d,7);
#else
                    for(int k=0;k<4;k++)ribbon(wall,wall,1.44f+k*.61f,1.477f+k*.61f,0x586476);
#endif
                    if(i%2==0){basis=orient(a.pos,a.dir);box({0,wall,2.23f},{.108f,.13f,3.31f},0x4f5963);}
                }
            }
            if(absf(d)<t.span+9){
                auto laneRibbon=[&](float x,float y,float h,U col){
                    float pa=t.pitLane(d),pb=t.pitLane(d2);
                    quad(a.pos+r0*(pa+x)+Vec{0,0,h},b.pos+r1*(pb+x)+Vec{0,0,h},
                         b.pos+r1*(pb+y)+Vec{0,0,h},a.pos+r0*(pa+y)+Vec{0,0,h},col);
                };
                if(absf(d)<.8f*t.span){
                    laneRibbon(-3.4f,3.4f,.07f,0x555d67);
                    laneRibbon(-3.32f,-3.14f,.093f,white);laneRibbon(3.14f,3.32f,.093f,white);
                    if(i%2)laneRibbon(-.104f,.104f,.1f,0xffc334);
                    if(absf(d)<t.span*.51f)ribbon((w+2)*side,(w+2)*side,0,1.01f,0xd4d7d9);
                }
            }
            if(i%18==0){
                float sign=i%36==0?1:-1;
                if(absf(d)<t.span)sign=-side;
                basis=orient(a.pos,a.dir);float y=sign*(w+6.84f);
                box({0,y,6.81f},{.179f,.19f,13.62f},0x818998);
                box({0,y,13.52f},{.552f,3.5f,1.541f},0x495562);
                box({-.292f,y,13.5f},{.113f,3.3f,1.364f},surface(0xfff7da,9));
            }
        }
        // The grid and trackside installations follow each venue's own local tangent.
        for(int i=0;i<22;++i){
            float s=-6.f-8*i;basis=orient(t.point(s,i%2?2.1f:-2.1f,.045f),t.at(s).dir);
            box({2.87f,0,0},{.15f,2.8f,.012f},white);
            for(float a=-1;a<=1;a+=2)box({2.41f,1.342f*a,0},{1.07f,.116f,.013f},white);
        }
        basis=orient(t.point(0),t.at(0).dir);
        for(int k=-12;k<12;k++)for(int j=0;j<2;j++)
            box({j*.5f,(k+.5f)*w/12,.037f},{.503f,w/12+.002f,.016f},(k+j)%2?white:black);
        box({0,t.box(),.112f},{6,3.24f,.024f},0xab7b26);
        for(int i=-1;i<=1;i+=2)box({i*3.f,t.box(),.131f},{.23f,3.27f,.03f},0xffce33);
        arch(w+2.83f,scarlet,true);
        for(int j=1;j<=2;++j){
            float s=float(j==1?c.s1:c.s2);
            basis=orient(t.point(s),t.at(s).dir);
            U split=j==1?0x1266e2:0xa238cf;
            arch(w+3.1f,split,false);
            box({0,0,.032f},{.3f,w*2,.014f},split);
        }
        for(int i=-5;i<=5;i++){
            float s=i*14.5f;
            basis=orient(t.point(s,(w+14.68f)*side),t.at(s).dir);paddock(5+i,side);
        }
        for(int i=-3;i<=4;i++){
            float s=36.f*i;
            basis=orient(t.point(s,-(w+9.2f)*side),t.at(s).dir);stands(-side);
        }
#ifdef APEX_WEB_TRACK
        decorate(t,site);
#else
        // Keep props clear of other sections, particularly street-circuit hairpins.
        for(int i=0;i<N;i+=6){
            float s=t.step*i;
            if(absf(delta(s,t.length))<230)continue;
            float sign=rand01()<.5f?-1.f:1.f;
            Vec p=t.point(s,sign*(w+22+rand01()*22),-1.6f);
            bool clear=true;
            for(int j=0;j<N;j+=3)if((p-t.get(j).pos).size()<27){clear=false;break;}
            if(!clear)continue;
            basis=orient(p,t.get(i).dir);
            if(c.theme==4||c.theme==1||i%72==0){
                float h=13+rand01()*(c.theme==1?68:33);
                U col=c.theme==1?0x2c4056:0xb5b9be;
                box({0,0,h*.5f-4},{16,13,h+8},col);
                for(int q=1;q<h/4;q++)box({0,-6.51f*sign,q*4.f},{14.2f,.12f,1.61f},
                       c.theme==1?(q%3?0x7196be:0xf5bc74):0x536878);
                box({0,0,h},{16.8f,13.7f,.87f},0x647181);
            }else if(c.theme==0){
                rod({0,0,0},{.4f,0,8},.26f,0x846344,5);
                for(int j=0;j<7;++j){
                    float a=tau*j/7;
                    face(basis.transform({.4f,0,8}),basis.transform({3*cs(a),3*sn(a),8.81f}),
                         basis.transform({5*cs(a+.45f),5*sn(a+.45f),7}),0x487851);
                }
            }else{
                float h=rand01()*5+4;
                rod({0,0,0},{0,0,h},.38f,0x5a473c,5);
                tube({0,0,h*.51f},{0,0,1.51f*h},.51f*h,.27f,0x35563d,7,false);
                tube({0,0,h},{0,0,1.98f*h},.37f*h,.051f,0x487650,7,false);
            }
        }
        if(t.id==0){
            basis=orient(t.point(143,78),t.at(143).dir);
            tube({0,0,-4},{0,0,38},10,10,0x493b37,16);
            for(int i=0;i<8;i++)tube({0,0,5.f*i},{0,0,5.f*i+.79f},14.4f,13.6f,0xefd9b9,22);
            tube({0,0,40},{0,0,49},17,.08f,0xd7cebd,24);
        }
#endif
    }
};
}
