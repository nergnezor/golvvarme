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
<script>
const el=id=>document.getElementById(id),info=el('info'),file=el('file'),go=el('go'),msg=el('msg')
async function start(){
 const s=await (await fetch('/api/status',{cache:'no-store'})).json()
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
   const r=await fetch(step===2?'/api/migrate':'/api/firmware',{method:'POST',headers:{'X-Control':s.nonce,'Content-Type':step===2?'text/plain':'application/octet-stream'},body})
   if(!r.ok)throw Error()
   msg.textContent='Startar om…'
   setTimeout(()=>location.replace('/'),12000)
  }catch{msg.textContent='Kunde inte bekräfta resultatet. Bryt inte strömmen. Kontrollera status via webben eller USB.'}
 }
}
start().catch(()=>info.textContent='Kortet svarar inte. Ladda om sidan.')
</script></html>)HTML";
