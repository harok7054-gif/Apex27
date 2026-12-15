#pragma once
#if defined(__wasm__)
extern "C" float sine(float);
extern "C" float cosine(float);
extern "C" float angleOf(float,float);
#else
#include <cmath>
#endif

namespace apex {
using U = unsigned int;
constexpr float pi=3.14159265359f, tau=2*pi;
inline float sn(float a){
#if defined(__wasm__)
    return sine(a);
#else
    return std::sin(a);
#endif
}
inline float cs(float a){
#if defined(__wasm__)
    return cosine(a);
#else
    return std::cos(a);
#endif
}
inline float angle(float y,float x){
#if defined(__wasm__)
    return angleOf(y,x);
#else
    return std::atan2(y,x);
#endif
}
inline float root(float x){
#if defined(__wasm__)
    return __builtin_sqrtf(x);
#else
    return std::sqrt(x);
#endif
}
inline float minf(float a,float b){return a<b?a:b;}
inline float maxf(float a,float b){return a>b?a:b;}
inline float absf(float x){return x<0?-x:x;}
inline float sat(float x,float a=0,float b=1){return minf(b,maxf(a,x));}
inline float mix(float x,float y,float f){return x+(y-x)*f;}
inline float approach(float x,float dest,float step){return x+sat(dest-x,-step,step);}
inline float smooth(float x){x=sat(x);return x*x*(3-2*x);}
inline float sq(float x){return x*x;}
inline int mod(int n,int d){return (n%d+d)%d;}
inline float wrap(float s,float len){s-=int(s/len)*len;return s<0?s+len:s;}
inline float delta(float s,float len){return wrap(s+len*.5f,len)-len*.5f;}
struct Vec {
    float x=0,y=0,z=0;
    Vec operator+(Vec b)const{return {x+b.x,y+b.y,z+b.z};}
    Vec operator-(Vec b)const{return {x-b.x,y-b.y,z-b.z};}
    Vec operator*(float k)const{return {x*k,y*k,z*k};}
    float size()const{return root(x*x+y*y+z*z);}
    Vec unit()const{return (*this)*(1/maxf(.00001f,size()));}
};
inline Vec cross(Vec a,Vec b){return {a.y*b.z-a.z*b.y,a.z*b.x-a.x*b.z,a.x*b.y-a.y*b.x};}
inline Vec lerp(Vec a,Vec b,float k){return a+(b-a)*k;}
struct Team { const char* name; U paint,trim; const char* names[2]; const char* codes[2]; };
inline constexpr Team teams[11]={
 {"Mercedes",0x192431,0x00efd2,{"Kimi Antonelli","George Russell"},{"ANT","RUS"}},
 {"Ferrari",0xe92131,0xffda42,{"Lewis Hamilton","Charles Leclerc"},{"HAM","LEC"}},
 {"Red Bull",0x1c305d,0xff4134,{"Max Verstappen","Isack Hadjar"},{"VER","HAD"}},
 {"McLaren",0xff720b,0x212934,{"Lando Norris","Oscar Piastri"},{"NOR","PIA"}},
 {"Racing Bulls",0xf1f5ff,0x3152f0,{"Liam Lawson","Arvid Lindblad"},{"LAW","LIN"}},
 {"Alpine",0x1564ed,0xff90c9,{"Pierre Gasly","Franco Colapinto"},{"GAS","COL"}},
 {"Haas",0xebedf2,0xf03745,{"Oliver Bearman","Rafael Câmara"},{"BEA","CAM"}},
 {"Audi",0x8e9aa8,0xff362b,{"Nico Hülkenberg","Gabriel Bortoleto"},{"HUL","BOR"}},
 {"Williams",0x1555cf,0x37ccff,{"Carlos Sainz","Alex Albon"},{"SAI","ALB"}},
 {"Aston Martin",0x006b5c,0xc6f535,{"Fernando Alonso","Lance Stroll"},{"ALO","STR"}},
 {"Cadillac",0x22212a,0xe6e6e7,{"Sergio Pérez","Valtteri Bottas"},{"PER","BOT"}}
};
inline const char* driver(int id){return teams[id/2].names[id%2];}
inline const char* code(int id){return teams[id/2].codes[id%2];}
constexpr int N=1024;
struct Circuit {
    const char *venue,*name,*local;
    int length,s1,s2,sprint,side,theme,height;
    struct Point {int x,y;} cm[N];
};
#include "Routes.inl"
struct Node {
    Vec pos,dir;
    float k=0,speed=0;
};
struct Track {
    int id=0;
    float length=0,step=0,span=0,width=0,minX=0,minY=0,maxX=0,maxY=0;
    Node pt[N];
    const Circuit& info()const{return calendar[id];}
    const Node& get(int i)const{return pt[i&(N-1)];}
    void build(int index) {
        id=index;
        const auto& c=info();
        length=float(c.length);step=length/N;
        width=id==7?5.3f:(c.theme==4?6.4f:7.4f);
        span=id==7?104.f:(id==6||id==21?140.f:188.f);
        minX=maxX=minY=maxY=0;
        for(int i=0;i<N;++i){
            float t=float(i)/N, d=t*length;
            float h=c.height*(.64f*sn(t*tau*2)+.36f*sn(t*tau*4)+.18f*sn(t*tau*7));
            if(id==3){ // grade-separated crossover, westbound stretch above the underpass
                h=10*smooth((250-absf(d-4894))/220)-2*smooth((180-absf(d-2529))/170)
                  +6*sn(t*tau*2)*smooth((absf(d-2529)-70)/250)*smooth((absf(d-4894)-70)/250);
            }
            Vec p={c.cm[i].x*.01f,c.cm[i].y*.01f,h};
            pt[i].pos=p;
            minX=minf(minX,p.x);maxX=maxf(maxX,p.x);minY=minf(minY,p.y);maxY=maxf(maxY,p.y);
        }
        for(int i=0;i<N;++i) pt[i].dir=(get(i+1).pos-get(i-1).pos).unit();
        for(int i=0;i<N;++i){
            Vec a=get(i-1).dir,b=get(i+1).dir;
            float k=angle(a.x*b.y-a.y*b.x,a.x*b.x+a.y*b.y)/(step*2);
            pt[i].k=k;
            pt[i].speed=sat(root(13.35f/maxf(.001f,absf(k)-.0032f)),10,94);
        }
        // Reverse braking pass crosses the seam twice so the last straight sees T1.
        for(int i=N*2-1;i>=0;--i) {
            Node& n=pt[i%N];
            float v=get(i+1).speed;
            n.speed=minf(n.speed,root(v*v+2*step*(11.4f+.0034f*v*v)));
        }
    }
    Node at(float s)const {
        float u=wrap(s,length)/step;
        int i=int(u);
        float f=u-i;
        const Node& a=get(i);const Node& b=get(i+1);
        return {lerp(a.pos,b.pos,f),lerp(a.dir,b.dir,f).unit(),mix(a.k,b.k,f),mix(a.speed,b.speed,f)};
    }
    static Vec right(Vec dir){return Vec{-dir.y,dir.x,0}.unit();}
    Vec point(float s,float lane=0,float z=0)const{
        Node n=at(s);return n.pos+right(n.dir)*lane+Vec{0,0,z};
    }
    float box()const{return (width+6.4f)*info().side;}
    float pitLane(float d)const{return box()*smooth((span-absf(d))/(span*.44f));}
    float limit()const{return (id==7||id==6||id==17?60:80)/3.6f;}
};
}
