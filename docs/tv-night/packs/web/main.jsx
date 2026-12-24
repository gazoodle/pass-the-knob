// Copyright (c) 2026 Gazoodle
// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
import { createRoot } from 'react-dom/client'
import { useState, useEffect, useRef } from 'react'
import { Page, Person, Join, Countdown, Leaderboard, Sure, useTable, Shout, Nudge } from 'kit'
import { models, tips, preview, arrows, weapons, moves, pits } from '../../battle.mjs'
import { duties } from '../../dive.mjs'
import './play.css'

const ping=GAME==='ping'
const title=ping?'Whatever You Do, Don’t Ping':'Three Moves to Scrap'
const waiting=s=>['lobby','dock'].includes(s.phase)
const role=(s,k)=>ping?duties(k,s.crew.length).map(r=>r[0]).join(' · '):models[s.seats[k]]
const names=s=>s.crew.map(i=>s.table[i]).join(', ')
const keyName=(i,n)=>n===4?weapons[i]:n<4?arrows[n]+' '+moves[n]:moves[n]

function Plan({s,act}){
  const [queue,choose]=useState([])
  const i=s.me,bot=s.bots[i]
  if(!bot.hp||s.phase!=='plan')return <h2>Watch the big screen</h2>
  if(s.locked.includes(i))return <h2>Waiting for {s.crew.filter((_,k)=>!s.locked.includes(s.seats[k])&&s.bots[s.seats[k]].hp).map(seat=>s.table[seat]).join(', ')||'the other droids'}</h2>
  const route=preview(s,i,queue)
  const end=route.at(-1)||bot
  return <>
    <h2>{models[i]} · {bot.hp} armour · Facing {arrows[bot.d]}</h2>
    <div className="map" aria-label="Predicted positions if rivals stay still">
      {Array.from({length:45},(_,j)=>{
        const here=p=>p.y*9+p.x===j
        const unit=s.bots.find(b=>b.hp&&here(b))
        const hazard=s.path.findIndex(here)
        const pit=pits.some(([x,y])=>here({x,y}))
        const stop=route.map((p,k)=>here(p)?k+1:'').filter(Boolean).join('·')
        const aim=route.at(-1)?.aim.some(here)
        return <span key={j} className={stop||unit===bot?'track':hazard>=0||pit?'danger':''}>
          {stop?stop+(here(end)?arrows[end.d]:''):pit?'×':unit?.i===4?'☠':unit?arrows[unit.d]:hazard>=0?'!'+(hazard+1):aim?'◎':''}
        </span>
      })}
    </div>
    <div className="orders">{[0,1,2].map(k=><div key={k}>{k+1} · {queue[k]==null?'…':keyName(i,queue[k])}
      <div>{route[k]?route[k].text+' '+arrows[route[k].d]:''}</div></div>)}</div>
    <p className="note">Preview assumes rivals stay still. {tips[i]}</p>
    {queue.length<3?<div className="buttons">{[0,2,3,1,6,7,8,9,4,5].map(n=>
      <button className="button second" key={n} onClick={()=>choose([...queue,n])}>{keyName(i,n)}</button>)}</div>:
      <Sure sure="Sure?" onSure={()=>act.say(s.match+' '+s.round+' '+queue.join(''))}>Lock in</Sure>}
    {queue.length>0&&<button className="quiet" onClick={()=>choose(queue.slice(0,-1))}>Undo last move</button>}
  </>
}

const labels={left:'← Left',right:'Right →',up:'↑ Rise',down:'↓ Dive',grab:'Grab',light:'Light',ping:'Ping'}
function Dive({s,act}){
  const send=a=>act.say(s.voyage+' '+a)
  if(s.phase==='eye'||s.phase==='warning')return <div className="still" onPointerDown={()=>send('noise')}>
    <h2>Hands off</h2><p>{s.struck?'The hull took a hit. ':''}Watch the big screen</p></div>
  return <>{duties(s.seat,s.crew.length).map(([job,...actions])=><section key={job}>
    <h2>{job}</h2><div className="buttons">{actions.map(a=>a==='surface'?
      s.cargo.length>=3&&<Sure key={a} sure="Sure?" onSure={()=>send(a)}>Surface</Sure>:
      <button key={a} className="button second" disabled={a==='light'&&s.wait>0||a==='ping'&&s.ping} onClick={()=>send(a)}>
        {labels[a]} {a==='light'&&s.wait>0?s.wait+'s':''}</button>)}</div></section>)}
    <p className="note">{s.cargo.length} recovered · {s.noise}% noise · {s.hull} hull plates</p></>
}

