#version 300 es
precision highp float;
layout(location=0) in vec3 aPos;
layout(location=1) in vec3 aNorm;
layout(location=2) in vec4 aCol;
uniform vec3 eye,origin;
uniform mat3 view,model;
uniform vec2 lens;
out vec3 P,N,C,local;
out float depth;
flat out int kind;
void main(){
 kind=int(aCol.a*255.+.5);
 bool strip=(kind<=7||kind==17||kind==18||(kind>=20&&kind<=23));
 local=strip?aNorm:aPos;
 P=origin+model*aPos;N=strip?vec3(0.,0.,1.):model*aNorm;C=aCol.rgb;
 vec3 cam=(P-eye)*view;depth=cam.z;
 gl_Position=vec4(lens*cam.xy,1.00006*cam.z-.105,cam.z);
}
