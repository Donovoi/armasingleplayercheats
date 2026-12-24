"""Offline Omega Kit session report. No package, web server or network required."""
import json


def render(data: dict) -> str:
    # Script contents are raw text in HTML, even for application/json.
    payload = json.dumps(data, ensure_ascii=True, allow_nan=False, separators=(",", ":"))
    payload = payload.replace("<", "\\u003c").replace(">", "\\u003e").replace("&", "\\u0026")
    return _PAGE.replace("@DATA@", payload)


_PAGE = r"""<!doctype html>
<html lang="en">
<head>
<meta charset="utf-8">
<meta name="viewport" content="width=device-width, initial-scale=1">
<meta http-equiv="Content-Security-Policy" content="default-src 'none'; style-src 'unsafe-inline'; script-src 'unsafe-inline'; base-uri 'none'; form-action 'none'">
<title>Omega Kit | Performance</title>
<style>
:root{color-scheme:dark;--bg:#131817;--panel:#202725;--tile:#2a3330;--rule:#404c47;
 --ink:#f3f6ed;--sub:#b8c5bc;--amber:#ffb84e;--sage:#b7dda9}
*{box-sizing:border-box}
body{margin:0;background:var(--bg);color:var(--ink);font:16px/1.35 "Arial Narrow","Roboto Condensed","Segoe UI",sans-serif;font-variant-numeric:tabular-nums}
main{max-width:1376px;margin:auto;padding:20px clamp(12px,3vw,44px) 36px}
header,.flex,.controls,.legend{display:flex;align-items:center;justify-content:space-between;flex-wrap:wrap;gap:10px}
header{border-top:4px solid var(--amber);padding:15px 0}
h1,h2,p,dl,dd{margin:0}h1{font-size:clamp(24px,3vw,34px);line-height:1.12;margin-top:4px;overflow-wrap:anywhere}
h2{font-size:20px;line-height:1.25}p,small,time,dt,.label,.legend{font-size:14px;color:var(--sub)}
.label,dt{text-transform:uppercase;font-weight:700;letter-spacing:.06em;font-size:12px}
strong,.label{color:var(--sage)}.hot{color:var(--amber)}
section,article,aside{min-width:0;background:var(--panel);padding:15px 17px}
.grid,.stats{display:grid;gap:9px;margin-bottom:9px}
.grid{grid-template-columns:minmax(0,2fr) minmax(330px,1fr)}
.stats{grid-template-columns:repeat(4,1fr);gap:2px}
.stats>div{background:var(--tile);padding:11px 16px}
.stats dd{font-weight:700;font-size:25px;line-height:1.3}
.metrics{display:grid;grid-template-columns:repeat(3,1fr);gap:10px 5px;margin:13px 0}
.metrics dd{font-size:17px;font-weight:600}
.legend{justify-content:flex-start}.legend b{color:var(--amber);font-size:18px}
button,input,select{font:inherit;font-size:15px;color:var(--ink);border:0;background:#3b4843;border-radius:0;padding:7px 11px;min-height:34px}
button,select,input[type=range],canvas{cursor:pointer}button{font-weight:700}
button:hover:not(:disabled),button[aria-pressed=true]{background:var(--amber);color:#161a17}
button:disabled{opacity:.45;cursor:default}
:focus-visible{outline:2px solid var(--amber);outline-offset:2px}
canvas{display:block;width:100%;height:190px;margin-top:9px;touch-action:pan-y}
.controls{flex-wrap:nowrap;margin:4px 0 8px}.controls button{min-width:42px}
input[type=range]{min-width:40px;flex:1;accent-color:var(--amber);padding:0;margin:0;background:none}
#selection{border-left:3px solid var(--amber);overflow-wrap:anywhere}
#context{font-size:18px;margin-top:10px;font-weight:600}
#observed{max-height:86px;overflow:auto;line-height:1.55;color:var(--sage)}
#jobLabel:not(:empty){margin-top:10px}#asset,#jobs{max-height:76px;overflow:auto}#jobs{margin-top:7px;color:var(--amber)}
.scroll{overflow:auto;margin-top:10px;max-height:246px;scrollbar-color:var(--sub) var(--tile)}
table{border-collapse:separate;border-spacing:0;text-align:right;width:100%;font-size:15px}
td,th{white-space:nowrap;padding:7px 10px;border-bottom:1px solid var(--rule)}
th{position:sticky;top:0;background:var(--tile);color:var(--sub);font-size:14px;font-weight:600;z-index:1}
td:first-child,th:first-child,.left{text-align:left}
td.wrap{white-space:normal;overflow-wrap:anywhere;min-width:145px;max-width:360px}
tr.marked{background:#423a28}tr.active td:first-child{box-shadow:inset 3px 0 var(--sage)}
.scroll button{font-size:14px;padding:4px 8px;min-height:27px}
#filters{justify-content:flex-start;margin:15px 0 8px;gap:6px}
#search{flex:1;min-width:150px;background:#303b37;border-bottom:1px solid var(--sub)}
#search::placeholder{color:#c2cec6}
#mods{max-height:540px}#mods th{padding:0}
#mods th button{width:100%;text-align:inherit;background:transparent;color:inherit;padding:10px;font-size:14px}
#mods th button:hover,#mods th[aria-sort]{background:#50432e;color:var(--amber)}
#mods th button:focus-visible{outline-offset:-3px}
td small{display:block;font-size:12px;letter-spacing:.03em}
details summary{cursor:pointer;color:var(--sage);font-weight:600}
details ul{margin:7px 0;padding-left:18px;font-size:14px}
.note{margin-top:9px}.empty{padding:22px 0;color:var(--sub)}
footer{margin-top:14px}
@media(max-width:900px){.grid{grid-template-columns:1fr}.stats dd{font-size:21px}}
@media(max-width:580px){.stats{grid-template-columns:1fr 1fr}.stats>div,article,aside,section{padding:11px}
 #filters>*{max-width:100%;flex-grow:1}canvas{height:160px}td,th{padding:6px}}
</style>
</head>
<body>
<main>
<header><div><div class="label">Omega Kit &nbsp; / &nbsp; Performance</div><h1 id="world"></h1></div>
<div><strong id="state"></strong><br><time id="updated"></time></div></header>
<dl class="stats">
 <div><dt>Median sampled FPS</dt><dd id="median"></dd></div>
 <div><dt>Longest update</dt><dd id="longest"></dd></div>
 <div><dt>Updates ≥ 50 ms</dt><dd id="slow"></dd></div>
 <div><dt>Flagged windows</dt><dd class="hot" id="count"></dd></div>
</dl>
<div class="grid">
<article>
 <div class="flex"><h2>Timeline</h2><div class="legend"><select id="metric" aria-label="Timeline metric">
  <option value="worst">Longest gap (ms)</option><option value="p95">P95 gap (ms)</option><option value="fps">Engine FPS</option><option value="kit">Kit peak (ms)</option><option value="private">Private memory (MiB)</option>
 </select><span><b>◆</b> &nbsp;Drop</span></div></div>
 <canvas id="chart" aria-hidden="true"></canvas>
 <div class="controls">
  <button id="prev" aria-label="Previous sample">‹</button>
  <input type="range" min="0" value="0" step="1" id="cursor" aria-label="Selected sample">
  <button id="next" aria-label="Next sample">›</button>
 </div>
 <p>Click the chart or move the slider to inspect a window. FPS is the engine’s 10-frame average at its end. P95 is the gap at the 95th percentile. Positions mark the longest gap. Missing readings break the line.</p>
</article>
<aside id="selection" aria-live="polite" aria-atomic="true">
 <div class="flex"><h2 id="stamp"></h2><strong id="flag" class="hot"></strong></div>
 <div id="context"></div><p id="position"></p><p id="asset"></p>
 <dl class="metrics" id="metrics"></dl>
 <div class="label">Observed in this window</div><p id="observed"></p><div class="label" id="jobLabel"></div><p id="jobs"></p>
</aside>
</div>
<div class="grid">
 <section><div class="flex"><h2>Worst drops</h2><small>By longest update</small></div>
  <div class="scroll" id="drops"></div></section>
 <section><div class="flex"><h2>Observed areas</h2><small>100 m grid</small></div>
  <div class="scroll" id="areas"></div></section>
</div>
<section>
 <div class="flex"><h2>All mods &nbsp;<small id="shown" role="status"></small></h2><small id="log"></small></div>
 <p class="note">Gear, vehicles, previews and actions can be observed anywhere in a window. A shared window does not establish which mod caused a drop. Player prefab means the mod defines or changes the controlled character. This alone is excluded from observed windows. Unseen means no tracked interaction appeared in the window counts. Background scripts can still run. F8 measures Workshop item checks and 3D preview requests separately. Click an F8 peak to jump to its window.</p>
 <div id="filters" class="flex">
  <input id="search" type="search" placeholder="Filter by name or mod ID" aria-label="Filter by name or mod ID">
  <select id="role" aria-label="Mod role"><option value="">All roles</option></select>
  <select id="filter" aria-label="Mod activity"><option value="">All activity</option>
   <option value="at">Selected window</option><option value="active">Observed</option>
   <option value="timed">Timed F8 work</option><option value="scripts">Contains scripts</option><option value="worlds">Contains worlds</option><option value="player">Player prefab</option><option value="drops">With drops</option><option value="idle">Unseen</option>
   <option value="logged">With log entries</option>
  </select><button id="clear">Reset</button>
 </div>
 <div class="scroll" id="mods"></div>
 <p class="note" id="source"></p>
</section>
<footer><p>Update times measure elapsed time between player-controller updates. Kit peak measures Omega Kit controller work. Neither measures GPU presentation time. A dash means no reading was available.</p></footer>
</main>
<noscript>Enable JavaScript to inspect these offline measurements.</noscript>
<script type="application/json" id="data">@DATA@</script>
<script>
'use strict';
const $ = id => document.getElementById(id);
const {rows, mods, world, updated, finished, log} = JSON.parse($('data').textContent);
function node(tag, text, cls) {
 const el = document.createElement(tag);
 if (text !== undefined) el.textContent = text;
 if (cls) el.className = cls;
 return el;
}
const number = n => n.toLocaleString('en-US');
const time = t => [Math.floor(t/3600), Math.floor(t/60)%60, t%60].map(n=>String(n).padStart(2,'0')).slice(t<3600?1:0).join(':');
const pos = r => 'X '+r.x+'   /   Z '+r.z;
const ms = n => n>0 ? +(n.toFixed(2))+' ms' : '—';
const timing = t => t===0?'<1 ms':ms(t);
const names = new Map(mods.map(m=>[m.id,m.name]));
const drops = rows.map((_,i)=>i).filter(i=>rows[i].drop).sort((a,b)=>rows[b].worst-rows[a].worst);
const fps = rows.map(r=>r.fps).filter(n=>n>0).sort((a,b)=>a-b);
const half = Math.floor(fps.length/2);
const peak = rows.reduce((best,r,i)=>r.worst>rows[best].worst?i:best,0);
const slider = $('cursor'), chart = $('chart');
const jumpRows = new Map(), modRows = new Map();
let selected = drops[0] ?? peak;
$('world').textContent = (world||'Scenario').replace(/\.ent$/i,'').replace(/^CTI_Campaign_/,'Conflict / ').replaceAll('_',' ');
$('state').textContent = (finished?'Completed':'Session snapshot')+'   /   '+(rows.length?time(rows[rows.length-1].t):'No samples');
$('updated').textContent = updated;
$('median').textContent = fps.length ? (fps[half]+fps[Math.floor((fps.length-1)/2)])/2 : '—';
$('longest').textContent = rows.length ? ms(rows[peak].worst) : '—';
$('slow').textContent = number(rows.reduce((sum,r)=>sum+r.slow,0));
$('count').textContent = number(drops.length)+' / '+number(rows.length);
slider.max = Math.max(0,rows.length-1);
slider.disabled = rows.length<2;
const start = rows.length ? rows[0].t : 0;
const span = rows.length ? rows[rows.length-1].t-start : 0;
const metric = $('metric');
metric.onchange=draw;
const left = 44, right = 19;
function draw() {
 const c = chart.getContext('2d'), w = chart.clientWidth, h = chart.clientHeight;
 const dpr = window.devicePixelRatio || 1;
 chart.width = Math.round(w*dpr); chart.height = Math.round(h*dpr);
 c.scale(dpr,dpr);
 c.font = '12px "Segoe UI", sans-serif';
 c.fillStyle = '#b8c5bc';
 if (!rows.length) {c.fillText('No controller windows recorded.',12,40);return;}
 const base = h-26;
 const x = t => left+(w-left-right)*(span?(t-start)/span:0.5);
 const field=metric.value;
 const cap=rows.reduce((n,r)=>Math.max(n,r[field]),0);
 const step=cap>1000?300:cap>100?30:cap>30?15:3;
 const ceiling=Math.max(1,Math.ceil(cap/step))*step;
 const y = r => base-(base-12)*r[field]/ceiling;
 const valid = r => r[field]>0 || field==='kit';
 c.textAlign='right';
 for (let i=0;i<4;i++) {
  const v = ceiling*i/3, yy = base-(base-12)*i/3;
  c.fillText(v,left-8,yy+4);
  c.fillStyle='#404c47'; c.fillRect(left,yy,w-left-right,1); c.fillStyle='#b8c5bc';
 }
 c.textAlign='center';
 const ticks = Math.max(1,Math.min(span,Math.floor((w-left-right)/83)));
 for(let i=0;i<=(span?ticks:0);i++){
  const t = start+Math.round(i*span/ticks);
  c.fillText(time(t),Math.min(w-30,x(t)),h-4);
 }
 c.beginPath(); c.lineWidth=2; c.strokeStyle='#b7dda9';
 let connect=false, previousTime=0;
 for(const r of rows){
  if(valid(r)) {
   if(connect && r.t-previousTime<=Math.ceil(r.ms/1000)+1) c.lineTo(x(r.t),y(r)); else c.moveTo(x(r.t),y(r));
   c.fillStyle='#b7dda9'; c.fillRect(x(r.t)-1,y(r)-1,2,2);
  }
  connect=valid(r); previousTime=r.t;
 }
 c.stroke();
 c.fillStyle='#ffb84e';
 for(const i of drops){
  const px=x(rows[i].t),py=y(rows[i]);
  c.beginPath(); c.moveTo(px,py-5); c.lineTo(px+5,py); c.lineTo(px,py+5); c.lineTo(px-5,py); c.fill();
 }
 const r=rows[selected], px=x(r.t);
 c.fillStyle='#f3f6ed'; c.fillRect(px-0.75,5,1.5,base);
 if(valid(r)){c.beginPath(); c.arc(px,y(r),7,0,2*Math.PI); c.strokeStyle='#f3f6ed'; c.stroke();}
}
function select(i) {
 if(!rows.length) {
  $('prev').disabled=$('next').disabled=true;
  $('stamp').textContent='No samples'; $('observed').textContent='—'; draw(); return;
 }
 for(const row of jumpRows.get(selected)||[]) row.classList.toggle('marked',false);
 selected=i;
 const r=rows[i];
 slider.value=i;
 slider.setAttribute('aria-valuetext',time(r.t)+' / '+(r.fps||'Unavailable')+' FPS');
 $('prev').disabled=i===0; $('next').disabled=i===rows.length-1;
 $('stamp').textContent=time(r.t)+'  /  '+(r.fps||'—')+' FPS';
 $('flag').textContent=r.drop?'◆ DROP':'';
 $('context').textContent=r.context || 'No context';
 $('position').textContent=pos(r)+'  ·  '+number(r.frames)+' updates in '+(r.ms/1000).toFixed(1)+' s';
 $('asset').textContent=r.asset || 'No asset recorded';
 $('metrics').replaceChildren();
 for(const [k,v] of [['Worst gap',ms(r.worst)],['P95 gap',ms(r.p95)],['≥ 50 ms',r.slow],
  ['GPU',ms(r.gpu)],['Simulation',ms(r.sim)],['Render',ms(r.render)],
  ['Kit peak',r.kit+' ms'],['Private commit',r.private?number(r.private)+' MiB':'—'],['Window',number(i+1)]]){
  const pair=node('div');pair.append(node('dt',k),node('dd',v));$('metrics').append(pair);
 }
 $('observed').textContent=r.mods.map(id=>names.get(id)||id).join(' · ') || 'No mods observed';
 const jobs=Object.entries(r.tasks).sort((a,b)=>b[1].peak-a[1].peak);
 $('jobLabel').textContent=jobs.length?'F8 peaks by mod':'';
 $('jobs').replaceChildren();
 $('jobs').scrollTop=0;
 $('observed').scrollTop=0;
 for(const [id,job] of jobs){
  $('jobs').append(node('div',names.get(id)+' / '+job.kind+' / '+timing(job.peak)+' / '+job.item));
 }
 for(const row of jumpRows.get(i)||[]) row.classList.toggle('marked',true);
 draw();
 if($('filter').value==='at') showMods(); else highlightMods(new Set(r.mods));
}
slider.oninput=()=>select(+slider.value);
$('prev').onclick=()=>select(selected-1); $('next').onclick=()=>select(selected+1);
chart.onclick=e=>{
 if(!rows.length) return;
 const t=start+span*(e.clientX-chart.getBoundingClientRect().left-left)/(chart.clientWidth-left-right);
 select(rows.reduce((best,r,i)=>Math.abs(r.t-t)<Math.abs(rows[best].t-t)?i:best,0));
};
window.addEventListener('resize',draw);

function table(id, labels) {
 const el=node('table'), head=el.createTHead().insertRow();
 for (const label of labels) head.append(node('th',label));
 $(id).replaceChildren(el);
 return el.createTBody();
}
function jump(body,i,label,values){
 const row=body.insertRow(), b=node('button',label);
 if(!jumpRows.has(i)) jumpRows.set(i,[]);
 jumpRows.get(i).push(row);
 b.onclick=()=>{select(i);slider.focus({preventScroll:true});$('selection').scrollIntoView({block:'nearest'});};
 row.insertCell().append(b);
 for (const value of values) row.insertCell().textContent=value;
 return row;
}
if(drops.length) {
 const list=table('drops',['Time','Worst','P95','FPS','Position','Context']);
 const areas=new Map();
 for(const i of drops){
  const r=rows[i];
  jump(list,i,time(r.t),[ms(r.worst),ms(r.p95),r.fps||'—',pos(r),r.context]).lastChild.className='wrap left';
  const key=Math.floor(r.x/100)+','+Math.floor(r.z/100);
  if(!areas.has(key))areas.set(key,{i,n:0});
  areas.get(key).n++;
 }
 const grid=table('areas',['Worst position','Drops','Worst']);
 for(const {i,n} of [...areas.values()].sort((a,b)=>b.n-a.n))jump(grid,i,pos(rows[i]),[n,ms(rows[i].worst)]);
} else {
 $('drops').append(node('p','No drops flagged.','empty'));
 $('areas').append(node('p','No flagged positions.','empty'));
}

const roles=[...new Set(mods.map(m=>m.role))].sort();
for(const role of roles)$('role').append(new Option(role,role));
$('log').textContent=log.found?'Session log   /   '+number(log.errors)+' errors   /   '+number(log.warnings)+' warnings   /   '+number(log.ambiguous)+' ambiguous':(finished?'Session log unavailable':'Log analysis runs on exit');
$('source').textContent=log.found?'Log counts use named settings diagnostics and file references from the first 32 MiB of this launch. Expand a name to see indexed resources and example references. Indexed files may never run.':'Activity comes from in-game samples. Reopen the report after exit to see log counts when available.';
const columns=[['name','Mod / ID'],['role','Role'],['windows','Windows'],['drops','With drops'],['worst','Worst gap'],['checks','Checks'],['previews','3D views'],['peak','F8 peak'],['warnings','Warnings'],['errors','Errors']];
let sort='windows', descending=true;
const body=table('mods',columns.map(c=>c[1]));
const titles=body.parentNode.tHead.rows[0].cells;
for(const [i,[key,label]] of columns.entries()){
 const b=node('button',label);
 b.onclick=()=>{descending=sort===key?!descending:i>=2;sort=key;showMods();};
 titles[i].replaceChildren(b);
}
function highlightMods(seen){
 for(const [id,{row,tag}] of modRows){
  row.classList.toggle('active',seen.has(id));
  tag.textContent=id+(seen.has(id)?' · Selected window':'');
 }
}
function showMods(){
 const query=$('search').value.trim().toLowerCase().split(/\s+/);
 const role=$('role').value, filter=$('filter').value;
 const seen=new Set(rows[selected]?.mods||[]);
 const matched=mods.filter(m=>{
  if(role && m.role!==role)return false;
  const text=(m.name+' '+m.id).toLowerCase();
  if(!query.every(q=>text.includes(q)))return false;
  switch(filter){
   case 'at':return seen.has(m.id);
   case 'idle':return !m.windows;
   case 'active':return m.windows;
   case 'timed':return m.sample>=0;
   case 'scripts':return m.inventory?.scripts;
   case 'worlds':return m.inventory?.worlds;
   case 'player':return m.player;
   case 'drops':return m.drops;
   case 'logged':return log.found && (m.errors||m.warnings);
   default:return true;
  }
 });
 matched.sort((a,b)=>{
  const diff=typeof a[sort]==='string'?a[sort].localeCompare(b[sort]):a[sort]-b[sort];
  return (descending?-diff:diff)||a.name.localeCompare(b.name);
 });
 for(const [i,[key,label]] of columns.entries()){
  const th=titles[i];
  th.firstChild.textContent=label+(sort===key?(descending?' ▼':' ▲'):'');
  if(sort===key)th.setAttribute('aria-sort',descending?'descending':'ascending');else th.removeAttribute('aria-sort');
 }
 $('shown').textContent=matched.length+' / '+mods.length;
 const expanded=new Set([...body.querySelectorAll('details[open]')].map(d=>d.dataset.id));
 body.replaceChildren(); modRows.clear();
 for(const m of matched){
  const row=body.insertRow(), name=row.insertCell();
  name.className='wrap';
  if(m.inventory || (log.found && m.examples.length)){
   const detail=node('details'),list=node('ul');
   detail.dataset.id=m.id; detail.open=expanded.has(m.id);
   if(m.inventory){
    const inv=m.inventory;
    list.append(node('li',number(inv.scripts)+' scripts / '+number(inv.prefabs)+' prefabs / '+number(inv.worlds)+' worlds'));
   }
   for(const line of m.examples)list.append(node('li',line));
   detail.append(node('summary',m.name),list); name.append(detail);
  }else name.textContent=m.name;
  const tag=node('small');
  name.append(tag); if(m.player) name.append(node('small','Player prefab')); modRows.set(m.id,{row,tag});
  for(const value of [m.role,m.windows?number(m.windows):'Unseen',number(m.drops),ms(m.worst),number(m.checks),number(m.previews)])row.insertCell().textContent=value;
  const peakCell=row.insertCell();
  if(m.sample>=0){
   const job=rows[m.sample].tasks[m.id], b=node('button',timing(m.peak));
   b.title=job.kind+' / '+job.item;
   b.onclick=()=>{select(m.sample);slider.focus({preventScroll:true});$('selection').scrollIntoView({block:'nearest'});};
   peakCell.append(b);
  }else peakCell.textContent='\u2014';
  for(const value of [m.warnings,m.errors])row.insertCell().textContent=log.found?number(value):'\u2014';
 }
 highlightMods(seen);
 if(!matched.length){
  const cell=body.insertRow().insertCell();cell.colSpan=columns.length;cell.className='empty';cell.textContent='No matching mods.';
 }
}
for(const id of ['search','role','filter'])$(id).oninput=showMods;
$('clear').onclick=()=>{for(const id of ['search','role','filter'])$(id).value='';sort='windows';descending=true;showMods();};
showMods();
select(selected);
</script>
</body>
</html>
"""
