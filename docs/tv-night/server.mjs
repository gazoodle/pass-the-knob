import {createServer} from 'node:http'
import {networkInterfaces} from 'node:os'
import {readFileSync} from 'node:fs'
import {randomInt,randomUUID} from 'node:crypto'
import {arena,plan,tick,cpu} from './battle.mjs'
import {newDive,start,command,view,duties} from './dive.mjs'

const port=Number(process.env.PORT||8731)
const lan=process.argv.includes('--lan')
const ip=Object.entries(networkInterfaces()).filter(([name])=>/^(en|eth|wl)/.test(name)).flatMap(([,v])=>v).find(a=>a.family==='IPv4'&&!a.internal)?.address
const address=lan&&ip?ip:'127.0.0.1'
const url='http://'+address+':'+port
let g=arena(), players=new Map(), orders={}, deadline=0, match=randomUUID()
const humans=()=>[...players.values()]
function join(key){
  if(players.has(key))return
  const free=[0,1,2,3].filter(i=>!humans().includes(i))
  if(!free.length)throw Error('Arena full')
  players.set(key,free[randomInt(free.length)])
}
function begin(){
  plan(g)
  orders={}
  deadline=Date.now()+(g.round===1?90000:45000)
}
function advance(){
  if(g.phase==='plan'){
    if(Date.now()<deadline&&humans().some(i=>g.bots[i].hp&&!orders[i]))return
    for(const b of g.bots.slice(0,4))if(b.hp&&!orders[b.i])orders[b.i]=cpu(g,b)
    g.phase='run'
    deadline=Date.now()+2100
  }else if(g.phase==='run'&&Date.now()>=deadline){
    if(g.step===3){
      g.round++
      begin()
    }else{
      tick(g,orders)
      deadline=Date.now()+1900
    }
  }
}
setInterval(advance,60)
const files={'/':'index.html','/play':'index.html','/ui.mjs':'ui.mjs','/battle.mjs':'battle.mjs','/style.css':'style.css','/bots.png':'bots.png','/arena.jpg':'arena.jpg','/poster.jpg':'poster.jpg','/ideas.jpg':'ideas.jpg'}
const mime={html:'text/html',css:'text/css',mjs:'text/javascript',jpg:'image/jpeg',png:'image/png'}
files['/dive']=files['/crew']='dive.html'
for(const file of ['dive.css','dive.mjs','sea.mjs','eye.jpg','kraken.jpg','loot.png','wreck.jpg'])files['/'+file]=file
let dive=newDive(),crew=[],voyage=randomUUID()
createServer((req,res)=>{
  const host=req.socket.remoteAddress==='127.0.0.1'
  const route=req.url
  const key=req.headers['x-seat']
  res.setHeader('Cache-Control','no-store')
  res.setHeader('X-Frame-Options','DENY')
  if(!['127.0.0.1','localhost',address].some(h=>req.headers.host===h+':'+port))return res.writeHead(403).end()
  if(req.method==='GET'&&Object.hasOwn(files,route)){
    const f=files[route]
    res.setHeader('Content-Type',mime[f.split('.').pop()]+'; charset=utf-8')
    if(f.endsWith('.jpg')||f.endsWith('.png'))res.setHeader('Cache-Control','public,max-age=3600')
    return res.end(readFileSync(new URL(f,import.meta.url)))
  }
  res.setHeader('Content-Type','application/json')
  if(!/^[a-f0-9]{32}$/.test(key||''))return res.writeHead(400).end()
  if(route==='/sea'){
    const now=Date.now(), action=req.headers['x-dive']
    if(req.method==='POST'){
      if(req.headers['x-voyage']!==voyage)return res.writeHead(409).end()
      if(action==='reset'&&host){
        dive=newDive();crew=[];voyage=randomUUID()
      }else if(action==='join'&&dive.phase==='dock'&&crew.length<5&&!crew.includes(key))crew.push(key)
      else if(action==='start'&&host&&dive.phase==='dock')start(dive,now)
      else if((host||crew.includes(key))&&duties(crew.indexOf(key),crew.length).some(([, ...keys])=>keys.includes(action)))command(dive,action,now)
      else return res.writeHead(409).end()
    }
    return res.end(JSON.stringify({...view(dive,now),voyage,host,url,lan:lan&&!!ip,seat:crew.indexOf(key),count:crew.length}))
  }
  if(req.method==='POST'){
    try{
      if(route==='/join'&&g.phase==='lobby')join(key)
      else if(route==='/reset'&&host){
        players.clear();orders={};g=arena();match=randomUUID()
      }else if(route==='/start'&&host&&g.phase==='lobby'){
        if(!players.size)join(key)
        begin()
      }else if(route==='/lock'&&g.phase==='plan'&&players.has(key)){
        const i=players.get(key), seq=req.headers['x-orders']
        if(!g.bots[i].hp||orders[i]||!/^\d{3}$/.test(seq)||req.headers['x-round']!==match+g.round)throw Error('Round closed')
        orders[i]=[...seq].map(Number)
      }else throw Error('Unavailable')
    }catch(e){return res.writeHead(409).end(JSON.stringify({error:e.message}))}
  }else if(route!=='/state')return res.writeHead(404).end()
  const next=g.phase==='run'?g.bots.slice(0,4).map(b=>orders[b.i]?.[g.step]):null
  res.end(JSON.stringify({...g,next,match,host,url,lan:lan&&!!ip,me:players.get(key)??-1,seats:humans(),locked:Object.keys(orders).map(Number),seconds:Math.max(0,Math.ceil((deadline-Date.now())/1000))}))
}).listen(port,lan?'0.0.0.0':'127.0.0.1',()=>console.log('Host http://127.0.0.1:'+port+'   Controllers '+url+'/play'))
