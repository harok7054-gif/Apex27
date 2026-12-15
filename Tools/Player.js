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
const params=new URLSearchParams(location.search);
const lang=(ko,en)=>w.locale()?ko:en;
function localize(changed=false){
 if(changed&&params.has('lang')&&location.protocol.startsWith('http')){
   const url=new URL(location.href);
   url.searchParams.set('lang',w.locale()?'ko':'en');
   try{history.replaceState(null,'',url);}catch{}
 }
 document.documentElement.lang=w.locale()?'ko':'en';
 ui.setAttribute('aria-label',lang('APEX 27 레이싱 게임','APEX 27 racing game'));
 el('nameTitle').textContent=lang('타임어택 닉네임','Time attack nickname');
 el('nameSubmit').textContent=lang('적용','Apply');el('cancel').textContent=lang('취소','Cancel');
 el('rotate').textContent='APEX 27\n'+lang('가로로 돌려 주세요','Rotate your phone to landscape');
}
 /*ROOM*/
 /*ONLINE*/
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
out vec3 P,N,C,local;
out float depth;
void main(){
 local=aPos;P=origin+model*aPos; N=model*aNorm; C=aCol.rgb;
 vec3 cam=(P-eye)*view;
 depth=cam.z;
 gl_Position=vec4(lens*cam.xy,1.00006*cam.z-.105,cam.z);
}
`;
const fs=`/*FINISH*/`;
// Weld normals only across shallow edges of the same material. Creases stay crisp.
function smoothNormals(count){
 const f=new Float32Array(w.memory.buffer,w.mesh(),count*7),source=f.slice();
 const colors=new Uint32Array(w.memory.buffer,w.mesh(),count*7);
 const groups=new Map(),next=new Int32Array(count);
 for(let i=0;i<count;i++){
   const p=i*7;
   const id=(Math.round(f[p]*8000)*65536+Math.round(f[p+1]*8000))*65536+Math.round(f[p+2]*8000);
   next[i]=groups.get(id)??-1;groups.set(id,i);
 }
 for(const start of groups.values())for(let i=start;i>=0;i=next[i]){
   const p=i*7+3;
   let x=0,y=0,z=0;
   for(let j=start;j>=0;j=next[j]){
      const q=j*7+3;
      if(colors[p+3]!==colors[q+3]||source[p]*source[q]+source[p+1]*source[q+1]+source[p+2]*source[q+2]<.69)continue;
      x+=source[q];y+=source[q+1];z+=source[q+2];
   }
   const d=Math.sqrt(x*x+y*y+z*z)||1;
   f[p]=x/d;f[p+1]=y/d;f[p+2]=z/d;
 }
}
function graphics(){
 const gl=world.getContext('webgl2',{antialias:true,alpha:true,powerPreference:'high-performance'});
 if(!gl)throw Error(lang('WebGL 2 초기화 실패. 브라우저의 그래픽 가속을 켠 뒤 다시 열어 주세요.','WebGL 2 is unavailable. Enable hardware acceleration and reload.'));
 const program=gl.createProgram();
 for(const [type,src] of [[gl.VERTEX_SHADER,vs],[gl.FRAGMENT_SHADER,fs]]){
   const s=gl.createShader(type);gl.shaderSource(s,src);gl.compileShader(s);
   if(!gl.getShaderParameter(s,gl.COMPILE_STATUS))throw Error(gl.getShaderInfoLog(s));
   gl.attachShader(program,s);
 }
 gl.linkProgram(program);if(!gl.getProgramParameter(program,gl.LINK_STATUS))throw Error(gl.getProgramInfoLog(program));
 gl.useProgram(program);gl.enable(gl.DEPTH_TEST);gl.depthFunc(gl.LEQUAL);
 const loc={};for(const n of ['eye','view','model','origin','lens','isCar','scene','contact[0]','shadowCount'])loc[n]=gl.getUniformLocation(program,n);
 const unit=p=>{const d=Math.hypot(...p)||1;return p.map(x=>x/d);};
 const identity=[1,0,0,0,1,0,0,0,1];
 const models=new Map();
 function geometry(type,id=0,tyre=0,detail=0){
   const count=w.makeMesh(type,id,tyre,detail);
   if(count>850000||!count)throw Error('Mesh capacity: '+count);
   if(type===3||(type===2&&detail))smoothNormals(count);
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
 const shadows=new Float32Array(24);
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
   let visible=0;
   for(let j=0;j<data[9]&&visible<6;j++){
     const p=40+j*16;
     if(j>0&&(data[p+14]===0||Math.hypot(data[p]-eye[0],data[p+1]-eye[1])>90))continue;
     const k=visible++*4;
     shadows[k]=data[p];shadows[k+1]=data[p+1];shadows[k+2]=data[p+3];shadows[k+3]=data[p+4];
   }
   gl.uniform4fv(loc['contact[0]'],shadows);gl.uniform1i(loc.shadowCount,visible);
   gl.uniform1f(loc.scene,scene);gl.uniform1f(loc.isCar,0);gl.uniform3f(loc.origin,0,0,0);
   gl.uniformMatrix3fv(loc.model,false,identity);draw(track,eye,f,r,lens);gl.uniform1f(loc.isCar,1);
   for(let j=0;j<data[9];j++){
      let i=40+j*16,p=data.subarray(i,i+3);
      if(data[i+14]===0&&j>0)continue;
      if(j>0&&(Math.hypot(p[0]-eye[0],p[1]-eye[1])>540||(p[0]-eye[0])*f[0]+(p[1]-eye[1])*f[1]<-4))continue;
      let id=data[i+12],compound=data[i+13],k=id*10+compound+(j===0?500:0);
      if(!models.has(k))models.set(k,geometry(2,id,compound,j===0?1:0));
      gl.uniform3fv(loc.origin,p);gl.uniformMatrix3fv(loc.model,false,data.subarray(i+3,i+12));
      draw(models.get(k));
   }
   gl.uniform1f(loc.isCar,2);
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
 const pick=params.get('lang');
 if(pick==='ko'||pick==='en')w.localize(Number(pick==='ko'));
 else if(!mask&&navigator.language.startsWith('ko'))w.localize(1);
 localize();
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
 master.gain.setTargetAtTime(v[10]===1&&v[11]&&!el("pitwall").open?(v[14]?.157:.105):0,now,.045);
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
  setTimeout(()=>{if(!eventCount)message(lang('기울기 센서 미감지 · 화살표로 조향 가능','No tilt signal. Use the arrows to steer.'));},2000);
 }
 if(typeof DeviceOrientationEvent==='undefined'){message(lang('기울기 센서 미지원 · 화살표 사용','Tilt unsupported. Use the arrows.'));return;}
 if(typeof DeviceOrientationEvent.requestPermission==='function')
  DeviceOrientationEvent.requestPermission().then(a=>a==='granted'?listen():message(lang('기울기 권한이 필요합니다','Allow motion access to steer.'))).catch(()=>message(lang('센서 권한을 확인하세요','Check your motion permissions.')));
 else listen();
}
function afterAction(action=0){
 if(document.documentElement.lang!==(w.locale()?'ko':'en'))localize(true);
 const request=w.menuRequest();
 if(request===1)online.open();
 if(request===2)online.askExit();
 if(action===16||action===17)online.controls(action);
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
    if(el('editor').open||el('pitwall').open)return;
    // The same keystroke can open a dialog. Suppress its default text insertion or dismissal.
    if(['Space','ArrowUp','ArrowDown','ArrowLeft','ArrowRight','Digit4','Escape'].includes(e.code))e.preventDefault();
    if(e.repeat)return;
    sound();keys.add(e.code);w.keyboard(e.keyCode);afterAction(e.code==="KeyP"?16:e.code==="KeyT"?17:0);
 });
 addEventListener('keyup',e=>keys.delete(e.code));
 const coords=e=>[(e.clientX-dx)/scale,(e.clientY-dy)/scale];
 ui.onpointerdown=e=>{
    sound();const [x,y]=coords(e);ui.setPointerCapture(e.pointerId);
    const action=w.hover(x,y);
    if(action)w.tap(Math.round(x),Math.round(y));
    else if(state[10]===1){
       const available=[0,1,2,3,4,5,6,7,8,9].find(i=>![...pressed.values()].includes(i));
       if(available!==undefined){pressed.set(e.pointerId,available);w.touchAt(available,x,y,1);}
    }
    afterAction(action);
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
   if(state&&state[10]===1&&!online.inGame())w.call(9);
   if(master)master.gain.value=0;
   last=performance.now();store();
 }
 window.addEventListener('blur',suspend);
 document.addEventListener('visibilitychange',()=>{if(document.hidden)suspend();last=performance.now();});
 el('entry').onsubmit=e=>{
   e.preventDefault();const bytes=encoder.encode(el('nick').value.trim());
   if(!bytes.length||bytes.length>31){el('nick').setCustomValidity(lang('한글 10자 또는 영문 20자 이내로 입력하세요.','Enter up to 20 characters, max 31 UTF-8 bytes.'));el('nick').reportValidity();return;}
   const p=w.nick();ram.set(bytes,p);ram[p+bytes.length]=0;w.setNick(1);el('editor').close();store();
 };
 el('nick').oninput=()=>el('nick').setCustomValidity('');
 el('cancel').onclick=()=>{w.setNick(0);el('editor').close();};
 el('editor').oncancel=()=>w.setNick(0);
 world.addEventListener('webglcontextlost',e=>{e.preventDefault();suspend();message(lang('그래픽 복구 중','Restoring graphics…'));});
 world.addEventListener('webglcontextrestored',()=>location.reload());
}
try{
 resize();w=new WebAssembly.Instance(new WebAssembly.Module(read64(gameBits)),{env}).exports;
 w.__wasm_call_ctors();ram=new Uint8Array(w.memory.buffer);load();const render=graphics();events();online.init();
 // Hidden tabs may suspend animation frames. Keep the host simulation running during brief focus changes.
 let hiddenAt=0;
 document.addEventListener('visibilitychange',()=>hiddenAt=document.hidden?performance.now():0);
 setInterval(()=>{
   if(!hiddenAt||!online.racing())return;
   const now=performance.now();let dt=Math.min(2,(now-Math.max(hiddenAt,last))/1000);hiddenAt=last=now;
   online.before(now);
   while(dt>0){state=readState(Math.min(.5,dt));dt-=.5;}
   online.after(now);
 },80);
 function loop(time){
  try{
    let dt=Math.min(.5,Math.max(0,(time-last)/1000));last=time;
    if(state&&state[10]===1){
       slowFrames=dt>.047?slowFrames+1:0;stableFrames=dt<.022?stableFrames+1:0;
       if(slowFrames>15&&renderScale>.65){renderScale=Math.max(.62,renderScale-.13);slowFrames=0;resize();}
       if(stableFrames>240&&renderScale<1){renderScale=Math.min(1,renderScale+.10);stableFrames=0;resize();}
    }else if(renderScale!==1){renderScale=1;resize();}
    online.before(time);
    state=readState(online.inGame()&&!online.racing()?0:dt);
    online.after(time);store();audioUpdate(state);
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
