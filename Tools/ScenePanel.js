const scenePanel=(()=>{
 const card=el('sceneCard'),tab=el('fxToggle'),slider=el('fxPower');
 const buttons=['fxAuto','fxNoon','fxGold','fxNight'];
 const api={override:-1,strength:1,reduced:false,stats,bind,layout};
 let frames=[],windowStart=0,lastPage='',showStudio=true;
 function layout(studio=showStudio){
    showStudio=studio;
    const width=Math.max(30,Math.round((studio?84:68)*scale)),height=Math.max(26,Math.round((studio?46:56)*scale));
    const top=Math.max(3,dy+(studio?53:50)*scale-height*.5);
    const spare=dy>height+12||dx>width+9;
    tab.querySelector('svg').style.display=width<50?'none':'';
    tab.style.cssText='width:'+width+'px;height:'+height+'px;font-size:'+Math.max(11,Math.min(18,16*scale))+
       'px;right:'+(spare?10:dx+(studio?494:415)*scale)+'px;top:'+(spare?9:top)+'px';
    el('sceneTools').style.setProperty('--start',(spare?height+14:top+height+5)+'px');
 }
 function translate(){
    const labels={fxTitle:['장면 그래픽','Scene graphics'],fxDay:['조명 시간대','Time of day'],
      fxAuto:['자동','Auto'],fxNoon:['낮','Day'],fxGold:['노을','Sunset'],fxNight:['야간','Night'],
      fxLevel:['셰이더 강도','Shader intensity'],fxReset:['초기화','Reset']};
    for(const [id,words] of Object.entries(labels))el(id).textContent=lang(...words);
    tab.title=lang('장면 그래픽 · F2','Scene graphics · F2');
    el('fxClose').ariaLabel=lang('닫기','Close');
 }
 function syncButtons(){
    buttons.forEach((id,i)=>el(id).setAttribute('aria-pressed',String(i-1===api.override)));
    el('fxValue').textContent=slider.value+'%';
 }
 function toggle(on){
    card.hidden=!on;tab.setAttribute('aria-expanded',String(on));
    if(on){translate();syncButtons();}
    ui.focus({preventScroll:true});
 }
 function bind(){
    translate();layout();
    tab.onclick=()=>toggle(card.hidden);
    el('fxClose').onclick=()=>toggle(false);
    buttons.forEach((id,i)=>el(id).onclick=()=>{api.override=i-1;syncButtons();ui.focus({preventScroll:true});});
    slider.oninput=()=>{api.strength=+slider.value*.01;syncButtons();};
    slider.onpointerup=()=>ui.focus({preventScroll:true});
    el('fxReset').onclick=()=>{api.override=-1;slider.value=100;api.strength=1;syncButtons();ui.focus({preventScroll:true});};
    addEventListener('keydown',e=>{
      if(el('editor').open||el('pitwall').open)return;
      if(e.code==='F2'||(e.code==='Escape'&&!card.hidden)){
         e.preventDefault();e.stopImmediatePropagation();if(!e.repeat)toggle(card.hidden);
      }else if(e.target===slider&&e.code==='Enter'){
         e.preventDefault();e.stopImmediatePropagation();ui.focus({preventScroll:true});
      }else if(el('sceneTools').contains(e.target)&&['Space','Enter'].includes(e.code))e.stopImmediatePropagation();
      else if(e.target===slider&&['ArrowRight','ArrowLeft','ArrowUp','ArrowDown'].includes(e.code))e.stopImmediatePropagation();
    },true);
    addEventListener('resize',()=>layout());
    document.addEventListener('visibilitychange',()=>{frames.length=0;windowStart=0;});
 }
 function stats(t,dt,data){
    const id=(data[7]<0?1:0)+w.locale()*2;
    if(id!==lastPage){layout(data[7]<0);translate();lastPage=id;}
    if(!windowStart)windowStart=t;
    if(dt>0&&!document.hidden)frames.push(dt*1000);
    if(t-windowStart<820)return;
    if(frames.length){
       const sorted=frames.sort((a,b)=>a-b);
       const average=sorted.reduce((a,b)=>a+b,0)/sorted.length;
       const worst=sorted[Math.floor(sorted.length*.95)];
       if(!card.hidden){
         el('fxMeter').textContent=Math.round(1000/average)+' FPS  ·  '+average.toFixed(1)+' ms  ·  P95 '+worst.toFixed(1)+' ms';
         el('fxTarget').textContent=world.width+' × '+world.height+'  /  '+(api.reduced?lang('경량','Eco'):'WebGL 2');
       }
    }
    frames=[];windowStart=t;
 }
 return api;
})();
