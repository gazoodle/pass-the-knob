const {webkit}=require('../../../tools/playtest/node_modules/playwright-core')
const fs=require('node:fs'),assert=require('node:assert/strict')
const live=process.argv[3]==='--glass'
// Most changes are a nearby fog level. Keep those in one byte, with a
// two-byte optical code only for lenses, brass and longer gaps.
function compact(data){
  const out=Buffer.alloc(data.length+Math.ceil(360*360/126)+4)
  data.copy(out,0,0,16)
  let end=16,next=0
  for(let i=16;i<data.length;i+=4){
    const word=data.readUInt32LE(i), pixel=word&131071, op=word>>>17
    let gap=pixel-next
    assert(gap>=0)
    next=pixel+1
    while(gap>=126){out[end++]=254;gap-=126}
    if(gap<16&&op<8)out[end++]=(gap<<3)|op
    else {out[end++]=128+gap;out.writeUInt16LE(op,end);end+=2}
  }
  while(end%4)out[end++]=255
  out.writeUInt32LE(end/4)
  return out.subarray(0,end)
}
;(async()=>{
  const b=await webkit.launch({executablePath:process.env.WEBKIT})
  try{
    const p=await b.newPage()
    await p.route('**/leak.html*',async route=>{
      let html=fs.readFileSync(__dirname+'/../leak.html','utf8')
      const marker='  reset()\n}\n</script>'
      assert(html.includes(marker))
      await route.fulfill({contentType:'text/html',body:html.replace(marker,live?fs.readFileSync(__dirname+'/glass.js','utf8')+'\n}\n</script>':`reset()
cancelAnimationFrame(raf)
const small=layer(360)
window.shot=i=>{
  if(i>72) goal=1
  render(i<=72?i*9.2/72:9.2+(i-72)*.1,i<=72?.128:.1)
  small.drawImage(display,0,0,360,360)
  const d=small.getImageData(0,0,360,360).data
  const words=new Uint16Array(360*360)
  for(let j=0;j<words.length;j++)words[j]=(d[j*4]>>3)<<11|(d[j*4+1]>>2)<<5|d[j*4+2]>>3
  let s=''
  const bytes=new Uint8Array(words.buffer)
  for(let j=0;j<bytes.length;j+=8192)s+=String.fromCharCode(...bytes.subarray(j,j+8192))
  return btoa(s)
}
}
</script>`)})
    })
    await p.route('**/*.png',route=>route.fulfill({path:__dirname+'/../'+new URL(route.request().url()).pathname.split('/').pop()}))
    await p.route('**/lamps.js',route=>route.fulfill({path:__dirname+'/../lamps.js',contentType:'text/javascript'}))
    await p.goto('http://localhost/leak.html?cave&export')
    await p.waitForFunction(()=>window.shot!==undefined)
    let first
    const file=fs.openSync(process.argv[2],'w')
    for(let i=0;i<=(live?360:130);i++){
      const data=Buffer.from(await p.evaluate(i=>window.shot(i),i),'base64')
      if(live){
        assert.equal(data.length,data.readUInt32LE(0)*4)
        fs.writeSync(file,i?compact(data):data)
        continue
      }
      assert.equal(data.length,259200)
      if(!i)first=data
      if(i===72)assert(!data.equals(first))
      if(i===130)assert(data.equals(first))
      fs.writeSync(file,data)
    }
    if(live){
      const water=await p.evaluate(()=>window.water())
      fs.writeSync(file,Buffer.from(new Uint32Array(water).buffer))
    }
    fs.closeSync(file)
  }finally{await b.close()}
})()
