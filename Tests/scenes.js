// Executed only in the instrumented test build. Use identical motion and HUD work across renderers.
w.initGame(0,0);
const render=graphics(),gl=world.getContext('webgl2');
const audit=params.has('audit'),bench=params.has('bench');
const report=document.createElement('pre');
report.style.cssText='position:fixed;left:0;top:0;margin:0;padding:7px;color:#aaffd7;background:#001123d9;font:14px monospace;white-space:pre-wrap;z-index:20';
document.body.append(report);
document.getElementById('fxToggle')?.setAttribute('style','display:none');
const width=+(params.get('width')||(audit?640:1280)),height=Math.round(width*9/16);
world.width=ui.width=width;world.height=ui.height=height;
for(const canvas of [ui,world])canvas.style.cssText='width:100vw;height:56.25vw;top:0;bottom:auto';
const trace=()=>{const e=gl.getError();if(e!==gl.NO_ERROR)throw Error('WebGL error '+e);};
function loadTrack(i){
 w.initGame(0,0);w.call(200+i);w.call(4);
 for(let step=0;step<6;step++)readState(.5);
 const now=readState(0);
 if(now[10]!==1||now[7]!==i||now[9]!==6)throw Error('Unexpected grid');
}
const frameTest=(dt=.016667)=>new Float32Array(w.memory.buffer,w.frame(dt,0,1,0,0,0),440);
function paint(drawUI){
 render(state);
 if(drawUI){
    ctx.setTransform(width/1360,0,0,height/768,0,0);ctx.clearRect(0,0,1360,768);
    ctx.textBaseline='middle';ctx.lineCap='round';ctx.lineJoin='round';w.menuDraw();
 }
}
function guard(cb){requestAnimationFrame(function(time){
 try{cb(time);}catch(e){report.textContent='FAIL '+e.message;fail(e);}
});}
function light(n){
 if(typeof scenePanel!=='undefined'){scenePanel.override=n;scenePanel.strength=1;}
}
if(params.has('batch')||params.has('latency')){
 // Measure submission plus GPU completion, independent of the browser's RAF throttling.
 // Both renderers execute the same 90 frames/round at the same speed, then wait for readback.
 const px=new Uint8Array(4);
 const fence=()=>{gl.readPixels(width>>1,height>>1,1,1,gl.RGBA,gl.UNSIGNED_BYTE,px);trace();};
 const tracks=(params.get('tracks')||'1,4,22').split(',').map(x=>+x-1);
 const latency=params.has('latency'),sample=[];
 const batches=+(params.get('batches')||(latency?90:6)),perBatch=latency?1:15;
 let total=0;
 report.textContent='GPU drain · '+width+'×'+height+' · '+(perBatch*batches)+' frames/round';
 for(const index of tracks){
    loadTrack(index);
    for(let i=0;i<9;i++)state=frameTest(.5);
    for(let i=0;i<22;i++){state=frameTest(1/30);paint(true);}
    fence();
    let ms=[];
    for(let n=0;n<batches;n++){
       const start=performance.now();
       for(let j=0;j<perBatch;++j){state=frameTest(1/30);paint(true);}
       fence();ms.push((performance.now()-start)/perBatch);
    }
    const avg=ms.reduce((a,b)=>a+b)/batches;
    total+=avg;sample.push(...ms);
    if(!latency)report.textContent+='\nR'+(index+1)+' · '+avg.toFixed(2)+' ms · s '+state[55].toFixed(1)+' · '+ms.map(n=>n.toFixed(2)).join(', ');
 }
 if(latency){
    sample.sort((x,y)=>x-y);
    const pct=q=>sample[Math.min(sample.length-1,Math.floor(sample.length*q))].toFixed(2);
    report.textContent+='\n'+sample.length+' single frames · P50 '+pct(.5)+' · P95 '+pct(.95)+' · P99 '+pct(.99)
      +' · max '+pct(1)+' ms · over 16.67 ms '+sample.filter(x=>x>1000/60).length;
 }
 report.textContent+='\nDONE · '+(total/tracks.length).toFixed(2)+' ms/frame';
}else if(bench){
 const tracks=(params.get('tracks')||'1,4,22').split(',').map(n=>Number(n)-1);
 const N=+(params.get('frames')||120),warm=+(params.get('warm')||22);
 let round=0,tick=0,prev=0,deltas=[],total=[],hidden=0,unfocused=0;
 report.textContent='WebGL 2 · '+width+'×'+height+' · '+N+' frames/round';
 function run(now){
   if(tick===0){loadTrack(tracks[round]);for(let i=0;i<9;i++)state=frameTest(.5);}
   if(tick>warm){
      deltas.push(now-prev);
      if(document.hidden)hidden++;
      if(!document.hasFocus())unfocused++;
   }
   prev=now;
   state=frameTest(1/30);paint(true);
   if(++tick>warm+N){
      trace();
      const ms=deltas.reduce((a,b)=>a+b)/deltas.length;
      deltas.sort((a,b)=>a-b);
      report.textContent+='\nR'+(1+tracks[round])+' · '+(1000/ms).toFixed(1)+' fps · '+ms.toFixed(2)+' ms · p95 '+deltas[Math.floor(.95*N)].toFixed(1)+' ms · s '+state[55].toFixed(1);
      total.push(ms);round++;tick=0;deltas=[];
      if(round===tracks.length){report.textContent+='\nDONE · '+(1000*total.length/total.reduce((a,b)=>a+b)).toFixed(2)+' fps · hidden '+hidden+' · unfocused '+unfocused;return;}
   }
   guard(run);
 }
 guard(run);
}else if(audit){
 const atlas=document.createElement('canvas');atlas.width=1600;atlas.height=6*225;
 atlas.style.cssText='height:auto;top:28px;position:relative;display:block;z-index:6';
 document.body.append(atlas);const brush=atlas.getContext('2d');
 const pixels=new Uint8Array(4*width*height);
 let round=0,fails=0,meshes=0,minContrast=255,rendered=0;
 function check(){
   loadTrack(round);
   for(let i=0;i<(Number(params.get('at'))||22);i++)state=frameTest(.5);
   const n=w.makeMesh(1,0,0,0);
   if(n>850000||n<3000)throw Error('Track mesh bounds');
   meshes=Math.max(meshes,n);
   for(const time of [0,1,2]){
     light(time);paint(false);trace();
     gl.readPixels(0,0,width,height,gl.RGBA,gl.UNSIGNED_BYTE,pixels);trace();
     let lo=255,hi=0;
     for(let i=0;i<pixels.length;i+=388){
       const l=pixels[i]*.3+pixels[i+1]*.59+pixels[i+2]*.11;
       lo=Math.min(lo,l);hi=Math.max(hi,l);
     }
     minContrast=Math.min(hi-lo,minContrast);
     if(hi-lo<45)fails++;
     const mode=params.has('time')?+params.get('time'):[1,2,0,0,0,0,0,0,1,0,0,0,0,0,0,1,0,2,1,0,0,2,2,1][round];
     if(time===mode){
       const x=round%4*400,y=Math.floor(round/4)*225;
       brush.drawImage(world,x,y,400,225);
       brush.fillStyle='#051328';brush.fillRect(x,y,122,24);
       brush.fillStyle='white';brush.font='bold 13px sans-serif';brush.fillText((round+1)+' · '+str(w.mapName(round)),x+6,y+17);
     }
     rendered++;
   }
   report.textContent='WebGL 2 · '+rendered+' views · '+fails+' failures · peak vertices '+meshes+' · min range '+minContrast.toFixed(0);
   if(++round<24)check();else report.textContent+=' · DONE';
 }
 check();
}else{
 loadTrack(+(params.get('track')||1)-1);
 const at=+(params.get('at')||0);
 for(let i=0;i<at*2;i++)state=frameTest(.5);
 state=frameTest(0);light(+(params.get('time')??-1));
 paint(params.has('hud'));trace();
 report.textContent='R'+(state[7]+1)+' · '+Math.round(state[13]*3.6)+' km/h · '+Math.round(state[55])+' m';
}
