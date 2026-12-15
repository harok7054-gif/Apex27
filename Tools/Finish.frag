#version 300 es
precision highp float;
in vec3 P,N,C,local;
in float depth;
uniform vec3 eye;
uniform float scene;
uniform float isCar;
uniform vec4 contact[6];
uniform int shadowCount;
out vec4 frag;
float hash(vec2 p){
 vec3 t=fract(vec3(p.xyx)*.1031);
 t+=dot(t,t.yzx+33.33);
 return fract((t.x+t.y)*t.z);
}
float cloud(vec2 p){
 vec2 f=fract(p),b=floor(p);f=f*f*(3.-2.*f);
 return mix(mix(hash(b),hash(b+vec2(1,0)),f.x),mix(hash(b+vec2(0,1)),hash(b+1.),f.x),f.y);
}
// An analytic reflection environment keeps the garage light bars stationary as the camera moves.
vec3 environment(vec3 r,bool studio,bool night){
 float horizon=smoothstep(-.06,.14,r.z);
 if(studio){
   vec2 uv=r.xy/max(.14,r.z);
   float bars=smoothstep(.89,.99,cos(uv.x*8.8+uv.y*2.3));
   float rail=smoothstep(.98,1.,cos(uv.y*3.2-uv.x*.7));
   vec3 sky=vec3(.31,.39,.52)+vec3(2.6,2.8,3.)*(bars*.87+rail*.51);
   vec3 red=vec3(1.,.027,.043)*exp(-abs(r.z-.042)*35.);
   return mix(vec3(.043,.051,.073),sky,horizon)+red;
 }
 float bank=smoothstep(.13,.16,r.z)*(1.-smoothstep(.33,.39,r.z));
 vec3 sky=night?vec3(.064,.102,.24):mix(vec3(.93,.94,1.),vec3(.129,.41,.87),max(r.z,0.));
 if(scene==0.)sky=mix(vec3(1.18,.71,.42),sky,smoothstep(.1,.7,r.z));
 if(night)sky+=vec3(2.,2.3,2.7)*smoothstep(.966,.999,cos(27.*r.x+12.*r.y))*bank;
 return mix(vec3(.064,.074,.094),sky,horizon);
}
float shadows(){
 float q=0.;
 for(int i=0;i<6;++i){
   if(i>=shadowCount)break;
   vec4 car=contact[i];
   vec2 d=P.xy-car.xy;
   vec2 r=vec2(-car.w,car.z);
   vec2 xy=abs(vec2(dot(d,car.zw),dot(d,r)));
   vec2 u=max(xy-vec2(1.69,.5),vec2(0));
   float core=1.-smoothstep(.03,.58,dot(u,u));
   vec2 projected=d+vec2(.29,-.34);
   vec2 h=max(abs(vec2(dot(projected,car.zw),dot(projected,r)))-vec2(1.88,.64),vec2(0));
   q=max(q,.39*core+.34*(1.-smoothstep(.03,.56,dot(h,h))));
 }
 return 1.-q;
}
void main(){
 vec3 v=normalize(eye-P),n=normalize(N);
 if(dot(n,v)<0.)n=-n;
 bool studio=scene<-.5,night=scene==1.;
 vec3 sun=normalize(vec3(.41,-.54,.86));
 float diff=max(0.,dot(n,sun)),up=clamp(.45+.55*n.z,0.,1.);
 vec3 color=C*(.47+.19*up+.45*diff);
 if(night)color=C*(.39+.19*up+.32*diff)*vec3(.79,.9,1.14);
 if(isCar>.5){
   vec3 r=reflect(-v,n),h=normalize(sun+v);
   float nv=clamp(dot(n,v),0.,1.),nh=clamp(dot(n,h),0.,1.);
   float peak=max(C.r,max(C.g,C.b)),low=min(C.r,min(C.g,C.b));
   bool tyre=isCar>1.5 && length(local.xz)>.233 && peak<.23;
   bool composite=!tyre && peak<.218 && peak-low<.09;
   bool metal=peak>.33 && low>.3 && peak-low<.14;
   float rough=tyre?.73:composite?.41:metal?.29:.205;
   vec3 albedo=pow(C,vec3(2.2));
   vec3 f0=metal?albedo*.59:vec3(tyre?.019:composite?.03:.055);
   float grain=hash(floor(local.xy*530.+local.z*234.))-.5;
   if(composite){
      vec2 uv=vec2(local.x+local.y,local.z-local.x*.43)*365.;
      float weave=sin(uv.x+uv.y)*sin(uv.x-uv.y);
      albedo*=1.+weave*.22*(1.-smoothstep(2.,9.,depth));
   }
   if(tyre){
      float seam=sin(local.y*430.)*.024;
      albedo*=.84+grain*.19+seam;
   }
   // Schlick Fresnel, GGX distribution and Smith visibility for the direct highlight.
   float a2=rough*rough*rough*rough;
   float d=nh*nh*(a2-1.)+1.;
   float D=a2/(3.141593*d*d);
   float k=(rough+1.)*(rough+1.)*.125;
   vec3 F=f0+(1.-f0)*pow(1.-nv,5.);
   float G=diff/(diff*(1.-k)+k)*nv/(nv*(1.-k)+k);
   vec3 spec=D*G*f0/(4.*max(.03,diff*nv));
   vec3 L=night?vec3(.58,.68,1.12):scene==0.?vec3(1.1,.83,.63):vec3(1.04,1.02,1.);
   vec3 lit=albedo*(vec3(.19,.214,.27)+.29*up+L*(.65*diff));
   lit+=L*spec*diff*.66;
   vec3 env=environment(r,studio,night);
   lit+=env*F*(1.-rough)*.79;
   if(!tyre&&!composite)lit+=albedo*env*(.19+.05*grain)+vec3(.5)*pow(nh,410.);
   if(C.r>.89&&C.g<.19&&local.x< -2.31)lit+=vec3(.66,.011,.002);
   if(isCar<1.5)lit*=.57+.43*smoothstep(.02,.55,local.z);
   color=pow(max(vec3(0),lit/(1.+.26*lit)),vec3(.454545));
   if(isCar<1.5&&local.z<.025)color=C*.41;
 }else if(studio){
   color+=vec3(.18,.015,.021)*exp(-abs(P.z-1.35)*2.);
   if(P.z<.025){
     float radius=length(P.xy/vec2(2.9,1.55));
     color*=.38+.62*smoothstep(.4,1.35,radius);
     color+=vec3(.148,.17,.215)*pow(max(dot(n,normalize(v+sun)),0.),10.);
     color+=vec3(.11,.005,.012)*exp(-abs(P.x+P.y*.7+3.)*1.6);
     color+=vec3(hash(floor(P.xy*124.))-.5)*.025;
     color*=shadows();
   }
   color*=1.-smoothstep(8.,24.,depth)*.7;
   if(C.r>.93)color+=C*.25;
 }else{
   float flatness=smoothstep(.91,1.,n.z);
   float fade=1.-smoothstep(16.,115.,depth);
   if(flatness>.4&&depth<130.){
     color+=vec3(hash(floor(P.xy*118.))-.5)*.078*flatness*fade;
     if(C.b<.36&&C.r>.21){
        float variation=cloud(P.xy*1.08)*.102+cloud(P.xy*.14)*.13;
        color*=.881+variation;
        color+=vec3(.068,.082,.104)*pow(1.-max(0.,dot(v,n)),4.);
     }
     color*=shadows();
   }
   if(night&&C.r>.86)color+=C*.4;
   if(night)color+=.08*(.5+.5*cos((P.x+P.y)*.09))*flatness;
   if(scene==0.)color*=vec3(1.08,.97,.89);
   vec3 haze=night?vec3(.16,.22,.35):scene==0.?vec3(.96,.72,.51):vec3(.80,.87,.93);
   color=mix(color,haze,1.-exp(-max(depth-42.,0.)*(night?.0025:.00165)));
 }
 frag=vec4(color,1.);
}
