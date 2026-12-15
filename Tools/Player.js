'use strict';
(()=>{
const el=id=>document.getElementById(id), world=el('world'),ui=el('ui'),ctx=ui.getContext('2d');
const gameBits='WASM_DATA';
const read64=s=>Uint8Array.from(atob(s),c=>c.charCodeAt(0));
const decoder=new TextDecoder(), encoder=new TextEncoder();
let w,ram,dx=0,dy=0,scale=1,rx=1,ry=1,state,tilt=0,neutral=null;
let last=performance.now(),audio,engine=[],master,started=false,orientationReady=false;
let renderScale=1,slowFrames=0,stableFrames=0;
const mobile=matchMedia('(pointer:coarse)').matches||navigator.maxTouchPoints>0;
let keys=new Set(),pressed=new Map();
function fail(err){el('err').style.display='grid';el('err').textContent='APEX 27\n'+(err.message||err);console.error(err);}
function resize(){
 const width=innerWidth,height=innerHeight;
 scale=Math.min(width/1360,height/768);dx=(width-scale*1360)/2;dy=(height-scale*768)/2;
 const d=Math.min(devicePixelRatio||1,2),res=Math.min(d,Math.min(2060/width,1300/height));
 world.width=Math.max(1,Math.round(width*res*renderScale));world.height=Math.max(1,Math.round(height*res*renderScale));
 ui.width=Math.round(width*d);ui.height=Math.round(height*d);
 rx=ui.width/width;ry=ui.height/height;
 ctx.textBaseline='middle';ctx.lineCap='round';ctx.lineJoin='round';
}
function str(ptr){let i=ptr;while(ram[i]&&i-ptr<255)i++;return decoder.decode(ram.subarray(ptr,i));}
const palette=new Map();
function color(n){let c=palette.get(n);if(!c){c='#'+n.toString(16).padStart(6,'0');palette.set(n,c);}return c;}
const env={sine:Math.sin,cosine:Math.cos,angleOf:Math.atan2,
 uiBox(x,y,b,h,c,a){ctx.globalAlpha=a;ctx.fillStyle=color(c);ctx.fillRect(x,y,b,h);},
 uiLine(x,y,b,d,width,c,a){ctx.globalAlpha=a;ctx.strokeStyle=color(c);ctx.lineWidth=width;ctx.beginPath();ctx.moveTo(x,y);ctx.lineTo(b,d);ctx.stroke();},
 uiText(ptr,x,y,size,c,align,style,max){
  let text=str(ptr);
  ctx.globalAlpha=1;ctx.fillStyle=color(c);
  ctx.textAlign=['left','center','right'][align];
  ctx.font=(style===2?'italic 900 ':style===3?'bold ':style===1?'800 ':'600 ')+size+'px '+(style===3?'Consolas,monospace':style===2?'"Arial Black",Arial,sans-serif':'"Segoe UI",Arial,sans-serif');
  ctx.fillText(text,x,y+size*.015,max||1850);
 }};
const vs=`#version 300 es
precision highp float;
layout(location=0) in vec3 aPos;
layout(location=1) in vec3 aNorm;
layout(location=2) in vec4 aCol;
uniform vec3 eye;
uniform mat3 view;
uniform mat3 model;
uniform vec3 origin;
uniform vec2 lens;
out vec3 P,N,C;
out float depth;
void main(){
 P=origin+model*aPos; N=model*aNorm; C=aCol.rgb;
 vec3 cam=(P-eye)*view;
 depth=cam.z;
 gl_Position=vec4(lens*cam.xy,1.00006*cam.z-.105,cam.z);
}
`;
const fs=`#version 300 es
precision highp float;
in vec3 P,N,C;
in float depth;
uniform vec3 eye;
uniform float scene;
uniform float isCar;
out vec4 frag;
float hash(vec2 p){
 vec3 t=fract(vec3(p.xyx)*.1031);
 t+=dot(t,t.yzx+33.33);
 return fract((t.x+t.y)*t.z);
}
void main(){
 vec3 v=normalize(eye-P);
 vec3 n=normalize(N);
 n=dot(n,v)<0.?-n:n;
 bool studio=scene<-.5;
 bool night=scene==1.;
 vec3 sun=normalize(vec3(.41,-.54,.86));
 float diff=max(0.,dot(n,sun)),up=clamp(.45+.55*n.z,0.,1.);
 vec3 albedo=C;
 vec3 color=albedo*(.53+.20*up+.38*diff);
 if(!studio&&night)color=albedo*(.47+.21*up+.32*diff)*vec3(.84,.92,1.18);
 if(isCar>.5){
   vec3 reflection=reflect(-v,n);
   float rim=pow(1.-abs(dot(n,v)),3.);
   float shine=pow(max(0.,dot(n,normalize(sun+v))),40.);
   float strips=smoothstep(.88,.98,cos(reflection.x*12.+reflection.y*3.))*.23;
   float lum=max(C.r,max(C.g,C.b));
   color=albedo*(.6+.42*up+.23*diff);
   float reflective=smoothstep(.15,.45,lum);
   color+=vec3(.91,.96,1.)*(shine*.48+rim*.19+(studio?strips:0.)*max(reflection.z,0.))*(.35+.65*reflective);
   color+=.09*vec3(.75,.85,1.)*max(reflection.z,0.);
   if(studio&&P.z<.025)color=albedo*.49;
 }else if(studio){
   float glow=exp(-abs(P.z-1.35)*2.);
   color+=vec3(.16,.012,.016)*glow;
   if(P.z<.025){
     float d=length(P.xy/vec2(2.9,1.55));
     color*=.32+.68*smoothstep(.4,1.35,d);
     color+=vec3(.148,.17,.215)*pow(max(dot(n,normalize(v+sun)),0.),10.);
     color+=vec3(.11,.005,.012)*exp(-abs(P.x+P.y*.7+3.)*1.6);
     color+=vec3(hash(floor(P.xy*124.))-.5)*.025;
   }
   color*=1.-smoothstep(8.,24.,depth)*.7;
   if(C.r>.93)color+=C*.25;
 }else{
   float flatness=smoothstep(.91,1.,n.z);
   float fade=1.-smoothstep(20.,180.,depth);
   color+=vec3(hash(floor(P.xy*118.))-.5)*.065*flatness*fade;
   if(night&&C.r>.86)color+=C*.4;
   if(night)color+=.08*(.5+.5*cos((P.x+P.y)*.09))*flatness;
   vec3 haze=night?vec3(.16,.22,.35):scene==0.?vec3(.96,.72,.51):vec3(.80,.87,.93);
   color=mix(color,haze,1.-exp(-max(depth-42.,0.)*(night?.0025:.00165)));
 }
 frag=vec4(color,1.);
}
`;
function graphics(){
 const gl=world.getContext('webgl2',{antialias:true,alpha:true,powerPreference:'high-performance'});
 if(!gl)throw Error('WebGL 2 초기화 실패. 브라우저의 그래픽 가속을 켠 뒤 다시 열어 주세요.');
 const program=gl.createProgram();
 for(const [type,src] of [[gl.VERTEX_SHADER,vs],[gl.FRAGMENT_SHADER,fs]]){
   const s=gl.createShader(type);gl.shaderSource(s,src);gl.compileShader(s);
   if(!gl.getShaderParameter(s,gl.COMPILE_STATUS))throw Error(gl.getShaderInfoLog(s));
   gl.attachShader(program,s);
 }
 gl.linkProgram(program);if(!gl.getProgramParameter(program,gl.LINK_STATUS))throw Error(gl.getProgramInfoLog(program));
 gl.useProgram(program);gl.enable(gl.DEPTH_TEST);gl.depthFunc(gl.LEQUAL);
 const loc={};for(const n of ['eye','view','model','origin','lens','isCar','scene'])loc[n]=gl.getUniformLocation(program,n);
 const unit=p=>{const d=Math.hypot(...p)||1;return p.map(x=>x/d);};
 const identity=[1,0,0,0,1,0,0,0,1];
 const models=new Map();
 function geometry(type,id=0,tyre=0,detail=0){
   const count=w.makeMesh(type,id,tyre,detail);
   if(count>850000||!count)throw Error('Mesh capacity: '+count);
   const buffer=gl.createBuffer(),vao=gl.createVertexArray();gl.bindVertexArray(vao);
   gl.bindBuffer(gl.ARRAY_BUFFER,buffer);gl.bufferData(gl.ARRAY_BUFFER,ram.subarray(w.mesh(),w.mesh()+28*count),gl.STATIC_DRAW);
   for(let i=0;i<3;i++){
    gl.enableVertexAttribArray(i);
    gl.vertexAttribPointer(i,i===2?4:3,i===2?gl.UNSIGNED_BYTE:gl.FLOAT,i===2,28,12*i);
   }
   if(type!==1)return {vao,buffer,count};
   // Group triangles once. Mobile devices only submit the nearby visible parts of the track.
   const bins=new Map(),pos=new Float32Array(w.memory.buffer,w.mesh(),count*7);
   for(let i=0;i<count;i+=3){
      const x=Math.floor(pos[i*7]/96),y=Math.floor(pos[i*7+1]/96);
      const key=x*16384+y;
      let b=bins.get(key);
      if(!b){b={x:x*96+48,y:y*96+48,indices:[],r:0};bins.set(key,b);}
      for(let j=i;j<i+3;j++){
         const dx=pos[j*7]-b.x,dy=pos[j*7+1]-b.y;
         b.r=Math.max(b.r,dx*dx+dy*dy);b.indices.push(j);
      }
   }
   const chunks=[],indices=new Uint32Array(count);
   let offset=0;
   for(const b of bins.values()){
      indices.set(b.indices,offset);
      chunks.push({x:b.x,y:b.y,r:Math.sqrt(b.r)+8,start:offset*4,length:b.indices.length});
      offset+=b.indices.length;
   }
   const index=gl.createBuffer();gl.bindBuffer(gl.ELEMENT_ARRAY_BUFFER,index);
   gl.bufferData(gl.ELEMENT_ARRAY_BUFFER,indices,gl.STATIC_DRAW);
   return {vao,buffer,count,index,chunks};
 }
 function draw(m,eye,f,r,lens){
    gl.bindVertexArray(m.vao);
    if(!m.chunks){gl.drawArrays(gl.TRIANGLES,0,m.count);return;}
    for(const b of m.chunks){
       const x=b.x-eye[0],y=b.y-eye[1],forward=x*f[0]+y*f[1],lateral=x*r[0]+y*r[1];
       if(forward< -b.r-30||forward>1200+b.r||Math.abs(lateral)*lens>forward+b.r*(1+lens)+50)continue;
       gl.drawElements(gl.TRIANGLES,b.length,gl.UNSIGNED_INT,b.start);
    }
 }
 function dispose(m){if(m){gl.deleteBuffer(m.buffer);if(m.index)gl.deleteBuffer(m.index);gl.deleteVertexArray(m.vao);}}
 let prev=-99,track=null;
 return (data)=>{
   const key=data[7],scene=key<0?-1:data[8];
   if(prev!==key){
     dispose(track);track=geometry(key<0?0:1);
     for(const item of models.values())dispose(item);
     models.clear();prev=key;
     world.style.background=scene===1?'linear-gradient(#080e23,#273854 47%,#151c27)':scene===0?'linear-gradient(#1d3857,#aa8c8d 29%,#f9c18d 49%,#935c42)':
      'linear-gradient(#265888,#83b6e2 25%,#d7e3ec 49%,#536953)';
   }
   gl.viewport(0,0,world.width,world.height);gl.clearColor(0,0,0,0);gl.clear(gl.COLOR_BUFFER_BIT|gl.DEPTH_BUFFER_BIT);
   const eye=data.subarray(0,3);
   const f=unit(Array.from(data.subarray(3,6),(x,i)=>x-eye[i])),r=unit([-f[1],f[0],0]);
   const u=[-f[2]*r[1],f[2]*r[0],f[0]*r[1]-f[1]*r[0]];
   gl.uniform3fv(loc.eye,eye);gl.uniformMatrix3fv(loc.view,false,[...r,...u,...f]);
   const lens=1/Math.tan(data[6]*Math.PI/360)*Math.min(1,1360/768*innerHeight/innerWidth);
   gl.uniform2f(loc.lens,lens,lens*world.width/world.height);
   gl.uniform1f(loc.scene,scene);gl.uniform1f(loc.isCar,0);gl.uniform3f(loc.origin,0,0,0);
   gl.uniformMatrix3fv(loc.model,false,identity);draw(track,eye,f,r,lens);gl.uniform1f(loc.isCar,1);
   for(let j=0;j<data[9];j++){
      let i=40+j*16,p=data.subarray(i,i+3);
      if(j>0&&(Math.hypot(p[0]-eye[0],p[1]-eye[1])>540||(p[0]-eye[0])*f[0]+(p[1]-eye[1])*f[1]<-4))continue;
      let id=data[i+12],compound=data[i+13],k=id*10+compound+(j===0?500:0);
      if(!models.has(k))models.set(k,geometry(2,id,compound,j===0?1:0));
      gl.uniform3fv(loc.origin,p);gl.uniformMatrix3fv(loc.model,false,data.subarray(i+3,i+12));
      draw(models.get(k));
   }
   for(let slot=0;slot<4;++slot){
      let i=40+22*16+slot*12,k=1000+slot*3+data[53];
      if(!models.has(k))models.set(k,geometry(3,slot,data[53],1));
      gl.uniform3fv(loc.origin,data.subarray(i,i+3));
      gl.uniformMatrix3fv(loc.model,false,data.subarray(i+3,i+12));draw(models.get(k));
   }
 };
}
function load(){
 let mask=0;
 try{
   for(let i=0;i<2;++i){
    const s=localStorage.getItem('apex27.v3.'+i);if(s===null)continue;
    mask|=1<<i;
    try{const v=read64(s);if(v.length===w.bytes())ram.set(v,w.slot(i));}catch(e){}
   }
 }catch(e){mask=0;}
 w.initGame(mask,mobile?1:0);
}
function store(){
 const p=w.pending();if(!p)return;
 try{
   let part=ram.subarray(p,p+w.bytes()),s=btoa(String.fromCharCode(...part));
   let k='apex27.v3.'+(part[8]&1);
   localStorage.setItem(k,s);
   w.stored(localStorage.getItem(k)===s?1:0);
 }catch(e){w.stored(0);}
}
function sound(){
 if(started)return;
 started=true;
 try{
  audio=new (window.AudioContext||window.webkitAudioContext)();
  master=audio.createGain();master.gain.value=0;master.connect(audio.destination);
  for(const [mult,type,amp] of [[.5,'triangle',.26],[1,'sawtooth',.19],[1.5,'triangle',.25],[3,'sine',.08]]){
   let s=audio.createOscillator(),g=audio.createGain();s.type=type;g.gain.value=amp;
   s.connect(g);g.connect(master);s.start();engine.push([s,mult]);
  }
 }catch(e){master=null;}
}
function audioUpdate(v){
 if(!master)return;
 const now=audio.currentTime;
 master.gain.setTargetAtTime(v[10]===1&&v[11]?(v[14]?.157:.105):0,now,.045);
 for(const [s,m] of engine)s.frequency.setTargetAtTime(Math.max(85,v[12]/20)*m,now,.032);
}
let messageTimer;
function message(t){
 const box=el('tip');box.textContent=t;box.style.display='block';clearTimeout(messageTimer);
 messageTimer=setTimeout(()=>box.style.display='none',3400);
}
function sensor(){
 if(orientationReady)return;
 let eventCount=0;
 function listen(){
  orientationReady=true;
  window.addEventListener('deviceorientation',e=>{
    if(e.beta==null||e.gamma==null)return;
    const a=screen.orientation?.angle??window.orientation??0;
    const sample=Math.abs(a)===90?e.beta*Math.sign(a):e.gamma;
    if(neutral===null)neutral=sample;
    tilt=Math.max(-1,Math.min(1,(sample-neutral)/24));eventCount++;
  });
  setTimeout(()=>{if(!eventCount)message('기울기 센서 미감지 · 화살표로 조향 가능');},2000);
 }
 if(typeof DeviceOrientationEvent==='undefined'){message('기울기 센서 미지원 · 화살표 사용');return;}
 if(typeof DeviceOrientationEvent.requestPermission==='function')
  DeviceOrientationEvent.requestPermission().then(a=>a==='granted'?listen():message('기울기 권한이 필요합니다')).catch(()=>message('센서 권한을 확인하세요'));
 else listen();
}
function afterAction(){
 if(w.shouldCalibrate()){neutral=null;tilt=0;}
 if(w.currentNick()&&!el('editor').open){
   el('nick').value=str(w.currentNick());el('editor').showModal();el('nick').select();
 }
 let v=readState(0);
 if(v[16]===2&&mobile)sensor();
 store();
}
function readState(dt){
 const key=(...names)=>Number(names.some(s=>keys.has(s)));
 const p=w.frame(dt,key('ArrowRight','KeyD')-key('ArrowLeft','KeyA'),key('ArrowUp','KeyW'),key('ArrowDown','KeyS'),key('Space','ShiftLeft'),tilt);
 return new Float32Array(w.memory.buffer,p,40+22*16+48);
}
function events(){
 addEventListener('resize',resize);
 addEventListener('keydown',e=>{
    if(el('editor').open)return;
    if(['Space','ArrowUp','ArrowDown','ArrowLeft','ArrowRight'].includes(e.code))e.preventDefault();
    if(e.repeat)return;
    sound();keys.add(e.code);w.keyboard(e.keyCode);afterAction();
 });
 addEventListener('keyup',e=>keys.delete(e.code));
 const coords=e=>[(e.clientX-dx)/scale,(e.clientY-dy)/scale];
 ui.onpointerdown=e=>{
    sound();const [x,y]=coords(e);ui.setPointerCapture(e.pointerId);
    if(w.hover(x,y))w.tap(Math.round(x),Math.round(y));
    else if(state[10]===1){
       const available=[0,1,2,3,4,5,6,7,8,9].find(i=>![...pressed.values()].includes(i));
       if(available!==undefined){pressed.set(e.pointerId,available);w.touchAt(available,x,y,1);}
    }
    afterAction();
 };
 ui.onpointermove=e=>{
    const [x,y]=coords(e),over=w.hover(x,y);
    ui.style.cursor=over?'pointer':'default';
    if(pressed.has(e.pointerId))w.touchAt(pressed.get(e.pointerId),x,y,1);
 };
 ui.onpointerup=ui.onpointercancel=ui.onlostpointercapture=e=>{
    if(pressed.has(e.pointerId)){w.touchAt(pressed.get(e.pointerId),0,0,0);pressed.delete(e.pointerId);}
 };
 function suspend(){
   keys.clear();pressed.clear();for(let i=0;i<10;i++)w.touchAt(i,0,0,0);
   if(state&&state[10]===1)w.call(9);
   if(master)master.gain.value=0;
   last=performance.now();store();
 }
 window.addEventListener('blur',suspend);
 document.addEventListener('visibilitychange',()=>{if(document.hidden)suspend();last=performance.now();});
 el('entry').onsubmit=e=>{
   e.preventDefault();const bytes=encoder.encode(el('nick').value.trim());
   if(!bytes.length||bytes.length>31){el('nick').setCustomValidity('한글 10자 또는 영문 20자 이내로 입력하세요.');el('nick').reportValidity();return;}
   const p=w.nick();ram.set(bytes,p);ram[p+bytes.length]=0;w.setNick(1);el('editor').close();store();
 };
 el('nick').oninput=()=>el('nick').setCustomValidity('');
 el('cancel').onclick=()=>{w.setNick(0);el('editor').close();};
 el('editor').oncancel=()=>w.setNick(0);
 world.addEventListener('webglcontextlost',e=>{e.preventDefault();suspend();message('그래픽 복구 중');});
 world.addEventListener('webglcontextrestored',()=>location.reload());
}
try{
 resize();w=new WebAssembly.Instance(new WebAssembly.Module(read64(gameBits)),{env}).exports;
 w.__wasm_call_ctors();ram=new Uint8Array(w.memory.buffer);load();const render=graphics();events();
 function loop(time){
  try{
    let dt=Math.min(.5,Math.max(0,(time-last)/1000));last=time;
    if(state&&state[10]===1){
       slowFrames=dt>.047?slowFrames+1:0;stableFrames=dt<.022?stableFrames+1:0;
       if(slowFrames>15&&renderScale>.65){renderScale=Math.max(.62,renderScale-.13);slowFrames=0;resize();}
       if(stableFrames>240&&renderScale<1){renderScale=Math.min(1,renderScale+.10);stableFrames=0;resize();}
    }else if(renderScale!==1){renderScale=1;resize();}
    state=readState(dt);store();audioUpdate(state);
    render(state);
    ctx.setTransform(1,0,0,1,0,0);ctx.clearRect(0,0,ui.width,ui.height);
    ctx.setTransform(rx*scale,0,0,ry*scale,dx*rx,dy*ry);
    w.menuDraw();
    requestAnimationFrame(loop);
  }catch(e){fail(e);}
 }
 loop(performance.now());
}catch(e){fail(e);}
})();
