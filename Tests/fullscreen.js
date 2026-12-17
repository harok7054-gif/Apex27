'use strict';
// Drive the production handler against a simulated mobile browser. No browser permissions needed.
const assert=require('node:assert/strict'),fs=require('node:fs'),vm=require('node:vm');
const code=fs.readFileSync('Tools/Fullscreen.js','utf8');
assert(fs.readFileSync('docs/index.html','utf8').includes(code));
const manifest=JSON.parse(fs.readFileSync('docs/manifest.webmanifest','utf8'));
assert.equal(manifest.display,'fullscreen');
assert.equal(manifest.orientation,'landscape');
for(const icon of manifest.icons){
 const png=fs.readFileSync('docs/'+icon.src);
 assert.equal(png.readUInt32BE(16)+'x'+png.readUInt32BE(20),icon.sizes);
}
function browser(type,options={}){
 const events={},links=[],history=[];
 const button=()=>({append(){},setAttribute(k,v){this[k]=v;},querySelector(){return {cloneNode(){return {};}};}});
 const elements={fullScreen:button(),lobbyScreen:button(),screenNote:{},pitwall:{append(){},open:false},editor:{}};
 const root={},document={documentElement:root,head:{append(link){links.push(link);}},body:{append(){}},
    createElement:()=>({}),addEventListener(k,v){events[k]=v;}};
 const legacy=type==='webkit',event=legacy?'webkitfullscreenchange':'fullscreenchange';
 const enter=legacy?'webkitRequestFullscreen':'requestFullscreen',exit=legacy?'webkitExitFullscreen':'exitFullscreen';
 const change=value=>{document[legacy?'webkitFullscreenElement':'fullscreenElement']=value;events[event]();};
 if(type!=='unsupported'){
    root[enter]=async function(settings){
       assert.equal(this,root);
       if(!legacy)assert.equal(settings.navigationUI,'hide');
       history.push('enter');
       if(type==='denied')throw Error('denied');
       change(root);
    };
    document[exit]=async()=>{history.push('exit');change(null);};
 }
 const sandbox={document,window:{addEventListener(){}},mobile:true,el:id=>elements[id],
   location:{protocol:options.offline?'file:':'https:',pathname:'/Apex27/'},
   matchMedia:q=>({matches:options.app&&q.includes('fullscreen')||false}),
   navigator:{userAgent:options.ios?'iPhone':'Android'},
   screen:{orientation:{lock:async dir=>{history.push(dir);if(options.noLock)throw Error('orientation unsupported');},
     unlock:()=>history.push('unlock')}},
   setTimeout(){},clearTimeout(){},lang:(ko,en)=>options.ios?ko:en,ui:{focus(){}},resize(){},scenePanel:{layout(){}}};
 vm.runInNewContext(code+'\nfullView.bind();',sandbox);
 return {...elements,history,links,back:()=>change(null)};
}
(async()=>{
 for(const api of ['standard','webkit']){
    const a=browser(api);
    assert.equal(a.links.length,2);
    assert.equal(a.fullScreen.title,'Fullscreen');
    await a.fullScreen.onclick();
    assert.equal(a.fullScreen['aria-pressed'],'true');
    assert.equal(a.lobbyScreen.title,'Exit fullscreen');
    a.pitwall.open=true;
    await a.lobbyScreen.onclick();
    assert.deepEqual(a.history,['enter','landscape','exit','unlock']);
    assert.equal(a.fullScreen['aria-pressed'],'false');
    await a.lobbyScreen.onclick();a.back();
    assert.equal(a.lobbyScreen.title,'Fullscreen');
    assert.equal(a.history.at(-1),'unlock');
 }
 const denied=browser('denied');
 await denied.fullScreen.onclick();
 assert.match(denied.screenNote.textContent,/blocked/);
 assert.equal(denied.fullScreen['aria-pressed'],'false');
 const safari=browser('unsupported',{ios:true,offline:true});
 await safari.fullScreen.onclick();
 assert.match(safari.screenNote.textContent,/홈 화면에 추가/);
 assert.equal(safari.links.length,0);
 const noLock=browser('standard',{noLock:true});
 await noLock.fullScreen.onclick();
 assert.equal(noLock.fullScreen.title,'Exit fullscreen');
 assert(browser('unsupported',{app:true}).fullScreen.hidden);
 console.log('PASS: simulated fullscreen, WebKit, landscape, OS exit, lobby, denial, iOS help and app icons');
})().catch(error=>{console.error(error);process.exitCode=1;});
