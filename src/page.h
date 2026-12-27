#pragma once
const char page[] PROGMEM=R"HTML(<!doctype html><html lang="sv"><meta charset="utf-8">
<meta name="viewport" content="width=device-width,initial-scale=1">
<title>Golvvärme · Zoner</title><style>
*{box-sizing:border-box}
:root{color-scheme:dark;--gold:#ffbf70;--violet:#c3a6ff}
body{background:#08090f;color:#f5f4fc;font:16px system-ui;margin:auto;max-width:76rem;padding:clamp(12px,3vw,34px);font-variant-numeric:tabular-nums}
header,.top,form,#demo:not([hidden]),#state{display:flex;align-items:center;gap:.65rem;flex-wrap:wrap}
header,.top{justify-content:space-between}
header{border-left:18px solid var(--gold);border-bottom:7px solid var(--gold);border-bottom-left-radius:30px;padding:0 0 12px 14px;position:relative}
header:after{content:"";position:absolute;bottom:-7px;right:0;width:42%;height:7px;background:linear-gradient(to right,#08090f 5px,var(--violet) 5px 65%,#08090f 65% calc(65% + 5px),#85c9ff calc(65% + 5px));border-radius:0 9px 9px 0}
h1,h2,.top b,button{font-family:"Arial Narrow",system-ui;text-transform:uppercase;letter-spacing:.065em;font-weight:750}
h1{font-size:clamp(1.5rem,4vw,2.1rem);color:var(--gold);margin:0}
h2{font-size:1rem;color:var(--violet);margin:1.75rem 0 .4rem}
#state{font-size:.94rem;color:#ddd9ee;margin:1rem 0}
#state:before{content:"";width:3.3rem;height:.66rem;border-radius:20px;background:var(--violet)}
main{display:grid;grid-template-columns:repeat(auto-fit,minmax(min(100%,29rem),1fr));gap:1.3rem}
article{background:#12141f;border-radius:24px 8px 8px 24px;padding:1rem 1rem 1rem 1.35rem;position:relative;min-width:0}
article:before{content:"";position:absolute;inset:0 auto 0 0;width:32px;border:solid var(--line);border-width:5px 0 5px 9px;border-radius:24px 0 0 24px;pointer-events:none;mask:linear-gradient(#000 0 19%,transparent 19% calc(19% + 5px),#000 calc(19% + 5px) 79%,transparent 79% calc(79% + 5px),#000 calc(79% + 5px))}
.top b{background:var(--line);color:#0a0a12;border-radius:6px 25px 25px 6px;padding:.42rem 1.1rem .42rem .8rem;font-size:.95rem;overflow-wrap:anywhere}
.top output{font-size:clamp(1.65rem,4vw,2.1rem);font-weight:600;letter-spacing:-.03em;color:var(--line)}
input,select,button{font:inherit;border:1px solid #5b6274;padding:.5rem .75rem;border-radius:30px;background:#0b0c14}
input[type=number]{width:5.7rem}input[type=checkbox]{accent-color:var(--line);width:1rem;height:1rem;vertical-align:middle}
button{color:#090811;background:var(--line);border:0;cursor:pointer;font-size:.82rem;font-weight:750;padding:.7rem 1.1rem}
button:hover{filter:brightness(1.2)}
small,#scan,article p{color:#bfc3d6}article p{margin:.5rem 0;font-size:.92rem}
#demo{color:var(--gold);font-size:.94rem}select{color:white;cursor:pointer}
canvas{width:100%;height:160px;margin-top:.7rem;touch-action:pan-y}
form{font-size:.92rem;margin:.75rem 0;padding-top:.7rem;border-top:1px solid #303448}
pre{white-space:pre-wrap}small{overflow-wrap:anywhere}
@media(max-width:540px){header{border-left-width:11px;padding-left:9px}#demo:not([hidden]){gap:.4rem;font-size:.85rem}form{gap:.45rem}select,input{font-size:16px}.top{gap:.25rem}}
#chart{--line:var(--violet);margin-bottom:1.2rem}
canvas{height:clamp(195px,28vh,290px);display:block}
#legend,.step,#all{display:flex;align-items:center;gap:.45rem;flex-wrap:wrap}
#legend button{background:transparent;color:var(--line);border:1px solid var(--line);padding:.52rem .75rem;letter-spacing:0;text-transform:none;font-weight:600}
#legend button[aria-pressed=false]{opacity:.47;border-color:#626679}
#all[hidden]{display:none}#all{--line:var(--gold);justify-content:space-between;border:0;background:#191a26;border-radius:20px;padding:1rem;margin:1.2rem 0}
#all strong{font-size:1.05rem}
.step{flex-wrap:nowrap;gap:0;border:1px solid #494b61;background:#08090f;border-radius:30px}
.step button{background:transparent;color:var(--line);font-size:1.4rem;width:42px;padding:.25rem;line-height:1.5}
.step input{border:0;width:4rem;padding:.25rem;text-align:center;background:none;font-size:1.18rem;appearance:textfield}
.step input::-webkit-inner-spin-button{appearance:none}
.step span{color:#babfdb}
form{justify-content:space-between}
#notice{color:#a7e9c9}
@media(max-width:540px){#legend button{padding:.32rem .55rem}#chart{padding:.75rem .65rem .75rem 1rem}#all{padding:.7rem}#all strong{width:100%}#all button[type=submit]{padding:.7rem .8rem}}
#firmware{--line:var(--gold);background:#12141f;padding:1rem;border-radius:16px;margin-top:1.75rem}
#firmware[hidden],#progress[hidden]{display:none}
#firmware h2{margin:0}#firmware p,#progress{width:100%;margin:.2rem 0}
#binary{max-width:100%;min-width:0}#install:disabled{opacity:.55;cursor:default}
#progress{accent-color:var(--gold)}#updateNote{color:var(--gold)}
#mirror{margin:1rem 0;padding:1rem;background:#12141f;border-radius:16px}
#mirror summary{cursor:pointer;font-weight:bold;color:#92dfd3}
#screen{width:min(192px,100%);height:auto;image-rendering:pixelated;background:black;margin:1rem auto;border:6px solid black;border-radius:6px}
#live{text-align:center;margin:0;color:#ccd1de}
#plan{--line:var(--violet);padding:1rem;background:#12141f;border-radius:16px;margin-top:1.5rem}
#plan summary{cursor:pointer;color:var(--violet);font-weight:bold}
#editor{display:grid;grid-template-columns:minmax(180px,280px) 1fr;gap:1.5rem;margin-top:1rem}
#floor{width:100%;touch-action:none;user-select:none;background:#090b13;border-radius:8px}
#pins g{cursor:grab}#pins .chosen rect{stroke:white;stroke-width:.8}
#pins text{fill:#090811;text-anchor:middle;font:bold 6px system-ui}
#zonePick{display:flex;gap:.55rem;flex-wrap:wrap;margin:1.3rem 0}
#zonePick [aria-pressed=false]{background:transparent;color:var(--line);border:1px solid var(--line)}
#savePlan:disabled{opacity:.5;cursor:default}#undoPlan{background:#293044;color:white;margin:.6rem 0}
#planNote{color:var(--gold)}
@media(max-width:600px){#editor{display:flex;flex-direction:column;gap:0}#floor{max-height:48vh}#zonePick{margin:.5rem 0}}
</style><header><h1>Golvvärme</h1>
<label id="demo" hidden>Simulerade värden <select aria-label="Tidsintervall">
<option value="24">24 timmar</option><option value="72">3 dygn</option>
<option value="168" selected>7 dygn</option></select></label></header>
<p id="state">Hämtar status…</p><article id="chart" hidden><div id="legend"></div><canvas aria-label="Simulerade temperaturer i fem zoner"></canvas></article>
<form id="all" hidden><strong>Alla zoner</strong><span class="control"></span><button type="submit">Sätt alla</button></form>
<p id="pairing" hidden><a style="color:var(--violet)" href="/matter">Matter · Google Home och SmartThings →</a></p>
<div id="notice" role="status"></div><main></main>
<details id="mirror" hidden><summary>Visa OLED-skärmen live</summary>
<canvas id="screen" width="64" height="128" aria-label="Skärmbild från golvvärmens OLED"></canvas>
<p id="live" role="status">Väntar på bild…</p></details>
<details id="plan" hidden><summary>Placera zoner på OLED-skärmen</summary>
<div id="editor"><svg id="floor" viewBox="-1 7 66 122" aria-label="Nedre plan">
<path id="walls" stroke="#a9b5cb" stroke-width="1" stroke-linecap="square" fill="none"/><g id="pins"></g></svg>
<div><h2>Nedre plan</h2><p>Dra siffrorna till rätt rum eller välj en zon och tryck på planen. Använd piltangenterna för finjustering.</p>
<small>Siffrorna visar zonnummer. Placeringen påverkar bara OLED-skärmen.</small>
<div id="zonePick"></div><button id="savePlan">Spara placering</button> <button id="undoPlan">Ångra</button>
<p id="planNote" role="status"></p></div></div></details>
<h2>Givare</h2><pre id="scan"></pre>
<form id="firmware" hidden>
<h2>Uppdatera firmware</h2><small id="build"></small>
<p>Välj firmware.bin för <b id="model">esp32dev-oled</b> från en betrodd källa. Kortet startar om efter installationen.</p>
<p id="blocked">Uppdatering spärrad. Regleringen måste vara stoppad och kortet redo.</p>
<input id="binary" type="file" accept=".bin" aria-label="Firmware för OLED" required>
<button id="install" disabled>Installera</button>
<progress id="progress" max="1" value="0" hidden></progress>
<p id="updateNote" role="status"></p></form><details hidden id="service"><summary>Servicelänk</summary>
<p>Den som har länken får styra värmen, parkoppla Matter och uppdatera kortet utan lösenord. Den gäller tills du återkallar eller ersätter den. Använd bara på betrott lokalt nät.</p>
<button id="create">Skapa ny länk</button> <button id="revoke">Återkalla</button>
<textarea id="link" readonly hidden style="width:100%" rows="5"></textarea>
<p id="result" role="status"></p></details>
<script>
const delegated=location.pathname==='/service'
const extra=delegated?{'X-Service':location.hash.slice(1)}:{}
function apiFetch(url,opts={}){
 return fetch(url,{...opts,headers:{...opts.headers,...extra},credentials:delegated?'omit':'same-origin'})
}
if(delegated)document.querySelector('#pairing a').href='/service/matter'+location.hash

const el=s=>document.querySelector(s)
const colors=['#ffbf70','#9bcaff','#c3a6ff','#ff9687','#89dfcf']
const temp=v=>(v/10).toFixed(1).replace('.',',')+' °C'
let series,updated=0
const visible=new Set([0,1,2,3,4])
function redraw(){
 const c=el('#chart canvas')
 if(!series||el("#chart").hidden)return
 const hours=Number(el('select').value)
 const w=c.clientWidth,h=c.clientHeight,d=devicePixelRatio
 const g=c.getContext('2d')
 c.width=w*d;c.height=h*d;g.scale(d,d)
 const x=i=>30+(w-43)*i/hours,y=v=>10+(240-v)*(h-36)/60
 g.font='12px system-ui';g.fillStyle='#aab3c1';g.strokeStyle='#36384c'
 g.beginPath()
 for(let v=180;v<=240;v+=20){
  g.moveTo(x(0),y(v));g.lineTo(x(hours),y(v));g.fillText(v/10+'°',0,y(v)+4)
 }
 const step=hours===24?6:24
 for(let i=0;i<=hours;i+=step){
  g.moveTo(x(i),10);g.lineTo(x(i),h-26)
  g.textAlign='center'
  g.fillText(i===hours?'Nu':hours===24?(i-hours)+'h':(i-hours)/24+'d',x(i),h-6)
 }
 g.stroke()
 for(const index of visible){
  const values=series[index].slice(-hours-1),color=colors[index]
  g.beginPath();values.forEach((v,i)=>g.lineTo(x(i),y(v)))
  g.strokeStyle=color;g.lineWidth=2;g.lineJoin='round';g.stroke()
  g.beginPath();g.arc(x(hours),y(values[hours]),3,0,2*Math.PI);g.fillStyle=color;g.fill()
 }
}
el('select').onchange=redraw
window.addEventListener('resize',redraw)
let key
 if(!delegated){
  el('#service').hidden=false
  for(const action of ['create','revoke'])el('#'+action).onclick=async()=>{
   const out=el('#link')
   out.hidden=true
   out.value=''
   el('#result').textContent='Kontrollerar…'
   try{
    const reply=await fetch('/api/service',{method:'POST',headers:{'X-Control':key,'Content-Type':'text/plain'},body:action})
    if(!reply.ok)throw Error()
    if(action==='create'){
     const key=await reply.text()
     if(!/^[a-f0-9]{48}$/.test(key))throw Error()
     out.value=location.origin+'/service#'+key
     out.hidden=false
     out.select()
    }
    el('#result').textContent=action==='create'?'Kopiera länken och håll den privat.':'Länken är återkallad.'
   }catch{el('#result').textContent='Åtgärden kunde inte bekräftas.'}
  }
 }
function controls(f,name){
 const c=f.querySelector('.control')
 c.className='step'
 c.innerHTML='<button type="button" aria-label="Sänk">−</button><input required name="target" type="number" step="0.1" min="7" max="28" value="21"><span>°C</span><button type="button" aria-label="Höj">+</button>'
 const input=f.elements.target
 input.setAttribute('aria-label','Börvärde '+name)
 c.querySelectorAll('button').forEach((b,i)=>b.onclick=()=>{
  const t=Number.isFinite(input.valueAsNumber)?input.valueAsNumber:21
  input.value=Math.min(28,Math.max(7,t+(i ? 0.5 : -0.5))).toFixed(1)
  input.dispatchEvent(new Event('input',{bubbles:true}))
 })
 f.oninput=()=>{f.dataset.dirty='1';el('#notice').textContent=''}
}
async function save(f,body){
 const submit=f.querySelector('button[type=submit]')
 submit.disabled=true
 try{
  const res=await apiFetch('/api/zone',{method:'POST',headers:{'Content-Type':'application/json','X-Control':key},body:JSON.stringify({...body,target:f.elements.target.valueAsNumber})})
  if(!res.ok)throw Error()
  delete f.dataset.dirty
  if(body.all)document.querySelectorAll('main form').forEach(form=>form.elements.target.value=f.elements.target.value)
  el('#notice').textContent=(body.all?'Alla zoner':'Zon '+body.zone)+' · '+temp(f.elements.target.valueAsNumber*10)+' sparat'
  await refresh()
 }catch{el('#notice').textContent='Kunde inte spara. Kontrollera anslutningen.'}
 finally{submit.disabled=false}
}
const all=el('#all')
controls(all,'alla zoner')
all.onsubmit=e=>{e.preventDefault();save(all,{all:true})}
const map=el('#floor'),pins=el('#pins'),planNote=el('#planNote')
let points,savedPoints,chosen=0,drag,loadingPlan=false
function drawPins(){
 points.forEach(([x,y],i)=>{
  const pin=pins.children[i]
  pin.setAttribute('transform','translate('+x+' '+y+')')
  pin.classList.toggle('chosen',chosen===i)
  el('#zonePick').children[i].setAttribute('aria-pressed',chosen===i)
 })
 const overlap=points.some(([x,y],i)=>points.slice(0,i).some(([a,b])=>Math.abs(a-x)<18&&Math.abs(b-y)<15))
 planNote.textContent=overlap?'Flytta isär markörerna.':''
 el('#savePlan').disabled=overlap||JSON.stringify(points)===JSON.stringify(savedPoints)
}
function movePin(x,y){
 points[chosen]=[Math.min(54,Math.max(9,Math.round(x))),Math.min(120,Math.max(16,Math.round(y)))]
 drawPins()
}
function mapPoint(e){
 return new DOMPoint(e.clientX,e.clientY).matrixTransform(map.getScreenCTM().inverse())
}
map.onpointerdown=e=>{
 if(!points||!e.isPrimary||e.button!==0)return
 const p=mapPoint(e),pin=e.target.closest('g[data-zone]')
 if(pin){
  chosen=Number(pin.dataset.zone)
  drag={id:e.pointerId,x:p.x-points[chosen][0],y:p.y-points[chosen][1]}
  map.setPointerCapture(e.pointerId)
  drawPins()
 }else movePin(p.x,p.y)
}
map.onpointermove=e=>{
 if(drag&&drag.id===e.pointerId){
  const p=mapPoint(e)
  movePin(p.x-drag.x,p.y-drag.y)
 }
}
map.onlostpointercapture=map.onpointercancel=()=>{drag=null}
el('#undoPlan').onclick=()=>{points=savedPoints.map(pair=>pair.slice());drawPins()}
el('#savePlan').onclick=async()=>{
 const snapshot=JSON.stringify(points)
 el('#savePlan').disabled=true
 try{
  const response=await apiFetch('/api/plan',{method:'POST',headers:{'Content-Type':'application/json','X-Control':key},body:snapshot})
  if(!response.ok)throw Error()
  savedPoints=JSON.parse(snapshot)
  drawPins()
  if(snapshot===JSON.stringify(points))planNote.textContent='Placering sparad på kortet.'
 }catch{drawPins();planNote.textContent='Kunde inte spara. Kontrollera anslutningen.'}
}
async function loadPlan(s){
 if(!s.oledBuild||points||loadingPlan)return
 loadingPlan=true
 try{
  const res=await apiFetch('/api/plan',{cache:'no-store'})
  if(!res.ok)return
  const plan=await res.json()
  savedPoints=plan.zones
  points=savedPoints.map(pair=>pair.slice())
  el('#walls').setAttribute('d',plan.walls.map(([a,b,c,d])=>'M'+a+' '+b+'L'+c+' '+d).join(''))
  s.zones.forEach((z,i)=>{
   const b=document.createElement('button')
   b.textContent=z.name
   b.style.setProperty('--line',colors[i])
   b.onclick=()=>{chosen=i;drawPins()}
   b.onkeydown=e=>{
    const delta={ArrowLeft:[-1,0],ArrowRight:[1,0],ArrowDown:[0,1],ArrowUp:[0,-1]}[e.key]
    if(!delta)return
    e.preventDefault()
    chosen=i
    movePin(points[i][0]+delta[0],points[i][1]+delta[1])
   }
   el('#zonePick').append(b)
   pins.insertAdjacentHTML('beforeend','<g data-zone="'+i+'" fill="'+colors[i]+'"><rect x="-8.5" y="-6.5" width="17" height="13" rx="2"/><text y="2">'+(i+1)+'</text></g>')
  })
  drawPins()
  el('#plan').hidden=false
 }finally{loadingPlan=false}
}
const updateForm=el('#firmware'),fileInput=el('#binary'),updateButton=el('#install')
const updateNote=el('#updateNote'),meter=el('#progress')
let uploading=false,canUpdate=false,firmwareType
function updateState(s){
 el('#mirror').hidden=!s.oledBuild
 updateForm.hidden=!s.oledBuild
 firmwareType=s.firmwareType
 canUpdate=!!s.canUpdate
 el('#build').textContent='OLED · '+s.oledBuild
 el('#blocked').hidden=canUpdate
 updateButton.disabled=!canUpdate||!fileInput.files.length||uploading
}
fileInput.onchange=()=>{
 updateButton.disabled=!canUpdate||!fileInput.files.length||uploading
 updateNote.textContent=''
}
function upload(file){
 return new Promise((resolve,reject)=>{
  const req=new XMLHttpRequest()
  req.open('POST','/api/firmware')
  if(delegated)req.setRequestHeader('X-Service',extra['X-Service'])
  req.setRequestHeader('X-Control',key)
  req.setRequestHeader('Content-Type','application/octet-stream')
  req.timeout=120000
  req.upload.onprogress=e=>{
   if(e.lengthComputable)meter.value=e.loaded/e.total
   if(e.loaded===e.total)updateNote.textContent='Kortet kontrollerar filen…'
  }
  req.onload=()=>resolve(req.status)
  req.onerror=req.ontimeout=()=>reject(Error('Kontakten bröts. Kontrollera versionen efter omstart.'))
  req.send(file)
 })
}
updateForm.onsubmit=async e=>{
 e.preventDefault()
 if(uploading||!canUpdate||!fileInput.files.length)return
 const file=fileInput.files[0]
 uploading=true
 fileInput.disabled=updateButton.disabled=true
 try{
  const header=new Uint8Array(await file.slice(0,320).arrayBuffer())
  const marker=firmwareType
  if(file.size<4096||file.size>(marker==="golvvarme-oled-matter-v1"?0x1f0000:0x140000)||header[0]!==233||
     new TextDecoder().decode(header.slice(288,288+marker.length))!==marker)
    throw Error('Välj firmware.bin för rätt OLED-variant.')
  const id=Array.from(header.slice(176,184),v=>v.toString(16).padStart(2,'0')).join('')
  if(!confirm('Installera '+id+' och starta om kortet? Låt strömmen vara på.'))return
  const oldKey=key
  meter.hidden=false
  meter.value=0
  updateNote.textContent='Laddar upp…'
  const code=await upload(file)
  if(code!==200)throw Error(({409:'Stoppa regleringen före uppdatering.',422:'Kortet avvisade filen. Kontrollera OLED-bygget.',403:'Ladda om sidan och försök igen.'})[code]||'Uppdateringen misslyckades ('+code+').')
  updateNote.textContent='Kortet startar om…'
  for(let i=0;i<20;i++){
   await new Promise(done=>setTimeout(done,1500))
   let s
   try{
    const r=await apiFetch('/api/status',{cache:'no-store',signal:AbortSignal.timeout(2500)})
    if(r.ok)s=await r.json()
   }catch{}
   if(!s||s.nonce===oldKey)continue
   if(s.oledBuild!==id)throw Error('Kortet startade med en annan version. Kontrollera status.')
   location.replace(location.pathname+'?updated='+id+location.hash)
   return
  }
  throw Error('Kunde inte bekräfta omstarten. Ladda om sidan och kontrollera versionen.')
 }catch(err){updateNote.textContent=err.message}
 finally{
  uploading=false
  fileInput.disabled=false
  meter.hidden=true
  updateButton.disabled=!canUpdate
 }
}
async function refresh(){
 if(uploading)return
 try{
 let r=await apiFetch('/api/status',{cache:'no-store'});if(!r.ok)throw Error()
 let s=await r.json()
 if(uploading)return
 key=s.nonce
 el('#pairing').hidden=!('matterReady' in s)
 el('#model').textContent=s.firmwareType==='golvvarme-oled-matter-v1'?'OLED + Matter':'esp32dev-oled'
 updateState(s)
 loadPlan(s).catch(()=>{})
 if(s.oledBuild&&new URLSearchParams(location.search).get('updated')===s.oledBuild){
  history.replaceState(null,'','/')
  el('#notice').textContent='Uppdatering klar · '+s.oledBuild
 }
 el('#state').textContent=(s.armed?'Drift':'Spärrad')+' · Pump '+(!s.managed?'extern':s.pump?'på':'av')+(s.storage?'':' · Lagringsfel')
 if(!s.demo)series=null
 el('#demo').hidden=!s.demo
 if(s.demo&&(!series||Date.now()-updated>60000)){
  const response=await apiFetch('/api/demo',{cache:'no-store'})
  if(!response.ok)throw Error()
  series=await response.json();updated=Date.now()
 }
 el('#chart').hidden=!s.demo
 all.hidden=false
 if(!all.dataset.dirty&&!all.contains(document.activeElement)){
  all.elements.target.value=s.zones.every(z=>z.target===s.zones[0].target)?s.zones[0].target:''
  all.elements.target.placeholder='Olika'
 }
 el('#scan').textContent=s.sensors.map(t=>t.id+'  '+(t.c??'Fel')).join('\n')||'Inga givare hittades'
 s.zones.forEach((z,i)=>{
 let a=el('#z'+i)
 if(!a){
 a=document.createElement('article');a.id='z'+i
 a.style.setProperty('--line',colors[i])
 a.innerHTML='<div class="top"><b></b><output></output></div><p></p><form><span class="control"></span><label><input name="enabled" type="checkbox">Aktiv</label><button type="submit">Spara</button></form><small></small>'
 el('main').append(a)
 const f=a.querySelector('form')
 controls(f,z.name)
 f.onsubmit=e=>{e.preventDefault();save(f,{zone:i+1,enabled:f.elements.enabled.checked})}
 const b=document.createElement('button')
 b.style.setProperty('--line',colors[i])
 b.setAttribute('aria-pressed','true')
 b.onclick=()=>{
  if(visible.has(i)){if(visible.size===1)return;visible.delete(i)}else visible.add(i)
  b.setAttribute('aria-pressed',String(visible.has(i)));redraw()
 }
 el('#legend').append(b)
 }
 const name=z.name==='Zon '+(i+1)?'Zon 0'+(i+1):z.name
 a.querySelector('b').textContent=name
 el('#legend').children[i].textContent=name+(s.demo?' · '+temp(series[i].at(-1)):'')
 a.querySelector('output').textContent=s.demo?temp(series[i].at(-1)):z.c===null?'Givarfel':temp(z.c*10)
 a.querySelector('p').textContent=(s.demo?'Demo · ':'')+(z.valve?'Ventil på':z.demand?'Värmebehov':'Ventil av')
 a.querySelector('small').textContent=(s.demo?'Ingen givare kopplad':z.id)+' · Korrigering '+z.offset+' °C'
 let f=a.querySelector('form')
 if(!f.dataset.dirty&&!f.contains(document.activeElement)){f.elements.target.value=z.target;f.elements.enabled.checked=z.enabled}
 })
 redraw()
 }catch{el('#state').textContent='Kontakt saknas · Värden kan vara gamla'}
}
function paintOLED(bytes,pixels){
 for(let y=0;y<128;y++)for(let x=0;x<64;x++){
  const i=4*(64*y+x)
  const lit=bytes[(7-(x>>3))*128+y] & (128>>(x&7))
  pixels[i]=pixels[i+1]=pixels[i+2]=lit?255:0
  pixels[i+3]=255
 }
}
const mirror=el('#mirror'),screenCtx=el('#screen').getContext('2d'),live=el('#live')
let reading=false
async function showOLED(){
 if(reading||!mirror.open||mirror.hidden||document.hidden||uploading)return
 reading=true
 try{
  const r=await apiFetch('/api/oled',{cache:'no-store',signal:AbortSignal.timeout(3000)})
  if(!r.ok)throw Error(r.status===503?'OLED-skärmen svarar inte.':'Kunde inte hämta bilden.')
  const bytes=new Uint8Array(await r.arrayBuffer())
  if(bytes.length!==1024)throw Error('Fel bildstorlek.')
  const image=screenCtx.createImageData(64,128)
  paintOLED(bytes,image.data)
  screenCtx.putImageData(image,0,0)
  if(live.textContent!=='Live · 1 bild/s')live.textContent='Live · 1 bild/s'
 }catch(e){
  screenCtx.clearRect(0,0,64,128)
  live.textContent=e.name==='Error'?e.message:'Anslutningen till kortet bröts.'
 }finally{reading=false}
}
mirror.ontoggle=showOLED
document.addEventListener('visibilitychange',showOLED)
setInterval(showOLED,1000)
refresh();setInterval(refresh,10000)
</script></html>)HTML";
