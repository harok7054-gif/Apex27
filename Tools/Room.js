// Host-only lobby state machine. Commands are bound to the sending connection.
// A revision represents exactly one combination of entrants and race options.
const protocol=3;
const validName=s=>typeof s==='string'&&s.trim()===s&&s.length>0&&s.length<=20&&
  !/[\x00-\x1f\x7f-\x9f\u202a-\u202e\u2066-\u2069<>]/u.test(s)&&new TextEncoder().encode(s).length<=31;
const within=(n,limit)=>Number.isInteger(n)&&n>=0&&n<limit;
const validProfile=p=>p&&validName(p.name)&&within(p.driver,22)&&within(p.tyre,3);
const validSettings=p=>p&&within(p.track,24)&&[5,10,20].includes(p.minutes);
const validGrid=r=>validSettings(r)&&Number.isSafeInteger(r.rev)&&Array.isArray(r.players)&&
 r.players.length>=1&&r.players.length<=6&&r.players.every(p=>validProfile(p)&&typeof p.ready==='boolean');
class Room{
 constructor(profile){
   if(!validProfile(profile)||!validSettings(profile))throw Error('Invalid room');
   this.track=profile.track;this.minutes=profile.minutes;this.rev=0;this.phase='lobby';
   this.players=[];this.join(0,profile);
 }
 invalidate(){this.rev++;for(const p of this.players)p.ready=false;}
 duplicate(id,name){
   const key=s=>s.normalize('NFKC').toLowerCase();
   return this.players.some(p=>p.id!==id&&key(p.name)===key(name));
 }
 join(id,m){
   if(this.phase!=='lobby'||this.players.length>=6)return 'closed';
   if(!validProfile(m)||this.players.some(p=>p.id===id))return 'invalid';
   if(this.duplicate(id,m.name))return 'duplicate';
   this.players.push({id,name:m.name,driver:m.driver,tyre:m.tyre,ready:false});
   this.invalidate();return '';
 }
 leave(id){
   const i=this.players.findIndex(p=>p.id===id);
   if(i<=0)return -1;
   if(this.phase==='lobby'){this.players.splice(i,1);this.invalidate();}
   else this.players[i].out=true;
   return i;
 }
 canStart(){return this.phase==='lobby'&&this.players.length>=2&&this.players.every(p=>p.ready);}
 act(id,m){
   if(!m||!Number.isSafeInteger(m.rev)||m.rev!==this.rev)return 'changed';
   const p=this.players.find(p=>p.id===id);
   if(!p||this.phase!=='lobby')return 'closed';
   if(m.type==='ready'&&typeof m.ready==='boolean')p.ready=m.ready;
   else if(m.type==='edit'&&validProfile(m)&&validSettings(m)){
     if(this.duplicate(id,m.name))return 'duplicate';
     p.name=m.name;p.driver=m.driver;p.tyre=m.tyre;
     this.track=m.track;this.minutes=m.minutes;this.invalidate();
   }else if(m.type==='start'&&id===0&&this.canStart())this.phase='racing';
   else return 'invalid';
   return '';
 }
 rematch(){
   if(this.phase!=='result')return;
   this.players=this.players.filter(p=>!p.out);this.phase='lobby';this.invalidate();
 }
 view(id){
   return {type:'grid',track:this.track,minutes:this.minutes,rev:this.rev,phase:this.phase,
      seat:this.players.findIndex(p=>p.id===id),players:this.players.map(({name,driver,tyre,ready})=>({name,driver,tyre,ready}))};
 }
}
const goodFrame=(data,count)=>Array.isArray(data)&&data.length===4+44*count&&data[3]===count&&
  data.every(n=>Number.isFinite(n)&&Math.abs(n)<=250000);
const goodInput=m=>Array.isArray(m.v)&&m.v.length===4&&m.v.every(n=>Number.isFinite(n)&&Math.abs(n)<=1)&&
  m.v[0]>=0&&m.v[1]>=0&&[0,1].includes(m.v[3])&&[0,16,17].includes(m.event);
// Interpolate the continuous fields, leave ranks, events and timing gates discrete.
function interpolateFrame(a,b,t){
 const v=b.slice(), blend=k=>{v[k]=a[k]+(b[k]-a[k])*t;};
 blend(0);blend(1);
 for(let i=4;i<v.length;i+=44)for(const k of [0,1,2,3,4,5,8,9,10,11,22,29,30])blend(i+k);
 return v;
}
