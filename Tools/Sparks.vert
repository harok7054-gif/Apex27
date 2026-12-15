#version 300 es
precision highp float;
uniform mat3 model,view;
uniform vec3 centre,eye;
uniform float clockTime,speed,braking;
uniform vec2 lens;
out float heat;
void main(){
 int id=gl_VertexID/6,idx=gl_VertexID%6;
 float seed=fract(sin(float(id)*53.12+1.1)*1352.11);
 float t=fract(clockTime*(2.8+seed)+seed*6.);
 float side=fract(seed*97.)-.5;
 float endPoint=float(idx==1||idx==2||idx==4);
 float q=max(0.,t-.085*endPoint);
 float y=side*(1.22+q*1.46);
 float z=.097+abs(sin(q*6.2))*(.09+.19*seed);
 vec3 loc=vec3(-1.81-q*(2.55+.038*speed),y,z);
 loc.z+=(idx==0||idx==1||idx==3?-.012:.012);
 vec3 p=(centre+model*loc-eye)*view;
 gl_Position=vec4(lens*p.xy,p.z*1.00006-.105,p.z);
 heat=(1.-q)*(1.-.85*endPoint)*step(seed,.54+.45*braking);
}
