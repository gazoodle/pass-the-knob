import assert from 'node:assert/strict'
import {arena,plan,tick,cpu} from './battle.mjs'
const g=arena()
plan(g)
Object.assign(g.bots[0],{x:0,y:1})
Object.assign(g.bots[1],{x:1,y:1})
tick(g,[[4],[3],[5],[5]])
assert.equal(g.bots[1].hp,0,'flipped into pit')
for(let k=0;k<100;k++){
  const game=arena()
  for(;game.phase!=='end';game.round++){
    assert.ok(game.round<=13)
    plan(game)
    const orders=game.bots.slice(0,4).map(b=>b.hp?cpu(game,b):[])
    for(let i=0;i<3&&game.phase!=='end';i++){
      tick(game,orders)
      const living=game.bots.filter(b=>b.hp)
      assert.equal(new Set(living.map(b=>b.x+','+b.y)).size,living.length)
      assert.ok(living.every(b=>b.x>=0&&b.x<9&&b.y>=0&&b.y<5))
    }
  }
  assert.ok(game.bots.filter(b=>b.hp).length<=2)
}

import {preview} from './battle.mjs'
import {newDive,start,command,view,duties} from './dive.mjs'
const fight=arena()
plan(fight)
const route=preview(fight,0,[9,7,8])
assert.deepEqual(route.map(b=>[b.x,b.y,b.d]),[[3,0,1],[3,0,2],[4,0,2]])
assert.equal(fight.bots[0].x,1)
assert.equal(preview(fight,0,[6,8])[1].y,1)
assert.equal(preview(fight,0,[1,2])[1].hp,0)
const sub=newDive()
start(sub,0)
command(sub,'ping',100)
assert.ok(view(sub,200).targets.every(Boolean))
assert.ok(view(sub,3200).targets.every(p=>!p))
command(sub,'ping',3300)
command(sub,'grab',3500)
assert.equal(view(sub,5600).phase,'eye')
command(sub,'left',5800)
command(sub,'right',6000)
assert.equal(sub.hull,2)
assert.equal(view(sub,11000).phase,'dive')
assert.equal(sub.noise,0)
command(sub,'surface',11200)
assert.equal(sub.phase,'dive')
for(const t of sub.targets){
  sub.x=t.x;sub.y=t.y
  command(sub,'grab',12000)
  command(sub,'grab',12001)
}
assert.equal(sub.cargo.length,4)
const win=newDive()
start(win,0)
for(const [i,t] of win.targets.entries()){
  Object.assign(win,t)
  command(win,'grab',i*1000)
}
command(win,'surface',5000)
assert.equal(win.won,true)
assert.equal(view(newDive(),1000).phase,'dock')
const empty=newDive()
start(empty,0)
assert.equal(view(empty,150001).phase,'end')
assert.deepEqual(duties(1,2).map(r=>r[0]),['Ballast','Salvage'])
