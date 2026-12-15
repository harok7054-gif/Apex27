// WebGL 2. No external images, environment probes or streamed assets.
// [default time, sun azimuth, ridge height, skyline height, forest height]
const skies=[
 [1,.39,.062,0,.16],[2,-.96,.033,.18,.1],[0,1.13,.038,.096,.81],[0,-.84,.122,0,.73],
 [0,2.1,.044,.093,.38],[0,-1.71,.026,.093,.59],[0,.81,.096,.101,.9],[0,-.92,.311,.12,.4],
 [1,.11,.22,0,.52],[0,1.92,.046,0,.41],[0,-1.03,.312,0,1.26],[0,.92,.269,0,1.4],
 [0,.58,.201,0,.77],[0,-2.14,.116,0,1.63],[0,.84,.067,.078,.28],[1,-.43,.105,.116,.43],
 [0,-.66,.196,0,.68],[2,-.42,.028,.17,.24],[1,.55,.116,.029,.42],[0,1.16,.196,.08,.45],
 [0,-.38,.106,.142,.63],[2,.52,.164,.161,.04],[2,1.12,.033,.043,.02],[1,-.13,.024,.124,.13]
];
function graphics(){
 const gl=world.getContext('webgl2',{antialias:false,alpha:false,powerPreference:'high-performance'});
 if(!gl)throw Error(lang('브라우저 그래픽 가속을 켜고 다시 여세요.','Enable WebGL 2 hardware acceleration and reload.'));
 const screenVS=`#version 300 es
 precision highp float;
 out vec2 uv;
 void main(){
    uv=vec2((gl_VertexID<<1)&2,gl_VertexID&2);
    gl_Position=vec4(uv*2.-1.,1.,1.);
 }`;
 function build(name,vert,frag){
    const obj=gl.createProgram();
    for(const [type,src] of [[gl.VERTEX_SHADER,vert],[gl.FRAGMENT_SHADER,frag]]){
      const stage=gl.createShader(type);gl.shaderSource(stage,src);gl.compileShader(stage);
      if(!gl.getShaderParameter(stage,gl.COMPILE_STATUS))throw Error(name+' · '+gl.getShaderInfoLog(stage));
      gl.attachShader(obj,stage);gl.deleteShader(stage);
    }
    gl.linkProgram(obj);
    if(!gl.getProgramParameter(obj,gl.LINK_STATUS))throw Error(name+' · '+gl.getProgramInfoLog(obj));
    const loc={obj};
    for(let i=0;i<gl.getProgramParameter(obj,gl.ACTIVE_UNIFORMS);i++){
       const u=gl.getActiveUniform(obj,i).name;
       loc[u.replace(/\[0\]$/,'')]=gl.getUniformLocation(obj,u);
    }
    return loc;
 }
 const stage=build('World',`/*WORLD*/`,`/*FINISH*/`);
 const sky=build('Atmosphere',screenVS,`/*SKY*/`);
 const grain=build('Surface FBM',screenVS,`/*GRAIN*/`);
 const post=build('Filmic post',screenVS,`/*POST*/`);
 const shadow=build('Sun shadow',`#version 300 es
 precision highp float;
 layout(location=0) in vec3 aPos;
 layout(location=1) in vec3 aNorm;
 layout(location=2) in vec4 col;
 uniform vec4 extent;
 uniform vec3 sun;
 out vec3 leaves;
 void main(){
   int k=int(col.a*255.+.5);
   vec2 xy=(aPos.xy-aPos.z*sun.xy/sun.z-extent.xy)*extent.zw*2.;
   leaves=vec3(0.);
   if(k==17||k==18)leaves=vec3(aNorm.xy,float(k-16));
   gl_Position=vec4(xy,-aPos.z/384.,1.);
   if(k<=5||k==7||k==12)
     gl_Position=vec4(2.,2.,2.,1.);
 }`,`#version 300 es
 precision highp float;
 in vec3 leaves;
 void main(){
   if(leaves.z>.5){
     float h=leaves.x,w=abs(leaves.y);
     float crown=leaves.z>1.5?(1.-h)*1.07:sqrt(max(0.,1.-pow(abs(h-.608)*2.51,2.)))*.85;
     if((h<.2||w>crown)&&(h>.54||w>.05))discard;
   }
 }`);
 const sparks=build('Titanium sparks',`/*SPARKS*/`,`#version 300 es
 precision highp float;
 in float heat;out vec4 frag;
 void main(){frag=vec4(vec3(1.,.68,.23)*heat,1.);}`);
 const field=new Float32Array(w.memory.buffer,w.lighting(),61);
 const unitTex=(slot,tex)=>{gl.activeTexture(gl.TEXTURE0+slot);gl.bindTexture(gl.TEXTURE_2D,tex);};
 const fb=gl.FRAMEBUFFER,tex2=gl.TEXTURE_2D;
 function texture(){
    const tex=gl.createTexture();unitTex(0,tex);
    gl.texParameteri(tex2,gl.TEXTURE_MIN_FILTER,gl.LINEAR);gl.texParameteri(tex2,gl.TEXTURE_MAG_FILTER,gl.LINEAR);
    gl.texParameteri(tex2,gl.TEXTURE_WRAP_S,gl.CLAMP_TO_EDGE);gl.texParameteri(tex2,gl.TEXTURE_WRAP_T,gl.CLAMP_TO_EDGE);
    return tex;
 }
 function validate(name){
   const status=gl.checkFramebufferStatus(fb);
   if(status!==gl.FRAMEBUFFER_COMPLETE)throw Error(name+' · frame buffer '+status);
 }
 function target(width,height,depth=false){
   const tex=texture(),frame=gl.createFramebuffer();
   gl.texImage2D(tex2,0,gl.RGBA8,width,height,0,gl.RGBA,gl.UNSIGNED_BYTE,null);
   gl.bindFramebuffer(fb,frame);gl.framebufferTexture2D(fb,gl.COLOR_ATTACHMENT0,tex2,tex,0);
   let z;
   if(depth){
     z=gl.createRenderbuffer();gl.bindRenderbuffer(gl.RENDERBUFFER,z);
     gl.renderbufferStorage(gl.RENDERBUFFER,gl.DEPTH_COMPONENT24,width,height);
     gl.framebufferRenderbuffer(fb,gl.DEPTH_ATTACHMENT,gl.RENDERBUFFER,z);
   }
   validate('Colour');return {width,height,tex,frame,z};
 }
 function drop(a){if(a){gl.deleteFramebuffer(a.frame);gl.deleteTexture(a.tex);if(a.z)gl.deleteRenderbuffer(a.z);}}
 function select(a){
    gl.bindFramebuffer(fb,a?a.frame:null);
    gl.viewport(0,0,a?a.width:world.width,a?a.height:world.height);
 }
 function fullscreen(){gl.bindVertexArray(null);gl.drawArrays(gl.TRIANGLES,0,3);}
 const mapSize=Math.min(mobile?1536:3072,gl.getParameter(gl.MAX_TEXTURE_SIZE));
 const sunlightMap={width:mapSize,height:mapSize,frame:gl.createFramebuffer(),tex:texture()};
 gl.texStorage2D(tex2,1,gl.DEPTH_COMPONENT16,mapSize,mapSize);
 gl.texParameteri(tex2,gl.TEXTURE_COMPARE_MODE,gl.COMPARE_REF_TO_TEXTURE);
 gl.texParameteri(tex2,gl.TEXTURE_COMPARE_FUNC,gl.LEQUAL);
 select(sunlightMap);gl.framebufferTexture2D(fb,gl.DEPTH_ATTACHMENT,tex2,sunlightMap.tex,0);
 gl.drawBuffers([gl.NONE]);gl.readBuffer(gl.NONE);validate('Shadow');
 // The atlas is evaluated once, so road detail does not cost five octaves per pixel every frame.
 const fieldTex=target(512,512);
 select(fieldTex);gl.useProgram(grain.obj);fullscreen();select(null);
 unitTex(0,fieldTex.tex);gl.texParameteri(tex2,gl.TEXTURE_WRAP_S,gl.REPEAT);gl.texParameteri(tex2,gl.TEXTURE_WRAP_T,gl.REPEAT);
 gl.texParameteri(tex2,gl.TEXTURE_MIN_FILTER,gl.LINEAR_MIPMAP_LINEAR);gl.generateMipmap(tex2);
 gl.deleteFramebuffer(fieldTex.frame);gl.deleteProgram(grain.obj);
 const signCanvas=document.createElement('canvas');signCanvas.width=1024;signCanvas.height=512;
 const pen=signCanvas.getContext('2d');pen.fillStyle='#f6f6eb';pen.fillRect(0,0,1024,384);
 pen.font='italic 900 98px Arial';pen.textAlign='center';pen.fillStyle='#161a22';
 pen.save();pen.scale(4,1);
 for(let i=0;i<3;i++)pen.fillText(String(50+i*50),128,i*128+97);
 pen.restore();
 const signTex=texture();
 function printSigns(venue){
    pen.fillStyle='#101a29';pen.fillRect(0,384,1024,128);
    pen.fillStyle='#e72839';pen.fillRect(0,384,296,128);
    pen.fillStyle='white';pen.font='italic 900 72px Arial';pen.fillText('APEX 27',147,474,245);
    pen.font='italic 900 78px Arial,sans-serif';pen.fillText(venue.toUpperCase(),598,476,540);
    for(let j=0;j<4;j++)for(let i=0;i<4;i++)if((i+j)%2)pen.fillRect(896+32*i,384+32*j,32,32);
    unitTex(4,signTex);gl.texImage2D(tex2,0,gl.RGBA,gl.RGBA,gl.UNSIGNED_BYTE,signCanvas);
    gl.generateMipmap(tex2);gl.texParameteri(tex2,gl.TEXTURE_MIN_FILTER,gl.LINEAR_MIPMAP_LINEAR);
 }
 printSigns('');
 for(const p of [sky,stage]){
   gl.useProgram(p.obj);gl.uniform1i(p.grain,2);
 }
 gl.useProgram(stage.obj);gl.uniform1i(stage.shadowMap,3);gl.uniform1i(stage.signs,4);
 gl.useProgram(post.obj);gl.uniform1i(post.picture,0);gl.uniform1i(post.flare,1);
 unitTex(2,fieldTex.tex);unitTex(3,sunlightMap.tex);unitTex(4,signTex);
 gl.depthFunc(gl.LEQUAL);
 let movie,bright,blur;
 function resizeTargets(){
    if(movie&&movie.width===world.width&&movie.height===world.height)return;
    drop(movie);drop(bright);drop(blur);
    movie=target(world.width,world.height,true);
    const w=Math.max(1,world.width>>2),h=Math.max(1,world.height>>2);
    bright=target(w,h);blur=target(w,h);
 }
 function film(t,speed,strength){
    gl.disable(gl.DEPTH_TEST);gl.useProgram(post.obj);
    gl.uniform1f(post.clockTime,t);gl.uniform1f(post.speed,speed);gl.uniform1f(post.strength,strength);
    const pass=(a,b,m)=>{
       select(b);unitTex(0,a.tex);gl.uniform1i(post.mode,m);
       gl.uniform2f(post.texel,1/a.width,1/a.height);fullscreen();
    };
    const bloom=strength>.01&&!scenePanel.reduced;
    unitTex(1,null);
    if(bloom){pass(movie,bright,0);pass(bright,blur,1);pass(blur,bright,2);}
    unitTex(1,bright.tex);pass(movie,null,bloom?3:4);
 }
 const unit=p=>{const d=Math.hypot(...p)||1;return p.map(x=>x/d);};
 const identity=[1,0,0,0,1,0,0,0,1];
 const models=new Map();
 const multi=gl.getExtension('WEBGL_multi_draw'),sizes=new Int32Array(1600),starts=new Int32Array(1600);
 function geometry(type,id=0,tyre=0,detail=0){
   const count=w.makeMesh(type,id,tyre,detail);
   if(count>850000||!count)throw Error('Mesh capacity: '+count);
   if(type===3||(type===2&&detail))smoothNormals(count);
   const buffer=gl.createBuffer(),vao=gl.createVertexArray();gl.bindVertexArray(vao);
   gl.bindBuffer(gl.ARRAY_BUFFER,buffer);gl.bufferData(gl.ARRAY_BUFFER,ram.subarray(w.mesh(),w.mesh()+28*count),gl.STATIC_DRAW);
   for(let i=0;i<3;i++){
    gl.enableVertexAttribArray(i);
    gl.vertexAttribPointer(i,i===2?4:3,i===2?gl.UNSIGNED_BYTE:gl.FLOAT,i===2,28,12*i);
   }
   if(type!==1)return {vao,buffer,count};
   // Group triangles once. Mobile devices only submit the nearby visible parts of the track.
   const bins=new Map(),pos=new Float32Array(w.memory.buffer,w.mesh(),count*7);
   for(let i=0;i<count;i+=3){
      const x=Math.floor(pos[i*7]/96),y=Math.floor(pos[i*7+1]/96);
      const key=x*16384+y;
      let b=bins.get(key);
      if(!b){b={x:x*96+48,y:y*96+48,indices:[],r:0};bins.set(key,b);}
      for(let j=i;j<i+3;j++){
         const dx=pos[j*7]-b.x,dy=pos[j*7+1]-b.y;
         b.r=Math.max(b.r,dx*dx+dy*dy);b.indices.push(j);
      }
   }
   const chunks=[],indices=new Uint32Array(count);
   let offset=0;
   for(const b of bins.values()){
      indices.set(b.indices,offset);
      chunks.push({x:b.x,y:b.y,r:Math.sqrt(b.r)+8,start:offset*4,length:b.indices.length});
      offset+=b.indices.length;
   }
   const index=gl.createBuffer();gl.bindBuffer(gl.ELEMENT_ARRAY_BUFFER,index);
   gl.bufferData(gl.ELEMENT_ARRAY_BUFFER,indices,gl.STATIC_DRAW);
   return {vao,buffer,count,index,chunks};
 }
 function draw(m,eye,f,r,lens){
    gl.bindVertexArray(m.vao);
    if(!m.chunks){gl.drawArrays(gl.TRIANGLES,0,m.count);return;}
    let n=0;
    for(const b of m.chunks){
       const x=b.x-eye[0],y=b.y-eye[1],forward=x*f[0]+y*f[1],lateral=x*r[0]+y*r[1];
       if(forward< -b.r-30||forward>990+b.r||Math.abs(lateral)*lens>forward+b.r*(1+lens)+50)continue;
       if(multi&&n<sizes.length){sizes[n]=b.length;starts[n++]=b.start;}
       else gl.drawElements(gl.TRIANGLES,b.length,gl.UNSIGNED_INT,b.start);
    }
    if(n)multi.multiDrawElementsWEBGL(gl.TRIANGLES,sizes,0,gl.UNSIGNED_INT,starts,0,n);
 }
 function dispose(m){if(m){gl.deleteBuffer(m.buffer);if(m.index)gl.deleteBuffer(m.index);gl.deleteVertexArray(m.vao);}}


 const nearby=new Int8Array(6),dist2=new Float32Array(6);
 const shadows=new Float32Array(24),extent=new Float32Array(4),sun=new Float32Array(3);
 const atmosphere=new Float32Array(4),lights=field.subarray(52,61);
 let prev=-99,track=null,prevTime=-1;
 function bake(){
    gl.useProgram(shadow.obj);select(sunlightMap);
    gl.uniform3fv(shadow.sun,sun);gl.uniform4fv(shadow.extent,extent);
    gl.clear(gl.DEPTH_BUFFER_BIT);gl.colorMask(false,false,false,false);
    gl.bindVertexArray(track.vao);gl.drawArrays(gl.TRIANGLES,0,track.count);
    gl.colorMask(true,true,true,true);
 }
 return data=>{
   resizeTargets();gl.enable(gl.DEPTH_TEST);
   const key=data[7],studio=key<0,profile=skies[studio?data[25]:key];
   const phase=scenePanel.override<0?(studio?0:profile[0]):scenePanel.override;
   const strength=scenePanel.strength;
   const t=performance.now()*.001;
   if(prev!==key){
     dispose(track);track=geometry(studio?0:1);
     if(!studio)printSigns(str(w.mapName(key)));
     for(const item of models.values())dispose(item);
     models.clear();prev=key;prevTime=-1;
   }
   if(prevTime!==phase){
      prevTime=phase;
      const az=studio?-.93:profile[1],elevation=phase===1?.157:phase===2?.89:studio?.81:.56;
      sun.set([Math.cos(elevation)*Math.cos(az),Math.cos(elevation)*Math.sin(az),Math.sin(elevation)]);
      atmosphere.set([profile[2],profile[3],profile[4],key+1]);
      extent.set([field[0],field[1],1/field[2],1/field[3]]);
      if(!studio)bake();
   }
   select(movie);gl.clearColor(.04,.061,.093,1.);gl.clear(gl.COLOR_BUFFER_BIT|gl.DEPTH_BUFFER_BIT);
   const eye=data.subarray(0,3);
   const f=unit(Array.from(data.subarray(3,6),(x,i)=>x-eye[i])),r=unit([-f[1],f[0],0]);
   const u=[-f[2]*r[1],f[2]*r[0],f[0]*r[1]-f[1]*r[0]];
   const view=[...r,...u,...f];
   const lens=1/Math.tan(data[6]*Math.PI/360)*Math.min(1,1360/768*innerHeight/innerWidth);
   function camera(p){
      gl.useProgram(p.obj);
      gl.uniformMatrix3fv(p.view,false,view);gl.uniform2f(p.lens,lens,lens*world.width/world.height);
      if(p===sparks)return;
      gl.uniform1i(p.phase,phase);gl.uniform3fv(p.sun,sun);
      if(p.climate)gl.uniform4fv(p.climate,atmosphere);
      if(p.strength)gl.uniform1f(p.strength,strength);
      if(p.clockTime)gl.uniform1f(p.clockTime,t);
   }
   camera(stage);gl.uniform3fv(stage.eye,eye);gl.uniform4fv(stage.extent,extent);
   gl.uniform3fv(stage.lamps,lights);gl.uniform2f(stage.road,field[4],field[5]);
   let visible=0;
   // Rank in camera space, so a 22-car grid cannot crowd out a close overtake.
   for(let j=0;j<data[9];j++){
     const p=40+j*16,x=data[p]-eye[0],y=data[p+1]-eye[1],d=x*x+y*y;
     if(j>0&&(data[p+14]===0||d>98*98||x*f[0]+y*f[1]<-5))continue;
     let index=visible;
     while(index>0&&dist2[index-1]>d){
        if(index<6){nearby[index]=nearby[index-1];dist2[index]=dist2[index-1];}
        --index;
     }
     if(index<6){nearby[index]=j;dist2[index]=d;visible=Math.min(visible+1,6);}
   }
   for(let j=0;j<visible;j++){
     const p=40+nearby[j]*16,k=j*4;
     shadows[k]=data[p];shadows[k+1]=data[p+1];shadows[k+2]=data[p+3];shadows[k+3]=data[p+4];
   }
   gl.uniform4fv(stage.contact,shadows);gl.uniform1i(stage.shadowCount,visible);
   gl.uniform1f(stage.scene,key);gl.uniform1f(stage.isCar,0);gl.uniform3f(stage.origin,0,0,0);
   gl.uniformMatrix3fv(stage.model,false,identity);draw(track,eye,f,r,lens);
   gl.uniform1f(stage.isCar,1);
   for(let j=0;j<data[9];j++){
      const i=40+j*16,p=data.subarray(i,i+3);
      if(data[i+14]===0&&j>0)continue;
      const x=p[0]-eye[0],y=p[1]-eye[1],distance=x*x+y*y;
      const forward=x*f[0]+y*f[1];
      if(j>0&&(distance>475*475||forward< -4||Math.abs(x*r[0]+y*r[1])*lens>forward+10))continue;
      const far=j>0&&distance>108*108;
      const id=data[i+12],compound=data[i+13],k=far?750+id:id*10+compound+(j===0?500:0);
      if(!models.has(k))models.set(k,geometry(far?4:2,id,compound,j===0?1:0));
      gl.uniform1f(stage.braking,studio?0:Math.min(1,Math.max(0,-field[8+j*2]/12)));
      gl.uniform3fv(stage.origin,p);gl.uniformMatrix3fv(stage.model,false,data.subarray(i+3,i+12));
      draw(models.get(k));
   }
   gl.uniform1f(stage.isCar,2);
   for(let slot=0;slot<4;++slot){
      const i=40+22*16+slot*12,k=1000+slot*3+data[53];
      if(!models.has(k))models.set(k,geometry(3,slot,data[53],1));
      gl.uniform3fv(stage.origin,data.subarray(i,i+3));
      gl.uniformMatrix3fv(stage.model,false,data.subarray(i+3,i+12));draw(models.get(k));
   }
   if(!studio){
      camera(sky);fullscreen();
      if(strength>.01&&!scenePanel.reduced){
         camera(sparks);gl.uniform3fv(sparks.eye,eye);gl.uniform1f(sparks.clockTime,t);
         gl.enable(gl.BLEND);gl.blendFunc(gl.ONE,gl.ONE);gl.depthMask(false);
         for(let j=0;j<data[9];j++){
            const i=40+j*16,speed=field[9+j*2],brake=Math.min(1,Math.max(0,-field[8+j*2]/17));
            if(data[i+14]===0||speed<51||speed<82&&brake<.68)continue;
            if(Math.sin(data[i+15]*.24+j)+Math.sin(data[i+15]*.61)<1.23-brake*.55)continue;
            gl.uniform3fv(sparks.centre,data.subarray(i,i+3));
            gl.uniformMatrix3fv(sparks.model,false,data.subarray(i+3,i+12));
            gl.uniform1f(sparks.speed,speed);gl.uniform1f(sparks.braking,brake);
            gl.drawArrays(gl.TRIANGLES,0,54);
         }
         gl.depthMask(true);gl.disable(gl.BLEND);
      }
   }
   film(t,studio?0:data[13],strength);
 };
}
