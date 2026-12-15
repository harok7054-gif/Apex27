'use strict';
// Read the WebAssembly modules from the same single files people actually play.
const fs=require('node:fs'),assert=require('node:assert/strict');
const {execFileSync}=require('node:child_process');
const html=fs.readFileSync('docs/index.html','utf8');
assert.equal(html===fs.readFileSync('Play/Apex27.html','utf8'),true,'Offline and Pages builds differ');
function load(text){
 const source=Buffer.from(text.match(/const gameBits='([^']+)'/)[1],'base64');
 const env={sine:Math.sin,cosine:Math.cos,angleOf:Math.atan2,uiBox(){},uiLine(){},uiText(){}};
 const game=new WebAssembly.Instance(new WebAssembly.Module(source),{env}).exports;
 game.__wasm_call_ctors();
 return game;
}
const w=load(html),ref=process.argv[2]==='--ref'?process.argv[3]:null;
const old=ref?load(execFileSync('git',['show',ref+':docs/index.html'],{maxBuffer:8*1024*1024,encoding:'utf8'})):null;
function setup(game,id){
 game.initGame(0,0);
 game.call(200+id);game.call(4);
}
function state(game,i){
 const p=game.frame(.125,Math.sin(i*.024)*.25,1,i%77>71?.9:0,i%53<16?1:0,0);
 return new Float32Array(game.memory.buffer,p,440);
}
const lights=new Float32Array(w.memory.buffer,w.lighting(),61);
let peak=0,gravel=0;
for(let id=0;id<24;id++){
 setup(w,id);
 if(old)setup(old,id);
 for(let i=0;i<240;i++){
    const pose=state(w,i);
    assert.equal(pose[7],id);assert.equal(pose[9],6);
    assert(lights.every(Number.isFinite)&&lights[2]>0&&lights[3]>0&&lights[4]>0);
    assert(lights[6]>3000&&lights[6]<8000);
    assert.equal(pose[13],lights[9]);
    if(old)assert.deepEqual(pose,state(old,i),'State mismatch at R'+(id+1)+' tick '+i);
 }
 const n=w.makeMesh(1,0,0,0);
 assert(n>10000&&n<=850000&&n%3===0);peak=Math.max(peak,n);
 const vertices=new Float32Array(w.memory.buffer,w.mesh(),n*7);
 const rgba=new Uint8Array(w.memory.buffer,w.mesh(),n*28);
 const tags=new Uint32Array(256);
 let previous=null,start=null,load=0;
 for(let i=0;i<n;i++){
    const p=i*7,kind=rgba[28*i+27];
    for(let j=0;j<6;j++)if(!Number.isFinite(vertices[p+j]))assert.fail('Bad vertex '+i);
    assert(kind===255||kind>0&&kind<=23);
    if(kind===1){
       const index=tags[kind]%6;
       const line=vertices[p+5];
       assert(Math.abs(line)<lights[4]);
       if(index===0){
          if(previous!==null)assert.equal(previous,line);
          else start=line;
       }else if(index===1)previous=line;
       load=Math.max(load,rgba[28*i+24]);
    }
    ++tags[kind];
 }
 assert.equal(previous,start);assert(load>50);
 assert.equal(tags[1],1024*6);
 assert.equal(tags[2],1024*24);
 assert.equal(tags[23],6);
 for(const k of [3,5,6,7,9,10])assert(tags[k],k+' missing at R'+(id+1));
 if(tags[4])gravel++;
}
assert(gravel>10);
for(let id=0;id<22;id++){
 const near=w.makeMesh(2,id,1,0),far=w.makeMesh(4,id,1,0);
 assert(far>100&&far<near/5);
}
console.log('PASS: 24 circuits, road continuity, lighting, material IDs, 22 rival LODs, peak '+peak+' vertices');
if(old)console.log('PASS: all 440 camera, race and vehicle values match '+ref+' at 5,760 replay samples');
