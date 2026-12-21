export const treasure=['Ship’s bell','Compass','Crown','Moon pearl']
export const stations=[
  ['Helm','left','right'],['Ballast','up','down'],['Sonar','ping'],['Salvage','grab','surface'],['Searchlight','light']
]
export function duties(seat,count){
  return stations.filter((_,i)=>seat===-1||i%count===seat)
}
export function newDive(){
  return {phase:'dock',x:4,y:2,hull:3,noise:0,cargo:[],message:'',serial:0,
    targets:treasure.map((_,i)=>({x:(i%2?5:1)+Math.floor(Math.random()*3),y:i<2?Math.floor(Math.random()*2):3+Math.floor(Math.random()*2)}))}
}
export function start(s,t){
  s.phase='dive'
  s.deadline=t+150000
  s.message='Ping to reveal the wreck. Steer the gold sight onto a treasure.'
}
export function advanceDive(s,t){
  if(s.phase==='dock'||s.phase==='end')return
  if(t>=s.deadline){s.phase='end';s.message='Out of air';return}
  if(s.phase==='warning'&&t>=s.until){
    s.phase='eye'
    s.until=t+5200
    s.message='Hands off. It can hear you.'
  }else if(s.phase==='eye'&&t>=s.until){
    s.phase='dive'
    s.noise=0
    s.message=s.cargo.length>=3?'Surface now or risk the fourth treasure.':'It’s gone. Resume salvage.'
  }
}
export function command(s,a,t){
  advanceDive(s,t)
  if(s.phase==='eye'){
    if(!s.struck){
      s.struck=true
      s.hull--
      s.message='It heard you! One hull plate lost.'
      if(!s.hull){s.phase='end';s.message='Hull breached'}
    }
    return
  }
  if(s.phase!=='dive')return
  let cost=3
  s.message=''
  if(a==='surface'){
    if(s.cargo.length<3){s.message='Recover three treasures first.';return}
    s.phase='end'
    s.won=true
    s.message=s.cargo.length===4?'All four recovered · Double haul!':'Safely home'
    return
  }
  if(a==='ping'){
    if(t<s.pingUntil)return
    cost=42
    s.pingUntil=t+3000
    s.message='Memorise the gold positions.'
  }else if(a==='light'){
    if(t<s.recharge)return
    s.lightUntil=t+3500
    s.recharge=t+12000
    cost=0
    s.message='Searchlight on · Quiet for 3½ seconds'
  }else if(a==='grab'){
    const i=s.targets.findIndex(p=>p.x===s.x&&p.y===s.y)
    if(i<0||s.cargo.includes(i)){cost=18;s.message='Empty claw. Try another square.'}
    else{
      cost=14
      s.cargo.push(i)
      s.message=treasure[i]+' secured!'
    }
  }else{
    s.x=Math.max(0,Math.min(8,s.x+Number(a==='right')-Number(a==='left')))
    s.y=Math.max(0,Math.min(4,s.y+Number(a==='down')-Number(a==='up')))
  }
  s.serial++
  s.last=a
  s.noise=Math.min(100,s.noise+cost)
  if(s.noise===100){
    s.phase='warning';s.until=t+2000;s.struck=false
    s.message='Something is coming. Release all controls!'
  }
}
export function view(s,t){
  advanceDive(s,t)
  const ping=t<s.pingUntil, light=t<s.lightUntil
  const targets=s.targets.map((p,i)=>!s.cargo.includes(i)&&(ping||light&&Math.hypot(p.x-s.x,p.y-s.y)<1.5)?p:null)
  return {...s,targets,ping,light,seconds:Math.max(0,Math.ceil((s.deadline-t)/1000)||0),
    wait:Math.max(0,Math.ceil((s.recharge-t)/1000)||0),remaining:Math.max(0,(s.until-t)||0)}
}
