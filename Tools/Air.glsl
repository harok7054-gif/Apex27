uniform sampler2D grain;
uniform vec3 sun;
uniform vec4 climate;
uniform int phase;
uniform float strength,clockTime;
vec3 fogColor(){
 return phase==2?vec3(.061,.088,.154):phase==1?vec3(.95,.50,.265):vec3(.598,.764,.905);
}
vec3 sunlight(){
 return phase==2?vec3(.58,.74,1.15):phase==1?vec3(1.48,.815,.465):vec3(1.11,1.055,.96);
}
vec3 atmosphere(vec3 d,bool backdrop){
 float h=max(0.,d.z),s=clamp(dot(sun,d),0.,1.);
 vec3 zenith=phase==2?vec3(.003,.006,.022):phase==1?vec3(.033,.093,.22):vec3(.034,.184,.49);
 vec3 col=mix(fogColor(),zenith,1.-exp(-h*(phase==1?5.7:4.8)));
 if(phase==1)col+=vec3(.38,.096,.026)*exp(-abs(h-.09)*15.);
 if(backdrop){
   vec2 p=d.xy/(h+.095)*.088+vec2(.072*climate.w,0.);
   vec4 tex=textureLod(grain,p,.65);
   float clouds=smoothstep(.39,.685,tex.r*.63+tex.a*.37+(textureLod(grain,p*2.61,1.).r-.5)*.24);
   vec3 cv=phase==2?vec3(.035,.044,.087):phase==1?mix(vec3(.32,.219,.29),vec3(1.44,.718,.318),s):vec3(.97,1.,1.12);
   col=mix(col,cv,clouds*.88*smoothstep(.015,.17,h));
   if(phase==2)col+=smoothstep(.969,.996,textureLod(grain,d.xy*1.9,0.).g)*.28*smoothstep(.08,.26,h);
 }
 if(phase!=2){
    col+=sunlight()*(pow(s,9.)*.138+pow(s,96.)*.38+pow(s,800.)*.85);
    col+=vec3(3.7,3.12,2.34)*smoothstep(.99976,.99996,s);
 }else col+=vec3(.081,.112,.218)*pow(s,47.);
 return col;
}
vec3 haze(vec3 c,float dist,vec3 v){
 float fog=1.-exp(-max(dist-16.,0.)*(phase==2?.0032:phase==1?.0025:.00195)*(.55+.45*strength));
 vec3 air=fogColor();
 if(phase!=2)air+=sunlight()*pow(max(0.,dot(sun,-v)),12.)*.42;
 return mix(c,air,clamp(fog,0.,1.));
}
// Linear lighting stored as square-root RGB in an RGBA8 target, range [0,4].
vec4 toFilm(vec3 c){return vec4(sqrt(max(c,vec3(0.)))*.5,1.);}
