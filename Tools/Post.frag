#version 300 es
precision highp float;
in vec2 uv;
uniform sampler2D picture,flare;
uniform vec2 texel;
uniform float speed,strength,clockTime;
uniform int mode;
out vec4 frag;
vec3 aces(vec3 x){
 return clamp((x*(2.51*x+.03))/(x*(2.43*x+.59)+.14),0.,1.);
}
vec3 bright(vec2 p){
 vec3 c=texture(picture,p).rgb;
 float lum=max(max(c.r,c.g),c.b);
 return c*smoothstep(.457,.718,lum);
}
vec3 gaussian(vec2 d){
 vec3 c=texture(picture,uv).rgb*.22703;
 c+=(texture(picture,uv+1.3846*d).rgb+texture(picture,uv-1.3846*d).rgb)*.316216;
 c+=(texture(picture,uv+3.2308*d).rgb+texture(picture,uv-3.2308*d).rgb)*.07027;
 return c;
}
void main(){
 if(mode==0){
    vec2 t=texel;
    vec3 a=bright(uv+t)+bright(uv-t)+bright(uv+vec2(-t.x,t.y))+bright(uv+vec2(t.x,-t.y));
    frag=vec4(a*.25,1.);return;
 }
 if(mode==1){frag=vec4(gaussian(vec2(texel.x,0.)),1.);return;}
 if(mode==2){frag=vec4(gaussian(vec2(0.,texel.y)),1.);return;}
 vec3 c=texture(picture,uv).rgb;
 vec2 q=uv-.5;
 float rad=dot(q,q);
 float edge=smoothstep(.09,.345,rad)*smoothstep(42.,83.,speed)*strength;
 if(edge>.002){
   vec2 drift=q*.015*edge;
   vec3 sum=texture(picture,uv+drift).rgb+texture(picture,uv-drift).rgb+texture(picture,uv-2.*drift).rgb;
   c=mix(c,sum/3.,min(.62,edge*.51));
   float wedge=atan(q.y,q.x)*83.4;
   float flicker=fract(sin(floor(wedge))*173.7+clockTime*3.7);
   c+=smoothstep(.952,.997,fract(wedge))*smoothstep(.73,.93,flicker)*.041*edge;
 }
 // A compact directional edge resolve, independent of the HUD canvas.
 vec3 d=abs(dFdx(c))+abs(dFdy(c));
 if(max(max(d.r,d.g),d.b)>.117){
   vec2 a=vec2(texel.x*.58,0.),b=vec2(0.,texel.y*.58);
   vec3 aa=texture(picture,uv+a).rgb+texture(picture,uv-a).rgb+texture(picture,uv+b).rgb+texture(picture,uv-b).rgb;
   c=mix(c,aa*.25,.44);
 }
 vec3 hdr=c*c*4.;
 if(mode==3)hdr+=texture(flare,uv).rgb*.295*strength;
 hdr*=1.-min(.36,.58*rad*strength);
 vec3 mapped=aces(hdr*.86);
 vec3 base=hdr/(1.+hdr*.66);
 vec3 outRGB=mix(base,mapped,min(1.,strength));
 frag=vec4(sqrt(max(outRGB,vec3(0.))),1.);
}
