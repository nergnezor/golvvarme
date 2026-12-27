#pragma once
const char page[] PROGMEM=R"HTML(<!doctype html><html lang="sv"><meta charset="utf-8">
<meta name="viewport" content="width=device-width,initial-scale=1">
<title>Golvvärme · Mellanfirmware</title>
<style>body{color-scheme:dark;background:#10121c;color:white;font:18px/1.5 system-ui;max-width:32rem;margin:10vh auto;padding:1rem}
h1{color:#92dfd3}button,input{font:inherit;max-width:100%;margin:1rem 0}button{background:#ccb0ff;color:#111;padding:.7rem;border:0;border-radius:1rem}strong{color:#ffc081}</style>
<h1>Golvvärme · OLED</h1>
<p>Service pågår. Värmen är avstängd.</p>
<strong>Avbrott vid tabellbyte kan kräva återställning via USB. Fortsätt bara med stabil ström, säkerhetskopia och tillgång till USB.</strong>
<p id="info">Läser kortet…</p>
<input hidden id="file" type="file" accept=".bin">
<button hidden id="go">Installera</button>
<p id="msg" role="status"></p>
<details hidden id="service"><summary>Servicelänk</summary>
<p>Den som har länken får uppdatera kortet utan lösenord. Den gäller tills du återkallar eller ersätter den. Använd bara på betrott lokalt nät.</p>
<button id="create">Skapa ny länk</button> <button id="revoke">Återkalla</button>
<textarea id="link" readonly hidden style="width:100%" rows="5"></textarea>
<p id="result" role="status"></p></details>
<script>
const el=id=>document.getElementById(id),info=el('info'),file=el('file'),go=el('go'),msg=el('msg')
const headers={}
async function start(){
 const delegated=location.pathname==='/service'
 if(delegated){
  const ticket=location.hash.slice(1)
  if(!/^[a-f0-9]{48}$/.test(ticket)){info.textContent='Öppna hela servicelänken.';return}
  headers['X-Service']=ticket
 }
 const res=await fetch('/api/status',{headers,cache:'no-store'})
 if(!res.ok){info.textContent='Åtkomst saknas. Öppna startsidan med administratörskontot.';return}
 const s=await res.json()
 if(!delegated){
  el('service').hidden=false
  for(const action of ['create','revoke'])el(action).onclick=async()=>{
   const out=el('link')
   out.hidden=true
   out.value=''
   el('result').textContent='Kontrollerar…'
   try{
    const reply=await fetch('/api/service',{method:'POST',headers:{'X-Control':s.nonce,'Content-Type':'text/plain'},body:action})
    if(!reply.ok)throw Error()
    if(action==='create'){
     const key=await reply.text()
     if(!/^[a-f0-9]{48}$/.test(key))throw Error()
     out.value=location.origin+'/service#'+key
     out.hidden=false
     out.select()
    }
    el('result').textContent=action==='create'?'Kopiera länken och håll den privat.':'Länken är återkallad.'
   }catch{el('result').textContent='Åtgärden kunde inte bekräftas.'}
  }
 }
 const step=s.step
 info.textContent=['Spärrad. Kontrollera kortet via USB.','Steg 1 · Välj samma bridge.bin igen för att flytta till första startplatsen.',
 'Steg 2 · Första startplatsen är aktiv. Tabellbytet tar bort den tomma filpartitionen och utökar båda programplatserna.',
 'Steg 3 · Ny tabell verifierad. Välj firmware.bin för OLED + Matter.'][step]||'Ladda om sidan.'
 if(!s.canUpdate){msg.textContent='Uppdatering spärrad. Kontrollera driftläget.';return}
 if(![1,2,3].includes(step))return
 go.hidden=false
 if(step===2)go.textContent='Bekräfta tabellbyte'
 else file.hidden=false
 go.onclick=async()=>{
  let body
  if(step===2){
   body=prompt('Risk för USB-återställning. Skriv BYT TABELL för att fortsätta.')
   if(body!=='BYT TABELL')return
  }else{
   body=file.files[0]
   if(!body||body.size<4096||body.size>(step===1?0x140000:0x1f0000))return msg.textContent='Kontrollera filstorleken.'
   const b=new Uint8Array(await body.slice(0,320).arrayBuffer())
   if(b[0]!==233||new TextDecoder().decode(b.slice(288,289+s.firmwareType.length))!==s.firmwareType+'\0')return msg.textContent='Fel firmware.'
  }
  go.disabled=true
  msg.textContent='Arbetar… Låt strömmen vara på.'
  try{
   const r=await fetch(step===2?'/api/migrate':'/api/firmware',{method:'POST',headers:{...headers,'X-Control':s.nonce,'Content-Type':step===2?'text/plain':'application/octet-stream'},body})
   if(!r.ok)throw Error()
   msg.textContent='Startar om…'
   setTimeout(()=>location.reload(),12000)
  }catch{msg.textContent='Kunde inte bekräfta resultatet. Bryt inte strömmen. Kontrollera status via webben eller USB.'}
 }
}
start().catch(()=>info.textContent='Kortet svarar inte. Ladda om sidan.')
</script></html>)HTML";
