#version 300 es
precision highp float;
in vec2 uv;
out vec4 field;
// Compute the seamless material atlas once, then filter in hardware at the projected footprint.
float rand(vec2 p){
 vec3 q=fract(p.xyx*vec3(.1031,.1030,.0973));
 q+=dot(q,q.yzx+33.33);
 return fract((q.x+q.y)*q.z);
}
float value(vec2 p,float period){
 vec2 i=floor(p),s=fract(p);
 s=s*s*(3.-2.*s);
 return mix(mix(rand(mod(i,period)),rand(mod(i+vec2(1,0),period)),s.x),
        mix(rand(mod(i+vec2(0,1),period)),rand(mod(i+vec2(1),period)),s.x),s.y);
}
float fbm(vec2 p){
 float a=.516,v=0.,size=8.;
 for(int i=0;i<5;i++){v+=a*value(p*size,size);size*=2.;a*=.5;}
 return v;
}
void main(){
 vec2 p=uv*92.,id=floor(p),st=fract(p);
 float near=2.,next=2.,tone=0.;
 for(int j=-1;j<=1;++j)for(int i=-1;i<=1;++i){
   vec2 d=vec2(i,j),q=mod(id+d,92.);
   vec2 xy=d+.09+.82*vec2(rand(q),rand(q+17.23))-st;
   float dist=dot(xy,xy);
   if(dist<near){next=near;near=dist;tone=rand(q+.73);}
   else next=min(dist,next);
 }
 float gravel=(.44+tone*.56)*(.42+.58*smoothstep(0.,.24,next-near));
 float grit=rand(floor(gl_FragCoord.xy));
 field=vec4(fbm(uv),mix(grit,value(uv*206.,206.),.35),gravel,fbm(uv.yx+.352));
}
