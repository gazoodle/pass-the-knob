// The emitter is under the glass. Light falls onto its ceramic package,
// solder fillets and neighbouring traces before the simulator refracts it.
export const selected={x:296,y:149,angle:0}
export function emitter(g,{x,y,angle},state){
  g.save()
  g.translate(2*x,2*y)
  g.rotate(angle*Math.PI/180)
  const red=state===1, colour=red?'255,14,5':'0,255,68'
  const fill=(x,y,w,h,c,r=1)=>{
    g.fillStyle=c;g.beginPath();g.roundRect(x,y,w,h,r);g.fill()
  }
  const metal=g.createLinearGradient(0,-6,0,6)
  ;['#414248','#e6e2d3','#fff','#91877b','#342d2d'].forEach((v,i)=>metal.addColorStop(i/4,v))
  g.shadowBlur=4;g.shadowOffsetY=2;g.shadowColor='#000b'
  fill(-15,-6,30,12,metal,2)
  g.shadowBlur=0;g.shadowOffsetY=0
  fill(-10,-6.5,20,13,'#413c33')
  fill(-10,-6.5,20,11.5,'#e3ddc8')
  fill(-7,-5.5,14,9.5,'#8d8062',2)
  fill(-6,-4.5,12,7.5,state?'rgb('+colour+')':'#c6b792',1.5)
  fill(-9,-5,1.5,9,'#343d37')
  fill(-4,-3.5,8,1,'#fff8')
  if(state){
    g.globalCompositeOperation='lighter'
    const glow=g.createRadialGradient(0,-1,1,0,-1,54)
    for(const [r,a] of [[0,1],[.12,.94],[.22,.65],[.38,.32],[.64,.1],[1,0]])
      glow.addColorStop(r,'rgba('+colour+','+a+')')
    g.fillStyle=glow;g.fillRect(-54,-55,108,108)
    g.shadowColor='rgb('+colour+')';g.shadowBlur=10
    fill(-5,-4,10,6,red?'#ff8471':'#8dffaa',2)
    fill(-3,-3,6,4,'#fffbd9',1)
  }
  g.restore()
}

export function compare(render){
  document.title='Spring a leak · Indicator placement'
  document.body.innerHTML=`<style>
  main{width:min(96vw,1140px);padding:24px 0}h1{font:500 26px Georgia;margin:0 0 8px}
  p{color:#bfc5ca;font-size:14px;margin:6px 0 18px}section{display:flex;justify-content:space-evenly;gap:16px;margin:24px auto 14px}
  figure{margin:0;display:grid;justify-items:center;gap:18px}
  canvas{width:min(43vw,58svh,500px);cursor:crosshair}
  figcaption{font-size:16px}small{display:block;color:#b7c0c6;font:13px monospace;margin:6px}
  button{border-radius:18px;text-decoration:none;font-size:14px;padding:8px 14px;color:#dfd6c5}
  button[aria-pressed=true]{background:#edd8aa;color:#141619}
  nav{display:flex;flex-wrap:wrap;justify-content:center;gap:2px}
  @media(max-width:600px){section{flex-wrap:wrap}canvas{width:72vw}h1{font-size:20px}}
  </style><main><h1>Spring a leak · Indicator placement</h1>
  <p>Drag on either board to move its LED. Use the arrow keys for one-pixel adjustments.</p>
  <nav></nav><section></section><button id="reset">Reset both positions</button></main>`
  const presets=[selected,{x:97,y:94,angle:74}]
  document.onkeydown=null
  const views=[]
  let mode=0, tick=0
  const modes=['Flash red','Wet · red','Dry · red','Clear · green','Unlit']
  const paint=()=>{
    const state=mode===0?1-tick:mode===1||mode===2?1:mode===3?2:0
    for(const v of views)v.ctx.drawImage(v.frames[state][mode<2?0:1],0,0)
  }
  modes.forEach((name,i)=>{
    const button=document.createElement('button')
    button.textContent=name
    button.onclick=()=>{
      mode=i;tick=0
      for(const [k,b] of document.querySelectorAll('nav button').entries())b.setAttribute('aria-pressed',String(k===mode))
      paint()
    }
    document.querySelector('nav').append(button)
  })
  presets.forEach((initial,i)=>{
    const figure=document.createElement('figure')
    figure.innerHTML='<canvas width="360" height="360" tabindex="0"></canvas><figcaption>'+(i?'B · Upper left, beside the mounting hole':'A · Right, beside the switch')+'<small></small><button>Rotate 90°</button><a target="_blank" rel="noopener">Try the wipe ↗</a></figcaption>'
    document.querySelector('section').append(figure)
    const canvas=figure.querySelector('canvas'),ctx=canvas.getContext('2d')
    canvas.setAttribute('aria-label','Move indicator '+(i?'B':'A'))
    const v={ctx,frames:[],pos:{...initial}}
    views.push(v)
    function refresh(){
      v.frames=[0,1,2].map(state=>render(g=>emitter(g,v.pos,state)).map(source=>{
        const copy=document.createElement('canvas')
        copy.width=copy.height=360
        copy.getContext('2d').drawImage(source,0,0,360,360)
        return copy
      }))
      figure.querySelector('small').textContent='x '+v.pos.x+'   y '+v.pos.y+'   '+v.pos.angle+'°'
      figure.querySelector('a').href='leak.html?cave&led='+[v.pos.x,v.pos.y,v.pos.angle].join(',')
      paint()
    }
    function move(x,y){
      if(Math.hypot(x-180,y-180)>160)return
      v.pos.x=x;v.pos.y=y
      if(!v.pending)v.pending=requestAnimationFrame(()=>{v.pending=0;refresh()})
    }
    function drag(e){
      const r=canvas.getBoundingClientRect()
      move(Math.round((e.clientX-r.left)*360/r.width),Math.round((e.clientY-r.top)*360/r.height))
    }
    canvas.onpointerdown=e=>{canvas.setPointerCapture(e.pointerId);drag(e)}
    canvas.onpointermove=e=>{if(canvas.hasPointerCapture(e.pointerId))drag(e)}
    canvas.onkeydown=e=>{
      const delta={ArrowLeft:[-1,0],ArrowRight:[1,0],ArrowUp:[0,-1],ArrowDown:[0,1]}[e.key]
      if(delta){e.preventDefault();move(v.pos.x+delta[0],v.pos.y+delta[1])}
    }
    figure.querySelector('button').onclick=()=>{v.pos.angle=(v.pos.angle+90)%360;refresh()}
    document.querySelector('#reset').addEventListener('click',()=>{v.pos={...initial};refresh()})
    refresh()
  })
  document.querySelector('nav button').click()
  setInterval(()=>{if(!mode){tick=1-tick;paint()}},400)
}
