'use strict';
const $=s=>document.getElementById(s);
const canvas=$('sky'),gl=canvas.getContext('webgl2',{antialias:false,alpha:false});
const topLayer=$('marks'),ctx=topLayer.getContext('2d');
let timeout;
function say(msg){$('message').textContent=msg;clearTimeout(timeout);timeout=setTimeout(()=>$('message').textContent='',5400)}
if(!gl){$('message').textContent='Enable WebGL 2 in your browser to display Earth.';throw Error('WebGL 2 required')}
function shader(type,src){
 const obj=gl.createShader(type);gl.shaderSource(obj,src);gl.compileShader(obj);
 if(!gl.getShaderParameter(obj,gl.COMPILE_STATUS))throw Error(gl.getShaderInfoLog(obj));return obj;
}
const prog=gl.createProgram();
gl.attachShader(prog,shader(gl.VERTEX_SHADER,`#version 300 es
out vec2 clip;
void main(){
 clip=vec2(gl_VertexID==1?3.:-1.,gl_VertexID==2?3.:-1.);
 gl_Position=vec4(clip,0.,1.);
}`));
gl.attachShader(prog,shader(gl.FRAGMENT_SHADER,`#version 300 es
precision highp float;
in vec2 clip;
uniform highp sampler2D colour,heights,waterMask;
uniform vec3 eye,front,east,up;
uniform vec2 scale;
uniform float shift;
out vec4 frag;
const float pi=3.14159265;
vec2 uv(vec3 n){
 return vec2(atan(n.x,n.z)/(2.*pi)+0.5,0.5-asin(clamp(n.y,-1.,1.))/pi);
}
float hash(vec2 p){
 vec3 q=fract(p.xyx*vec3(.1031,.1030,.0973));
 q+=dot(q,q.yzx+33.33);
 return fract((q.x+q.y)*q.z);
}
void main(){
 vec3 d=normalize(front+east*(clip.x-shift)*scale.x+up*clip.y*scale.y);
 float b=-dot(eye,d),c=dot(eye,eye)-1.,det=b*b-c;
 float edge=length(cross(d,eye));
 vec3 space=mix(vec3(.004,.014,.037),vec3(.022,.065,.104),.5+.5*clip.y);
 float star=hash(floor(gl_FragCoord.xy));
 space+=vec3(.65,.83,1.)*smoothstep(.9990,1.,star)*.64;
 if(det<0. || b<=0.){
   float halo=smoothstep(0.,.13,b)*exp(-max(0.,edge-1.)*85.);
   frag=vec4(space+vec3(.09,.4,.66)*halo,1.);return;
 }
 float t=b-sqrt(det);
 vec3 n=normalize(eye+t*d);
 float h=textureLod(heights,uv(n),0.).r*.001281;
 float t2=b-sqrt(det+2.*h+h*h);
 vec3 p=eye+t2*d;
 n=normalize(p);
 vec2 tc=uv(n);
 float lod=clamp(log2(max(.01,t)*1.6),0.,3.);
 vec3 base=textureLod(colour,tc,lod).rgb;
 vec3 relief=textureLod(heights,tc,lod).rgb;
 float ocean=textureLod(waterMask,tc,lod).r;
 vec3 land=pow(base,vec3(1.15,1.05,1.13))*vec3(.94,1.,.94);
 vec3 water=mix(vec3(.045,.44,.52),vec3(.02,.18,.31),smoothstep(.00,.27,relief.g));
 water=mix(water,vec3(.009,.057,.16),smoothstep(.25,.69,relief.g));
 if(n.y>.9962) water=vec3(.73,.85,.90);
 vec3 albedo=mix(land,water,ocean);
 float sun=clamp(dot(n,normalize(normalize(eye)+.8*up-.5*east)),0.,1.);
 float rim=1.-clamp(dot(n,-d),0.,1.);
 float fog=pow(rim,4.)*smoothstep(.012,.16,t);
 vec3 col=albedo*(.45+.78*sun);
 col+=vec3(.06,.26,.39)*fog;
 col=mix(col,vec3(.39,.69,.88),pow(rim,12.)*.64);
 frag=vec4(col,1.);
}`));
gl.linkProgram(prog);
if(!gl.getProgramParameter(prog,gl.LINK_STATUS))throw Error(gl.getProgramInfoLog(prog));
gl.useProgram(prog);
const u=s=>gl.getUniformLocation(prog,s);
async function tex(name,source,i){
 const img=new Image();img.src=source;await img.decode();
 gl.activeTexture(gl.TEXTURE0+i);
 gl.bindTexture(gl.TEXTURE_2D,gl.createTexture());
 gl.texParameteri(gl.TEXTURE_2D,gl.TEXTURE_WRAP_T,gl.CLAMP_TO_EDGE);
 gl.texParameteri(gl.TEXTURE_2D,gl.TEXTURE_WRAP_S,gl.REPEAT);
 gl.texImage2D(gl.TEXTURE_2D,0,gl.RGBA,gl.RGBA,gl.UNSIGNED_BYTE,img);
 gl.generateMipmap(gl.TEXTURE_2D);gl.uniform1i(u(name),i);
}
const {sin,cos,atan2,asin,sqrt,abs,PI,round,min,max}=Math,rad=PI/180,R=6371008.8,cap=2020.6208;
const dot=(a,b)=>a.reduce((s,v,i)=>s+v*b[i],0),mul=(a,x)=>a.map(v=>x*v),sum=(a,b)=>a.map((v,i)=>v+b[i]);
const unit=a=>mul(a,1/Math.hypot(...a));
const cross=(a,b)=>[a[1]*b[2]-a[2]*b[1],a[2]*b[0]-a[0]*b[2],a[0]*b[1]-a[1]*b[0]];
const clamp=(v,l,h)=>max(l,min(h,v)),wrap=a=>((a+540)%360+360)%360-180;
function basis(lat,lon){
 const a=lat*rad,b=lon*rad;
 const out=[sin(b)*cos(a),sin(a),cos(b)*cos(a)],e=[cos(b),0,-sin(b)];
 return [out,e,cross(out,e)];
}
const points=[[-32.526,115.722,81],[56.65,23.72,90],[34.91,-117.88,82],[35.676,139.65,94],[-.18,-78.47,90],[-33.93,18.42,55],[51.5,-.12,110]];
const cities=['Mandurah','Zemgale','Edwards','Tokyo','Quito','Cape Town','London'];
let lat,lon,hdg,v,alt,dist,time,burn,offset,origin,run=false,rate=1,rows=[],replay=null,follow=true,chase=false,zoom=2.75;
let custom=null;
let viewLat,viewLon,eye,front,east,up,sx,sy,shift,drag,pick=false,dirty=true,last=performance.now(),handle=null,live=false;
let w,h,keys=new Set(),sampleAt=0,importToken=0;
function reset(i=0,xy){
 replay=null;handle=null;live=false;importToken++;
 if(i===7&&!xy)xy=custom;
 if(xy)custom=xy;
 if(!xy&&i===7)i=0;
 $('place').selectedIndex=xy?7:i;
 [lat,lon,hdg]=xy||points[i];
 origin=xy?'Custom route':cities[i];v=200;alt=13700;time=0;burn=0;dist=0;offset=0;sampleAt=0;rate=1;rows=[];
 run=false;chase=false;follow=true;zoom=2.75;pick=false;
 $('thrust').value=100;$('thrust').disabled=false;$('seek').hidden=true;
 addPoint();paint();
}
function addPoint(){rows.push([time,lat,lon,alt,v,hdg,dist]);sampleAt=time+1}
function step(dt){
 const throttle=+$('thrust').value/100;
 const dir=(pos,neg)=>Number(keys.has(pos))-Number(keys.has(neg));
 const turn=dir('KeyD','KeyA');
 hdg=(hdg+turn*min(12,1550/max(v,50))*dt+360)%360;
 if(keys.has('ArrowUp')||keys.has('ArrowDown'))$('thrust').value=clamp(100*throttle+dir('ArrowUp','ArrowDown')*dt*42,0,100);
 if(throttle>=1){
  burn=min(140.7,burn+dt);const a=burn/140.7;
  v=200+(cap-200)*a*(.62+.38*a);
 }else{
  const target=200+throttle*351;
  v+=clamp(target-v,-24*dt,9*dt);
  burn=140.7*clamp((sqrt(.62**2+1.52*max(0,v-200)/(cap-200))-.62)/.76,0,1);
 }
 const q=min(1,burn/134);
 offset=clamp(offset+dir('KeyW','KeyS')*dt*245,-16500,12000);
 const prev=alt;alt+=clamp(clamp(13700+17420*q*q*(3-2*q)+offset,9000,36000)-alt,-v*.55*dt,v*.55*dt);
 const arc=sqrt(max(0,(v*dt)**2-(alt-prev)**2))/(R+alt);
 const [p,e,n]=basis(lat,lon),d=sum(mul(n,cos(hdg*rad)),mul(e,sin(hdg*rad)));
 const pos=sum(mul(p,cos(arc)),mul(d,sin(arc))),tangent=sum(mul(d,cos(arc)),mul(p,-sin(arc)));
 lat=asin(clamp(pos[1],-1,1))/rad;lon=atan2(pos[0],pos[2])/rad;
 const local=basis(lat,lon);hdg=(atan2(dot(tangent,local[1]),dot(tangent,local[2]))/rad+360)%360;
 dist+=arc*R/1000;time+=dt;
 if(time>=sampleAt)addPoint();
}
function playback(t){
 time=clamp(t,0,rows[rows.length-1][0]);
 let l=0,r=rows.length-1;
 while(r-l>1){const k=(l+r)>>1;if(rows[k][0]<=time)l=k;else r=k}
 const a=rows[l],b=rows[r],q=clamp((time-a[0])/(b[0]-a[0]||1),0,1);
 const mix=i=>a[i]+(b[i]-a[i])*q;
 lat=mix(1);lon=wrap(a[2]+wrap(b[2]-a[2])*q);alt=mix(3);v=mix(4);
 hdg=(a[5]+wrap(b[5]-a[5])*q+360)%360;dist=mix(6);
 $('seek').value=time;
}
function size(){
 w=innerWidth;h=innerHeight;const dpi=min(1.75,devicePixelRatio);
 for(const c of [canvas,topLayer]){c.width=round(w*dpi);c.height=round(h*dpi)}
 gl.viewport(0,0,canvas.width,canvas.height);ctx.setTransform(dpi,0,0,dpi,0,0);dirty=true;
}
function camera(){
 if(follow){viewLat=lat;viewLon=lon}
 const [p,e,n]=basis(viewLat,viewLon);
 shift=w>650?min(.39,320/w):0;sy=.49;sx=sy*w/h;
 if(chase){
  const d=sum(mul(n,cos(rad*hdg)),mul(e,sin(rad*hdg)));
  eye=sum(mul(p,1+(alt+21000)/R),mul(d,-68000/R));
  front=unit(sum(d,mul(p,-.36)));east=unit(cross(p,d));up=unit(cross(front,east));
 }else{eye=mul(p,zoom);front=mul(p,-1);east=e;up=n}
 gl.uniform3fv(u('eye'),eye);gl.uniform3fv(u('east'),east);gl.uniform3fv(u('front'),front);gl.uniform3fv(u('up'),up);
 gl.uniform2f(u('scale'),sx,sy);gl.uniform1f(u('shift'),shift);gl.drawArrays(gl.TRIANGLES,0,3);
}
function project(la,lo,metres=0){
 const p=basis(la,lo)[0],r=1+metres/R;
 if(dot(p,eye)<1-.000001)return;
 const v=sum(mul(p,r),mul(eye,-1)),z=dot(v,front);
 if(z<.000001)return;
 return [(1+shift+dot(v,east)/z/sx)*w*.5,(1-dot(v,up)/z/sy)*h*.5]
}
function atPixel(x,y){
 const d=unit(sum(front,sum(mul(east,(2*x/w-1-shift)*sx),mul(up,(1-2*y/h)*sy))));
 const b=-dot(eye,d),det=b*b-dot(eye,eye)+1;if(det<0||b<0)return;
 const p=sum(eye,mul(d,b-sqrt(det)));
 return [asin(clamp(p[1],-1,1))/rad,atan2(p[0],p[2])/rad,hdg]
}
function overlay(){
 ctx.clearRect(0,0,w,h);
 function line(data,col,weight){
  ctx.beginPath();let last;
  for(const p of data){
   if(p&&last&&Math.hypot(p[0]-last[0],p[1]-last[1])<w/3)ctx.lineTo(...p);
   else if(p)ctx.moveTo(...p);
   last=p;
  }
  ctx.strokeStyle=col;ctx.lineWidth=weight;ctx.stroke();
 }
 if(!chase&&zoom>1.35){
  for(let i=-75;i<=75;i+=15)line(Array.from({length:181},(_,j)=>project(i,2*j-180)),'#def7ff22',.7);
  for(let j=0;j<360;j+=15)line(Array.from({length:91},(_,i)=>project(i*2-90,j)),'#def7ff22',.7);
 }
 const path=[];
 for(let i=0;i<rows.length;i+=max(1,Math.ceil(rows.length/3500))){
  const r=rows[i];if(r[0]>time)break;path.push(project(r[1],r[2],r[3]))
 }
 const jet=project(lat,lon,alt);
 path.push(jet);line(path,'#062b37cf',5);line(path,'#78ffe1',2.3);
 if(jet){
  const [x,y]=jet;const next=project(clamp(lat+.001*cos(hdg*rad),-89.999,89.999),lon+.001*sin(hdg*rad)/max(.001,cos(lat*rad)),alt);
  ctx.save();ctx.translate(x,y);
  if(!chase&&next)ctx.rotate(atan2(next[0]-x,y-next[1]));
  ctx.strokeStyle='#72f5d48c';ctx.lineWidth=1;ctx.beginPath();ctx.arc(0,0,26,0,PI*2);ctx.stroke();
  ctx.fillStyle='#f7fffe';ctx.strokeStyle='#05232c';ctx.lineWidth=1.6;
  ctx.beginPath();for(const p of [[0,-20],[3,-12],[4,-5],[17,6],[17,9],[4,6],[4,10],[9,14],[9,16],[0,14],[-9,16],[-9,14],[-4,10],[-4,6],[-17,9],[-17,6],[-4,-5],[-3,-12]])ctx.lineTo(...p);
  ctx.closePath();ctx.stroke();ctx.fill();ctx.restore();
  if(!chase){
   ctx.save();ctx.font='bold 12px Consolas, monospace';ctx.fillStyle='#061d26ee';ctx.fillRect(x+31,y-13,96,26);
   ctx.fillStyle='#9ffff0';ctx.fillText('F-35B  /  01',x+36,y+4);ctx.restore()
  }
 }
}
const fmt=n=>round(n).toLocaleString('en-US');
function paint(){
 dirty=true;
 $('lat').textContent=abs(lat).toFixed(3)+'°'+(lat<0?'S':'N')+'   '+abs(lon).toFixed(3)+'°'+(lon<0?'W':'E');
 $('speed').textContent=fmt(v/.44704);$('alt').textContent=fmt(alt)+' m';
 $('heading').textContent=String(round(hdg)%360).padStart(3,'0')+'°';
 $('dist').textContent=dist.toLocaleString('en-US',{maximumFractionDigits:1})+' km';
 $('time').textContent=[time/3600,time/60%60,time%60].map(n=>String(Math.floor(n)).padStart(2,'0')).join(':');
 $('mode').textContent=replay?(live?'ARMA  /  LIVE':'ARMA  /  REPLAY'):'FREE FLIGHT';
 $('name').textContent=origin;
 $('pct').textContent=replay?'Track':$('thrust').value+'%';
 $('burn').textContent=replay?'Recorded flight  /  '+rows.length+' samples':(v>=cap-.001?'Record speed  /  Cruise':$('thrust').value==100?'Boost  /  '+(140.7-burn).toFixed(1)+' s to peak':'Throttle control');
 $('fly').textContent=run?'Ⅱ   Pause':(replay?'▶   Replay':'▶   Fly');
 $('rate').textContent=rate+'× time';$('camera').textContent=chase?'Globe view':'Chase view';
}
function frame(t){
 let dt=min(.25,(t-last)/1000)*rate;last=t;
 if(run&&!$('help').open){
  if(replay){
   playback(time+dt);
   if(time>=rows[rows.length-1][0])run=false;
  }else while(dt>0){const stepSize=min(dt,.1);step(stepSize);dt-=stepSize}
  paint()
 }
 if(dirty){camera();overlay();dirty=false}
 requestAnimationFrame(frame);
}
function toggle(){
 if(replay&&time>=rows[rows.length-1][0])playback(0);
 live=false;run=!run;paint()
}
$('fly').onclick=toggle;
$('reset').onclick=()=>reset($('place').selectedIndex);
$('rate').onclick=()=>{rate=rate>=256?1:rate*4;paint()};
$('camera').onclick=()=>{chase=!chase;follow=true;paint()};
$('center').onclick=()=>{follow=true;zoom=2.75;chase=false;paint()};
$('about').onclick=()=>$('help').showModal();$('done').onclick=()=>$('help').close();
$('place').onchange=e=>{
 const i=e.target.selectedIndex;if(i<7)return reset(i);
 pick=true;chase=false;zoom=2.75;run=false;paint();say('Click a point on Earth for your departure.')
};
addEventListener('resize',size);
addEventListener('keydown',e=>{
 if($('help').open||e.target.tagName==='SELECT')return;
 if(e.code==='Space'){e.preventDefault();if(!e.repeat)toggle();return}
 if(e.code==='KeyC'&&!e.repeat)$('camera').click();
 keys.add(e.code)
});
addEventListener('keyup',e=>keys.delete(e.code));addEventListener('blur',()=>keys.clear());
topLayer.onwheel=e=>{e.preventDefault();chase=false;zoom=1+clamp((zoom-1)*Math.exp(clamp(e.deltaY*.0015,-1,1)),.007,6);dirty=true};
topLayer.onpointerdown=e=>{if(chase)return;topLayer.setPointerCapture(e.pointerId);drag=[e.clientX,e.clientY,viewLat,viewLon]};
topLayer.onpointermove=e=>{
 if(!drag)return;
 follow=false;const m=min(1.5,zoom-1)*75/h;
 viewLat=clamp(drag[2]+(e.clientY-drag[1])*m,-89.8,89.8);viewLon=wrap(drag[3]-(e.clientX-drag[0])*m/max(.2,cos(viewLat*rad)));dirty=true
};
function choose(e){const p=atPixel(e.clientX,e.clientY);if(!p)return;reset(0,p);$('place').selectedIndex=7}
topLayer.onpointerup=e=>{if(pick&&drag&&Math.hypot(e.clientX-drag[0],e.clientY-drag[1])<5)choose(e);drag=null};
topLayer.onpointercancel=()=>drag=null;
topLayer.ondblclick=e=>{if(!chase)choose(e)};
$('seek').oninput=e=>{run=false;live=false;playback(+e.target.value);paint()};
function parse(text){
 if(!text.startsWith('seconds,latitude,longitude,metres,mps,heading,ground_km'))throw Error('Choose the OmegaEarthTrack.txt file from the game profile.');
 const result=[];
 for(const line of text.trim().split(/\r?\n/).slice(1)){
  const a=line.split(',').map(Number);
  if(a.length!==7||!a.every(Number.isFinite)||a[0]<0||abs(a[1])>90||abs(a[2])>180||a[3]<-500||a[3]>100000||a[4]<0||a[4]>4000||a[0]<=(result.at(-1)?.[0]??-1))continue;
  result.push(a);
 }
 if(result.length<2)throw Error('The track needs at least two samples. Try again after takeoff.');
 return result
}
function loadTrack(data,watch=false,refresh=false){
 rows=parse(data);replay=true;live=watch;pick=false;
 if(!refresh){
  const first=rows[0];
  const start=points.findIndex(p=>abs(p[0]-first[1])<.02&&abs(p[1]-first[2])<.02);
  $('place').selectedIndex=start>=0?start:7;
  custom=first.slice(1,3).concat(first[5]);origin=start<0?'F-35B':cities[start];
  follow=true;zoom=1+clamp(rows.at(-1)[6]/2300,.17,1.75);chase=false;rate=1;run=false
 }
 $('seek').hidden=false;$('seek').max=rows.at(-1)[0];$('seek').step=.1;$('thrust').disabled=true;
 playback(rows.at(-1)[0]);paint()
}
async function read(file,watch){
 if(file.size>10000000)throw Error('This file exceeds the 10 MB track limit.');
 const token=importToken;const data=await file.text();if(token===importToken)loadTrack(data,watch);
}
$('watch').onclick=async()=>{
 if(!window.showOpenFilePicker){$('import').click();return}
 try{
  const [f]=await showOpenFilePicker({multiple:false,types:[{description:'OmegaEarthTrack',accept:{'text/plain':['.txt']}}]});
  importToken++;await read(await f.getFile(),true);handle=f;
 }catch(e){if(e.name!=='AbortError')say(e.message)}
};
$('import').onchange=async e=>{try{if(e.target.files.length){importToken++;await read(e.target.files[0],false)}}catch(err){say(err.message)}};
setInterval(async()=>{
 if(!handle||!live)return;
 const token=importToken;
 try{const f=await handle.getFile();if(f.size>1e7)throw Error();const data=await f.text();if(live&&token===importToken)loadTrack(data,true,true)}
 catch{if(token===importToken){live=false;say('Track paused. Reopen the file to reconnect.');paint()}}
},1500);
$('kml').onclick=()=>{
 const track=rows.filter(r=>r[0]<=time);
 if(track.length<2){say('Fly a little farther before exporting.');return}
 const coords=track.map(r=>r[2].toFixed(6)+','+r[1].toFixed(6)+','+r[3].toFixed(1)).join('\n');
 const kml='<?xml version="1.0" encoding="UTF-8"?><kml xmlns="http://www.opengis.net/kml/2.2"><Placemark><name>Omega Flight</name><Style><LineStyle><color>ffd4f572</color><width>4</width></LineStyle></Style><LineString><altitudeMode>absolute</altitudeMode><coordinates>'+coords+'</coordinates></LineString></Placemark></kml>';
 const link=document.createElement('a');link.href=URL.createObjectURL(new Blob([kml],{type:'application/vnd.google-earth.kml+xml'}));link.download='Omega-Flight.kml';link.click();setTimeout(()=>URL.revokeObjectURL(link.href),1000)
};
size();reset();
if(window.lastFlight)try{loadTrack(atob(window.lastFlight))}catch(e){say(e.message)}
Promise.all([tex('colour',earthTexture,0),tex('heights',earthHeight,1),tex('waterMask',landMask,2)]).then(()=>requestAnimationFrame(frame)).catch(()=>say('Unable to load globe data. Check that the Earth folder is complete.'));
