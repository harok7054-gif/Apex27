#version 300 es
precision highp float;
precision highp sampler2DShadow;
in vec3 P,N,C,local;
in float depth;
flat in int kind;
uniform vec3 eye;
uniform float scene,isCar,braking;
uniform vec2 road;
uniform vec4 contact[6];
uniform int shadowCount;
uniform sampler2DShadow shadowMap;
uniform sampler2D signs;
uniform vec4 extent;
uniform vec3 lamps[3];
out vec4 frag;
/*AIR*/
float sqr(float a){return a*a;}
float shadowAt(vec3 p){
    vec2 at=(p.xy-p.z*sun.xy/sun.z-extent.xy)*extent.zw+.5;
    if(any(lessThan(at,vec2(.001)))||any(greaterThan(at,vec2(.999))))return 1.;
    float visible=texture(shadowMap,vec3(at,.5-(p.z+.43)/768.));
    return mix(phase==2?.74:.38,1.,visible);
}
float contacts(){
    float shade=0.;
    vec2 shift=sun.xy/max(.23,sun.z);
    for(int i=0;i<6;++i){
       if(i>=shadowCount)break;
       vec4 car=contact[i];
       vec2 offset=P.xy-car.xy;
       if(dot(offset,offset)>55.)continue;
       vec2 side=vec2(-car.w,car.z);
       mat2 rot=mat2(car.zw,side);
       vec2 xy=offset*rot;
       vec2 under=max(abs(xy)-vec2(1.51,.46),vec2(0.));
       vec2 rubber=abs(xy+vec2(.09,0.))-vec2(1.72,.86);
       float body=1.-smoothstep(.01,.59,dot(under,under));
       float tires=1.-smoothstep(.017,.136,dot(rubber,rubber));
       vec2 sunray=shift*rot;
       float heightFactor=clamp(-dot(xy,sunray)/max(.01,dot(sunray,sunray)),.06,.81);
       vec2 dist=xy+sunray*heightFactor;
       vec2 h=max(abs(dist)-mix(vec2(1.61,.66),vec2(.76,.17),heightFactor),vec2(0.));
       float projected=1.-smoothstep(.015,.194,dot(h,h));
       vec2 wheel=abs(abs(xy+sunray*.362+vec2(.09,0.))-vec2(1.72,.86));
       vec2 wing=max(abs(xy+sunray*.92+vec2(2.21,0.))-vec2(.18,.56),vec2(0.));
       projected=max(projected,1.-smoothstep(.03,.16,min(dot(wheel,wheel),dot(wing,wing))));
       shade=max(shade,min(.93,max(tires*.78,body*.62)+projected*.46));
    }
    return 1.-shade;
}
vec3 studioReflection(vec3 r){
    vec2 uv=r.xy/max(.14,r.z);
    float bar=smoothstep(.885,.99,cos(uv.x*8.8+uv.y*2.3));
    float rail=smoothstep(.98,1.,cos(uv.y*3.2-uv.x*.7));
    vec3 sky=vec3(.29,.39,.52)+vec3(2.6,2.8,3.)*(bar*.87+rail*.51);
    return mix(vec3(.035,.047,.067),sky,smoothstep(-.05,.14,r.z))
        +vec3(1.,.027,.043)*exp(-abs(r.z-.042)*35.);
}
vec3 carPaint(vec3 n,vec3 v){
    bool studio=scene<0.;
    vec3 r=reflect(-v,n);
    float nv=clamp(dot(v,n),0.,1.);
    float peak=max(C.r,max(C.g,C.b)),low=min(C.r,min(C.g,C.b));
    bool tyre=isCar>1.5&&length(local.xz)>.233&&peak<.23;
    bool composite=!tyre&&peak<.218&&peak-low<.09;
    bool metal=peak>.33&&low>.3&&peak-low<.14;
    vec3 albedo=C*C;
    float rough=tyre?.77:composite?.39:metal?.285:.229;
    vec3 f0=metal?albedo*.6:vec3(tyre?.014:composite?.028:.047);
    if(composite){
       vec2 weave=vec2(local.x+local.y,local.z-local.x*.43)*142.;
       vec2 fibre=vec2(weave.x+weave.y,weave.x-weave.y);
       float clarity=1.-smoothstep(.6,3.3,length(fwidth(fibre)));
       float braid=sin(fibre.x)*sin(fibre.y)*clarity;
       albedo*=1.+braid*.56*strength;
       rough+=.064*braid;
    }else if(tyre){
       albedo*=.87+texture(grain,local.xy*.58+local.z*.84).g*.21;
    }
    float nl=max(0.,dot(n,sun)),nh=clamp(dot(n,normalize(v+sun)),0.,1.);
    float a2=sqr(sqr(rough)),den=nh*nh*(a2-1.)+1.;
    float D=a2/(3.14159*den*den);
    float k=sqr(rough+1.)*.125;
    float G=nl/(nl*(1.-k)+k)*nv/(nv*(1.-k)+k);
    vec3 fresnel=f0+(1.-f0)*pow(1.-nv,5.);
    float sky=clamp(.45+.55*n.z,0.,1.);
    vec3 env=studio?studioReflection(r):mix(vec3(.041,.049,.059),atmosphere(r,false),smoothstep(-.11,.09,r.z));
    float shadow=studio?1.:shadowAt(P);
    vec3 lit=albedo*(vec3(.162,.194,.235)+.298*sky+sunlight()*(nl*.66*shadow));
    lit+=sunlight()*D*G*f0/(4.*max(.055,nv))*.69*shadow;
    if(!studio){
       // The three nearest physical floodlights move in reflection with the camera and the body.
       for(int i=0;i<3;i++){
          vec3 delta=lamps[i]-P;
          float distance2=max(.5,dot(delta,delta));
          vec3 l=delta*inversesqrt(distance2);
          float intensity=(phase==2?2.45:phase==1?.72:.19)/(1.+distance2*.0018);
          env+=vec3(1.15,1.12,1.08)*intensity*pow(max(0.,dot(r,l)),124.);
          lit+=albedo*intensity*max(0.,dot(n,l))*.14;
       }
    }
    lit+=env*fresnel*(1.-rough)*(.15+.69*strength);
    if(!tyre&&!composite&&!metal){
       // Additional low-roughness dielectric layer above the coloured base.
       float coat=.04+.96*pow(1.-nv,5.);
       lit=lit*(1.-.24*coat)+strength*(env*coat*.49+sunlight()*pow(nh,388.)*1.48*shadow+albedo*env*.12);
    }
    if(isCar<1.5&&local.x< -2.33&&C.r>.94&&(abs(local.y)<.08||abs(local.y)>.52&&local.z<1.02))
       lit+=vec3(.81,.009,.002)*(1.+braking*4.);
    if(isCar<1.5)lit*=.49+.51*smoothstep(.025,.51,local.z);
    if(isCar<1.5&&local.z<.025)lit=C*C*.115;
    return studio?lit:haze(lit,depth,v);
}
vec3 trackSurface(vec3 v){
    float s=local.x,lane=local.y;
    float closeup=1.-smoothstep(14.,105.,depth);
    vec4 macro=texture(grain,P.xy*.044);
    vec4 small=texture(grain,P.xy*.72);
    float micro=(small.g-.5)*strength;
    float grainVariation=(macro.r-.5)*.35+(macro.a-.5)*.18;
    vec3 base=C*C;
    float rough=.72;
    if(kind==1){
       // The line, load and distance are continuous through the track seam.
       float load=clamp(C.r,0.,1.);
       float d=lane-local.z+.093*(macro.g-.5);
       float rubber=(1.-smoothstep(.25,2.51,abs(d)))*(.11+.39*load);
       float tyres=abs(abs(d)-.87);
       float feather=.033+min(.19,fwidth(tyres)*.64);
       float belt=1.-smoothstep(.125,.125+feather,tyres);
       float fine=1.-smoothstep(.028,.028+feather,abs(tyres-.103));
       float slide=abs(abs(d-.9*sin(s*.061+macro.r*.18))-.83);
       float skid=(1.-smoothstep(.077,.077+feather,slide))*smoothstep(.29,.67,macro.a)*load;
       float rubbering=clamp(rubber*(.85+.35*macro.a)+belt*(.056+load*.139)+fine*.045+skid*.44,0.,.71);
       vec4 grit=texture(grain,P.xy*.17);
       float chip=(small.b-.45)*.245+micro*.63+(grit.g-.5)*.38+(grit.b-.437)*.29;
       float seam=1.-smoothstep(.008,.028+fwidth(lane),abs(abs(lane)-road.x*.66));
       float surfaceNoise=grainVariation+chip*closeup-.113*seam*macro.g;
       base=vec3(.089,.096,.108)*(1.+surfaceNoise*strength)*(1.-rubbering*min(1.24,strength));
       rough=clamp(.78+micro*.17+(grit.g-.5)*.19+grainVariation-.23*rubbering,.41,.94);
       if(depth<93.&&strength>.01){
          float sparkle=pow(max(0.,dot(sun,reflect(-v,normalize(vec3(small.ag-.5,3.))))),48.);
          base+=sunlight()*.055*sparkle*closeup*strength;
       }
    }else if(kind==2){
       float edge=abs(lane)-road.x;
       float wear=smoothstep(.535,.69,small.r*.64+macro.g*.35+.11*micro);
       float stepEdge=1.-smoothstep(.022,.114,abs(edge-.747));
       float block=abs(fract(s/road.y)-.5);
       float gap=smoothstep(.456,.499,block);
       base=mix(base,vec3(.213,.192,.17),min(1.,wear*strength));
       base*=1.+.29*micro+.19*stepEdge-.4*step(.75,edge)-.41*gap;
       rough=.46+.27*wear;
    }else if(kind==3){
       float mowing=sin(P.x*.57+P.y*.26);
       float blades=texture(grain,P.xy*vec2(1.14,.32)).b;
       base*=.87+strength*(.095*mowing+grainVariation*2.3+(blades-.39)*.62*closeup);
    }else if(kind==4){
       vec4 stone=texture(grain,P.xy*.416);
       base*=.86+strength*(grainVariation+(stone.b-.37)*1.23*closeup+micro*.16);
    }else if(kind==5){
       base*=.8+(grainVariation*.59+micro*.49)*strength;
    }
    float light=shadowAt(P);
    vec3 lit=base*(vec3(.214,.264,.337)+sunlight()*light*(.36+.63*sun.z));
    if(phase==2){
       float pool=.37+.63*sqr(.5+.5*cos(6.283185*s/(18.*road.y)));
       lit=base*(vec3(.145,.199,.317)+vec3(.68,.771,.97)*light*pool);
       lit+=vec3(.013,.02,.04)*pool*max(0.,1.-rough);
    }
    float grazing=pow(1.-clamp(v.z,0.,1.),5.);
    lit+=fogColor()*grazing*(1.-rough)*.195*light*strength;
    if(depth<100.)lit*=contacts();
    return lit;
}
vec3 objectLight(vec3 n,vec3 v){
    float diffuse=max(0.,dot(n,sun)),up=clamp(.53+.47*n.z,0.,1.);
    vec3 base=C*C,emission=vec3(0.);
    float ambient=1.;
    vec2 faceUV=vec2(abs(n.y)>.65?P.x:P.y,P.z);
    if(kind==6){
       float q=fract(local.x*.25);
       float rib=1.-smoothstep(.002,.009+fwidth(q),abs(q-.5));
       float band=1.-smoothstep(.025,.068,abs(fract(P.z*2.)-.5));
       base*=.83+.12*texture(grain,P.xy*.204).r-.27*rib-.075*band;
       n=normalize(cross(dFdx(P),dFdy(P)));
       if(dot(n,v)<0.)n=-n;
       diffuse=max(0.,dot(n,sun));up=.52;
    }else if(kind==7){
       vec2 wire=vec2(local.x,P.z);
       float steps=abs(fract((wire.x+wire.y)*3.4)-.5);
       float crossWire=abs(fract((wire.x-wire.y)*3.4)-.5);
       float bar=abs(fract(P.z*1.65)-.5);
       if(bar>.036&&(depth>49.||min(steps,crossWire)>.025))discard;
       base*=1.22;
    }else if(kind==8&&abs(n.z)<.7){
       vec2 grid=faceUV*vec2(.382,.313);
       vec2 q=fract(grid);
       float pane=step(.115,q.x)*step(.273,q.y)*step(q.y,.905);
       float key=fract(dot(floor(grid),vec2(.383,.872))+sin(floor(grid.y))*.37);
       float glow=step(.64,key);
       vec3 sky=atmosphere(reflect(-v,n),false);
       base=mix(base,base*.36+sky*.195,pane);
       if(phase!=0)emission+=mix(vec3(.085,.215,.43),vec3(.92,.53,.195),step(.88,key))*glow*pane*(phase==2?1.:.41);
       ambient=.76+.24*smoothstep(-4.,28.,P.z);
    }else if(kind==9){
       emission=vec3(1.,.926,.827)*(phase==2?3.28:phase==1?1.84:.22);
    }else if(kind==10){
       vec2 p=vec2(P.x+P.y*.289,P.z)*vec2(1.92,1.18);
       float pick=fract(sin(dot(floor(p),vec2(13.1,52.4)))*114.73);
       vec2 xy=fract(p)-.5;
       base=mix(vec3(.034,.05,.096),mix(vec3(.028,.125,.26),vec3(.83,.061,.023),step(.57,pick)),step(.16,pick));
       if(pick>.78)base=pick>.946?vec3(.77):vec3(.92,.46,.045);
       if(length(xy-vec2(0.,.25))<.191)base=vec3(.52,.297,.179)*(.35+pick);
       base*=.49+.51*smoothstep(-.5,.2,xy.y);
    }else if(kind==11){
       emission=base*(phase==2?2.55:phase==1?.56:.05);
    }else if(kind==12){
       vec3 r=reflect(-v,vec3(0,0,1));
       float ripple=texture(grain,P.xy*vec2(.11,.75)+clockTime*.034).r;
       base=mix(base,atmosphere(r,false),.54)*(.61+.6*ripple);
    }else if(kind==13){
       vec3 neon=.57+.48*cos(vec3(5.1,2.3,.31)+P.z*.103+sin(P.x*.138+P.y*.113+clockTime*.5)*2.);
       emission=neon*neon*(phase==2?1.66:.56);base*=.2;
    }else if(kind==14||kind==15){
       vec2 g=fract(vec2(faceUV.x+P.z,faceUV.x-P.z)*.26);
       float metal=step(.915,max(g.x,g.y));
       base=mix(vec3(.056,.154,.23),vec3(.73,.81,.87),metal);
       if(kind==15)emission+=vec3(.437,.082,.99)*(.48+metal);
    }else if(kind==16||kind==17||kind==18){
       if(kind!=16){
          float h=local.x,w=abs(local.y);
          float foliage=texture(grain,P.xy*.087+P.z*.062).r;
          float shape=kind==18?(1.-h)*1.12+sin(56.*h)*.058:sqrt(max(0.,1.-sqr((h-.608)*2.51)))*.88;
          vec2 canopy=P.xy*.37+P.z*vec2(.174,-.308);
          vec4 leaves=texture(grain,canopy);
          float envelope=shape+.79*(foliage-.5)+.49*(leaves.r-.5)+.18*(leaves.g-.5);
          if(h<.2||w>envelope){
             if(w>.047||h>.54)discard;
             base=vec3(.114,.075,.053);
          }else{
             float clusters=smoothstep(.312,.64,.54*foliage+.46*leaves.r);
             base*=.26+clusters*.91+leaves.g*.225;
             base*=mix(vec3(.59,.78,.89),vec3(.99,.95,.85),clusters);
          }
          ambient=.42+.56*h;
       }
       diffuse=.69;
    }else if(kind>=20&&kind<=22){
       // Position-based UVs for the three braking-distance boards.
       vec2 tex=vec2(local.y*.5+.5,(float(kind-20)+1.-local.x)/4.);
       base=texture(signs,tex).rgb;
    }else if(kind==23){
       base=texture(signs,vec2(local.y*.5+.5,1.-local.x*.25)).rgb;
       emission=base*(phase==2?.67:.09);
    }
    float occ=depth<130.?shadowAt(P+n*.18):1.;
    vec3 direct=sunlight()*(.06+.76*diffuse);
    vec3 light=vec3(.238,.269,.34)*(.64+.63*up)+direct*occ;
    if(phase==2)light=vec3(.244,.327,.504)*(.62+.47*up)+.23*occ;
    return base*light*ambient+emission;
}
void main(){
 vec3 v=normalize(eye-P);
 vec3 n=normalize(N);
 if(dot(n,v)<0.)n=-n;
 vec3 c;
 if(isCar>.5)c=carPaint(n,v);
 else if(scene<0.){
    c=C*C*(.56+.47*max(0.,dot(n,sun)));
    c+=vec3(.22,.005,.003)*exp(-abs(P.z-1.35)*3.);
    if(P.z<.025){
       c*=.3+.7*smoothstep(.4,1.4,length(P.xy/vec2(2.9,1.55)));
       c+=vec3(.14,.16,.2)*pow(max(dot(n,normalize(v+sun)),0.),12.);
       c+=vec3(.033,.002,.003)*exp(-abs(P.x+P.y*.7+3.)*1.6);
       c*=contacts();
    }
    c*=1.-smoothstep(9.,27.,depth)*.68;
    if(C.r>.92)c+=C*.31;
 }else{
    if(kind<=5)c=trackSurface(v);
    else{
       c=objectLight(n,v);
       if(kind==255&&abs(n.z)>.86&&depth<48.)c*=contacts();
    }
    c=haze(c,depth,v);
 }
 frag=toFilm(c);
}
