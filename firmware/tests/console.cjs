const fs = require('node:fs')
const assert = require('node:assert/strict')
for(const edition of ['JAEGER']){
  const frames = []
  const emit = addr => {
    const mem = Buffer.from(board.memory.buffer)
    const frame = mem.toString('utf8',addr,mem.indexOf(0,addr))
    assert(Buffer.byteLength(frame)<512)
    frames.push(JSON.parse(frame))
  }
  const board = new WebAssembly.Instance(
    new WebAssembly.Module(fs.readFileSync('build/'+edition+'.wasm')),{env:{emit,strlen:p=>{const m=new Uint8Array(board.memory.buffer);let n=0;while(m[p+n])n++;return n}}}
  ).exports
  const raw = str => {
    frames.length=0
    for(const c of Buffer.from(str))board.receive(c)
    return frames.slice()
  }
  const command = (op,args) => raw(JSON.stringify({protocol:'proto_v1',op,args})+'\n')
  const one = (op,args) => {
    const out=command(op,args)
    assert.equal(out.length,1)
    return out[0]
  }
  board.greet()
  assert.equal(frames.length,2)
  const greeting = frames.slice()
  const [id,diag] = greeting
  assert.deepEqual(id,{protocol:'proto_v1',op:'identify',edition,
    serial:'DEV-'+edition+'-123456789ABC',firmware:'0.2.0-dev',chip:'ESP32-S3',slot:'ota_0'})
  assert.deepEqual(diag,{protocol:'proto_v1',op:'diagnostics',edition,serial:id.serial,
    unit:null,mac:'12:34:56:78:9A:BC',
    flash_bytes:8388608,psram_bytes:0,free_heap:180000,
    simulation:true,hardware_tested:false})
  fs.writeFileSync('build/'+edition+'.jsonl',greeting.map(r=>JSON.stringify(r)+'\n').join(''))
  assert.deepEqual(command('dump'),greeting)
  assert.deepEqual(one('identify'),id)
  one('brick',[2,1])
  assert.deepEqual(one('discover'),{protocol:'proto_v1',op:'discover',edition,simulation:true,brick:null})
  one('detach')
  assert.deepEqual(one('diagnostics'),diag)
  const valid='{"protocol":"proto_v1","op":"identify"}'
  assert.deepEqual(raw(valid+'\r\n'),[id])
  assert.deepEqual(raw(valid+'\n'+valid+'\n'),[id,id])
  raw(valid.slice(0,5))
  board.reset()
  assert.deepEqual(raw(valid+'\n'),[id])
  for(const bad of ['','x'.repeat(511),'x'.repeat(512),'x'.repeat(10000),valid+'\0',valid+'x',
      valid.replace('identify','erase'), valid.replace('proto_v1','proto_v2'),
      valid.replace('identify','identify","op":"dump'),valid.replace('identify','dump')+'\rX']){
    const [error,reply] = raw(bad+'\n'+valid+'\n')
    assert(error.error)
    assert.deepEqual(reply,id)
  }
  let now=0
  const scan=(x=0,y=0,b=0,dt=20)=>{
    now=(now+dt)>>>0
    board.tick(now)
    return one('sample',[x,y,b])
  }
  const sample=(x=0,y=0,b=0)=>{
    scan(x,y,b)
    scan(x,y,b)
    return scan(x,y,b)
  }
  const first=one('state').title
  assert.equal(first,'Sub-GHz')
  for(const args of [[-1],[5],[1,2],[true],[1.25],[],[1001]]) assert(one('key',args).error)
  assert.equal(one('state').title,first)
  for(const side of [1,2])for(const turn of [1,2]){
    const sign=turn===1?1:-1
    one('home')
    assert.equal(one('joystick',[side,turn]).joystick,'Center + release')

    assert.equal(sample(0,-900*sign).title,first)
    assert.match(sample().joystick,/ready$/)
    assert.equal(sample(0,-900*sign).title,'NFC/RFID')
    sample()
    assert.equal(sample(0,900*sign).title,first)
    assert.equal(one('stick_only',[1]).simulation,true)
    sample()
    const activate=sample(900*sign)
    assert(activate.page===1)
    sample()
    const back=sample(-900*sign)
    assert(back.page===0)
    assert(one('profile',[0,0,200,210,0]).error)
    assert.equal(one('profile',[0,0,150,400,4]).joystick,'Center + release')
    assert.equal(one('detach').joystick,'Host keys')
    assert(sample().error)
  }
  // Repeat independently of legacy orientation/menu tests.
  for(const side of [1,2])for(const turn of [1,2]){
    const dy=turn===1?-850:850
    const next='NFC/RFID'
    one('home')
    one('profile',[0,0,150,500,0])
    one('joystick',[side,turn])
    const enter=state=>state.page===1
    // Held during insertion, including an apparent one-frame release.
    for(let i=0;i<8;++i)assert(!enter(scan(0,0,1)))
    scan()
    for(let i=0;i<8;++i)assert(!enter(scan(0,0,1)))
    // A host cannot compress the dwell time with a burst in one tick.
    for(let i=0;i<12;++i) assert(!scan(0,0,0,0).joystick.endsWith('ready'))
    assert.equal(sample(0,dy).title,first)
    sample()
    for(let i=0;i<12;++i) assert.equal(scan(0,dy,0,0).title,first)
    assert.equal(scan(0,dy,0,39).title,first)
    assert.equal(scan(0,dy,0,1).title,next)
    for(let i=0;i<15;++i) assert.equal(scan(0,dy).title,next)
    // Two short neutral scans cannot rearm.
    scan()
    scan()
    assert.equal(sample(0,dy).title,next)
    // A dropped stream requires another deliberate neutral gesture.
    sample()
    scan(0,-dy)
    scan(0,-dy)
    board.tick(now=(now+141)>>>0)
    assert.equal(one('state').joystick,'Center + release')
    assert.equal(sample(0,-dy).title,next)
    sample()
    assert.equal(sample(0,-dy).title,first)
    sample()
    // Alternating movement, switch bounce, and threshold chatter.
    for(let i=0;i<16;++i){
      assert.equal(scan(0,i%2?dy:-dy).title,first)
      assert.equal(scan(0,i%2?501:499).title,first)
      assert(!enter(scan(0,0,i%2)))
    }
    assert(!enter(sample(0,0,0)))
    assert.equal(sample(800,dy).title,first)
    assert.equal(sample(0,dy).title,first)
    sample()
    assert(!enter(sample(300,0,1)))
    assert(!enter(sample(0,0,1)))
    sample()
    assert(enter(sample(0,0,1)))
    scan()
    assert(enter(sample(0,0,2)))
    sample()
    assert(!enter(sample(0,0,2)))
    // Cancellation on invalid input, profiles, keys, detach, and replug.
    for(const abort of [
      ()=>assert(one('sample',[0,0,3]).error),
      ()=>assert(one('sample',[1001,0,0]).error),
      ()=>assert(raw('x'.repeat(512)+'\n')[0].error),
      ()=>one('key',[3]),
      ()=>one('profile',[0,0,150,500,0]),
      ()=>{one('detach');one('joystick',[side,turn])}
    ]){
      sample()
      scan(0,dy)
      scan(0,dy)
      abort()
      assert.equal(sample(0,dy).title,first)
    }
    now=0xffffffdf
    assert.match(sample().joystick,/ready$/)
    assert.equal(sample(0,dy).title,next)
    one('detach')
  }
  console.log(edition,'neutral dwell, bounce, noise, held inputs, stale frames and timer rollover passed')
  for(const [i,name] of [[2,'Thumb joystick'],[4,'LF reader']]){
    one('joystick',[1,1])
    const state=one('brick',[i,1])
    assert.equal(state.brick,name)
    assert.equal(state.dock_power,false)
    assert(one('sample',[900,0,0]).error)
    assert.equal(one('brick',[i,0]).brick,'None')
  }
  for(const invalid of [[-1,1],[0,1],[12,1],[1,1],[3,1],[2,2],[1],[2,0,1]])assert(one('brick',invalid).error)
  one('dev')
  assert(one('brick',[4,1]).error)
  assert(one('joystick',[1,1]).error)
  assert.deepEqual(command('key',[2]).slice(0,2),greeting)
  assert.equal(one('key',[3]).title,first)
  console.log(edition,'console framing, identity, navigation, orientation, faults and recovery passed')
  // Inspect scheduled motion independently from the immediate logical focus.
  for(const start of [0,0xffffffb0]){
    board.tick(start)
    one('home')
    const changed=one('key',[1])
    assert.notEqual(changed.title,first)
    assert.equal(changed.focus_millirows,0)
    const redraws=[]
    let prior=0
    for(let dt=1;dt<=300;dt++){
      board.tick((start+dt)>>>0)
      const s=one('state')
      assert(s.focus_millirows>=prior && s.focus_millirows<=1000)
      if(s.focus_millirows!==prior)redraws.push(dt)
      if(dt===100)assert.equal(s.focus_millirows,500)
      prior=s.focus_millirows
    }
    assert.deepEqual(redraws,[34,67,100,134,167,200])
    assert.equal(one('state').animation_frames,6)
  }
  board.tick(0)
  one('home')
  one('key',[1])
  for(const dt of [55,110,180,250]) board.tick(dt)
  assert.equal(one('state').target_fps,15)
  assert.equal(one('state').focus_millirows,1000)
  let time=250
  for(let i=0;i<8;i++){
    one('key',[i%2])
    for(let dt=0;dt<200;dt++)board.tick(++time)
  }
  assert.equal(one('state').target_fps,30)
  one('key',[0])
  board.tick(time+=100)
  const halfway=one('state')
  one('key',[1])
  assert.equal(one('state').focus_millirows,halfway.focus_millirows)
  board.tick(time+=2000)
  assert.equal(one('state').animation_frames,halfway.animation_frames+1)
  assert.equal(one('state').focus_millirows,1000)
  console.log(edition,'motion timing, load recovery, idle, reversal and clock wrap passed')
}
