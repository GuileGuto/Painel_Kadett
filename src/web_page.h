#pragma once
// Página de ajustes servida pelo ESP (aba Ajustes / Atualizar / Info). Sem dependências externas.
static const char WEB_PAGE[] = R"HTML(<!DOCTYPE html>
<html lang="pt-BR"><head><meta charset="utf-8">
<meta name="viewport" content="width=device-width,initial-scale=1">
<title>Painel Kadett</title>
<style>
:root{--bg:#0b0b0b;--card:#181818;--line:#262626;--txt:#ededed;--dim:#8a8a8a;--ok:#2ec27e;--warn:#f5a524;--crit:#e5484d;--cold:#3b9eff}
*{box-sizing:border-box}body{margin:0;background:var(--bg);color:var(--txt);font:15px/1.4 system-ui,-apple-system,Segoe UI,Roboto,sans-serif}
main{max-width:480px;margin:0 auto;padding:16px 14px 40px}
h1{font-size:20px;font-weight:600;margin:4px 0 2px}.sub{color:var(--dim);font-size:13px;margin-bottom:14px}
.tabs{display:flex;gap:4px;background:#141414;border-radius:10px;padding:4px;margin-bottom:16px;position:sticky;top:0;z-index:2}
.tabs button{flex:1;border:0;background:none;color:var(--dim);padding:9px 0;border-radius:7px;font:inherit;cursor:pointer}
.tabs button.on{background:#2a2a2a;color:var(--txt)}
.sec{font-size:12px;letter-spacing:.06em;margin:18px 2px 8px}
.card{background:var(--card);border-radius:10px;padding:10px 12px;margin-bottom:8px}
.card label{display:block;color:var(--dim);font-size:13px;margin-bottom:6px}
.row{display:flex;gap:8px;align-items:center}
.row input{flex:1;min-width:0}
input[type=number],input[type=password],input[type=text]{width:100%;background:#0f0f0f;border:1px solid var(--line);border-radius:8px;color:var(--txt);font:inherit;font-size:17px;padding:8px 10px}
input:focus{outline:none;border-color:#555}
.unit{color:var(--dim);font-size:13px;white-space:nowrap}
.chk{display:flex;gap:10px;align-items:flex-start;color:var(--txt);font-size:14px}
.chk input{width:20px;height:20px;margin-top:1px;accent-color:var(--ok)}
.hint{color:var(--dim);font-size:12px;margin-top:6px}
.btn{display:block;width:100%;border:0;border-radius:10px;padding:13px;font:inherit;font-weight:600;cursor:pointer;margin-top:10px}
.pri{background:var(--ok);color:#04342c}.sec2{background:#222;color:var(--txt)}
.err{color:var(--crit);font-size:14px;margin-top:10px;min-height:1em}
.grid{display:grid;grid-template-columns:1fr 1fr;gap:8px}
.big{font-size:26px;font-variant-numeric:tabular-nums}
.kv{display:flex;justify-content:space-between;padding:7px 0;border-bottom:1px solid var(--line)}.kv:last-child{border:0}
.kv span:first-child{color:var(--dim)}
.overlay{position:fixed;inset:0;background:rgba(0,0,0,.85);display:none;align-items:center;justify-content:center;padding:24px;text-align:center;z-index:9}
.overlay div{max-width:320px}.overlay b{display:block;font-size:18px;margin-bottom:8px}
[hidden]{display:none!important}
</style></head><body><main>
<h1>Painel Kadett</h1><div class="sub" id="sub">carregando…</div>
<nav class="tabs"><button class="on" data-t="aj">Ajustes</button><button data-t="up">Atualizar</button><button data-t="in">Info</button></nav>

<form id="aj">
<div class="sec" style="color:var(--ok)">ROTAÇÃO</div>
<div class="card"><label for="rpmCut">Corte</label><div class="row"><input type="number" id="rpmCut" name="rpmCut" step="50" inputmode="numeric"><span class="unit">rpm</span></div></div>
<div class="card"><label for="rpmShiftWarn">Amarelo a partir de</label><div class="row"><input type="number" id="rpmShiftWarn" name="rpmShiftWarn" step="50" inputmode="numeric"><span class="unit">rpm</span></div></div>
<div class="card"><label for="rpmMax">Fim da escala</label><div class="row"><input type="number" id="rpmMax" name="rpmMax" step="500" inputmode="numeric"><span class="unit">rpm</span></div></div>
<div class="card"><label for="rpmStep">Passo do número na tela</label><div class="row"><input type="number" id="rpmStep" name="rpmStep" min="1" max="100" inputmode="numeric"><span class="unit">rpm</span></div><div class="hint">1 mostra cada rpm; 10 ou 50 deixam o número mais estável.</div></div>

<div class="sec" style="color:var(--warn)">ALERTAS</div>
<div class="card"><label>Temperatura do motor — aviso / crítico</label><div class="row"><input type="number" name="tempWarn" id="tempWarn" step="1" inputmode="numeric"><input type="number" name="tempCrit" id="tempCrit" step="1" inputmode="numeric"><span class="unit">°C</span></div></div>
<div class="card"><label>Óleo mínimo — lenta / alta</label><div class="row"><input type="number" name="oilMinIdle" id="oilMinIdle" step="0.1" inputmode="decimal"><input type="number" name="oilMinHigh" id="oilMinHigh" step="0.1" inputmode="decimal"><span class="unit">bar</span></div>
<label style="margin-top:10px">Lenta até / alta a partir de</label><div class="row"><input type="number" name="oilRpmLow" id="oilRpmLow" step="100" inputmode="numeric"><input type="number" name="oilRpmHigh" id="oilRpmHigh" step="100" inputmode="numeric"><span class="unit">rpm</span></div><div class="hint">Entre as duas rotações o mínimo sobe em linha reta.</div></div>
<div class="card"><label for="fuelMin">Combustível mínimo</label><div class="row"><input type="number" id="fuelMin" name="fuelMin" step="0.1" inputmode="decimal"><span class="unit">bar</span></div>
<label class="chk" style="margin-top:10px"><input type="checkbox" id="fuelVacuumRef"><span>Regulador referenciado ao coletor (alerta usa combustível − pressão do coletor)</span></label></div>

<div class="sec" style="color:var(--dim)">TELA 2</div>
<div class="card"><label for="infoRotateS">Trocar de item a cada</label><div class="row"><input type="number" id="infoRotateS" name="infoRotateS" min="1" max="30" inputmode="numeric"><span class="unit">s</span></div></div>

<div class="sec" style="color:var(--cold)">WI-FI</div>
<div class="card"><label for="wifiPass">Nova senha da rede</label><input type="password" id="wifiPass" name="wifiPass" autocomplete="new-password" placeholder="deixe vazio para manter"><div class="hint">De 8 a 32 caracteres, sem espaços nem acentos.</div></div>

<div class="err" id="err"></div>
<button type="submit" class="btn pri">Salvar e reiniciar</button>
<button type="button" class="btn sec2" id="defaults">Restaurar padrão de fábrica</button>
</form>

<section id="up" hidden>
<div class="sec" style="color:var(--cold)">ROTEADOR DO CELULAR</div>
<form id="sta" class="card">
<label for="staSsid">Nome da rede</label><input type="text" id="staSsid" maxlength="32" autocomplete="off" autocapitalize="off" spellcheck="false" placeholder="Galaxy-Guilherme">
<label for="staPass" style="margin-top:10px">Senha</label><input type="password" id="staPass" maxlength="63" autocomplete="new-password" placeholder="deixe vazio para manter">
<div class="hint">Salvo no painel. Só é usado na hora de atualizar.</div>
<div class="err" id="staErr"></div>
<button type="submit" class="btn sec2" style="margin-top:4px">Salvar roteador</button>
</form>
<div class="sec" style="color:var(--ok)">ATUALIZAÇÃO</div>
<div class="card"><div class="kv"><span>Instalada</span><span id="verUp">—</span></div><div class="kv"><span>Repositório</span><span id="repo">—</span></div></div>
<div class="err" id="upErr"></div>
<button type="button" class="btn pri" id="otaGo">Atualizar pelo roteador</button>
<div class="hint" style="padding:0 2px">1. Ligue o roteador do celular. 2. Toque no botão. A rede Painel-Kadett desliga e o painel mostra o progresso na tela dele. Só funciona com o motor desligado.</div>
<div class="sec" style="color:var(--dim)">RESERVA: ENVIAR ARQUIVO</div>
<div class="card"><label for="binFile">firmware.bin baixado do GitHub</label><input type="file" id="binFile" accept=".bin" style="width:100%;color:var(--dim);font-size:14px">
<div class="hint">Baixe o firmware.bin do último release no celular antes de entrar na rede Painel-Kadett.</div>
<div style="height:6px;background:#0f0f0f;border-radius:3px;margin-top:10px;overflow:hidden"><div id="upBar" style="height:100%;width:0;background:var(--ok)"></div></div>
<button type="button" class="btn sec2" id="binGo">Enviar arquivo .bin</button></div>
</section>

<section id="in" hidden>
<div class="grid">
<div class="card"><label>Rotação</label><div class="big" id="vRpm">—</div></div>
<div class="card"><label>Lambda</label><div class="big" id="vLam">—</div></div>
<div class="card"><label>Motor</label><div class="big" id="vTemp">—</div></div>
<div class="card"><label>Óleo</label><div class="big" id="vOil">—</div></div>
<div class="card"><label>Combustível</label><div class="big" id="vFuel">—</div></div>
<div class="card"><label>Marcha</label><div class="big" id="vGear">—</div></div>
</div>
<div class="card" style="margin-top:8px">
<div class="kv"><span>Firmware</span><span id="iVer">—</span></div>
<div class="kv"><span>Fonte dos dados</span><span id="iSrc">—</span></div>
<div class="kv"><span>Ligado há</span><span id="iUp">—</span></div>
<div class="kv"><span>Memória livre</span><span id="iHeap">—</span></div>
<div class="kv"><span>Aparelhos conectados</span><span id="iCli">—</span></div>
</div>
</section>
</main>
<div class="overlay" id="ov"><div><b id="ovT">Salvo</b><span id="ovM"></span></div></div>
<script>
const $=id=>document.getElementById(id);
const F=['rpmMax','rpmCut','rpmShiftWarn','rpmStep','infoRotateS','tempWarn','tempCrit','oilMinIdle','oilMinHigh','oilRpmLow','oilRpmHigh','fuelMin'];
let tab='aj',timer=null;
document.querySelectorAll('.tabs button').forEach(b=>b.onclick=()=>{
  document.querySelectorAll('.tabs button').forEach(x=>x.classList.toggle('on',x===b));
  tab=b.dataset.t;['aj','up','in'].forEach(t=>$(t).hidden=t!==tab);
  clearInterval(timer);if(tab==='in'){info();timer=setInterval(info,1000);}
});
function done(t,m){$('ovT').textContent=t;$('ovM').textContent=m;$('ov').style.display='flex';}
async function load(){
  try{const r=await fetch('/api/settings');const s=await r.json();
    F.forEach(k=>$(k).value=s[k]);$('fuelVacuumRef').checked=!!s.fuelVacuumRef;
    $('sub').textContent='firmware '+s.ver+' · 192.168.4.1';$('verUp').textContent=s.ver;
  }catch(e){$('sub').textContent='sem resposta do painel';}
}
$('aj').onsubmit=async e=>{
  e.preventDefault();$('err').textContent='';
  const p=new URLSearchParams();F.forEach(k=>p.append(k,$(k).value));
  p.append('fuelVacuumRef',$('fuelVacuumRef').checked?'1':'0');
  if($('wifiPass').value)p.append('wifiPass',$('wifiPass').value);
  try{const r=await fetch('/api/settings',{method:'POST',body:p});const j=await r.json();
    if(j.ok)done('Salvo','O painel está reiniciando. O Wi-Fi desliga: segure o botão 3 s para ligar de novo.');
    else $('err').textContent=j.err;
  }catch(e){$('err').textContent='Não foi possível falar com o painel.';}
};
$('defaults').onclick=async()=>{
  if(!confirm('Voltar todos os ajustes, a senha do Wi-Fi e o roteador do celular ao padrão de fábrica?'))return;
  try{await fetch('/api/defaults',{method:'POST'});done('Padrão restaurado','O painel está reiniciando com os valores de fábrica.');}
  catch(e){$('err').textContent='Não foi possível falar com o painel.';}
};
const fx=(v,d)=>v==null?'—':Number(v).toFixed(d);
async function info(){
  try{const j=await (await fetch('/api/info')).json();
    $('vRpm').textContent=j.rpm;$('vLam').textContent=fx(j.lambda,2);
    $('vTemp').textContent=fx(j.temp,0)+' °C';$('vOil').textContent=fx(j.oil,1)+' bar';
    $('vFuel').textContent=fx(j.fuel,1)+' bar';$('vGear').textContent=j.gear==0?'N':j.gear<0?'R':j.gear;
    $('iVer').textContent=j.ver;$('iSrc').textContent=j.sim?'simulador':'CAN (FT470)';
    const s=j.uptime;$('iUp').textContent=Math.floor(s/3600)+'h '+String(Math.floor(s/60)%60).padStart(2,'0')+'min';
    $('iHeap').textContent=Math.round(j.heap/1024)+' KB';$('iCli').textContent=j.clients;
  }catch(e){}
}
async function ota(){
  try{const j=await (await fetch('/api/ota')).json();
    $('staSsid').value=j.ssid;$('staPass').placeholder=j.hasPass?'deixe vazio para manter':'senha do roteador';
    $('repo').textContent=j.repo;$('verUp').textContent=j.ver;
  }catch(e){}
}
$('sta').onsubmit=async e=>{
  e.preventDefault();$('staErr').textContent='';
  const p=new URLSearchParams();p.append('ssid',$('staSsid').value.trim());p.append('pass',$('staPass').value);
  try{const j=await (await fetch('/api/ota/sta',{method:'POST',body:p})).json();
    if(j.ok){$('staPass').value='';$('staErr').style.color='var(--ok)';$('staErr').textContent='Roteador salvo.';ota();}
    else{$('staErr').style.color='';$('staErr').textContent=j.err;}
  }catch(e){$('staErr').textContent='Não foi possível falar com o painel.';}
};
$('otaGo').onclick=async()=>{
  $('upErr').textContent='';
  if(!confirm('O roteador do celular está ligado? A rede Painel-Kadett vai desligar e o painel vai baixar a versão nova.'))return;
  try{const j=await (await fetch('/api/ota/start',{method:'POST'})).json();
    if(j.ok)done('Atualizando','Acompanhe na tela do painel. Se der erro, ele volta para a versão atual e religa a rede Painel-Kadett.');
    else $('upErr').textContent=j.err;
  }catch(e){$('upErr').textContent='Não foi possível falar com o painel.';}
};
$('binGo').onclick=()=>{
  $('upErr').textContent='';const f=$('binFile').files[0];
  if(!f){$('upErr').textContent='Escolha o arquivo firmware.bin primeiro.';return;}
  if(!/\.bin$/i.test(f.name)){$('upErr').textContent='O arquivo precisa ser .bin.';return;}
  const fd=new FormData();fd.append('fw',f,f.name);
  const x=new XMLHttpRequest();x.open('POST','/api/ota/upload');
  x.upload.onprogress=e=>{if(e.lengthComputable)$('upBar').style.width=Math.round(e.loaded*100/e.total)+'%';};
  x.onload=()=>{let j={};try{j=JSON.parse(x.responseText);}catch(e){}
    if(j.ok)done('Atualizado','O painel está reiniciando com a versão nova.');
    else{$('upBar').style.width='0';$('upErr').textContent=j.err||'Falha no envio.';}};
  x.onerror=()=>{$('upBar').style.width='0';$('upErr').textContent='A conexão caiu durante o envio.';};
  x.send(fd);
};
$('binFile').onchange=()=>{$('upErr').textContent='';$('upBar').style.width='0';};
load();ota();
</script></body></html>)HTML";
