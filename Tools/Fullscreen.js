// Use the document so the 3D scene, touch HUD, editor and multiplayer dialog stay together.
const fullView=(()=>{
 const root=document.documentElement,button=el('fullScreen'),lobby=el('lobbyScreen'),note=el('screenNote');
 const standalone=matchMedia('(display-mode: standalone)'),immersive=matchMedia('(display-mode: fullscreen)');
 const active=()=>!!(document.fullscreenElement||document.webkitFullscreenElement);
 const standard=typeof root.requestFullscreen==='function'&&document.fullscreenEnabled!==false;
 const legacy=typeof root.webkitRequestFullscreen==='function'&&document.webkitFullscreenEnabled!==false;
 let noticeTimer,locked=false,wasActive=false;
 function update(){
    const on=active();
    const title=on?lang('전체화면 종료','Exit fullscreen'):lang('전체화면','Fullscreen');
    const installed=navigator.standalone||standalone.matches;
    for(const control of [button,lobby]){
       // An installed fullscreen app has no browser window to restore.
       control.hidden=!on&&(immersive.matches||(installed&&!standard&&!legacy));
       control.title=title;control.setAttribute('aria-label',title);
       control.setAttribute('aria-pressed',String(on));
    }
    button.querySelector('span').textContent=title;
 }
 function help(exiting=false){
    const apple=/iPhone|iPod|iPad/.test(navigator.userAgent)||
        (navigator.platform==='MacIntel'&&navigator.maxTouchPoints>1);
    const text=exiting?lang('브라우저의 전체화면 종료 버튼을 사용하세요.','Use the browser’s exit fullscreen control.'):
      apple?lang('전체화면을 사용할 수 없습니다. Safari에서 공유 → 홈 화면에 추가 → 웹 앱으로 열기를 켜고 홈 화면에서 실행하세요.',
                 'Fullscreen unavailable. In Safari choose Share → Add to Home Screen, enable Open as Web App and launch from the Home Screen.'):
      lang('전체화면이 차단되었거나 지원되지 않습니다. 브라우저에서 게임을 직접 열어 주세요. 휴대폰에서는 브라우저 메뉴의 홈 화면에 추가도 시도해 보세요.',
           'Fullscreen is blocked or unavailable. Open the link in your browser. On mobile, try Add to Home screen from the browser menu.');
    const dialog=el('pitwall');
    (dialog.open?dialog:document.body).append(note);
    note.textContent=text;clearTimeout(noticeTimer);
    noticeTimer=setTimeout(()=>note.textContent='',8500);
 }
 function changed(){
    const on=active();
    if(on!==wasActive){
       wasActive=on;
       note.textContent='';
       // Landscape is optional. A denied orientation lock must not cancel fullscreen.
       if(on&&mobile&&screen.orientation?.lock){
          try{
             locked=true;
             Promise.resolve(screen.orientation.lock('landscape')).catch(()=>{locked=false;});
          }catch{locked=false;}
       }else if(!on&&locked){
          locked=false;
          try{screen.orientation.unlock();}catch{}
       }
    }
    update();resize();
 }
 async function toggle(){
    const exiting=active();
    try{
       // The request must run synchronously in the tap handler, before any await.
       if(exiting){
          if(document.exitFullscreen)await document.exitFullscreen();
          else await document.webkitExitFullscreen();
       }else if(standard)await root.requestFullscreen({navigationUI:'hide'});
       else if(legacy)await root.webkitRequestFullscreen();
       else help();
    }catch{help(exiting);}
    if(!el('pitwall').open&&!el('editor').open)ui.focus({preventScroll:true});
 }
 function bind(){
    lobby.append(button.querySelector('svg').cloneNode(true));
    button.onclick=lobby.onclick=toggle;
    document.addEventListener('fullscreenchange',changed);
    document.addEventListener('webkitfullscreenchange',changed);
    document.addEventListener('fullscreenerror',()=>help(active()));
    document.addEventListener('webkitfullscreenerror',()=>help(active()));
    immersive.addEventListener?.('change',changed);
    standalone.addEventListener?.('change',changed);
    window.addEventListener('pageshow',changed);
    if((location.protocol==='https:'||location.protocol==='http:')&&!location.pathname.endsWith('/Apex27.html')){
       for(const [rel,href] of [['manifest','./manifest.webmanifest'],['apple-touch-icon','./apex-192.png']]){
          const link=document.createElement('link');link.rel=rel;link.href=href;document.head.append(link);
       }
    }
    update();scenePanel.layout();
 }
 return {update,bind};
})();
