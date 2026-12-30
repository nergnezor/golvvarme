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
form{font-size:.92rem;margin:.75rem 0;padding-top:.7rem;border-top:1px solid #303448}
pre{white-space:pre-wrap}small{overflow-wrap:anywhere}
@media(max-width:540px){header{border-left-width:11px;padding-left:9px}#demo:not([hidden]){gap:.4rem;font-size:.85rem}form{gap:.45rem}select,input{font-size:16px}.top{gap:.25rem}}
.step,#all{display:flex;align-items:center;gap:.45rem;flex-wrap:wrap}
#all[hidden]{display:none}#all{--line:var(--gold);justify-content:space-between;border:0;background:#191a26;border-radius:20px;padding:1rem;margin:1.2rem 0}
#all strong{font-size:1.05rem}
.step{flex-wrap:nowrap;gap:0;border:1px solid #494b61;background:#08090f;border-radius:30px}
.step button{background:transparent;color:var(--line);font-size:1.4rem;width:42px;padding:.25rem;line-height:1.5}
.step input{border:0;width:4rem;padding:.25rem;text-align:center;background:none;font-size:1.18rem;appearance:textfield}
.step input::-webkit-inner-spin-button{appearance:none}
.step span{color:#babfdb}
form{justify-content:space-between}
#notice{color:#a7e9c9}
@media(max-width:540px){#all{padding:.7rem}#all strong{width:100%}#all button[type=submit]{padding:.7rem .8rem}}
#firmware{--line:var(--gold);background:#12141f;padding:1rem;border-radius:16px;margin-top:1.75rem}
#firmware[hidden],#progress[hidden]{display:none}
#firmware h2{margin:0}#firmware p,#progress{width:100%;margin:.2rem 0}
#binary{max-width:100%;min-width:0}#install:disabled{opacity:.55;cursor:default}
#progress{accent-color:var(--gold)}#updateNote{color:var(--gold)}
#mirror{margin:1rem 0;padding:1rem;background:#000;border-radius:16px;color:white}
#views{max-width:min(46svh,480px);margin:0 auto 1rem}
#views svg{width:100%;display:block;overflow:visible}
@media(max-width:540px){#mirror{padding:.75rem .4rem}}
#views text{text-anchor:middle;font:700 8px system-ui;letter-spacing:-.3px;font-variant-numeric:tabular-nums}
#views .roomName{font:600 2.7px system-ui;letter-spacing:.05px}
#views .waves{animation:rise 3s linear infinite}
@keyframes rise{to{transform:translateY(-8px)}}
@media(prefers-reduced-motion:reduce){#views .waves{animation:none}}
#weekNote:empty{display:none}
#live,#weekNote{text-align:center;margin:0;color:#ccc}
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
body:not(.admin){background:black;padding:0;display:grid;min-height:100svh;place-items:center}
body:not(.admin)>:not(#mirror):not(#feedback){display:none!important}
body:not(.admin) #mirror{width:100%;margin:0;padding:0}
body:not(.admin) #views{max-width:min(100%,52svh);margin:0 auto}
body:not(.admin) #live{display:none}
#feedback{position:fixed;bottom:1rem;left:50%;transform:translateX(-50%);background:#fff;color:#000;font-weight:bold;padding:.5rem 1rem;border-radius:1rem;text-align:center;z-index:3}
#feedback:empty{display:none}
.adjust{cursor:pointer;touch-action:manipulation;outline:none}
.adjust:focus-visible circle,.adjust:active circle,.adjust.saved circle{fill:white}
.adjust:focus-visible path,.adjust:active path,.adjust.saved path{stroke:black}
.adjust[aria-disabled=true]{opacity:.36;cursor:default}
#views{display:grid;align-items:center;gap:1rem;grid-template-columns:minmax(0,1fr)}
#week.only .values{display:none}
#week.only .trace{opacity:1}
#curves{display:block;margin:.25rem auto;background:black;color:white;border:1px solid #666}
@media(min-width:740px){
body:not(.admin) #views{max-width:min(100%,82svh);grid-template-columns:repeat(2,minmax(0,1fr))}
}
.key{text-align:center;font:500 clamp(13px,1.8svh,17px)/1.45 system-ui;color:#ddd;margin:.3rem auto}
.key i{display:inline-block;width:1.6em;border-top:2px solid white;vertical-align:middle}
.key .dash{border-top-style:dashed}
#series{font-weight:700;color:white}
#views #week text{font:600 2.45px system-ui;letter-spacing:0;fill:white}
#views #week .axis{font-size:2.1px;fill:#bbb}
#week .trace{opacity:1}
</style><body><div id="feedback" role="status">Hämtar planritning…</div><header><h1>Golvvärme</h1>
</header><p id="state">Hämtar status…</p>
<section id="mirror" hidden>
<div id="views"><div><svg id="screen" viewBox="0 8 63 119" role="group" aria-label="Planritning med veckokurvor och aktuell temperatur"></svg><div class="key">Rumstemperatur · 7 dygn → nu<br>Streckad linje = mål · Skalstreck = 1 °C<br>Vågor betyder att värmen är på.</div></div><div><div class="key" id="series"></div><div class="key"><i></i> Rumstemperatur　<i class="dash"></i> Mål nu<br>1 ruta = 1 °C × 1 dygn · Tjock kurva vid kanten = utanför skalan</div><svg id="week" viewBox="0 0 63 134" role="img" aria-label="Temperatur senaste veckan"></svg>
<button type="button" id="curves" aria-pressed="false">Dölj siffror</button></div></div>
<p id="weekNote" role="status"></p>
<p id="live" role="status">Hämtar planritning…</p></section>
<form id="all" hidden><strong>Alla zoner</strong><span class="control"></span><button type="submit">Sätt alla</button></form>
<p id="pairing" hidden><a style="color:var(--violet)" href="/matter">Matter · Google Home och SmartThings →</a></p>
<div id="notice" role="status"></div><main></main>
<details id="plan" hidden><summary>Placera zoner på OLED-skärmen</summary>
<div id="editor"><svg id="floor" viewBox="-1 7 66 122" aria-label="Nedre plan">
<path id="walls" stroke="#a9b5cb" stroke-width="1" stroke-linecap="square" fill="none"/><g id="pins"></g></svg>
<div><h2>Nedre plan</h2><p>Dra siffrorna till rätt rum eller välj en zon och tryck på planen. Använd piltangenterna för finjustering.</p>
<small>Siffrorna visar zonnummer. Placeringen påverkar OLED-skärmen och webbplanen.</small>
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
const admin=new URLSearchParams(location.search).has('admin')
document.body.classList.toggle('admin',admin)
const delegated=location.pathname==='/service'
const extra=delegated?{'X-Service':location.hash.slice(1)}:{}
function apiFetch(url,opts={}){
 return fetch(url,{...opts,headers:{...opts.headers,...extra},credentials:delegated?'omit':'same-origin'})
}
if(delegated)document.querySelector('#pairing a').href='/service/matter'+location.hash
const el=s=>document.querySelector(s)
const colors=['#ffbf70','#9bcaff','#c3a6ff','#ff9687','#89dfcf']
const temp=v=>(v/10).toFixed(1).replace('.',',')+' °C'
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
  drawLive()
  drawPins()
  if(snapshot===JSON.stringify(points))planNote.textContent='Placering sparad på kortet.'
 }catch{drawPins();planNote.textContent='Kunde inte spara. Kontrollera anslutningen.'}
}
async function loadPlan(s){
 if(!s.oledBuild||points||loadingPlan)return
 loadingPlan=true
 try{
  const res=await apiFetch('/api/plan',{cache:'no-store',signal:AbortSignal.timeout(6000)})
  if(!res.ok)throw Error()
  const plan=await res.json()
  savedPoints=plan.zones
  geometry=plan;el('#feedback').textContent='';drawLive()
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
 if(uploading||refreshing||saving)return
 const generation=revision
 refreshing=true
 try{
 let r=await apiFetch('/api/status',{cache:'no-store',signal:AbortSignal.timeout(6000)});if(!r.ok)throw Error()
 let s=await r.json()
 if(uploading||generation!==revision)return
 if(!s.oledBuild)document.body.classList.add("admin")
 key=s.nonce
 el('#pairing').hidden=!('matterReady' in s)
 el('#model').textContent=s.firmwareType==='golvvarme-oled-matter-v1'?'OLED + Matter':'esp32dev-oled'
 updateState(s)
 loadPlan(s).catch(()=>{el('#feedback').textContent='Planritningen saknas'})
 if(s.oledBuild&&new URLSearchParams(location.search).get('updated')===s.oledBuild){
  history.replaceState(null,'','/')
  el('#notice').textContent='Uppdatering klar · '+s.oledBuild
 }
 el('#state').textContent=(s.armed?'Drift':'Spärrad')+' · Pump '+(!s.managed?'extern':s.pump?'på':'av')+(s.storage?'':' · Lagringsfel')
 current=s
 if(geometry)el('#feedback').textContent=''
 drawLive()
 if(s.oledBuild)readWeek()
 if(!admin&&s.oledBuild)return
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
 }
 const name=z.name==='Zon '+(i+1)?'Zon 0'+(i+1):z.name
 a.querySelector('b').textContent=name
 a.querySelector('output').textContent=z.shown===null?'Givarfel':fmt(z.shown)+' °C'
 a.querySelector('p').textContent=(s.demo?'Demo · ':'')+(z.valve?'Ventil på':z.demand?'Värmebehov':'Ventil av')
 a.querySelector('small').textContent=(s.demo?'Ingen givare kopplad':z.id)+' · Korrigering '+z.offset+' °C'
 let f=a.querySelector('form')
 if(!f.dataset.dirty&&!f.contains(document.activeElement)){f.elements.target.value=z.target;f.elements.enabled.checked=z.enabled}
 })
 }catch{if(generation!==revision)return
 el('#feedback').textContent='Kontakt saknas'
 el('#state').textContent='Kontakt saknas · Värden kan vara gamla';el('#mirror').hidden=true}finally{refreshing=false}
}
let refreshing=false,saving=false,revision=0
async function adjust(i,delta,button){
 if(saving||uploading||button.getAttribute('aria-disabled')==='true')return
 const target=Math.max(7,Math.min(28,Math.round((current.zones[i].target+delta)*10)/10))
 saving=true;revision++
 button.classList.add('saved')
 try{
  const response=await apiFetch('/api/zone',{method:'POST',headers:{'Content-Type':'application/json','X-Control':key},
   body:JSON.stringify({zone:i+1,target}),signal:AbortSignal.timeout(6000)})
  if(!response.ok)throw Error()
  const next=await response.json()
  if(Math.abs(next.zones[i].target-target)>.01)throw Error()
  current=next
  const focused=document.activeElement===button
  drawLive()
  const now=el('#'+button.id)
  if(now){
   if(focused)now.focus({preventScroll:true})
   now.classList.add('saved');setTimeout(()=>now.classList.remove('saved'),260)
  }
  el('#feedback').textContent=''
 }catch{
  button.classList.remove('saved')
  el('#feedback').textContent='Kunde inte bekräfta ändringen'
 }finally{saving=false}
}
let current,geometry,historyData=null,readingWeek=false
async function readWeek(){
 if(readingWeek||uploading)return
 readingWeek=true
 try{
  const r=await apiFetch('/api/week',{cache:'no-store',signal:AbortSignal.timeout(3000)})
  if(!r.ok)throw Error()
  const data=new DataView(await r.arrayBuffer())
  if(data.byteLength!==1280)throw Error()
  historyData=Array.from({length:5},(_,i)=>Array.from({length:64},(_,j)=>data.getFloat32((64*i+j)*4,true)))
 }catch{historyData=null}
 finally{readingWeek=false;drawLive()}
}
const fmt=n=>!Number.isFinite(n)?'–':String(Math.sign(n)*Math.round(Math.abs(n)))
function zoneBox([x,y],rooms){
 const bounds=rooms.find(([l,t,r,b])=>x>l&&x<r&&y>t&&y<b)
 if(!bounds)return [x,y,null]
 const [l,t,r,b]=bounds
 return [Math.max(l+9,Math.min(x,r-9)),t+10,bounds]
}
function traceY(value,target,mid,radius){
 return mid-Math.max(-radius,Math.min(radius,(value-target)*3))

}
function drawWeekly(){
 if(!current||!geometry)return
 const svg=el('#week'),s=current
 const signature=JSON.stringify([(historyData||readingWeek),savedPoints,s.demo,s.zones.map(z=>[z.name,fmt(z.shown),fmt(z.target),z.heating])])
 if(svg.dataset.frame===signature)return
 svg.replaceChildren()
 function add(parent,tag,attrs,text){
  const n=document.createElementNS('http://www.w3.org/2000/svg',tag)
  for(const [k,v] of Object.entries(attrs))n.setAttribute(k,v)
  if(text!==undefined)n.textContent=text
  parent.append(n);return n
 }
 {
  el('#series').textContent=s.demo?'7 dygn · Simulerade temperaturer':'Rumstemperatur · 7 dygn'
  const degrees=v=>Number.isFinite(v)?String(Math.round(v*10)/10).replace('.',',')+'°':'–'
  const caption=(x,y,text,anchor='middle',cls='axis',parent=svg)=>
   add(parent,'text',{x,y,class:cls,style:'text-anchor:'+anchor},text)
  s.zones.forEach((z,i)=>{
   const y=27*i,mid=y+13
   const row=historyData?.[i]||[],samples=row.filter(Number.isFinite)
   add(svg,'rect',{x:0,y:y+4.5,width:63,height:17,rx:1,fill:'#131313'})
   const values=add(svg,'g',{class:'values'})
   caption(1,y+3,(z.heating?'● ':'')+Array.from(z.name).slice(0,12).join(''),'start','zone')
   caption(62,y+3,'Nu '+degrees(z.shown)+'   Mål '+degrees(z.target),'end','reading',values)
   for(const step of [-2,-1,0,1,2]){
    const gy=mid-step*3
    caption(7.7,gy+.73,degrees(z.target+step),'end','axis degree')
    if(step===0)continue
    add(svg,'line',{x1:9,x2:61,y1:gy,y2:gy,stroke:'#383838','stroke-width':.18})
   }
   for(let j=1;j<7;j++){
    const x=9+j*52/7
    add(svg,'line',{x1:x,x2:x,y1:y+5,y2:y+21,stroke:'#383838','stroke-width':.18})
   }
   add(svg,'line',{class:'goal',x1:9,x2:61,y1:mid,y2:mid,stroke:'#bbb','stroke-width':.3,'stroke-dasharray':'1 1'})
   caption(9,y+24,'−7 dygn','start')
   caption(62,y+24,'Nu','end')
   if(!samples.length){caption(33,y+24,'Inga mätvärden');return}
   caption(32,y+24,'Min '+degrees(Math.min(...samples))+'   Max '+degrees(Math.max(...samples)),'middle','axis',values)
   const trace=add(svg,'g',{class:'trace'}),color='white'
   let d='',pen='M'
   historyData[i].forEach((v,j)=>{
    if(!Number.isFinite(v)){pen='M';return}
    const x=9+j*52/63,h=traceY(v,z.target,mid,7.8)
    if(Math.abs(v-z.target)*3>7.8)add(trace,'circle',{cx:x,cy:h,r:.68,fill:color})
    if(pen==='M'||j===63)add(trace,'circle',{cx:x,cy:h,r:.58,fill:color})
    d+=pen+x+' '+h;pen='L'
   })
   add(trace,'path',{d,fill:'none',stroke:color,'stroke-width':.45})
  })
  el('#weekNote').textContent=historyData||readingWeek?'':'Veckohistorik saknas'
  svg.dataset.frame=signature
  return
 }
}
function drawLive(){
 drawWeekly()
 if(!current||!geometry)return
 const svg=el('#screen'),s=current
 const signature=JSON.stringify([historyData||readingWeek,savedPoints,s.demo,s.zones.map(z=>[z.name,fmt(z.shown),z.target,z.heating])])
 if(svg.dataset.frame===signature)return
 svg.replaceChildren()
 function add(parent,tag,attrs,text){
  const n=document.createElementNS('http://www.w3.org/2000/svg',tag)
  for(const [k,v] of Object.entries(attrs))n.setAttribute(k,v)
  if(text!==undefined)n.textContent=text
  parent.append(n);return n
 }
 el('#weekNote').textContent=historyData||readingWeek?'':'Veckohistorik saknas'
 const backdrop=add(svg,'g',{}),labels=add(svg,'g',{})
 if(s.demo||!s.armed)add(labels,'text',{x:46.5,y:90.5,class:'roomName',fill:'white',stroke:'black','stroke-width':.45,'paint-order':'stroke'},s.demo?'DEMO':'STOPP')
 s.zones.forEach((z,i)=>{
  const color='white', [x,y,room]=zoneBox(savedPoints[i],geometry.rooms)
  if(room){
   const [l,t,r,b]=room
   const rect={x:l+.6,y:t+.6,width:r-l-1.2,height:b-t-1.2}
   add(backdrop,'rect',{...rect,fill:color,opacity:z.heating ? .14:.05})
   const mid=(t+b)/2,left=l+1.6,width=r-l-3.2
   add(backdrop,'line',{x1:left,x2:r-1.6,y1:mid,y2:mid,stroke:'#bbb','stroke-width':.35,'stroke-dasharray':'1 1'})
   if(b-t>=30)for(const dy of [-3,3])
    add(backdrop,'path',{d:'M'+(left-.65)+' '+(mid+dy)+'h1.3',stroke:'#ccc','stroke-width':.35})
   const row=historyData?.[i]||[]
   let curve='',pen='M'
   row.forEach((v,j)=>{
    if(!Number.isFinite(v)){pen='M';return}
    const px=left+j*width/63,radius=Math.max(1,(b-t)/2-12)
    const py=traceY(v,z.target,mid,radius)
    if(Math.abs(v-z.target)*3>radius)add(backdrop,'circle',{cx:px,cy:py,r:.68,fill:color})
    if(pen==='M'||j===63)add(backdrop,'circle',{cx:px,cy:py,r:.5,fill:color})
    curve+=pen+px+' '+py;pen='L'
   })
   if(curve)add(backdrop,'path',{class:'trend',d:curve,fill:'none',stroke:color,'stroke-width':.45})
   if(z.heating){
    const id='waves'+i
    add(add(backdrop,'clipPath',{id}),'rect',{...rect,y:b-9,height:8})
    const group=add(backdrop,'g',{'clip-path':'url(#'+id+')'})
    let d=''
    for(let row=t;row<b+12;row+=8)
     d+='M'+l+' '+row+' q4 -3 8 0 t8 0 t8 0 t8 0 t8 0'
    add(group,'path',{d,class:'waves',fill:'none',stroke:color,'stroke-width':.55,opacity:.32})
   }
  }
  if(!admin){
   for(const direction of [-1,1]){
    const cx=room?(direction<0?room[0]+6:room[2]-6):x+direction*5
    const cy=room?room[3]-6:y+5
    const group=add(labels,'g',{id:'adjust'+i+(direction<0?'minus':'plus'),class:'adjust',role:'button',tabindex:0,
     'aria-label':(direction<0?'Sänk ':'Höj ')+z.name+' en halv grad',
     'aria-disabled':direction<0?z.target<=7:z.target>=28,transform:'translate('+cx+' '+cy+')'})
    add(group,'rect',{x:-5,y:-5,width:10,height:10,fill:'transparent'})
    add(group,'circle',{r:3.85,fill:'black',stroke:'white','stroke-width':.32})
    add(group,'path',{d:direction<0?'M-1.7 0H1.7':'M-1.7 0H1.7M0 -1.7V1.7',stroke:'white','stroke-width':.55,'stroke-linecap':'round'})
    group.onclick=()=>adjust(i,direction*.5,group)
    group.onkeydown=e=>{if(e.key==='Enter'||e.key===' '){e.preventDefault();if(!e.repeat)group.onclick()}}
   }
  }
  const name=Array.from(z.name)
  add(labels,'text',{x,y:y-5.8,class:'roomName',fill:color},name.length>14?name.slice(0,13).join('')+'…':z.name)
  add(labels,'text',{x,y:y+2.2,fill:color},fmt(z.shown))
 })
 const d=geometry.walls.map(([a,b,c,d])=>'M'+a+' '+b+'L'+c+' '+d).join('')
 add(svg,'path',{d,stroke:'white','stroke-width':.65,'stroke-linecap':'round'})
 el('#live').textContent=(s.demo?'Demo · ':'')+'Sju dygn · Streckad linje visar måltemperaturen · Vågor visar värme'
 svg.dataset.frame=signature
}
el('#curves').onclick=function(){
 const only=el('#week').classList.toggle('only')
 this.setAttribute('aria-pressed',String(only))
 this.textContent=only?'Visa siffror':'Dölj siffror'
}
refresh()
setInterval(()=>{if(!document.hidden)refresh()},3000)
document.addEventListener('visibilitychange',()=>{if(!document.hidden)refresh()})
</script></html>)HTML";
