'use strict';
// Load the production lobby state machine and two independent instances of the published game.
const fs=require('node:fs'),assert=require('node:assert/strict');
const js=fs.readFileSync('Tools/Room.js','utf8');
const {Room,goodInput,goodFrame,validGrid,interpolateFrame}=new Function(js+
 '\nreturn {Room,goodInput,goodFrame,validGrid,interpolateFrame}')();
const html=fs.readFileSync('docs/index.html','utf8');
assert.equal(html,fs.readFileSync('Play/Apex27.html','utf8'));
assert(html.includes(js));
for(const [,body] of html.matchAll(/<script>([\s\S]*?)<\/script>/g))new Function(body);
const compiled=new WebAssembly.Module(Buffer.from(html.match(/const gameBits='([^']+)'/)[1],'base64'));
function instance(){
 const env={sine:Math.sin,cosine:Math.cos,angleOf:Math.atan2,uiBox(){},uiLine(){},uiText(){}};
 const w=new WebAssembly.Instance(compiled,{env}).exports;
 w.__wasm_call_ctors();w.initGame(0,0);
 const ram=new Uint8Array(w.memory.buffer);
 const vector=(ptr,n)=>new Float32Array(w.memory.buffer,ptr,n);
 return {w,vector,step:(dt,gas=0,steer=0)=>vector(w.frame(dt,steer,gas,0,0,0),72),
  begin(r){
   assert(w.netStart(r.track,r.minutes,r.players.length,r.seat));
   r.players.forEach((p,i)=>{
     ram.set(new TextEncoder().encode(p.name+'\0'),w.nick());
     assert(w.netCar(i,p.driver,p.tyre));
   });
  }};
}
const h=instance(),g=instance();
h.w.menuDraw();h.w.tap(423,124);assert.equal(h.w.menuRequest(),1);
g.w.keyboard(52);assert.equal(g.w.menuRequest(),1);
g.w.localize(1);assert.equal(g.w.locale(),1);
const p={name:'은하',driver:2,tyre:1,track:0,minutes:5},other={...p,name:'Storm',driver:11,tyre:0};
const room=new Room(p),act=(id,type,opts={})=>room.act(id,{type,rev:room.rev,...opts});
assert.equal(act(0,'ready',{ready:true}),'');
assert(!room.canStart());assert(act(0,'start'));
assert(room.join(1,{...other,name:'<x>'}));assert(room.join(1,{...other,tyre:9}));
assert(room.join(1,{...other,name:'은하'}));
assert.equal(room.join(9,other),'');assert(!room.players[0].ready);
assert(validGrid(room.view(9)));assert.equal(room.view(9).seat,1);
const old=room.rev;
for(const id of [9,0])assert.equal(act(id,'ready',{ready:true}),'');
assert(room.canStart());assert(act(9,'start'));assert.equal(room.phase,'lobby');
assert(act(9,'edit',{...other,minutes:7}));
assert.equal(act(9,'edit',{...other,track:7}),'');
assert(!room.players.some(e=>e.ready));assert.equal(room.track,7);
assert.equal(act(0,'ready',{ready:true,rev:old}),'changed');
for(const id of [0,9])assert.equal(act(id,'ready',{ready:true}),'');
assert.equal(act(0,'start'),'');assert(room.join(5,{...p,name:'Late'}));
assert(!goodInput({v:[1,5,2,0],event:0}));
assert(!goodInput({v:[1,0,NaN,0],event:0}));
assert(!goodInput({v:[1,0,0,0],event:19}));
h.begin(room.view(0));g.begin(room.view(9));
const ws=h.w,wr=g.w;
assert.equal(ws.netSize(),92);assert.equal(wr.netSize(),92);
const send=()=>Array.from(h.vector(ws.netWrite(),ws.netSize()));
const recv=data=>{g.vector(wr.netPacket(),wr.netSize()).set(data);return wr.netRead();};
let packet=send();assert(goodFrame(packet,2));assert(recv(packet));
for(const bad of [9,NaN,-1]){let b=packet.slice();b[48+12]=bad;assert(!recv(b));}
assert(!goodFrame([...packet,2],2));assert(!goodFrame(packet.map(()=>Infinity),2));
assert.equal(g.step(0)[52],other.driver);assert.equal(h.step(0)[52],p.driver);
assert.equal(g.step(0)[9],2);assert.equal(g.step(0)[21],2);
wr.keyboard(82);assert.equal(g.step(0)[9],2);
wr.keyboard(27);assert.equal(wr.menuRequest(),2);assert.equal(g.step(0)[10],1);
let sawPit=false,stopped=false,led=false;
for(let i=0;i<6200;i++){
 g.step(.05,1,i<90?.1:0);
 const input={v:Array.from(g.vector(wr.netKeys(),4)),event:i===201?16:i===202?17:0};
 assert(goodInput(input));ws.netControl(1,...input.v,input.event);
 const a=h.step(.05,i>300?1:0);
 const next=send();
 assert(goodFrame(next,2));assert(recv(interpolateFrame(packet,next,.5)));assert(recv(next));
 const b=g.step(0);
 assert.equal(a[34],b[34]);assert.equal(a[55],b[71]);assert.equal(a[71],b[55]);
 assert.equal(a[21]+b[21],3);assert.equal(a[10],1);assert.equal(b[10],1);
 if(b[21]===1)led=true;
 if(b[23]===2)sawPit=true;
 if(b[33])stopped=true;
 packet=next;
 if(packet[2])break;
}
assert(led&&sawPit&&stopped);assert.equal(packet[0],300);assert.equal(packet[2],1);
// The guest crossed the finish line inside the pit path. Neither adjacent lap is clean.
assert(g.step(0)[19]===2&&g.step(0)[20]===0);assert(h.step(0)[20]>0);assert.equal(g.step(0)[28],0);
ws.netExit();wr.netExit();assert.equal(g.step(0)[10],0);
room.phase='result';room.rematch();assert(!room.canStart());
for(let j=2;j<6;j++)assert.equal(room.join(20+j,{...p,name:'car'+j}),'');
assert.equal(room.join(33,{...p,name:'overflow'}),'closed');
h.begin(room.view(0));g.begin(room.view(25));
assert.equal(ws.netSize(),268);ws.netDrop(1);
for(let i=0;i<20;i++)h.step(.25,1);
packet=send();assert(recv(packet));assert.equal(packet[48+31],1);assert.equal(packet[48+7],6);
assert.equal(g.step(0)[9],6);assert.equal(g.step(0)[52],p.driver);
console.log('PASS: lobby edits, unanimous readiness, seat ownership, timed WebAssembly PvP, overtaking, pit service, invalid frames, 6 seats and retirement');
