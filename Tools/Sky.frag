#version 300 es
precision highp float;
in vec2 uv;
uniform mat3 view;
uniform vec2 lens;
out vec4 frag;
/*AIR*/
void main(){
 vec3 ray=normalize(view*vec3((uv*2.-1.)/lens,1.));
 vec3 c=atmosphere(ray,true);
 vec2 d=normalize(ray.xy+vec2(.00001,0.));
 float h=ray.z;
 if(h<.46){
    // Three radially continuous silhouettes. The closest layer carries a broken treeline.
    vec2 p=d*.64+vec2(.134*climate.w,-.219*climate.w);
    vec4 ridges=textureLod(grain,p,0.);
    float ridge=climate.x*(.31+.61*ridges.r+.35*ridges.a+.075*ridges.g);
    float valley=climate.x*(.18+.56*ridges.a+.11*ridges.b);
    vec3 light=phase==2?vec3(.018,.027,.047):phase==1?vec3(.182,.115,.127):vec3(.116,.23,.268);
    vec3 farAir=fogColor();
    if(phase!=2)farAir+=sunlight()*.55*pow(max(0.,dot(ray,sun)),12.);
    c=mix(c,mix(light,farAir,.68),1.-smoothstep(ridge-.002,ridge+.001,h));
    c=mix(c,mix(light,farAir,.38),1.-smoothstep(valley-.002,valley+.001,h));
    float trees=.009+climate.z*(.008+.044*ridges.r+.022*ridges.g);
    c=mix(c,mix(light*vec3(.43,.65,.44),farAir,.15),1.-smoothstep(trees-.001,trees+.001,h));
    if(climate.y>.001){
      float bearing=atan(d.y,d.x)*29.2845+climate.w;
      float key=floor(bearing);
      float tower=climate.y*(.10+.82*fract(sin(key*13.51)*811.21));
      if(h<tower&&fract(bearing)<.945){
        vec3 skyline=mix(light,farAir,.41);
        if(phase==2&&fract(h*272.)>.61&&fract(bearing*6.)>.38)
           skyline+=vec3(.46,.276,.101)*step(.53,fract(sin(key+floor(h*272.))*86.));
        c=skyline;
      }
    }
 }
 frag=toFilm(c);
}
