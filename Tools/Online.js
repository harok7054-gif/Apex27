const online=(()=>{
 const dlg=el('pitwall'),shortCode=/^[A-HJ-NP-Z2-9]{8}$/,prefix='apex27-v'+protocol+'-';
 let mode='entry',host=null,peer=null,upstream=null,grid=null,code='',serial=0,guestId=0;
 let edited=false,pending=false,connectTimer,prevSend=0,lastReceive=0,from=null,to=null,arrived=0;
 let results=null,confirmExit=false,statusKey='',watchdog=0;
 const links=new Map(),fields=['driverTag','vehicle','rubber','circuit','duration'];
 const t=(ko,en)=>w.locale()?ko:en;
 const text=(id,value)=>el(id).textContent=value;
 const show=(id,on)=>el(id).hidden=!on;
 const strings=()=>({
   lobbyTitle:t('온라인 대전','Online PvP'),onlineLang:t('EN','한국어'),
   leave:mode==='entry'?t('차고로','Garage'):t('나가기','Leave'),
   configTitle:t('경기 설정','Race setup'),tagLabel:t('닉네임','Nickname'),carLabel:t('차량 · 드라이버','Car · Driver'),
   mapLabel:t('서킷','Circuit'),durationLabel:t('경기 시간','Race length'),tyreLabel:t('출발 타이어','Starting tyre'),
   rosterTitle:mode==='entry'?t('친구와 달리기','Race with friends'):mode==='result'?t('최종 순위','Classification'):t('출전 명단','Starting grid'),
   copy:t('링크 복사','Copy invite'),join:t('참가','Join'),create:t('방 만들기','Create room'),
   apply:t('변경 적용','Apply changes'),ready:grid?.players[grid.seat]?.ready?t('준비 취소','Unready'):t('준비','Ready'),
   launch:t('경기 시작','Start race'),again:t('다음 경기 준비','Back to lobby'),
   stay:t('계속 달리기','Keep racing'),quit:t('경기 나가기','Quit race'),
   quitQuestion:host?t('지금 나가면 모든 참가자의 경기가 종료됩니다. 나갈까요?','Leaving ends the race for everyone. Leave the room?'):
       t('지금 나가면 기권 처리됩니다. 나갈까요?','Leaving counts as a retirement. Leave the race?'),
   hint:t('방을 만들고 초대 링크를 공유하세요. 친구의 방에 들어가려면 8자리 코드를 입력하고 참가를 누르세요.',
        'Create a room and share the invite. To join a friend, enter their 8-character code and select Join.'),
   how:mode==='result'?t('주행거리 순위 · 개인 최고 랩','Distance standings · Personal best lap'):
       grid?t('설정이나 참가자가 바뀌면 모두 다시 준비해야 합니다.','Changes to the grid or settings reset all ready flags.'):
       t('방장의 브라우저가 경기를 진행합니다. 초대받은 방의 맵과 시간이 적용됩니다.','The host runs the race. Joining adopts the room’s track and duration.'),
 });
 function status(key=''){
   statusKey=key;
   const messages={
    entry:t('2~6인 · 로그인 없이 참가 · 조향 및 제동 보조','2–6 players · No account · Steering and brake assists'),
    connecting:t('방에 연결 중…','Connecting to room…'),
    network:t('연결 실패. 방 코드와 네트워크를 확인하고 다시 시도하세요.','Connection failed. Check the room code and network, then retry.'),
    offline:t('방장과 연결이 끊어졌습니다.','The host disconnected.'),
    invalid:t('입력값을 확인하세요. 닉네임은 한글 10자 또는 영문 20자 이내입니다.','Check your settings. Use a name of up to 20 characters and 31 UTF-8 bytes.'),
    duplicate:t('이미 사용 중인 닉네임입니다.','That nickname is already in use.'),
    badCode:t('8자리 초대 코드를 확인하세요.','Check the eight-character room code.'),
    closed:t('경기 중이거나 방이 가득 찼습니다.','The room is full or racing.'),
    changed:t('방 설정이 변경되었습니다. 다시 확인하세요.','The grid changed. Review the new settings.'),
    invite:t('초대 링크를 복사했습니다.','Invite link copied.'),
    wait:t('친구를 초대하세요. 2명부터 출발할 수 있습니다.','Invite a friend. At least two players are required.'),
    ready:t('전원이 준비하면 방장이 출발할 수 있습니다.','The host can start when everyone is ready.'),
    green:host?t('전원 준비 완료. 출발할 수 있습니다.','Everyone is ready. Start the race.'):t('전원 준비 완료. 방장의 출발 신호를 기다립니다.','Grid ready. Waiting for the host.'),
    edit:t('변경 사항을 적용한 후 준비를 누르세요.','Apply your changes before marking ready.'),
    result:host?t('같은 방에서 다음 경기를 준비할 수 있습니다.','Set up a rematch in this room.'):t('다음 경기를 위해 방장을 기다립니다.','Waiting for the host to set up a rematch.'),
    running:t('경기는 계속 진행 중입니다.','Race in progress.'),
    ended:t('상대가 모두 기권했습니다.','All opponents retired.'),
    unsupported:t('이 브라우저는 WebRTC를 지원하지 않습니다.','WebRTC is unavailable in this browser.')
   };
   text('status',messages[key]||'');
   el('status').classList.toggle('alert',['network','offline','invalid','duplicate','badCode','closed','changed','unsupported'].includes(key));
 }
 function options(id,list){
    const select=el(id),prior=select.value;
    select.replaceChildren(...list.map(([v,s])=>new Option(s,v)));
    if(prior!=='')select.value=prior;
 }
 function choices(){
   options('duration',[5,10,20].map(v=>[v,v+t('분',' min')]));
   options('rubber',[t('소프트','Soft'),t('미디엄','Medium'),t('하드','Hard')].map((s,i)=>[i,s]));
   options('vehicle',Array.from({length:22},(_,i)=>[i,str(w.teamName(i))+'  /  '+str(w.driverName(i))]));
   options('circuit',Array.from({length:24},(_,i)=>[i,'R'+String(i+1).padStart(2,'0')+'   '+str(w.mapName(i))]));
 }
 function profile(){
   return {name:el('driverTag').value.trim().normalize('NFC'),driver:+el('vehicle').value,tyre:+el('rubber').value,
           track:+el('circuit').value,minutes:+el('duration').value};
 }
 function fill(p,r){
   el('driverTag').value=p.name;el('vehicle').value=p.driver;el('rubber').value=p.tyre;
   el('circuit').value=r.track;el('duration').value=r.minutes;
 }
 function render(key){
   const waiting=mode==='lobby',entry=mode==='entry',done=mode==='result';
   for(const [id,s] of Object.entries(strings()))text(id,s);
   show('inside',!confirmExit);show('quitQuestion',confirmExit);show('leave',!confirmExit);
   show('stay',confirmExit);show('quit',confirmExit);
   show('invite',!done);show('welcome',entry||mode==='connecting');show('create',entry);
   show('join',entry);show('copy',waiting);show('apply',waiting&&edited);
   show('ready',waiting);show('launch',waiting&&!!host);show('again',done&&!!host);
   el('roomCode').readOnly=!entry;
   el('roomCode').placeholder=t('방 코드','Room code');
   if(!entry)el('roomCode').value=code;
   for(const f of fields)el(f).disabled=(!entry&&!waiting)||pending;
   el('ready').disabled=edited||pending;
   el('launch').disabled=edited||pending||!host?.canStart();
   el('apply').disabled=pending;
   text('phase',grid?(host?'HOST':'GUEST'):'PvP');
   text('slots',grid?grid.players.length+' / 6':'2 – 6');
   el('grid').replaceChildren();
   if(grid){
     const rows=grid.players.map((p,i)=>({...p,i}));
     if(done)rows.sort((a,b)=>results[4+a.i*44+7]-results[4+b.i*44+7]);
     for(const p of rows){
       const row=document.createElement('div'),k=4+44*p.i;
       row.className='entrant'+(p.i===grid.seat?' self':'');
       function part(tag,value,ok=false){
         const node=document.createElement(tag);node.textContent=value;
         if(ok)node.className='ok';row.append(node);
       }
       part('i',done?'P'+results[k+7]:p.i===0?'★':'0'+(p.i+1));
       part('b',p.name);part('small',str(w.teamName(p.driver)));
       if(done){
         const pb=results[k+15],time=pb?Math.floor(pb/60)+':'+(pb%60).toFixed(3).padStart(6,'0'):'—';
         part('strong',results[k+31]?'DNF':(Math.max(0,results[k])/1000).toFixed(2)+' km · '+time,results[k+7]===1);
       }else part('strong',p.ready?t('준비 완료','READY'):t('대기 중','WAITING'),p.ready);
       el('grid').append(row);
     }
   }
   status(key||(confirmExit?'running':done?'result':entry?'entry':!waiting?'connecting':
       edited?'edit':grid.players.length<2?'wait':grid.players.every(p=>p.ready)?'green':'ready'));
 }
 function open(invite=''){
   keys.clear();choices();edited=pending=confirmExit=false;mode='entry';
   let nickname=str(w.playerName());
   try{nickname=sessionStorage.getItem('apex27.name')||nickname;}catch{}
   fill({name:nickname,driver:w.chosenDriver(),tyre:w.chosenTyre()},{track:w.chosenTrack(),minutes:5});
   el('roomCode').value=invite;render();dlg.showModal();el('driverTag').select();
 }
 function disconnect(reason){
   serial++;clearTimeout(connectTimer);clearInterval(watchdog);
   const old=peer;peer=null;
   if(old)old.destroy();
   links.clear();host=upstream=grid=from=to=results=null;guestId=0;
   if(mode==='racing'||mode==='result'){w.netExit();pressed.clear();}
   mode='entry';keys.clear();edited=pending=confirmExit=false;
   if(reason){render(reason);if(!dlg.open)dlg.showModal();}
   else dlg.close();
 }
 const send=(link,m)=>{if(link?.open)link.send(m);};
 function broadcast(m){for(const client of links.values())if(client.joined)send(client.link,m);}
 function sync(){
   for(const [id,c] of links)if(c.joined)send(c.link,host.view(id));
   receiveGrid(host.view(0));
 }
 function receiveGrid(r){
   if(!validGrid(r)||!within(r.seat,r.players.length)||(!host&&r.seat===0))return disconnect('invalid');
   if(r.phase==='racing'&&r.players.length>=2&&r.players.every(p=>p.ready)){
     if(mode!=='lobby'||r.rev!==grid.rev||r.seat!==grid.seat)return disconnect('changed');
     grid=r;start();return;
   }
   if(r.phase!=='lobby'||mode==='racing')return disconnect('invalid');
   clearTimeout(connectTimer);
   const changed=grid&&grid.rev!==r.rev;
   const ownEdit=pending||(edited&&host);
   const entrantsChanged=grid&&grid.players.length!==r.players.length;
   const rematch=mode==='result';
   if(rematch){w.netExit();pressed.clear();}
   if(!grid||changed||pending){fill(r.players[r.seat],r);edited=false;}
   pending=false;grid=r;mode='lobby';
   try{sessionStorage.setItem('apex27.name',r.players[r.seat].name);}catch{}
   render(!rematch&&changed&&!ownEdit&&!entrantsChanged&&r.players.length>1?'changed':'');if(!dlg.open)dlg.showModal();
 }
 function command(m){
   if(mode!=='lobby'||pending)return;
   m.rev=grid.rev;
   if(host){
      const err=host.act(0,m);
      if(err){status(err);return;}
      sync();
   }else{pending=true;render();send(upstream,m);}
 }
 function accept(link,token){
   if(!host||token!==serial||links.size>=10){link.close();return;}
   const id=++guestId,client={link,at:performance.now(),joined:false,requests:0,since:0};
   links.set(id,client);
   function drop(){
     if(!host||token!==serial||!links.delete(id))return;
     const seat=host.leave(id);
     if(seat<1)return;
     if(mode==='lobby')sync();
     else if(mode==='racing'){
        w.netDrop(seat);
        if(host.players.slice(1).every(p=>p.out))clientGone=true;
     }
   }
   link.on('close',drop);link.on('error',drop);
   link.on('data',m=>{
     if(token!==serial||!host||!links.has(id)||!m||typeof m!=='object')return;
     const now=performance.now();
     if(now-client.since>1000){client.since=now;client.requests=0;}
     if(++client.requests>110){drop();link.close();return;}
     client.at=now;
     if(!client.joined){
        const err=m.type==='join'&&m.version===protocol?host.join(id,m):'invalid';
        if(err){send(link,{type:'reject',err});setTimeout(()=>link.close(),500);return;}
        client.joined=true;sync();return;
     }
     if(m.type==='ping'){send(link,{type:'pong'});return;}
     if(mode==='racing'&&m.type==='control'&&goodInput(m)){
       const seat=host.players.findIndex(p=>p.id===id);
       w.netControl(seat,...m.v,m.event);client.inputTime=now;
     }else if(mode==='lobby'&&['edit','ready'].includes(m.type)){
       const err=host.act(id,m);
       if(err){send(link,host.view(id));send(link,{type:'notice',err});}else sync();
     }
   });
 }
 function receive(m){
   if(!m||typeof m!=='object')return;
   lastReceive=performance.now();
   if(m.type==='reject')return disconnect(m.err);
   if(m.type==='notice'){pending=false;render(m.err);return;}
   if(m.type==='grid')return receiveGrid(m);
   if(mode!=='racing'||m.type!=='state'||!goodFrame(m.data,grid.players.length))return;
   from=to||m.data;to=m.data;arrived=lastReceive;
   if(to[2]){
      if(!applyFrame(to))return disconnect('invalid');
      end(to);
   }
 }
 function connect(create){
   if(mode!=='entry')return;
   const p=profile();
   if(!validProfile(p)||!validSettings(p)){status('invalid');return;}
   code=create?Array.from(crypto.getRandomValues(new Uint8Array(8)),v=>'ABCDEFGHJKLMNPQRSTUVWXYZ23456789'[v%32]).join(''):
         el('roomCode').value.trim().toUpperCase();
   if(!shortCode.test(code))return status('badCode');
   if(!window.RTCPeerConnection||!window.Peer)return status('unsupported');
   sound();mode='connecting';render();
   const token=++serial;
   function error(reason='network'){if(serial===token)disconnect(reason);}
   connectTimer=setTimeout(()=>error(),18000);
   try{
     const config={secure:true,debug:0};
     peer=create?new Peer(prefix+code,config):new Peer(config);
     peer.on('connection',link=>accept(link,token));
     peer.on('open',()=>{
       if(token!==serial||mode!=='connecting')return;
       lastReceive=performance.now();
       if(create){host=new Room(p);sync();}
       else{
          upstream=peer.connect(prefix+code,{reliable:true,serialization:'json'});
          upstream.on('open',()=>{if(token===serial)send(upstream,{type:'join',version:protocol,...p});});
          upstream.on('data',m=>{if(token===serial)receive(m);});
          upstream.on('close',()=>error('offline'));upstream.on('error',()=>error());
       }
       watchdog=setInterval(()=>{
          if(token!==serial)return;
          const now=performance.now();
          if(host){
            for(const c of links.values())if(now-c.at>(c.joined?20000:12000))c.link.close();
          }else{
            if(now-lastReceive>20000)return error('offline');
            if(mode!=='connecting')send(upstream,{type:'ping'});
          }
       },2000);
     });
     peer.on('error',()=>{if(mode==='connecting')error();});
     peer.on('disconnected',()=>{
       if(token!==serial)return;
       if(mode==='connecting')return error();
       setTimeout(()=>{if(token===serial&&peer?.disconnected&&!peer.destroyed)peer.reconnect();},1800);
     });
   }catch{error();}
 }
 let clientGone=false;
 function start(){
   if(!w.netStart(grid.track,grid.minutes,grid.players.length,grid.seat))return disconnect('invalid');
   mode='racing';
   for(const [i,p] of grid.players.entries()){
      const bytes=encoder.encode(p.name),ptr=w.nick();
      ram.set(bytes,ptr);ram[ptr+bytes.length]=0;
      if(!w.netCar(i,p.driver,p.tyre))return disconnect('invalid');
   }
   keys.clear();pressed.clear();from=to=results=null;clientGone=confirmExit=pending=false;
   last=performance.now();prevSend=0;dlg.close();neutral=null;
 }
 function applyFrame(data){
    new Float32Array(w.memory.buffer,w.netPacket(),w.netSize()).set(data);
    return w.netRead();
 }
 function end(data){
   if(host)host.phase='result';
   mode='result';results=data;confirmExit=false;keys.clear();
   render(clientGone?'ended':'result');if(!dlg.open)dlg.showModal();
 }
 function controls(event=0){
   if(!host&&mode==='racing'){
     const v=Array.from(new Float32Array(w.memory.buffer,w.netKeys(),4));
     send(upstream,{type:'control',v,event});
   }
 }
 function before(now){
   if(mode!=='racing')return;
   if(host){
      for(const [id,c] of links)if(c.joined&&now-(c.inputTime||0)>850){
         w.netControl(host.players.findIndex(p=>p.id===id),0,1,0,0,0);
      }
   }else if(to){
      const ratio=Math.min(1,Math.max(0,(now-arrived)/50));
      if(!applyFrame(interpolateFrame(from,to,ratio)))disconnect('invalid');
   }
 }
 function after(now){
    if(mode!=='racing'||now-prevSend<50)return;
    prevSend=now;
    if(!host){controls();return;}
    const data=Array.from(new Float32Array(w.memory.buffer,w.netWrite(),w.netSize()),n=>Math.round(n*10000)/10000);
    if(clientGone){
      data[2]=1;data[11]=1;
      for(let i=1;i<grid.players.length;i++)data[11+i*44]=i+1;
    }
    broadcast({type:'state',data});
    if(data[2])end(data);
 }
 function askExit(){
   if(mode!=='racing')return;
   keys.clear();pressed.clear();for(let i=0;i<10;i++)w.touchAt(i,0,0,0);
   confirmExit=true;render();dlg.showModal();
 }
 function stay(){confirmExit=false;dlg.close();}
 function init(){
   el('onlineLang').onclick=()=>{w.localize(1-w.locale());localize(true);choices();render(statusKey);store();};
   el('leave').onclick=el('quit').onclick=()=>disconnect();
   el('stay').onclick=stay;
   dlg.oncancel=e=>{e.preventDefault();if(confirmExit)stay();else disconnect();};
   el('create').onclick=()=>connect(true);el('join').onclick=()=>connect(false);
   el('copy').onclick=async()=>{
     const url=new URL('https://harok7054-gif.github.io/Apex27/');
     if(location.protocol==='http:'||location.protocol==='https:')url.href=location.href;
     url.search='?room='+code;url.hash='';
     try{await navigator.clipboard.writeText(url.href);status('invite');}
     catch{el('roomCode').select();text('status',t('선택된 방 코드를 복사하세요.','Copy the selected room code.'));}
   };
   for(const id of fields)el(id).oninput=()=>{if(mode==='lobby'){edited=true;render();}};
   el('apply').onclick=()=>{
      const p=profile();
      if(!validProfile(p)||!validSettings(p))return status('invalid');
      command({type:'edit',...p});
   };
   el('ready').onclick=()=>{sound();if(state?.[16]===2&&mobile)sensor();
      command({type:'ready',ready:!grid.players[grid.seat].ready});};
   el('launch').onclick=()=>command({type:'start'});
   el('again').onclick=()=>{if(host&&mode==='result'){host.rematch();sync();}};
   addEventListener('pagehide',()=>{if(peer)disconnect();});
   if(params.has('room')||params.has('pvp'))open((params.get('room')||'').slice(0,8).toUpperCase());
 }
 return {open,init,before,after,controls,askExit,racing:()=>mode==='racing',inGame:()=>mode==='racing'||mode==='result'};
})();
