export const models = ['Jackknife','Bulwark','Spitfire','Shredder','The Bailiff']
export const weapons = ['Flip','Plough','Weld','Spin','Crush']
export const tips = [
  'Throw the droid ahead two squares for 2 damage. Aim for a pit.',
  'Shove the droid ahead one square for 2 damage. Your plate always halves frontal hits.',
  'Burn the first target up to three squares ahead for 3 damage.',
  'Deal 2 damage to every neighbour, including diagonals.'
]
export const arrows = ['↑','→','↓','←']
export const moves = ['North','East','South','West','Weapon','Brace','↶ Turn left','↷ Turn right','Reverse','Boost ×2']
export const pits = [[2,1],[6,1],[2,3],[6,3]]
const dx = [0,1,0,-1], dy = [-1,0,1,0]
const distance = (a,b) => Math.abs(a.x-b.x)+Math.abs(a.y-b.y)
const near = (a,b) => Math.max(Math.abs(a.x-b.x),Math.abs(a.y-b.y))
const ahead = (a,d,n=1) => ({x:a.x+dx[d]*n,y:a.y+dy[d]*n})
const inside = a => a.x>=0 && a.x<9 && a.y>=0 && a.y<5
const pit = a => pits.some(([x,y])=>x===a.x && y===a.y)
const live = g => g.bots.filter(b=>b.hp>0)
const at = (g,p) => live(g).find(b=>!distance(b,p))
const nearest = (a,targets) => targets.sort((b,c)=>distance(a,b)-distance(a,c))[0]

export function arena() {
  const bots = [[1,0,1],[7,4,3],[1,4,1],[7,0,3],[4,2,2]].map(([x,y,d],i)=>({i,x,y,d,hp:i===4?99:8}))
  return {bots,round:1,step:0,events:[],phase:'lobby'}
}
export function plan(g) {
  g.phase='plan'
  g.step=0
  g.events=[]
  const house=g.bots[4], target=nearest(house,live(g).filter(b=>b!==house))
  const path=[]
  let p=house
  for(let i=0;i<3;i++){
    const d = [0,1,2,3].filter(d=>inside(ahead(p,d)) && !pit(ahead(p,d)))
      .sort((a,b)=>distance(ahead(p,a),target)-distance(ahead(p,b),target))[0]
    if(!distance(p,target)) break
    p=ahead(p,d)
    path.push({...p,d})
  }
  g.path=path
}
export function cpu(g,bot){
  const b={...bot}, target=nearest(b,live(g).filter(t=>t.i!==4 && t.i!==b.i))
  return Array.from({length:3},(_,k)=>{
    if(b.i===3?near(b,target)<=1:[1,2,3].slice(0,b.i===2?3:1).some(n=>!distance(ahead(b,b.d,n),target))) return 4
    const score=[0,1,2,3].map(d=>{
      const p=ahead(b,d)
      return {d,cost:!inside(p)||pit(p)?100:distance(p,target)+(g.path[k]&&!distance(g.path[k],p)?4:0)+Math.random()*1.25}
    })
    const d=score.sort((a,b)=>a.cost-b.cost)[0].d
    b.d=d
    if(distance(ahead(b,d),target)) Object.assign(b,ahead(b,d))
    return d
  })
}
export function tick(g,orders) {
  const house=g.bots[4], events=g.events=[]
  const order=b=>orders[b.i]?.[g.step]
  const players=live(g).filter(b=>b!==house)
  const hit=(b,n,label)=>{
    b.hp=Math.max(0,b.hp-n)
    b.hit=true
    events.push(models[b.i]+(b.hp?' −'+n+' '+label:' OUT · '+label))
  }
  const fall=b=>{if(pit(b)) hit(b,b.hp,'Pit')}
  for(const b of g.bots){
    b.active=b.hit=b.flying=false
    b.cmd=order(b)
    b.brace=b.cmd===5
  }
  // Turns always take effect. Occupied and contested squares block travel.
  for(const b of players){
    if(b.cmd<4)b.d=b.cmd
    if(b.cmd===6||b.cmd===7)b.d=(b.d+(b.cmd===6?3:1))%4
  }
  let moving=players.filter(b=>b.cmd<4||b.cmd===8||b.cmd===9)
  for(let stride=0;stride<2&&moving.length;stride++){
    const destinations=new Map()
    for(const b of moving){
      const p=ahead(b,b.d,b.cmd===8?-1:1)
      if(inside(p)&&!at(g,p)) destinations.set(b,p)
    }
    const boost=[]
    for(const [b,p] of destinations){
      if([...destinations.values()].filter(q=>!distance(p,q)).length===1){
        Object.assign(b,p)
        fall(b)
        if(b.hp&&b.cmd===9)boost.push(b)
      }
    }
    moving=boost
  }
  // Rotate first strike on every beat, including across round boundaries.
  const first=((g.round-1)*3+g.step)%4
  for(let j=0;j<4;j++){
    const b=g.bots[(j+first)%4]
    if(!b.hp||b.cmd!==4) continue
    b.active=true
    let targets
    if(b.i===3) targets=live(g).filter(t=>t!==b&&near(b,t)===1)
    else targets=[[1,2,3].slice(0,b.i===2?3:1).map(n=>at(g,ahead(b,b.d,n))).find(Boolean)]
    for(const t of targets){
      if(!t||t===house||t.brace) continue
      const armour=t.i===1 && !distance(ahead(t,t.d,distance(t,b)),b)
      hit(t,armour?1:b.i===2?3:2,weapons[b.i])
      if(b.i<2&&t.hp){
        for(let n=0;n<(b.i===0?2:1);n++){
          const p=ahead(t,b.d)
          if(!inside(p)||at(g,p)) break
          Object.assign(t,p)
          t.flying=b.i===0
          fall(t)
          if(!t.hp) break
        }
      }
    }
  }
  const next=g.path[g.step]
  if(next){
    const t=at(g,next)
    if(t && t!==house){
      house.active=true
      hit(t,t.brace?1:4,'Bailiff')
      if(t.hp) Object.assign(t,{x:house.x,y:house.y,flying:true})
    }
    Object.assign(house,next)
  }
  g.step++
  if(g.step===3 && g.round>=6) for(const b of players) if(b.hp)hit(b,1,'Overheat')
  const left=live(g).filter(b=>b!==house)
  if(left.length<2){
    g.phase='end'
    g.result=left.length?models[left[0].i]+' wins':'Double scrap!'
  }
}

// Replay the actual rules with the other pilots idle. Their choices stay private.
export function preview(game,i,queue){
  const g=JSON.parse(JSON.stringify(game)), b=g.bots[i], steps=[]
  for(const cmd of queue){
    if(!b.hp||g.phase==='end')break
    const before={...b}
    const aim=[]
    if(cmd===4){
      for(let y=0;y<5;y++)for(let x=0;x<9;x++){
        const p={x,y},n=distance(p,b)
        if(i===3?near(p,b)===1:n>0&&n<=(i===2?3:1)&&!distance(p,ahead(b,b.d,n)))aim.push(p)
      }
    }
    tick(g,{[i]:queue})
    let text=cmd===5?'Guard this beat':cmd===4?(g.bots.some(t=>t.i!==i&&t.i!==4&&t.hit)?'Hit':'No target'):
      cmd===6||cmd===7?'Turn in place':!distance(b,before)?'Blocked':'Move '+distance(b,before)
    if(pit(b))text='Pit · out!'
    else if(b.hit)text='Lose '+(before.hp-b.hp)+' HP'
    steps.push({...b,text,aim})
  }
  return steps
}
