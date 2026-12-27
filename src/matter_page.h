#pragma once
static const char matterPage[] PROGMEM=R"HTML(<!doctype html>
<html lang="sv"><meta charset="utf-8"><meta name="viewport" content="width=device-width, initial-scale=1">
<title>Matter · Golvvärme</title>
<style>
body{background:#10232b;color:#eff8f5;font:17px/1.5 system-ui;margin:2rem auto;max-width:34rem;padding:0 1rem}
article{background:#203943;padding:1rem 1.2rem;border-radius:1rem;margin:1rem 0}
a,small{color:#8ee4b6}h1,h2{line-height:1.2}h2{font-size:1.15rem}
button{color:#10232b;background:#8ee4b6;border:0;border-radius:.6rem;padding:.75rem 1rem;font:inherit}
#digits{font: bold 1.45rem monospace;overflow-wrap:anywhere;user-select:all;display:block;margin:.7rem 0}
#code{text-align:center}#qr svg{display:block;width:min(100%,260px);height:auto;margin:auto;background:white}
</style>
<a href="/">← Golvvärme</a><h1>Matter</h1>
<article><strong id="status" role="status">Hämtar status…</strong><p id="info"></p>
<button hidden id="show">Visa parkopplingskod</button>
<section hidden id="code"><div id="qr"></div><output id="digits"></output>
<p>På samma mobil? Ange siffrorna manuellt i appen. På en annan skärm kan du skanna QR-koden.</p>
<button id="hide">Dölj kod</button> <p><small>Koden döljs efter två minuter.</small></p></section>
<p id="error" role="alert"></p></article>
<article id="first" hidden><h2>Första anslutningen</h2>
<p>Anslut mobilen och hubben till samma hemnät som golvvärmen.</p>
<p>I Google Home eller SmartThings, välj att lägga till en Matter-enhet. Skanna koden eller välj manuell inmatning. Namnge varje termostat efter rätt rum.</p>
<p>Detta är ett utvecklingsbygge. Appen kan kräva ett testkonto eller avvisa enheten.</p></article>
<article id="shared" hidden><h2>Anslut en app till</h2>
<p>Öppna enheten i appen där den redan finns. Välj att dela en Matter-enhet eller länka en annan tjänst. Använd den nya koden i nästa app.</p>
<p>Golvvärmen kan se att den är parkopplad men inte säkert vilken app som används.</p></article>
<script src="/matter/qr.js"></script><script>
const delegated=location.pathname==='/service/matter'
const extra=delegated?{'X-Service':location.hash.slice(1)}:{}
if(delegated)document.querySelector('a').href='/service'+location.hash

const el=id=>document.getElementById(id)
let token='',timer,seq=0,busy=false
function hide(){
 ++seq;clearTimeout(timer);el('digits').textContent='';el('qr').replaceChildren();el('code').hidden=true
}
function draw(value){
 const qr=qrcode(0,'M');qr.addData(value);qr.make()
 el('qr').innerHTML=qr.createSvgTag({cellSize:6,margin:24,scalable:true})
}
async function refresh(pair=false){
 if(busy)return
 busy=true
 const stamp=seq
 try{
  const r=await fetch(pair?'/api/matter/pair':'/api/matter',pair?
   {method:'POST',headers:{...extra,'X-Control':token},cache:'no-store'}:{headers:extra,cache:'no-store'})
  if(!r.ok)throw Error()
  const s=await r.json();token=s.nonce
  const allowed=s.ready&&!s.paired
  el('status').textContent=!s.ready?'Matter är inte redo':s.paired?'Parkopplad':s.open?'Öppen för parkoppling':'Inte parkopplad'
  el('info').textContent=!s.ready?'Kontrollera att centralen är ansluten till hemnätet.':s.paired?'Använd den första appen om du vill dela enheten.':s.open?'Visa koden när du är redo att lägga till enheten.':'Knappen öppnar parkoppling i fem minuter.'
  if(!allowed)hide()
  el('first').hidden=!allowed;el('shared').hidden=!s.paired
  if(pair&&allowed&&stamp===seq&&!document.hidden){
   if(!s.code)throw Error()
   el('error').textContent=''
   el('digits').textContent=s.code;el('code').hidden=false
   timer=setTimeout(hide,120000)
   try{const mt=decodeURIComponent(s.payload);if(!mt.startsWith('MT:'))throw Error();draw(mt)}
   catch{el('error').textContent='QR-koden saknas. Ange siffrorna i appen.'}
  }
  el('show').hidden=!allowed||!el('code').hidden
 }catch{
  hide();el('show').hidden=true;el('status').textContent='Kunde inte läsa Matter-status'
  el('error').textContent='Kontrollera inloggningen och hemnätet. Försök igen.'
 }finally{busy=false}
}
el('show').onclick=()=>refresh(true)
el('hide').onclick=()=>{hide();refresh()}
document.addEventListener('visibilitychange',()=>{if(document.hidden)hide();else refresh()})
window.addEventListener('pagehide',hide)
refresh();setInterval(()=>{if(!document.hidden)refresh()},5000)
</script></html>)HTML";
