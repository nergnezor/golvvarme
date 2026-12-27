#pragma once
const char page[] PROGMEM=R"HTML(<!doctype html><html lang="sv"><meta charset="utf-8">
<meta name="viewport" content="width=device-width,initial-scale=1">
<title>Golvvärme</title><style>
body{background:#10232b;color:#eff8f5;font:17px system-ui;margin:auto;max-width:48rem;padding:1rem}
article{background:#203943;border-radius:1rem;padding:1rem;margin:1rem 0}
input,select,button{font:inherit;border:0;border-radius:.45rem;padding:.45rem;margin:.25rem}
input[type=number]{width:5rem}button{background:#8ee4b6}small{color:#c6ddd9}
</style><h1>Golvvärme</h1><p id="state">Hämtar status…</p><p id="setup" hidden><a style="color:#8ee4b6" href="/install">Ny ägare eller nytt Wi-Fi? Byt hemnätverk här →</a></p><p id="matter" hidden><a style="color:#8ee4b6" href="/matter">Matter · Google Home och SmartThings →</a></p><main></main>
<h2>Givare</h2><pre id="scan"></pre><script>
const el=s=>document.querySelector(s)
let key
async function refresh(){
 try{
 let r=await fetch('/api/status',{cache:'no-store'});if(!r.ok)throw Error()
 let s=await r.json();key=s.nonce
 el("#setup").hidden=!s.localSetup
 el("#matter").hidden=s.variant!=="matter"||s.reserve
 el('#state').textContent=(s.armed?'Drift':'Spärrad')+' · Pump '+(!s.managed?'extern':s.pump?'på':'av')+(s.storage?'':' · Lagringsfel')+(s.reserve?' · Reservnät öppet':'')
 el('#scan').textContent=s.sensors.map(t=>t.id+'  '+(t.c??'Fel')).join('\n')
 s.zones.forEach((z,i)=>{
 let a=el('#z'+i)
 if(!a){
 a=document.createElement('article');a.id='z'+i
 a.innerHTML='<b></b><p></p><form>Börvärde °C <input required name="target" type="number" step="0.1" min="7" max="28"> <label><input name="enabled" type="checkbox">Aktiv</label> <button>Spara</button></form><small></small>'
 el('main').append(a)
 let f=a.querySelector('form')
 f.oninput=()=>f.dataset.dirty='1'
 f.onsubmit=async e=>{e.preventDefault()
 try{let res=await fetch('/api/zone',{method:'POST',headers:{'Content-Type':'application/json','X-Control':key},body:JSON.stringify({zone:i+1,target:+f.elements.target.value,enabled:f.elements.enabled.checked})})
 if(!res.ok)throw Error();delete f.dataset.dirty;refresh()}catch{alert('Kunde inte spara')}}
 }
 a.querySelector('b').textContent=z.name
 a.querySelector('p').textContent=(z.c===null?'Givarfel':z.c.toFixed(1)+' °C')+' · '+(z.valve?'Ventil på':z.demand?'Värmebehov':'Av')
 a.querySelector('small').textContent=z.id+' · Korrigering '+z.offset+' °C'
 let f=a.querySelector('form')
 if(!f.dataset.dirty&&!f.contains(document.activeElement)){f.elements.target.value=z.target;f.elements.enabled.checked=z.enabled}
 })
 }catch{el('#state').textContent='Kontakt saknas · Värden kan vara gamla'}
}
refresh();setInterval(refresh,10000)
</script></html>)HTML";
