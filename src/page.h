#pragma once
const char page[] PROGMEM=R"HTML(<!doctype html><html lang="sv"><meta charset="utf-8">
<meta name="viewport" content="width=device-width,initial-scale=1">
<title>Golvvärme</title><style>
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
</style><header><h1>Golvvärme</h1>
<label id="demo" hidden>Simulerade värden <select aria-label="Tidsintervall">
<option value="24">24 timmar</option><option value="72">3 dygn</option>
<option value="168" selected>7 dygn</option></select></label></header>
<p id="state">Hämtar status…</p><article id="chart" hidden><div id="legend"></div><canvas aria-label="Simulerade temperaturer i fem zoner"></canvas></article>
<form id="all" hidden><strong>Alla zoner</strong><span class="control"></span><button type="submit">Sätt alla</button></form>
<div id="notice" role="status"></div><main></main>
<h2>Givare</h2><pre id="scan"></pre><script>
const el=s=>document.querySelector(s)
const colors=['#ffbf70','#9bcaff','#c3a6ff','#ff9687','#89dfcf']
const temp=v=>(v/10).toFixed(1).replace('.',',')+' °C'
let series,updated=0
const visible=new Set([0,1,2,3,4])
function redraw(){
 const c=el('canvas')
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
  const res=await fetch('/api/zone',{method:'POST',headers:{'Content-Type':'application/json','X-Control':key},body:JSON.stringify({...body,target:f.elements.target.valueAsNumber})})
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
async function refresh(){
 try{
 let r=await fetch('/api/status',{cache:'no-store'});if(!r.ok)throw Error()
 let s=await r.json();key=s.nonce
 el('#state').textContent=(s.armed?'Drift':'Spärrad')+' · Pump '+(!s.managed?'extern':s.pump?'på':'av')+(s.storage?'':' · Lagringsfel')
 if(!s.demo)series=null
 el('#demo').hidden=!s.demo
 if(s.demo&&(!series||Date.now()-updated>60000)){
  const response=await fetch('/api/demo',{cache:'no-store'})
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
refresh();setInterval(refresh,10000)
</script></html>)HTML";
