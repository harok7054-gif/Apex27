const fs=require('fs');
const mod=new WebAssembly.Module(fs.readFileSync('Tools/cache/test.wasm'));
const lib={sine:Math.sin,cosine:Math.cos,angleOf:Math.atan2};
const w=new WebAssembly.Instance(mod,{env:lib}).exports;
w.__wasm_call_ctors();
const assert=require('node:assert/strict');
function run(track,laps,rivals,minutes){
 const m=Array.from(new Float32Array(w.memory.buffer,w.run(track,laps,rivals,minutes),17));
 assert(m.every(Number.isFinite));return m;
}
const all=[];
for(let k=0;k<24;k++){
 const lap=run(k,1,0,0),pit=run(k,2,0,0),race=run(k,40,21,5);
 const ok=lap[1]===1&&lap[2]>0&&Math.abs(lap[2]-lap[13]-lap[14]-lap[15])<.01;
 console.log('R'+String(k+1).padStart(2,'0'), 'clean',ok,'lap',lap[2].toFixed(3),'pit',pit[8],'min grid laps',race[16],'passes',race[10]);
 all.push({round:k+1,clean:ok,lap:lap[2],sectors:lap.slice(13,16),maxSpeed:lap[7],pitStops:pit[8],pitErrors:pit[9],gridMinLaps:race[16],passes:race[10],seconds:race[0]});
}
for(const minutes of [10,20]){
 const m=run(0,40,21,minutes);
 assert.equal(m[0],minutes*60);assert(m[16]>=2);
 console.log(minutes,'min story, elapsed',m[0],'min laps',m[16]);
}
fs.writeFileSync('Tests/telemetry.json',JSON.stringify(all,null,2)+'\n');
for(const r of all){
 assert.ok(r.clean&&r.pitStops===1&&!r.pitErrors&&r.seconds===300&&r.gridMinLaps>=1,'Round '+r.round);
}
assert(all.some(t=>t.passes>0));
console.log('PASS: 24 tracks, flying splits, pit entry/stop/exit, all 22 cars, 5/10/20 min');
