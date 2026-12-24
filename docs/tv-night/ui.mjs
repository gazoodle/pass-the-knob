import {models,weapons,tips,arrows,moves,pits,preview} from './battle.mjs'
const el=id=>document.getElementById(id)
const stage=el('stage'), phone=location.pathname==='/play'
document.body.classList.toggle('phone',phone)
const key=sessionStorage.seat ||= Array.from(crypto.getRandomValues(new Uint8Array(16)),n=>n.toString(16).padStart(2,'0')).join('')
let state, queue=[], last='', pending=false, audio
el('ideas').onclick=()=>el('gallery').showModal()
el('close').onclick=()=>el('gallery').close()
el('full').onclick=()=>document.fullscreenElement?document.exitFullscreen():document.documentElement.requestFullscreen?.()
el('reset').onclick=()=>{if(state.phase==='end'||confirm('End this match and clear the seats?'))request('/reset')}
function sound(f,d){
  if(!audio)return
  const o=audio.createOscillator(),gain=audio.createGain()
  o.type='triangle';o.frequency.value=f
  o.frequency.exponentialRampToValueAtTime(f/3,audio.currentTime+d)
  gain.gain.value=.25;gain.gain.exponentialRampToValueAtTime(.001,audio.currentTime+d)
  o.connect(gain).connect(audio.destination);o.start();o.stop(audio.currentTime+d)
}
async function request(path='/state'){
  if(pending&&path==='/state')return
  const revision=last
  if(path!=='/state') pending=true
  try{
    const r=await fetch(path,{method:path==='/state'?'GET':'POST',headers:{'X-Seat':key,'X-Orders':queue.join(''),'X-Round':state?.match+String(state?.round)}})
    const data=await r.json()
    if(!r.ok)throw Error(data.error)
    if(path==='/state'&&(pending||last!==revision))return
    el('notice').textContent=''
    const id=[data.match,data.phase,data.round,data.step,data.me,data.seats,data.locked].join('|')
    if(id!==last){
      if(state?.round!==data.round||data.phase==='lobby')queue=[]
      if(data.phase==='run'||data.phase==='end')sound(data.events.length?130:400,.32)
      state=data;last=id;render()
    }
    if(el('clock'))el('clock').textContent=data.seconds+'s'
  }catch(e){el('notice').textContent=e.message==='Failed to fetch'?'Reconnecting…':e.message}
  finally{if(path!=='/state')pending=false}
}
const colours=['#ffca38','#59bbff','#ff7664','#d69aff','#ffecd5']
const sprite=(i,row=0)=>`<div class="sprite" style="background-position:${i*25}% ${row*50}%"></div>`
const label=i=>`<strong style="color:${colours[i]}">${models[i]}</strong>`
const action=(i,n)=>n===4?weapons[i]:n<4?arrows[n]+' '+moves[n]:moves[n]
function roster(){
  return state.bots.slice(0,4).map(({i,hp,cmd})=>`<div class="pilot ${hp?'':'out'}" style="--colour:${colours[i]}">${sprite(i,hp<=3?2:0)}<div>${label(i)}<small>${state.me===i?'YOU':state.seats.includes(i)?'PILOT '+(state.seats.indexOf(i)+1):'CPU'} · ${!hp?'OUT':state.next?.[i]!=null?'NEXT '+action(i,state.next[i]):state.phase==='run'&&cmd!=null?action(i,cmd):state.locked.includes(i)?'LOCKED':hp+' HP'}</small><meter min="0" max="8" value="${hp}"></meter></div></div>`).join('')
}
function lobby(){
  const {me,host,lan,url,seats}=state
  const join=me>=0?`<p>You drew ${label(me)}. ${tips[me]}</p>`:seats.length===4?'All seats taken':phone||host?'<button data-act="join">Draw a droid</button>':''
  if(phone)return `<section class="pad"><small>THE FOUNDRY • ${seats.length}/4 READY</small><h1>Three Moves<br>to Scrap</h1>${sprite(me<0?4:me)}${join}<p>Watch the TV. Pick three actions in secret. Last droid standing wins.</p></section>`
  return `<section class="poster"><small>01 &nbsp; / &nbsp; THE FOUNDRY &nbsp; • &nbsp; 1–4 PLAYERS</small><h1>Three moves<br>to <em>scrap</em></h1><p>1. Choose three actions in order.<br>2. Check the numbered route before locking in.<br>3. Everyone moves together. Last droid wins.</p><div class="actions">${host?`<button class="gold" data-act="start">${seats.length?'Start fight':'Play solo'} ▶</button>`:''}${join}</div></section>
  <div class="roster">${roster()}</div>
  <footer><div><small>${lan?'JOIN ON THE SAME WI-FI':'LOCAL PREVIEW'}</small><b>${lan?url+'/play':'Play solo here or launch with --lan for phones'}</b></div><p>${seats.length}/4 seats taken · CPUs fill spare seats</p></footer>`
}
function forecast(){
  const i=state.me
  const steps=preview(state,i,queue)
  const end=steps.at(-1)||state.bots[i]
  const cells=[]
  for(let y=0;y<5;y++)for(let x=0;x<9;x++){
    const here=p=>p.x===x&&p.y===y
    const droid=state.bots.find(b=>b.hp&&here(b))
    const route=steps.map((s,n)=>here(s)?n+1:'').filter(Boolean).join('·')
    const hazard=state.path.findIndex(here)
    const pit=pits.some(([a,b])=>a===x&&b===y)
    const aim=steps.at(-1)?.aim.some(here)
    const mark=route?route+(here(end)?arrows[end.d]:''):pit?'×':droid?.i===4?'☠':droid?arrows[droid.d]:hazard>=0?'!'+(hazard+1):aim?'◎':''
    cells.push(`<i class="${pit?'hole':hazard>=0?'risk':aim?'sight':''} ${route||droid?.i===i?'trail':''}" style="color:${route?colours[i]:droid?colours[droid.i]:'white'}">${mark}</i>`)
  }
  if(!phone){
    const grid=document.querySelector('.grid')
    for(const p of steps.at(-1)?.aim||[])grid.insertAdjacentHTML('beforeend',`<div class="target" style="${pos(p)}">◎</div>`)
    steps.forEach((s,n)=>{
      const count=steps.slice(0,n).filter(t=>t.x===s.x&&t.y===s.y).length
      grid.insertAdjacentHTML('beforeend',`<div class="stop" style="${pos(s)};margin-top:${count*3.2}%"><b class="${s.hit?'warn':''}">${n+1} ${arrows[s.d]}</b></div>`)
    })
  }
  return `<div class="forecast">${cells.join('')}</div><div class="slots">${[0,1,2].map(n=>{
    const s=steps[n]
    return `<span>${n+1} · ${queue[n]===undefined?'…':action(i,queue[n])}<br><b class="${s?.hit?'ouch':''}">${s?s.text+' '+arrows[s.d]:queue[n]===undefined?'Choose':'Out'}</b></span>`
  }).join('')}</div>`
}
function controller(){
  const {me:i,phase,locked,bots}=state
  if(i<0)return phone?'Match in progress. Join after reset.':''
  const b=bots[i]
  const ready=phase==='plan'&&b.hp&&!locked.includes(i)
  return `<section class="pad"><h2>${label(i)} · ${b.hp} HP · Faces ${arrows[b.d]}</h2>
    ${ready?`<small>Preview · rivals may move</small>${forecast()}
    <div class="keys">${[0,2,3,1,6,7,8,9,4,5].map(n=>`<button data-move="${n}" ${queue.length===3?'disabled':''}>${action(i,n)}</button>`).join('')}</div>
    <div class="actions"><button data-act="undo" ${queue.length?'':'disabled'}>Undo</button><button class="gold" data-act="lock" ${queue.length===3?'':'disabled'}>Lock in</button></div>
    <p><b>${weapons[i]}</b> · ${tips[i]}</p>
    <details><summary>How to read the plan</summary>
    <p>Numbers show your three stops. Arrows show facing. × is a pit. Red !1 means the Bailiff arrives on beat 1. ◎ shows your latest shot.</p>
    <p>Directions move one square and face that way, even if blocked. Turn pivots in place. Reverse backs up one. Boost drives up to two forward. Brace blocks enemy hits and softens a crush.</p>
    <p>Everyone moves, then fires, then the Bailiff moves. Rivals stand still in this preview. The CPU chooses for you at zero.</p></details>`:
    `<h2>${phase==='end'?state.result:!b.hp?'Scrapped':phase==='run'?'Watch the TV':'Locked in'}</h2><p>${queue.map(n=>action(i,n)).join(' • ')}</p>`}
  </section>`
}
const pos=p=>`left:${p.x*100/9}%;top:${p.y*20}%`
function board(){
  const {bots}=state
  return `<div class="arena"><div class="grid">
  ${pits.map(([x,y])=>`<div class="pit" style="${pos({x,y})}"><b>PIT</b></div>`).join('')}
  ${bots.map(b=>`<div id="b${b.i}" class="unit" style="${pos(b)};--colour:${colours[b.i]}"><div class="turn">${sprite(b.i)}</div><i></i></div>`).join('')}
  </div></div>`
}
function impact(grid,b){
  const burst=document.createElement('div')
  burst.className='burst'
  burst.style.cssText=pos(b)
  grid.append(burst)
  for(let i=0;i<18;i++){
    const spark=document.createElement('span')
    burst.append(spark)
    const a=i*20+Math.random()*16
    const r=(b.hp?3:6)+Math.random()*6
    spark.animate([{transform:'rotate('+a+'deg)'},{transform:'rotate('+a+'deg) translateX('+r+'cqw)',opacity:0}],{duration:420+Math.random()*370,fill:'forwards'})
  }
  setTimeout(()=>burst.remove(),850)
}
function render(){
  const {phase,round,step,me,host,bots,events}=state
  el('reset').hidden=phone||!host||phase==='lobby'
  if(phase==='lobby'){stage.innerHTML=lobby();return}
  const heading=`<div class="head"><small>ROUND ${round}</small><b>${phase==='plan'?'Pick 3 moves, then lock in':phase==='end'?state.result:!step?'Orders revealed':'Beat '+step+' / 3'}</b>${phase==='plan'?'<em id="clock"></em>':''}</div>`
  if(phone){stage.innerHTML=heading+controller();return}
  if(!el('battle'))stage.innerHTML=`<div id="top"></div><div id="teams" class="roster"></div><div id="battle" class="${me>=0?'solo':''}">${board()}<div id="controls"></div></div><div id="log"></div>`
  el('top').innerHTML=heading
  el('teams').innerHTML=roster()
  document.querySelectorAll('.target,.stop').forEach(e=>e.remove())
  el('controls').innerHTML=controller()
  el('log').innerHTML=phase==='end'&&host?'<button data-act="reset" class="gold">New match</button>':events.join(' &nbsp; / &nbsp; ')||(round>=6?'Overheat! Everyone loses 1 HP after beat 3.':'Red 1, 2, 3 = the Bailiff’s next steps. Avoid those squares on those beats. Pits are fatal.')
  const grid=document.querySelector('.grid')
  grid.querySelectorAll('.danger').forEach(e=>e.remove())
  state.path.forEach((p,n)=>{if(n>=step)grid.insertAdjacentHTML('afterbegin',`<div class="danger" style="${pos(p)}">${n+1}</div>`)})
  for(const b of bots){
    const u=el('b'+b.i)
    u.style.left=b.x*100/9+'%';u.style.top=b.y*20+'%'
    u.className='unit'+(step&&b.brace?' guard':'')+(b.hp?'':' dead')+(b.i===4?' house':'')+(me===b.i?' mine':'')
    const turn=u.firstElementChild
    turn.style.transform='rotate('+((b.d-2)*90)+'deg)'
    turn.innerHTML=sprite(b.i,phase==='run'&&b.active?1:b.hp<=3?2:0)
    u.lastElementChild.textContent=b.i===4?'☠':arrows[b.d]
    if(step&&b.flying)turn.firstChild.animate([{transform:'scale(1)'},{transform:'scale(1.58) rotate(180deg)'},{transform:'scale(1) rotate(360deg)'}],750)
    if(step&&b.hit){
      turn.animate([{filter:'brightness(4)'},{filter:'brightness(1)'}],650)
      impact(grid,b)
    }
  }
}
stage.onclick=e=>{
  const {move,act}=e.target.dataset
  if(pending)return
  if(!audio&&window.AudioContext)audio=new AudioContext()
  sound(680,.09)
  if(move!==undefined&&queue.length<3)queue.push(Number(move))
  else if(act==='undo')queue.pop()
  else if(act)return request('/'+act)
  else return
  if(phone)stage.querySelector('.pad').outerHTML=controller()
  else {
    document.querySelectorAll('.target,.stop').forEach(e=>e.remove())
    el('controls').innerHTML=controller()
  }
}
if(location.pathname==='/stage.html'){
  window.soundStage=on=>{
    if(on&&window.AudioContext){audio ||= new AudioContext();audio.resume()}
    else audio?.suspend()
  }
  window.showStage=data=>{
    const id=[data.match,data.phase,data.round,data.step,data.seats,data.locked].join('|')
    if(last===id)return
    if(data.phase==='run'||data.phase==='end')sound(data.events.length?130:400,.32)
    state=data;last=id;render()
  }
}else{
  request()
  setInterval(()=>request(),250)
}
