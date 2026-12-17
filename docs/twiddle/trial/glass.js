// Loaded by render.cjs inside the simulator. Keep its physics and optics.
reset()
cancelAnimationFrame(raf)
const {emitter,selected}=await import('./lamps.js')
const small=layer(360), last=new Uint16Array(360*360), lens=new Uint16Array(last.length)
const down=()=>{
  small.clearRect(0,0,360,360)
  small.drawImage(display,0,0,360,360)
  return small.getImageData(0,0,360,360).data
}
function recordLens(i,x,y,trans,shine){
  const u=i%W,v=Math.floor(i/W)
  if((u|v)&1)return
  const delta=d=>Math.min(31,Math.max(0,Math.round(d/2)+16))
  const light=shine>=12?8+Math.round(19*Math.min(1,shine/255)):Math.max(0,Math.min(7,Math.round(14*trans-7)))
  lens[(v/2)*360+u/2]=4096+(light<<10)+(delta(y-v)<<5)+delta(x-u)
}
// Record the amount collected per 12-pixel section of blade. The Knob
// decides when each section fills, slides, detaches and drains.
const positions=[],lanes=30
window.shot=i=>{
  const t=i/24
  if(i>221)goal=1
  const state=finish!==null?2:t>=8.2&&Math.floor((t-8.2)/.4)%2===0?1:0
  const words=[0,0,0,state]
  if(!i){
    // The light is below the water. Store only the illuminated footprint.
    const x=Math.round(selected.x/6)*6-30,y=Math.round(selected.y/6)*6-30
    words.push(y*360+x)
    for(let light=0;light<=2;light++){
      lamp=g=>emitter(g,selected,light)
      lastOpen=-1
      backing(1,true)
      c.drawImage(scene.canvas,0,0)
      const rgba=down()
      const size=light?60:360
      const pcb=new Uint16Array(size*size)
      for(let j=0;j<pcb.length;j++){
        const q=4*(light?(y+Math.floor(j/size))*360+x+j%size:j)
        pcb[j]=(rgba[q]>>3)<<11|(rgba[q+1]>>2)<<5|rgba[q+2]>>3
      }
      for(const pair of new Uint32Array(pcb.buffer))words.push(pair)
    }
  }
  const collected=Array(lanes).fill(0)
  const record=(open,s)=>{
    if(i>=197&&i<=264)positions.push({s,collected})
    const angle=1.39*open
    words[1]=Math.round(Math.cos(angle)*65536)
    words[2]=Math.round(Math.sin(angle)*65536)
    lens.fill(0)
    if(s!==null)refract(t,s,recordLens)
    c.clearRect(0,0,W,W)
    steam(t)
    if(s>0)blade(s)
    const overlay=down()
    for(let j=0;j<last.length;j++){
      const x=j%360,y=Math.floor(j/360),k=2*x+2*y*W
      if((x-180)**2+(y-180)**2>180**2)continue
      let op=lens[j]
      if(!op&&s!==null&&sweep[k]>s)op=Math.round(8*Math.min(.84,Math.max(0,t-wet[k])*.52)*(.84+.12*speck[k]))
      const a=overlay[4*j+3]
      if(s>0&&a>120){
        op=512+(overlay[4*j]>>5)*256+(overlay[4*j+1]>>4)*16+(overlay[4*j+2]>>4)
      }else if(t<6.2&&a>8&&!op)op=Math.round(a/16)
      if(op!==last[j])words.push((op<<17)|j)
      last[j]=op
    }
  }
  record.collect=(length,r)=>{collected[Math.min(lanes-1,Math.floor(length/12))]+=r*r}
  render(t,1/24,record)
  words[0]=words.length
  const bytes=new Uint8Array(new Uint32Array(words).buffer)
  let encoded=''
  for(let j=0;j<bytes.length;j+=8192)encoded+=String.fromCharCode(...bytes.subarray(j,j+8192))
  return btoa(encoded)
}

// The trailer is read in place by os/main/runoff.h. Use the same cap,
// normals, highlights and RGB565 lens codes as the rest of the glass.
window.water=()=>{
  if(positions.length!==68)throw Error('Blade timing changed')
  const words=[0x31544157,Math.round(drain[0]/2),Math.round(drain[1]/2)]
  for(const {s,collected} of positions){
    words.push(Math.round(Math.sin(s)*4096),Math.round(Math.cos(s)*4096))
    for(const volume of collected)words.push(Math.round(volume*4))
  }
  for(let volume=0;volume<=1024;volume++)
    words.push(Math.min(12,Math.max(1,Math.round(Math.sqrt(volume)*.375))))
  for(let tick=0;tick<14;tick++){
    const a=tick/13
    words.push(Math.round(4096*ease(a)),Math.round(4096*a*a),
      Math.round(4096*(1-ease((a-.76)/.24))),Math.round(2*Math.sin(pi*a)))
  }
  // Sparse, slow trails on the unwiped glass. Each sample records when
  // the blade will intercept it and which section receives its volume.
  for(const [x,y,fall,r] of [[84,124,53,4],[143,67,59,5],[211,103,83,4],
    [248,162,70,5],[292,116,63,3],[274,228,45,4]]){
    for(let tick=0;tick<96;tick++){
      const a=tick/95
      const u=Math.round(x+2*Math.sin(a*7)),v=Math.round(y+fall*ease(a))
      const swept=positions.findIndex(p=>p.s>=angle(u*2,v*2))
      if(swept<0)throw Error('Unreachable bead')
      const lane=Math.floor(Math.hypot(u-180,360-v)/12)
      words.push(u | v<<9 | swept<<18 | lane<<25, Math.round(r*ease(a*5)))
    }
  }
  h.fill(0)
  for(let stretch=0;stretch<3;stretch++)for(let r=1;r<=12;r++)
    bead(40+r*50,100+100*stretch,2*r,1+.3*stretch)
  lens.fill(0)
  refract(10,pi,recordLens)
  const atlas=[]
  for(let stretch=0;stretch<3;stretch++)for(let r=1;r<=12;r++)
    for(let v=-20;v<=20;v++)for(let u=-12;u<=12;u++)
      atlas.push(lens[(50+50*stretch+v)*360+20+25*r+u])
  for(const pair of new Uint32Array(new Uint16Array(atlas).buffer))words.push(pair)
  return words
}
