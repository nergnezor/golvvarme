#pragma once
const char ownerPage[] PROGMEM=R"HTML(<!doctype html><html lang="sv"><meta charset="utf-8">
<meta name="viewport" content="width=device-width,initial-scale=1">
<title>Golvvärme · Byt nätverk</title>
<style>body{margin:2rem auto;max-width:31rem;padding:0 1rem;font:18px/1.45 system-ui;color:#12333d;background:#f3f9f7}
label,input,button{display:block;width:100%;box-sizing:border-box;font:inherit}
input,button{border:1px solid #799795;border-radius:10px;padding:.65rem;margin:.25rem 0 1rem}
button{color:white;background:#096451}button:disabled{opacity:.55}a{color:#096451}#msg{font-weight:bold}</style>
<a href="/">← Se och ändra rumstemperaturer</a>
<h1>Byt hemnätverk</h1>
<p>Rummens inställningar finns kvar. Använd ett nät med 2,4 GHz. Stanna kvar på reservnätet även om mobilen varnar för att internet saknas.</p>
<form>
<label>Hemnätets namn<input name="ssid" required maxlength="32" autocapitalize="off" spellcheck="false"></label>
<label>Hemnätets lösenord<input type="password" name="psk" required minlength="8" maxlength="63" autocomplete="off"></label>
<label>Nytt lösenord för golvvärmen<input type="password" name="admin" required minlength="16" maxlength="64" autocomplete="new-password"></label>
<label>Upprepa det nya lösenordet<input type="password" name="repeat" required autocomplete="new-password"></label>
<p>Välj minst 16 tecken. Använd ett annat lösenord än till hemnätet och reservnätet.</p>
<button>Testa och spara</button></form>
<p id="msg" role="status"></p>
<script>
const form=document.querySelector('form'),btn=form.querySelector('button'),msg=document.querySelector('#msg')
let busy=false
async function poll(){
 try{
 const r=await fetch('/install/status',{cache:'no-store'})
 if(!r.ok)throw Error()
 const s=await r.json()
 busy=s.testing
 btn.disabled=busy
 if(s.saved){
 form.hidden=true
 msg.textContent='Klart! Anslut mobilen till ditt hemnät. Öppna http://'+s.ip+' och logga in som admin med ditt nya lösenord. Håll BOOT i fem sekunder för att stänga reservnätet.'
 }else if(s.error)msg.textContent='Kunde inte spara. Kontrollera nätets namn och lösenord och försök igen.'
 else if(busy)msg.textContent='Provar anslutningen i upp till en minut…'
 }catch{msg.textContent='Kontrollera att mobilen fortfarande är ansluten till Golvvarme-reserv.'}
 if(busy)setTimeout(poll,2500)
}
form.onsubmit=async e=>{
 e.preventDefault()
 const data=Object.fromEntries(new FormData(form))
 if(data.admin!==data.repeat){msg.textContent='Lösenorden för golvvärmen skiljer sig åt.';return}
 delete data.repeat
 btn.disabled=true;busy=true
 try{
 const r=await fetch('/install',{method:'POST',headers:{'Content-Type':'application/json','X-Control':'install'},body:JSON.stringify(data)})
 if(!r.ok){btn.disabled=busy=false;msg.textContent='Kontrollera längderna och välj olika lösenord.';return}
 }catch{}
 msg.textContent='Provar anslutningen…';setTimeout(poll,1500)
}
poll()
</script></html>)HTML";
