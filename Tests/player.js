'use strict';
// Exercise the actual WASM embedded in Play/Apex27.html, including menu hit areas.
const fs=require('fs'), assert=require('node:assert/strict');
const html=fs.readFileSync('Play/Apex27.html','utf8');
const src=Buffer.from(html.match(/const gameBits='([^']+)'/)[1],'base64');
const lines=[];
const decoder=new TextDecoder();
const env={sine:Math.sin,cosine:Math.cos,angleOf:Math.atan2,uiBox(){},uiLine(){},
 uiText(ptr){let end=ptr;while(ram[end])end++;lines.push(decoder.decode(ram.subarray(ptr,end)));}};
const w=new WebAssembly.Instance(new WebAssembly.Module(src),{env}).exports;
w.__wasm_call_ctors();
const ram=new Uint8Array(w.memory.buffer);
function state(dt=0,gas=0,brake=0,boost=0,steer=0,tilt=0){
 const p=w.frame(dt,steer,gas,brake,boost,tilt);
 return Array.from(new Float32Array(w.memory.buffer,p,56));
}
function draw(){lines.length=0;w.menuDraw();return lines;}
function click(x,y){draw();assert(w.hover(x,y),'unbound button '+x+' '+y);w.tap(x,y);}
function commit(){
 let ptr=w.pending();assert(ptr);
 let n=ram[ptr+8]&1;
 ram.copyWithin(w.slot(n),ptr,ptr+w.bytes());w.stored(1);return n;
}
function visible(s){assert(draw().includes(s),s+' missing in '+lines.join('/'));}
w.initGame(0,0);
visible('START PRACTICE');
click(930,52);visible('연습 시작');visible('바레인');visible('월드 시리즈     /     2027');click(930,52);visible('START PRACTICE');
const meshCount=w.makeMesh(2,6,1,1);
const sample=new Float32Array(w.memory.buffer,w.mesh(),meshCount*7);
assert(meshCount>1000&&sample.some((n,i)=>i%7===0&&n>2.4));
click(285,512);assert.equal(state()[37],11);
click(110,130);assert.equal(state()[18],0);
click(303,130);assert.equal(state()[18],2);
click(438,514);assert(w.currentNick());
ram.set(new TextEncoder().encode('서울27\0'),w.nick());w.setNick(1);visible('서울27');
commit();
click(268,646);assert.equal(state()[10],1);assert.equal(state()[9],1);commit();
for(let i=0;i<7;i++)state(.2,1);
w.keyboard(27);assert.equal(state()[10],2);let paused=state()[17];
assert.equal(state(.25,1)[17],paused);w.keyboard(27);
function attack(laps){
 let a=state();
 for(let k=0;k<5000&&a[10]===1;k++)a=state(.2,1);
 assert.equal(a[10],3);assert.equal(a[19],laps);assert(a[20]>0);
 assert.equal(a[24],0);visible('NEW TOP 10');visible('서울27');
}
attack(1);commit();click(840,672);assert.equal(state()[10],1);
w.keyboard(27);click(705,493);
click(438,463);assert.equal(state()[29],3);
click(242,655);commit();attack(3);
const latest=commit();w.initGame(3,1);assert.equal(state()[32],0);
click(224,570);visible('서울27');
ram[w.slot(latest)+84]^=1;w.initGame(3,1);assert.equal(state()[32],2);
ram[w.slot(1-latest)+14]^=1;w.initGame(3,1);assert.equal(state()[32],1);
w.initGame(0,1);click(1252,55);assert.equal(state()[10],7);
click(914,204);assert.equal(state()[16],1);click(916,201);assert.equal(state()[16],2);
click(686,610);click(291,648);
let a;
w.touchAt(0,1240,650,1);w.touchAt(1,240,610,1);
for(let i=0;i<26;i++)a=state(.2);
assert(a[13]>10&&a[39]===1);
w.touchAt(0,1240,650,0);w.touchAt(1,240,610,0);
let speed=a[13];
w.touchAt(0,1090,641,1);a=state(.2);assert(a[13]<speed);w.touchAt(0,0,0,0);
w.keyboard(80);assert.equal(state()[31],1);
w.keyboard(84);w.keyboard(82);assert.equal(state()[31],0);
w.initGame(0,0);w.keyboard(50);assert.equal(state()[18],1);
w.keyboard(13);assert.equal(state()[9],22);
for(let k=0;k<1600;k++){a=state(.2,1);if(a[10]===3)break;}
assert.equal(a[34],300);assert.equal(a[28],1);
commit();w.initGame(3,0);assert.equal(state()[25],1);
console.log('PASS: published game meshes, buttons, UTF-8 nickname, lap + 3-lap records, retry, backup slots, mobile pedals, pause, round resume');
