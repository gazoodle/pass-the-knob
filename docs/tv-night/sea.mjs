import {duties,treasure} from './dive.mjs'
const el=id=>document.getElementById(id)
const phone=location.pathname==='/crew'
document.body.classList.toggle('phone',phone)
const key=sessionStorage.seat ||= Array.from(crypto.getRandomValues(new Uint8Array(16)),n=>n.toString(16).padStart(2,'0')).join('')
const main=el('main')
const labels={left:'◀ Left',right:'Right ▶',up:'▲ Rise',down:'▼ Dive',grab:'Grab',surface:'Surface',ping:'Ping',light:'Light'}
const keys={ArrowLeft:'left',ArrowRight:'right',ArrowUp:'up',ArrowDown:'down',' ':'grab',p:'ping',l:'light',s:'surface'}
let state,layout='',audio,muted=false,seq=0,applied=0
function enable(){
  if(!window.AudioContext||phone)return
  audio ||= new AudioContext()
  audio.resume()
  el('audio').textContent=muted?'Sound off':'Sound on'
}
function note(freq,end,length,volume,delay=0){
  if(!audio||muted)return
  const o=audio.createOscillator(),gain=audio.createGain(),t=audio.currentTime+delay
  o.frequency.setValueAtTime(freq,t)
  o.frequency.exponentialRampToValueAtTime(end,t+length)
  gain.gain.setValueAtTime(.0001,t)
  gain.gain.exponentialRampToValueAtTime(volume,t+.04)
  gain.gain.exponentialRampToValueAtTime(.0001,t+length)
  o.connect(gain).connect(audio.destination)
  o.start(t);o.stop(t+length)
}
function sounds(s){
  if(!state||phone)return
  if(s.phase!==state.phase){
    if(s.phase==='warning'){note(92,32,2,.42);note(99,40,2,.34)}
    if(s.phase==='eye')for(let i=0;i<5;i++){note(79,41,.52,.4,i);note(62,38,.38,.23,i+.22)}
    if(s.phase==='end')for(let i=0;i<4;i++)note(s.won?220*2**(i/3):125, s.won?220*2**(i/3):36,1.6,.17,.28*i)
  }
  if(s.hull<state.hull)note(275,27,1.1,.55)
  if(s.serial===state.serial)return
  if(s.last==='ping')for(let i=0;i<4;i++)note(1080,990,1.3,.19/2**i,i*.39)
  else if(s.cargo.length>state.cargo.length){note(523,523,.85,.15);note(784,784,1.3,.14,.15)}
  else note(152,70,.22,.11)
}
el('audio').onclick=()=>{muted=audio?!muted:false;enable();note(660,650,.44,.11)}
el('full').onclick=()=>document.fullscreenElement?document.exitFullscreen():document.documentElement.requestFullscreen?.()
el('reset').onclick=()=>{if(state.phase==='end'||confirm('Return everyone to the dock?'))send('reset')}
async function send(action){
  const id=++seq
  try{
    const r=await fetch('/sea',{method:action?'POST':'GET',headers:{'X-Seat':key,'X-Dive':action||'','X-Voyage':state?.voyage||''}})
    if(id<applied||r.status===409)return
    const s=await r.json()
    if(id<applied)return
    applied=id
    el('error').textContent=''
    sounds(s)
    state=s;render(s)
  }catch{el('error').textContent='Reconnecting to the sub…'}
}
function dock(s){
  const jobs=duties(s.seat,s.count).map(r=>r[0]).join(' · ')
  const join=s.seat>=0?'<strong>Station '+(s.seat+1)+' • '+jobs+'</strong>':s.count===5?'All stations crewed':'<button class="gold" data-do="join">Join crew</button>'
  return `<section class="cover"><small>THE WRECK OF THE MERIDIAN &nbsp; / &nbsp; 1–5 CREW</small>
    <h1>Whatever you do,<br><em>don’t ping.</em></h1>
    <p>Recover three treasures. Get back to the surface before the air runs out.</p>
    <p>Sonar gives you three seconds of sight. Noise brings something closer. <b>When it looks in, hands off.</b></p>
    ${phone?join:s.host?`<button class="gold" data-do="start">${s.count?'Dive with crew':'Dive solo'} &nbsp; ↓</button>`:'Waiting for the captain…'}
  </section><footer><div><small>${s.lan?'CREW LINK • SAME WI-FI':'LOCAL PREVIEW'}</small>${s.lan?s.url+'/crew':'Launch with --lan to connect phones'}</div><span>${s.count}/5 aboard</span></footer>`
}
const loot=i=>`<span class="loot" style="background-position:${i%2*100}% ${i<2?0:100}%" aria-label="${treasure[i]}"></span>`
function controls(s){
  if(!s.host&&(s.seat<0||!phone))return phone?'<p>Watch the TV. Join the next dive.</p>':''
  return '<div class="console">'+duties(phone?s.seat:-1,s.count).map(([role,...cmds])=>`<div><small>${role}</small>${cmds.map(a=>`<button data-do="${a}" id="${a}">${labels[a]}</button>`).join('')}</div>`).join('')+'</div>'
}
function cockpit(s){
  return `<div class="instruments"><div><small>Air</small><b id="air"></b></div><div><small>Hull</small><b id="plates"></b></div>
  <div class="noise"><small id="noiseText">Noise</small><div><i id="bar"></i></div></div><div><small>Salvage</small><b id="cargo"></b></div></div>
  ${phone?'':`<div class="brass"><div id="glass">
  <div id="sea"></div><div id="beam"></div><div id="wave"></div>
  <div id="field">${Array.from({length:45},()=>'<i></i>').join('')}
    ${treasure.map((_,i)=>`<div id="t${i}" class="object">${loot(i)}</div>`).join('')}
    <div id="aim"><div></div><i></i><i></i></div></div>
  <div id="visitor"></div><div class="veil"></div>
  <canvas id="snow" width="1440" height="760"></canvas>
  <div id="haul"></div><div id="caption"></div>
  </div></div>`}
  <div id="message" aria-live="polite"></div>${controls(s)}
  <div id="help"></div>`
}
function render(s){
  const id=[s.voyage,s.phase==='dock'?'dock':s.phase==='end'?'end':'play',s.count,s.seat].join()
  el('reset').hidden=phone||!s.host||s.phase==='dock'
  document.body.dataset.phase=s.phase
  if(layout!==id){
    layout=id
    if(s.phase==='dock')main.innerHTML=dock(s)
    else if(s.phase==='end')main.innerHTML=`<section class="cover ${s.won?'':'lost'}"><small>THE MERIDIAN • DIVE REPORT</small><h1>${s.message}</h1><div class="prizes">${s.cargo.map(loot).join('')}</div><p>${s.cargo.length} recovered · ${s.won?(s.cargo.length===4?800:300):0} points</p>${s.host&&!phone?'<button data-do="reset" class="gold">Back to dock</button>':'Awaiting the captain'}</section>`
    else main.innerHTML=cockpit(s)
  }
  if(s.phase==='dock'||s.phase==='end')return
  el('air').textContent=Math.floor(s.seconds/60)+':'+String(s.seconds%60).padStart(2,'0')
  el('plates').textContent='◆'.repeat(s.hull)+'◇'.repeat(3-s.hull)
  el('cargo').textContent=s.cargo.length===4?'4 ★':s.cargo.length+' / 3'
  el('noiseText').textContent='Noise '+s.noise+'%'
  el('bar').style.width=s.noise+'%'
  const quiet=s.phase!=='dive'
  const advice=s.cargo.length>=3?'Surface now or risk a fourth treasure for double points.':'Aim at a treasure, then grab. Recover three and surface.'
  const aligned=s.targets.some(p=>p&&p.x===s.x&&p.y===s.y)
  const expired=s.last==='ping'&&!s.ping||s.last==='light'&&!s.light
  el('message').textContent=quiet?s.message:aligned?'Target aligned · Grab now':expired?advice:s.message||advice
  el('help').textContent=quiet?(s.phase==='warning'?'Stop now':'Stay still for '+Math.ceil(s.remaining/1000)+'s'):phone?'Steer by the TV. At 100% noise everyone must stop.':'Arrows steer · P ping +42 · L light +0 · Space grab · S surface · At 100% noise, hands off'
  if(el('light'))el('light').textContent=s.wait?'Light '+s.wait+'s':'Light'
  if(el('ping'))el('ping').textContent=s.ping?'Scanning':'Ping'
  if(el('surface'))el('surface').disabled=s.cargo.length<3
  if(phone)return
  const glass=el('glass')
  glass.classList.toggle('lit',s.ping)
  glass.classList.toggle('lamp',s.light)
  glass.classList.toggle('hit',s.phase==='eye'&&s.struck)
  glass.style.setProperty('--x',(10+(s.x+.5)*80/9)+'%')
  glass.style.setProperty('--y',(10+(s.y+.5)*16)+'%')
  const place=(node,p)=>{node.style.left=(p.x+.5)*100/9+'%';node.style.top=(p.y+.5)*20+'%'}
  place(el('aim'),s)
  const aim=el('aim')
  aim.classList.toggle('aligned',aligned)
  if(s.last==='grab'&&aim.dataset.serial!==String(s.serial)){
    aim.dataset.serial=s.serial
    for(const [i,jaw] of [...aim.querySelectorAll('i')].entries()){
      jaw.animate([{translate:'0'},{translate:(i?-80:80)+'% 0'},{translate:'0'}],600)
    }
  }
  s.targets.forEach((p,i)=>{
    const u=el('t'+i)
    u.hidden=!p
    if(p)place(u,p)
  })
  if(el('haul').childElementCount!==s.cargo.length)el('haul').innerHTML=s.cargo.map(loot).join('')
  el('caption').textContent=quiet?'':s.ping?'SONAR RETURN':s.light?'SEARCHLIGHT':''
}
const particles=Array.from({length:170},()=>[Math.random()*1440,Math.random()*760,.4+Math.random()*1.9])
function marineSnow(t){
  const c=el('snow')?.getContext('2d')
  if(c){
    c.clearRect(0,0,1440,760)
    c.fillStyle='#bdefff'
    for(const [x,y,z] of particles){
      c.globalAlpha=(.15+.1*Math.sin(t*.001+x))*z
      c.beginPath()
      c.arc((x+t*.009*z+10*Math.cos(y+t*.001))%1440,(y+t*.012*z)%760,z,0,Math.PI*2)
      c.fill()
    }
  }
  requestAnimationFrame(marineSnow)
}
if(!phone&&!matchMedia("(prefers-reduced-motion: reduce)").matches)requestAnimationFrame(marineSnow)
main.onclick=e=>{if(e.target.dataset.do){enable();send(e.target.dataset.do)}}
document.addEventListener('keydown',e=>{
  if(!phone&&state?.host&&keys[e.key]&&el('air')){
    e.preventDefault()
    if(!e.repeat){enable();send(keys[e.key])}
  }
})
if(location.pathname==='/stage.html'){
  window.soundStage=on=>{muted=!on;enable()}
  window.showStage=s=>{sounds(s);state=s;render(s)}
}else{
  send()
  setInterval(()=>send(),160)
}
