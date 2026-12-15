// Web-only details inside World<Sink>. The track centreline and all physics stay unchanged.
// The high byte is an integer material ID, never an opacity.
static U surface(U rgb,int kind){return (rgb&0xffffff)|(U(kind)<<24);}
// Below about 20 pixels the full rival model adds sub-pixel fragments and unstable highlights.
void farCar(int id){
    U paint=teams[id/2].paint,trim=teams[id/2].trim;
    box({-.24f,0,.18f},{3.74f,1.75f,.17f},carbon);
    box({-.26f,0,.4f},{2.11f,1.58f,.32f},paint);
    box({.12f,0,.49f},{3.5f,.59f,.41f},paint);
    box({2.12f,0,.38f},{.94f,.29f,.29f},paint);
    box({2.36f,0,.176f},{.6f,2,.15f},black);
    box({-.69f,0,.89f},{.58f,.39f,.61f},paint);
    box({-.09f,0,.858f},{.32f,.31f,.31f},trim);
    box({-2.26f,0,.93f},{.4f,1.16f,.24f},paint);
    box({-2.06f,0,.55f},{.49f,.36f,.67f},black);
    box({-2.38f,0,.36f},{.08f,.18f,.14f},0xff1734);
    for(int i=0;i<4;i++){
        Vec p=hub(i),w={0,i<2?.21f:.163f,0};
        tube(p-w,p+w,.362f,.362f,black,8);
    }
}
struct LineData{float line,load,turn;};
LineData racingLine(const Track& track,int i){
    // Smooth centre-line curvature over a physical distance, also across the lap seam.
    auto curve=[&](float advance){
        int j=i+int(advance/track.step);
        float k=0;
        for(int q=-4;q<=4;++q)k+=track.get(j+q).k*(5-absf(float(q)));
        return sat(k*3.12f,-1,1);
    };
    float bend=curve(0),entry=curve(42),exit=curve(-40),approach=curve(80);
    float load=sat(.78f*absf(bend)+.64f*absf(entry)+.37f*absf(approach)+.33f*absf(exit));
    float target=.87f*bend-.36f*entry-.25f*exit-.17f*approach;
    return {sat(target,-.83f,.83f)*(track.width-1.37f),load,bend+.65f*entry};
}
struct Venue{
    U ground,accent,edge;
    bool runoff,urban,palms;
    int trees; // 0 arid, 1 deciduous, 2 conifers, 3 park and palms
    float skyline; // approximate city roof height above the local datum
};
inline static constexpr Venue venues[24]={
    {0xc89761,0xe53537,0x805746,0,0,1,0,0},  // Sakhir
    {0x987d69,0x1ecdc1,0x0f97ab,0,1,1,0,71}, // Corniche
    {0x62904c,0x137554,0x2da883,1,0,0,1,48}, // Albert Park
    {0x559246,0xd62d39,0x16985e,1,0,0,1,0},  // Suzuka
    {0x819c57,0xd83032,0x39867d,1,0,0,1,26}, // Shanghai
    {0x668e47,0xef68a3,0x32ced4,0,0,1,3,34}, // Miami
    {0x548447,0xec2c37,0x29845d,1,0,0,1,31}, // Montreal
    {0x88847c,0xc62b3b,0x989393,0,1,0,1,39}, // Monaco
    {0xaf924b,0xeb4333,0x398453,1,0,0,1,0},  // Portimao
    {0x789149,0x146edc,0x418c66,1,0,0,1,0},  // Silverstone
    {0x77a046,0xd51832,0x268c5c,1,0,0,2,0},  // Spielberg
    {0x467c3b,0xddaa28,0x35755e,1,0,0,2,0},  // Spa
    {0x869648,0x4f84b4,0x227e65,1,0,0,1,0},  // Hungaroring
    {0x58883e,0x149153,0x209654,1,0,0,1,0},  // Monza
    {0xc1a06f,0xd3343a,0x3a69a1,0,1,0,1,21}, // Madrid
    {0x968b7e,0x3282b5,0x366e85,0,1,0,1,35}, // Baku
    {0x889057,0xc73d3f,0x49776e,1,0,0,1,0},  // Istanbul
    {0x3d624e,0x3e99de,0x217e7c,0,1,1,3,89}, // Marina Bay
    {0x998049,0xd72846,0x253d84,1,0,0,1,0},  // Austin
    {0x70944a,0x18875d,0x248765,1,0,0,1,28}, // Mexico
    {0x599148,0xead43f,0x258757,1,0,0,1,36}, // Interlagos
    {0x55505c,0xec3281,0x744aa9,0,1,1,0,85}, // Las Vegas
    {0xd1aa6e,0x993753,0x326bb1,1,0,1,0,20}, // Lusail
    {0xb69975,0x15b8ca,0x219cca,0,0,1,0,54}  // Yas Marina
};
bool clearSite(const Track& t,Vec pt,float radius){
    for(int i=0;i<N;i+=2){
        Vec b=t.get(i).pos-pt;
        if(b.x*b.x+b.y*b.y<radius*radius)return false;
    }
    return true;
}
// Seek a clear plot close to a landmark's approximate distance along the lap.
void plot(const Track& t,float s,float lane,float radius){
    float sign=lane<0?-1.f:1.f;
    for(int k=0;k<64;k++){
        float d=s+float((k%7)-3)*14.f;
        float offset=(k%2?1.f:-1.f)*sign*(absf(lane)+float(k/7)*19.f);
        if(k==0){d=s;offset=lane;}
        Vec p=t.point(d,offset);
        if(!clearSite(t,p,radius+16))continue;
        Vec f=t.at(d).dir;f.z=0;
        basis=orient(p,f.unit());return;
    }
    basis=orient({t.maxX+radius+25,t.maxY+20,0},{1,0,0});
}
void wheelLandmark(float r,U stripe){
    // Ferris wheel in the transverse plane, with a double rim and suspended cabins.
    Vec hub={0,0,r+6.f};
    for(int i=0;i<48;++i){
        float a=tau*i/48,b=tau*(i+1)/48;
        Vec p=hub+Vec{0,r*cs(a),r*sn(a)},q=hub+Vec{0,r*cs(b),r*sn(b)};
        rod(p,q,.51f,surface(stripe,11),4);
        rod(p+Vec{2,0,0},q+Vec{2,0,0},.37f,white,4);
        if(i%2==0){
            rod(hub,p,.15f,white,4);
            box(p+Vec{1,0,-1.35f},{3,2.6f,2.7f},surface(i%4?stripe:0xf8f0cf,11));
            box(p+Vec{1,0,-1.1f},{3.1f,2.67f,1.14f},0x30415a);
        }
    }
    for(int i=-1;i<=1;i+=2)for(int j=-1;j<=1;j+=2)
        rod({6.f*i,r*.36f*j,-3},hub,.72f,white,6);
    tube({-2,0,r+6},{4,0,r+6},3,3,stripe,12);
}
void crown(float h,float r,U col){
    // Rings with layered terraces.
    tube({0,0,-9},{0,0,h},r*.65f,r*.75f,surface(0x496277,8),18);
    for(int i=0;i<8;i++)tube({0,0,h*i/8},{0,0,h*i/8+.91f},r*.91f,r,col,24);
    tube({0,0,h},{0,0,h+r*.53f},r*1.12f,.17f,col,24);
    rod({0,0,h},{0,0,h+r*.92f},.15f,white);
}
void sailRoof(int count,float spacing,float height,U accent){
    for(int k=0;k<count;k++){
        float x=(k-count*.5f)*spacing;
        Vec a={x,0,height-.84f},b={x+spacing,0,height-.84f},c={x+spacing,14,height+1},d={x,14,height+1};
        Vec peak={x+.54f*spacing,8,height+7};
        auto tri=[&](Vec v,Vec w,U col){face(basis.transform(v),basis.transform(w),basis.transform(peak),col);};
        tri(a,b,white);tri(b,c,0xb9c8cf);tri(c,d,white);tri(d,a,0xcddce5);
        rod({x,12,-3},peak,.29f,white,5);
        rod(a,b,.24f,surface(accent,11),4);
    }
}
void marina(){
    box({0,0,-1.6f},{136,68,1.9f},surface(0x158a93,12));
    for(int i=-2;i<=2;i++){
        float x=i*23.f;
        box({x,2,1},{17,6,3.5f},white);
        box({x+1,2,3.5f},{12,5,2},0xd4d5cc);
        box({x+1,2,4},{12.1f,5.12f,1.05f},0x385778);
        box({x+1.7f,2,5.24f},{8,4,1.1f},white);
        rod({x,2,5},{x-.52f,2,14.f+2.f*i},.12f,silver,5);
    }
}
void stadium(U col){
    for(int j=-5;j<=5;++j){
        float a=.243f*j;
        Vec p={44.f*sn(a),44.f*cs(a)-13,8};
        box(p,{11,13,22},surface(0x99a1b4,8));
        box(p+Vec{0,0,11},{11.4f,14,.89f},surface(col,11));
        rod(p+Vec{0,0,11},p+Vec{0,0,19},.36f,white);
        box(p+Vec{0,0,19},{6,1,2},surface(0xfff2d5,9));
    }
}
void dome(float radius,int skin){
    for(int i=-3;i<8;i++){
        float a=pi*i/16,b=pi*(i+1)/16;
        tube({0,0,radius*(.65f+sn(a))},{0,0,radius*(.65f+sn(b))},
             radius*cs(a),maxf(.01f,radius*cs(b)),surface(skin==13?0x8852de:0xb6ceda,skin),40,false);
    }
}
void civicTower(float h,float w,U facade,U rim){
    box({0,0,h*.5f-7},{w,w*.85f,h+14},surface(facade,8));
    box({0,0,h-.42f},{w+1,w*.85f+1,1.16f},surface(rim,11));
    box({0,0,h+1.32f},{w*.68f,w*.63f,2},facade);
}
void bridges(const Track& t,float s,U color){
    basis=orient(t.point(s),t.at(s).dir);
    for(int j=-1;j<=1;j+=2){
        box({0,17.f*j,5},{6,2,16},0xcacfd0);
        rod({-3,17.f*j,12},{-3,0,8},.17f,white,4);
    }
    box({0,0,7.34f},{6,38,2.84f},surface(0x476881,8));
    box({0,0,6.08f},{6.12f,39,.49f},surface(color,11));
    box({0,0,8.86f},{6.25f,39,.45f},white);
}
void landmark(const Track& t,const Venue& v){
    const U hot=v.accent;
    switch(t.id){
    case 0: // Bahrain — Sakhir tower and tent roofs
        plot(t,177,73,19);crown(45,16,0xf6d7ad);
        plot(t,314,-67,39);sailRoof(6,11,12,hot);break;
    case 1: // Corniche — Red Sea, long tent structures and illuminated waterfront
        plot(t,480,-97,78);marina();
        plot(t,253,89,39);sailRoof(5,13,15,hot);
        plot(t,1874,89,18);civicTower(135,24,0x447491,0x46e6ee);break;
    case 2: // Albert Park lake, park canopy and skyline
        plot(t,310,102,75);box({0,0,-1.02f},{135,63,1.35f},surface(0x458990,12));
        plot(t,636,-121,24);civicTower(83,21,0x607c84,0xe9bb36);
        bridges(t,202,0x39b774);break;
    case 3: // Suzuka
        plot(t,198,-72,41);wheelLandmark(32,0xda293b);
        bridges(t,3288,0xd43231);break;
    case 4: // Shanghai — elevated viewing pods across the main straight
        for(int j=-1;j<=1;j+=2){
            plot(t,220,j*71.f,33);crown(27,28,0xc8dbec);
        }
        bridges(t,173,hot);bridges(t,332,hot);break;
    case 5: // Miami — stadium canopy and marina
        plot(t,354,-119,70);stadium(0x5df3e4);
        plot(t,1280,112,79);marina();
        bridges(t,211,0xff639a);break;
    case 6: // Ile Notre-Dame and the Biosphere
        plot(t,336,-89,38);dome(34,14);plot(t,3010,110,74);marina();break;
    case 7: // Harbour and illuminated tunnel
        plot(t,2514,115,77);marina();
        plot(t,3010,111,77);marina();
        for(int i=0;i<41;i++){
            float s=1425.f+i*6.f;
            basis=orient(t.point(s),t.at(s).dir);
            box({0,0,6.8f},{6.65f,24,.85f},0x727578);
            box({0,-10,3},{6.66f,1.5f,7},0x967e6a);
            if(i%2==0)box({0,10,3},{1.25f,1.15f,7},0xd3c4ad);
            for(int j=-1;j<=1;j+=2)box({0,j*4.6f,6.3f},{5,.4f,.21f},surface(0xffecbc,9));
        }
        break;
    case 8: // Algarve — sun-baked ridges, red roof and a row of turbine rotors
        plot(t,280,-72,49);sailRoof(6,13,11,hot);
        for(int j=0;j<4;j++){
            plot(t,480.f+j*108,190,34);rod({0,0,-16},{0,0,55},1.05f,white);
            for(int k=0;k<3;k++){
                float a=tau*k/3+.5f*j;
                tube({0,0,55},{0,26*cs(a),55+26*sn(a)},1.65f,.14f,white,4,false);
            }
        }
        break;
    case 9: // Silverstone Wing
        plot(t,160,53,40);
        box({0,0,7},{68,19,17},surface(0x577488,8));
        for(int j=0;j<4;j++){
            float x=-36.f+j*18.f,z=21.f-j;
            panel({x,-14,z},{x+18,-14,15},{x+18,11,16},{x,11,z+2},white);
            rod({x,-14,z},{x+18,-14,15},.43f,0xdd2d29);
        }
        bridges(t,1030,hot);break;
    case 10: // Spielberg — circular steel frame on the hillside
        plot(t,611,97,31);
        for(int j=0;j<32;j++){
            float a=tau*j/32,b=tau*(j+1)/32;
            rod({0,23*cs(a),19+23*sn(a)},{0,23*cs(b),19+23*sn(b)},1.14f,0xaaa69d,5);
        }
        plot(t,272,-64,36);sailRoof(5,12,14,hot);break;
    case 11: // Spa — forested valley, terraced paddock and stone chalet
        plot(t,877,-61,29);
        box({0,0,6},{26,13,16},surface(0xae8a66,8));
        for(int j=-1;j<=1;j+=2)
            panel({-16,0,21},{16,0,21},{16,9.f*j,13},{-16,9.f*j,13},0x4f4849);
        bridges(t,163,0xe0ae39);break;
    case 12: // Hungaroring — partially covered hillside terraces
        plot(t,236,-90,52);stadium(0x435e82);bridges(t,426,hot);break;
    case 13: // Monza — wooded park and historic concrete banking
        plot(t,736,74,40);
        for(int i=-4;i<=4;i++){
            float x=i*8.f;
            box({x,1,2},{1,1,9},0xa59780);
            panel({x-4,-9,2},{x+4,-9,2},{x+4,7,10},{x-4,7,10},0xb8ac98);
        }
        bridges(t,931,hot);bridges(t,3274,hot);break;
    case 14: // Madrid — IFEMA halls and large banked grandstand
        plot(t,128,-92,46);sailRoof(5,15,13,0xe94332);
        plot(t,3274,94,63);stadium(0xf6442c);bridges(t,254,hot);break;
    case 15: // Baku — crenellated walls, three flame-shaped towers
        plot(t,1784,-44,19);
        tube({0,0,-6},{0,0,23},11,10,0xb69469,12);
        for(int k=0;k<14;k++)box({10*cs(k*tau/14),10*sn(k*tau/14),24},{2,2,3},0xbda478);
        plot(t,360,164,64);
        for(int j=-1;j<=1;j++)for(int k=0;k<13;k++){
            float h=k*9.f,r=16-.071f*k*k;
            box({.12f*k*k,39.f*j,h},{r*1.7f,r*2,9.2f},surface(0x568598,8));
        }
        break;
    case 16: // Istanbul — domed pavilions and stepped roofline
        plot(t,163,67,25);crown(22,19,0xd4c7ab);
        plot(t,358,-82,41);sailRoof(7,10,12,hot);break;
    case 17: // Marina Bay — observation wheel and three connected hotel towers
        plot(t,242,-110,61);wheelLandmark(53,0x76deff);
        plot(t,625,215,108);
        for(int j=-1;j<=1;j++)box({0,j*61.f,63},{31,42,147},surface(0x42647c,8));
        box({0,0,137},{42,207,8},surface(0xefc58b,11));break;
    case 18: // Austin — red curved spine and observation deck
        plot(t,319,-81,27);
        for(int j=-1;j<=1;j+=2)rod({0,j*7.f,-3},{0,j*4.f,71},.87f,white);
        box({0,0,69},{19,22,4},surface(0xa5c0ce,8));
        for(int j=-4;j<=4;j++){
            rod({0,1.1f*j,-4},{0,1.1f*j,64},.46f,hot);
            rod({0,1.1f*j,64},{-13,1.1f*j,79},.51f,hot);
        }
        break;
    case 19: // Mexico City — Foro Sol stadium
        for(int j=-1;j<=1;j+=2){
            basis=orient(t.point(3490,77.f*j),t.at(3490).dir*float(j));stadium(j==1?hot:0xd72b3c);
        }
        bridges(t,245,hot);break;
    case 20: // Interlagos — apartments beyond the bowl
        for(int j=0;j<7;j++){
            plot(t,310+j*41.f,-126,17);
            civicTower(32+rand01()*36,19,j%2?0xc0a37c:0xbdb8a9,0xefddbe);
        }
        bridges(t,229,hot);break;
    case 21: // Las Vegas — illuminated sphere and Strip
        plot(t,1290,142,77);dome(69,13);
        plot(t,218,-89,37);civicTower(87,47,0x784388,0xff418a);
        plot(t,390,116,32);civicTower(113,48,0x404da0,0x63dafe);break;
    case 22: // Lusail — floodlit canopy and desert skyline
        plot(t,192,-87,52);sailRoof(8,12,12,hot);
        for(int j=0;j<3;j++){
            plot(t,425.f+j*71,169,19);civicTower(61+22*j,21,0x505169,0xe7a56a);
        }
        break;
    case 23: // Yas Marina — lit lattice canopy over the bridge, marina
        plot(t,374,-117,76);marina();
        bridges(t,3740,0xae75ef);
        for(int j=-1;j<=1;j+=2){
            plot(t,3735,76.f*j,39);dome(32,15);
        }
        plot(t,210,65,39);sailRoof(6,11,11,hot);break;
    }
}
void decorate(const Track& t,const Venue& v){
    // Locally aligned props have real parallax. Keep dense foliage and tall buildings away from the road.
    for(int i=0;i<N;i+=3){
        float s=t.step*i,d=absf(delta(s,t.length));
        if(d<176)continue;
        for(int k=0;k<2;k++){
            float sign=k?1.f:-1.f;
            bool tower=v.skyline>0&&rand01()<(v.urban?.54f:.12f);
            if(!tower&&!v.trees&&!v.palms)continue;
            float offset=tower?(v.urban?28:127)+rand01()*75:16+rand01()*36;
            Vec p=t.point(s,sign*offset,-1.47f);
            if(!clearSite(t,p,tower?29.f:14.6f))continue;
            Vec f=t.get(i).dir;f.z=0;basis=orient(p,f.unit());
            if(tower){
                float height=(.29f+rand01())*v.skyline;
                float width=12+rand01()*13;
                U facade=t.id==7?(i%2?0xd8b99e:0xd4c6b3):t.id==15?0xae9b85:i%2?0x56687c:0x7893a3;
                civicTower(height,width,facade,i%4?v.accent:white);
                continue;
            }
            if(v.palms&&rand01()>.34f){
                float h=7+rand01()*9;
                tube({0,0,-2},{.9f,0,h},.38f,.19f,0x69553d,5,false);
                for(int j=0;j<9;j++){
                    float a=tau*j/9,r=3.1f+rand01()*2;
                    Vec tip={.9f+r*cs(a),r*sn(a),h-1.48f*rand01()};
                    Vec leaf={.9f+2.3f*cs(a),2.3f*sn(a),h+1.3f};
                    Vec w={-.57f*sn(a),.57f*cs(a),0};
                    panel({.9f,0,h},leaf+w,tip,leaf-w,surface(j%2?0x3c7138:0x517d3c,16));
                }
            }else if(v.trees){
                float h=(v.trees==2?17.f:10.f)+rand01()*10;
                for(int j=0;j<2;j++){
                    float x=(j?0:1)*h*(v.trees==2?.25f:.46f),y=(j?1:0)*h*(v.trees==2?.25f:.46f);
                    // Two crossed, alpha-tested leaf cards with a trunk and irregular silhouette.
                    this->out.ribbon({p.x-x,p.y-y,p.z},{p.x-x,p.y-y,p.z+h},{p.x+x,p.y+y,p.z+h},{p.x+x,p.y+y,p.z},
                      {0,-1,rand01()},{1,-1,rand01()},1,surface(i%2?0x365e36:0x4a753d,v.trees==2?18:17),
                      surface(i%2?0x648849:0x76a84f,v.trees==2?18:17));
                }
            }
        }
    }
    // Distance boards facing the approaching car, only before substantial braking zones.
    for(int i=4;i<N;i+=4){
        const Node& p=t.get(i);
        if(p.speed<41||t.get(i+4).speed>41||absf(delta(i*t.step,t.length))<210)continue;
        float sign=t.get(i+9).k>0?-1.f:1.f;
        for(int j=1;j<=3;j++){
            float s=i*t.step-50.f*j;
            basis=orient(t.point(s,sign*(t.width+4.5f)),t.at(s).dir);
            box({0,0,1.18f},{.12f,1.96f,1.19f},white);
            U board=surface(white,19+j);
            this->out.ribbon(basis.transform({-.071f,-.94f,.61f}),basis.transform({-.071f,-.94f,1.74f}),
                basis.transform({-.071f,.94f,1.74f}),basis.transform({-.071f,.94f,.61f}),
                {0,-1,0},{1,-1,0},1,board,board);
        }
        i+=32;
    }
    landmark(t,v);
}
