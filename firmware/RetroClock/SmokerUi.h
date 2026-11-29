#pragma once

const char SMOKER_UI[] PROGMEM = R"HTML(<!doctype html>
<html lang="en"><head><meta charset="utf-8"><meta name="viewport" content="width=device-width,initial-scale=1">
<title>Smoker · Retro Clock</title>
<style>
:root{color-scheme:dark;--bg:#040824;--panel:#0a1038;--line:#485890;--ink:#f8f8f8;--muted:#aab7dc;--grill:#fc9838;--meat:#71d9ec}
*{box-sizing:border-box}
body{margin:0;background:var(--bg);color:var(--ink);font:15px/1.5 "Courier New",monospace}
main{max-width:56rem;margin:auto;padding:1rem}
a{color:var(--ink)}
header{display:flex;justify-content:space-between;align-items:center;flex-wrap:wrap;gap:.75rem}
h1,h2,p{margin:0}h1{font-size:1.9rem;letter-spacing:.05em}h2{font-size:1rem}
section{margin:1rem 0;padding:1rem;border:1px solid var(--line);background:var(--panel)}
.readings{display:grid;grid-template-columns:repeat(4,minmax(0,1fr));gap:.75rem}
.readings p{color:var(--muted)}strong{display:block;font-size:clamp(1.1rem,3.6vw,1.8rem);color:var(--ink)}
#grill{color:var(--grill)}#meat{color:var(--meat)}
form{display:flex;align-items:center;flex-wrap:wrap;gap:.5rem;margin-top:.75rem}
input,button,select{font:inherit;background:var(--bg);border:1px solid var(--line);color:var(--ink);padding:.45rem .65rem}
button{cursor:pointer}button:disabled{opacity:.55;cursor:default}input{width:5em}
input[type=text]{width:15em;max-width:100%}
input[type=datetime-local]{width:auto;max-width:100%}
.readings #eta-detail{grid-column:1/-1;color:var(--muted)}
@media(max-width:450px){.readings{grid-template-columns:repeat(2,minmax(0,1fr))}}
button:focus-visible,input:focus-visible,select:focus-visible,a:focus-visible{outline:2px solid var(--meat);outline-offset:2px}
#chart{width:100%;height:clamp(14rem,42vw,22rem);display:block;margin-top:.65rem}
#note,#feedback,#start-feedback,#start-summary{color:var(--muted);min-height:1.5em;margin-top:.5rem}
</style></head>
<body><main>
<header><a href="/">← Clock</a><h1>Smoker</h1></header>
<p id="status" role="status">Connecting to clock…</p>
<section>
<h2>This clock</h2>
<form id="display-settings">
<label><input type="checkbox" id="show-ticker" style="width:auto"> Show smoker readings on the clock</label>
<label for="smoker-role">Smoker role</label>
<select id="smoker-role">
<option value="0">Off</option>
<option value="1">Display only</option>
<option value="2">Automatic receiver</option>
<option value="3">Preferred receiver</option>
</select>
<button id="save-display" type="submit" disabled>Save settings</button>
</form>
<p class="muted">Automatic clocks can take over when the receiver goes offline. A preferred clock gets first choice when the group starts. The current receiver stays in charge until it leaves.</p>
<p><a id="source-link" hidden>Open current receiver’s cook graph</a></p>
<p id="display-feedback" role="status"></p>
</section>
<section class="readings" aria-label="Current readings">
<p>Grill<strong id="grill">—</strong></p>
<p>Meat<strong id="meat">—</strong></p>
<p><span id="eta-label">Time to target</span><strong id="eta">—</strong><span id="eta-clock"></span></p>
<p>Probe battery<strong id="battery">—</strong></p>
<p id="eta-detail" hidden></p>
</section>
<section>
<h2>Cook history</h2>
<p id="start-summary"></p>
<form id="cook-start">
<label for="start">Cook started at</label>
<input id="start" type="datetime-local" required>
<button id="save-start" type="submit" disabled>Save start</button>
<button id="auto-start" type="button" hidden>Use first reading</button>
</form>
<p id="start-feedback" role="status"></p>
<canvas id="chart" role="img" aria-label="Grill and meat temperature in Fahrenheit by elapsed cook time"></canvas>
<p id="note">The graph starts when the probe is detected.</p>
</section>
<section>
<form id="settings">
<label for="target">Meat target (°F)</label>
<input id="target" type="number" required min="80" max="212" step="1">
<label for="target-name">Target name</label>
<input id="target-name" type="text" maxlength="24" pattern="[A-Za-z0-9 \\-]*" placeholder="stall">
<button id="save" type="submit" disabled>Save target</button>
</form>
<p id="feedback" role="status"></p>
</section>
</main><script>
const $=id=>document.getElementById(id);
const chart=$('chart'), context=chart.getContext('2d');
const statusText={
  disabled:'Smoker off on this clock.',
  standby:'Waiting for a receiver on this Wi-Fi network.',
  starting:'Starting Bluetooth receiver…',
  listening:'Waiting for the TempSpike booster.',
  active:'Receiving live temperatures.',
  stale:'Signal lost. Waiting for the probe to reconnect.',
  recovered:'Bluetooth was disabled after a restart during its trial or a crash. You can retry.',
  error:'Bluetooth could not start. Restart the clock to retry.'
};
let snapshot, token, saving=false, targetEdited=false, startEdited=false, displayEdited=false, available=false;
const temp=n=>n===null?'—':n.toFixed(0)+'°F';
const elapsed=s=>{
  const n=Math.floor(Math.abs(s)/60), hours=Math.floor(n/60), minutes=n%60;
  return (s<0?'−':'')+(hours?hours+'h ':'')+minutes+'m';
};
function localInput(epoch){
  const date=new Date(epoch*1000);
  return new Date(date.getTime()-date.getTimezoneOffset()*60000).toISOString().slice(0,16);
}

function drawChart(){
  const offset=snapshot?.cookElapsedOffset||0;
  const data=(snapshot?.history||[]).map(([seconds,meat,grill])=>[seconds+offset,meat,grill]);
  const width=chart.clientWidth, height=chart.clientHeight, scale=window.devicePixelRatio||1;
  chart.width=Math.round(width*scale);chart.height=Math.round(height*scale);
  context.scale(scale,scale);
  context.font='12px monospace';context.fillStyle='#aab7dc';
  if(!data.length){context.fillText('Waiting for cook data',12,28);return;}
  const left=49,right=width-12,top=14,bottom=height-27;
  const first=snapshot.manualStart?Math.min(0,data[0][0]):data[0][0];
  const finish=Math.max(first+60,0,data[data.length-1][0]);
  const temps=data.flatMap(sample=>sample.slice(1)).concat(snapshot.targetF);
  const low=Math.floor(Math.min(...temps)/25)*25;
  const high=Math.max(low+50,Math.ceil(Math.max(...temps)/25)*25);
  const x=t=>left+(right-left)*(t-first)/(finish-first);
  const y=t=>bottom-(bottom-top)*(t-low)/(high-low);
  context.textAlign='right';context.textBaseline='middle';
  for(let i=0;i<=4;i++){
    const t=low+(high-low)*i/4,row=y(t);
    context.strokeStyle='#354372';context.beginPath();context.moveTo(left,row);context.lineTo(right,row);context.stroke();
    context.fillText(Math.round(t)+'°F',left-6,row);
  }
  context.textBaseline='top';
  for(let i=0;i<=2;i++){
    const t=first+(finish-first)*i/2;
    context.textAlign=['left','center','right'][i];context.fillText(elapsed(t),x(t),bottom+7);
  }
  context.strokeStyle='#aab7dc';context.setLineDash([4,4]);
  context.beginPath();context.moveTo(left,y(snapshot.targetF));context.lineTo(right,y(snapshot.targetF));context.stroke();
  if(snapshot.manualStart&&first<0&&finish>0){
    context.beginPath();context.moveTo(x(0),top);context.lineTo(x(0),bottom);context.stroke();
  }
  context.setLineDash([]);
  for(const [column,color] of [[1,'#71d9ec'],[2,'#fc9838']]){
    context.strokeStyle=color;context.fillStyle=color;context.lineWidth=2;context.beginPath();
    let previous=-Infinity;
    for(const sample of data){
      if(sample[0]-previous>95)context.moveTo(x(sample[0]),y(sample[column]));
      else context.lineTo(x(sample[0]),y(sample[column]));
      previous=sample[0];
    }
    context.stroke();
    for(let i=0;i<data.length;i++){
      const sample=data[i];
      if((i===0||sample[0]-data[i-1][0]>95)&&(i===data.length-1||data[i+1][0]-sample[0]>95))
        context.fillRect(x(sample[0])-1.5,y(sample[column])-1.5,3,3);
    }
  }
}
function update(s){
  snapshot=s;
  const connection=s.receiver?.connection;
  let nextStatus=statusText[s.status]||'Waiting for clock.';
  if(connection==='connecting')nextStatus='Connecting directly to the booster…';
  if(s.status==='active'&&connection==='polling'&&s.receiver.source==='direct')nextStatus='Receiving live temperatures by direct polling.';
  if(!s.enabled&&s.followHost)nextStatus=s.following?'Showing live readings from '+s.followHost+'.':'Receiver at '+s.followHost+'.';
  $('source-link').hidden=!s.followHost;
  if(s.followHost)$('source-link').href='http://'+s.followHost+'/smoker';
  if($('status').textContent!==nextStatus)$('status').textContent=nextStatus;
  $('grill').textContent=temp(s.grillF);$('meat').textContent=temp(s.meatF);
  $('eta').textContent=s.eta==='ready'?elapsed(s.etaMinutes*60):
    ({reached:'Reached',learning:'Learning',holding:'Holding'}[s.eta]||'—');
  $('eta-label').textContent='Time to '+s.targetName;
  $('eta-clock').textContent=s.etaFinishEpoch
    ? '('+new Date(s.etaFinishEpoch*1000).toLocaleTimeString([], {hour:'numeric',minute:'2-digit'})+')':'';
  $('battery').textContent=s.batteryPercent==null?'—':'~'+s.batteryPercent+'%';
  $('battery').title=s.batteryMillivolts==null?'':s.batteryMillivolts+' mV reported by the probe';
  const details=[];
  if(s.eta==='ready'&&s.etaFitPercent!=null){
    if(s.etaLateMinutes!=null&&s.etaLateMinutes>s.etaEarlyMinutes)
      details.push('Trend range '+elapsed(s.etaEarlyMinutes*60)+'–'+elapsed(s.etaLateMinutes*60));
    else if(s.etaLateMinutes==null)
      details.push('Trend range starts at '+elapsed(s.etaEarlyMinutes*60)+' · upper end uncertain');
    details.push('Trend fit '+s.etaFitPercent+'%');
  }
  $('eta-detail').hidden=!details.length;
  $('eta-detail').textContent=details.join(' · ');
  $('eta-detail').title='Based on the last 20 minutes of meat temperature. Fit describes the recent trend; changes like a stall can shift the estimate.';
  $('start-summary').textContent=s.cookStartEpoch
    ? (s.manualStart?'Started ':'First reading ')+new Date(s.cookStartEpoch*1000).toLocaleString():'';
  $('save-start').disabled=saving||!s.clockEpoch;
  $('auto-start').disabled=saving;
  $('auto-start').hidden=!s.manualStart;
  if(s.clockEpoch){
    $('start').max=localInput(s.clockEpoch);
    if(!startEdited&&document.activeElement!==$('start'))$('start').value=localInput(s.cookStartEpoch||s.clockEpoch);
  }
  $('save').disabled=saving;
  $('save-display').disabled=saving;
  if(!displayEdited){
    $('show-ticker').checked=s.showTicker;
    $('smoker-role').value=String(s.role);
  }
  if(!targetEdited&&document.activeElement!==$('target')&&document.activeElement!==$('target-name')){
    $('target').value=s.targetF;
    $('target-name').value=s.targetName;
  }
  $('note').textContent=s.history.length?'Orange grill · blue meat · dashed target':'The graph starts when the probe is detected.';
  drawChart();
}
async function request(path,options){
  const response=await fetch(path,{cache:'no-store',...options});
  if(!response.ok){
    const text=await response.text();
    throw Error(text.startsWith('{')?(JSON.parse(text).message||'Request failed.'):text||'Request failed.');
  }
  return response.json();
}
async function poll(){
  try{
    if(!saving){
      const next=await request('/api/smoker',{signal:AbortSignal.timeout(5000)});
      if(!saving){available=true;update(next);}
    }
  }catch{
    available=false;
    $('status').textContent='Clock unavailable. Retrying…';
    for(const id of ['grill','meat','eta','battery'])$(id).textContent='—';
    $('eta-clock').textContent='';
    $('eta-detail').hidden=true;
    $('save-display').disabled=$('save').disabled=$('save-start').disabled=$('auto-start').disabled=true;
  }finally{setTimeout(poll,4000);}
}
async function save(values,message,path='/api/smoker',feedback='feedback'){
  if(!available||saving)return;
  saving=true;update(snapshot);$(feedback).textContent='';
  try{
    token=(await request('/api/status',{signal:AbortSignal.timeout(5000)})).token;
    if(!token)throw Error('Could not read the clock token.');
    snapshot=await request(path,{method:'POST',body:new URLSearchParams({...values,_token:token}),signal:AbortSignal.timeout(8000)});
    if('targetF' in values)targetEdited=false;
    if('epoch' in values)startEdited=false;
    if('showTicker' in values)displayEdited=false;
    $(feedback).textContent=message;
  }catch(error){$(feedback).textContent=error.message;}
  finally{saving=false;update(snapshot);}
}
for(const id of ['show-ticker','smoker-role'])$(id).oninput=()=>{displayEdited=true;};
$('display-settings').onsubmit=event=>{
  event.preventDefault();
  save({showTicker:$('show-ticker').checked?'1':'0',role:$('smoker-role').value},
       'Smoker settings saved.','/api/smoker','display-feedback');
};
for(const id of ['target','target-name'])$(id).oninput=()=>{targetEdited=true;};
$('settings').onsubmit=event=>{event.preventDefault();save({targetF:$('target').value,targetName:$('target-name').value},'Target saved.');};
$('start').oninput=()=>{startEdited=true;};
$('cook-start').onsubmit=event=>{
  event.preventDefault();
  const epoch=Math.floor(new Date($('start').value).getTime()/1000);
  if(Number.isFinite(epoch))save({epoch},'Cook start saved.','/api/smoker/start','start-feedback');
};
$('auto-start').onclick=()=>save({epoch:'auto'},'Using the first reading.','/api/smoker/start','start-feedback');
window.addEventListener('resize',drawChart);
poll();
</script></body></html>)HTML";