function Job({s,act}){
  const [newSeat,setNew]=useState(false)
  const k=s.crew.indexOf(s.you)
  if(k<0&&waiting(s)&&s.crew.length<(ping?5:4)){
    if(!(s.you>=0)){
      if(!newSeat&&s.away?.length)return <><h2>Are you one of these?</h2>{s.away.map(i=>
        <button className="button second" key={i} onClick={()=>act.join(s.table[i])}><Person seat={i}/></button>)}
        <button className="quiet" onClick={()=>setNew(true)}>Someone else</button></>
      return <Join/>
    }
    return <><h2>{title}</h2><button className="button beckon" onClick={()=>act.say('join')}>{ping?'Join crew':'Draw a droid'}</button></>
  }
  if(k<0)return <><h2>You are watching</h2><p>{names(s)}</p></>
  if(waiting(s))return <><h2>{role(s,k)}</h2><p>{ping?'Watch the big screen':tips[s.me]}</p></>
  if(s.phase==='end')return <h2>{ping?s.message:s.result}</h2>
  return ping?<Dive s={s} act={act}/>:<Plan key={s.match+'-'+s.round} s={s} act={act}/>
}

function Screen({s,act}){
  const frame=useRef()
  const [sound,setSound]=useState(false)
  function show(){frame.current?.contentWindow?.showStage?.({...s,count:s.crew.length,seconds:Math.ceil((s.countdown?.left||0)/1000)})}
  useEffect(show,[s])
  const where=waiting(s)?(!s.crew.length?'Join on your phone':s.gate?.knob?'Start on the knob':'Waiting for the marshal'):s.phase==='end'?(s.gate?.knob?'Continue on the knob':'Waiting for the marshal'):
    ping?(s.phase==='dive'?'Use your station on your phone':'Hands off'):s.phase==='plan'?'Choose three moves on your phone':'Watch the arena'
  return <div className="theatre">
    <div className="cue">{where}</div><Countdown/>
    <iframe ref={frame} title={title} src="/stage.html" onLoad={show}/>
    <div className="faces">{s.crew.map((seat,k)=>{
      const done=!ping&&s.phase==='plan'&&s.locked.includes(s.seats[k])
      const late=!ping&&s.phase==='plan'&&!done&&s.bots[s.seats[k]].hp>0
      return <div key={seat} className={late?'waiting':''}><Person seat={seat}/>{s.shouts?.[seat]?.words&&<div className="speech">{s.shouts[seat].words}</div>}<div>{role(s,k)} {done?'✓':''}</div></div>
    })}</div>
    <div className="tvtools"><button className={!sound?'beckon':''} onClick={()=>{frame.current.contentWindow.soundStage?.(!sound);setSound(!sound)}}>{sound?'Mute':'Sound'}</button>
      <button onClick={()=>act.display(false)}>Leave big screen</button></div>
  </div>
}

function Phone({s,act,panel,open}){
  const [help,setHelp]=useState([])
  useEffect(()=>{fetch('/how.txt').then(r=>r.text()).then(t=>setHelp(t.trim().split('\n'))).catch(()=>setHelp(['Reconnect and try again.']))},[])

  return <div className="hand" data-panel={panel}>
    <div className="toolbar">{s.you>=0?<Person seat={s.you}/>:<span>Guest</span>}
      <button onClick={()=>open('')}>Back</button><button onClick={()=>open('')}>Home</button>
      <button title="Help" aria-label="Help" className="help" onClick={()=>open('help')}>?</button>
      <button aria-label="More" onClick={()=>open('more')}>…</button></div>
    <div className="job" hidden={Boolean(panel)}><Countdown/><Job s={s} act={act}/></div>
    {panel==='help'&&<article><h2>{title}</h2>{help.map(line=><p key={line}>{line}</p>)}<p>To reconnect, scan the two joining codes in the knob’s menu.</p><p>Made with ♥ by @gazoodle © 2026</p></article>}
  </div>
}

function More({s,open}){
  return <div className="more">
      <button className="button second" onClick={()=>open('help')}>How to play</button>
      {s.leaderboard?.board?.length>0&&<><h2>Scores</h2><Leaderboard rows={s.leaderboard.board} you={s.you}/></>}
      {s.leaderboard?.evening?.length>0&&<><h2>Today</h2><Leaderboard rows={s.leaderboard.evening} you={s.you}/></>}
      {s.you>=0&&<><Join/><Shout/>{s.crew.filter(i=>i!==s.you).map(i=><Nudge key={i} seat={i} named/>)}</>}
  </div>
}

function App(){
  const [s,act]=useTable(GAME)
  const [panel,open]=useState('')
  return <Page state={s?.phase?s:null} act={act} side={s?.phase&&<More s={s} open={open}/>}>
    {s?.phase&&(s.display?<Screen s={s} act={act}/>:<Phone s={s} act={act} panel={panel} open={open}/>)}
    {s?.lost&&<section className="trouble"><h2>Lost the knob</h2><p>Check you are on the same Wi-Fi as the knob.</p><button className="button" onClick={()=>location.reload()}>Try again</button></section>}
  </Page>
}
createRoot(document.getElementById('root')).render(<App/>)
