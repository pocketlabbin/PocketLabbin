const assert=require('node:assert/strict')
const fs=require('node:fs')
const pins=fs.readFileSync('../../phase-b/05-pocketpuh/pins.csv','utf8').trim().split(/\r?\n/).slice(1)
const header=fs.readFileSync('src/pins.hpp','utf8')
assert.deepEqual([...header.matchAll(/^constexpr unsigned (\w+) = (\d+);/gm)].map(m=>m[1]+','+m[2]),pins)
assert.equal(new Set(pins.map(row=>row.split(',')[1])).size,33)
assert(pins.includes('CHG_N,34'))
console.log('All 33 B2 signals match pins.csv')
function simulate(name, fault=false){
  const main=name==='pocketpuh', s3=main || name==='test-jaeger', outputs=[], inputs=[], log=[]
  let now=0, data='', mv=220, high=false, key=()=>-1, online=true, flash=s3?8<<20:4<<20
  let ram=0, macError=false, ir=()=>1, us=0, adc=null
  // Eight eFuse bytes: unit 42 and its complement. Unwritten reads as zero.
  const burned=fault==='unit'?[0,0,0,0,0,0,0,0]:[42,0,0,0,213,255,255,255]
  const serial='DEV-'+(s3?'JAEGER':name.slice(5).toUpperCase())+'-02123400ABCD'
  const env={
    begin:n=>assert.deepEqual([now,n],[3000,115200]),
    emitText:p=>{
      const mem=Buffer.from(board.memory.buffer)
      log.push(mem.toString('ascii',p,mem.indexOf(0,p)))
    },
    numeric:n=>log.push(n), flash:()=>flash, psram:()=>ram, slot:()=>fault==='slot'?0:17,
    esp_efuse_mac_get_default:p=>{
      Buffer.from(board.memory.buffer).set([2,18,52,0,171,205],p)
      return macError || fault==='mac'?-1:0
    },
    strlen:p=>{const m=new Uint8Array(board.memory.buffer);let n=0;while(m[p+n])n++;return n},
    esp_efuse_read_block:(block,p,offset,bits)=>{
      assert.deepEqual([block,offset,bits],[3,0,64])
      Buffer.from(board.memory.buffer).set(burned,p)
      return 0
    },
    delay:n=>{ now+=n; us+=n*1000 }, millis:()=>now, micros:()=>us+=10,
    serialConnected:()=>online, available:()=>data.length,
    read:()=>{const c=data.charCodeAt(0); data=data.slice(1); return c},
    gpio_set_level:(p,v)=>{outputs.push([now,p,v]);return fault==='preload' && p===21?-1:0},
    gpio_set_direction:(p,v)=>{outputs.push([now,p,'out',v]);return fault==='direction' && p===35?-1:0},
    pinMode:(p,m)=>inputs.push([p,m]),
    digitalRead:p=>p===3?high:p===48?ir(us):p!==key(now),
    analogReadMilliVolts:p=>{assert.equal(p,1);assert.deepEqual(adc,[1,2]);adc=null;return mv},
    analogSetPinAttenuation:(p,v)=>{adc=[p,v]}
  }
  const board=new WebAssembly.Instance(new WebAssembly.Module(fs.readFileSync('build/'+name+'.wasm')),{env}).exports
  board.start()
  const raw=s=>{
    data=s
    do { board.step() } while(data)
    return log.splice(0)
  }
  const cmd=s=>raw(s+'\n')
  const inactive=s3?[21,47,38,18,33,35,41].flatMap(p=>[[0,p,+(p===35||p===41)],[0,p,'out',2]]):[]
  assert.deepEqual(outputs,inactive.filter(row=>!(fault==='preload' && row[1]===21 && row[2]==='out')))
  if(main){
    board.step()
    now+=350
    board.step()
    if(fault && fault!=='unit') assert.deepEqual(log,['{"error":"unavailable_identity"}',10])
    else {
      assert.deepEqual(log.filter(v=>typeof v==='number'),[10,10])
      const id=JSON.parse(log[0]), stats=JSON.parse(log[2])
      assert.equal(id.serial,serial)
      assert.equal(id.slot,'ota_1')
      assert.equal(stats.serial,serial)
      assert.equal(stats.unit,fault==='unit'?null:'JG-0000042-2')
      assert.equal(stats.mac,'02:12:34:00:AB:CD')
      assert.equal(stats.psram_bytes,0)
      assert.equal(stats.flash_bytes,8<<20)
    }
    assert.deepEqual(inputs,[])
    return
  }
  if(fault){
    assert.deepEqual(cmd('keys'),['FAIL inactive GPIO setup'])
    assert.deepEqual(cmd('id'),['FAIL inactive GPIO setup'])
    assert.deepEqual(inputs,[])
    return
  }
  assert.deepEqual(raw('id\r\n'),['PASS',name,serial,s3?'ESP32-S3':'ESP32-C3',flash,0,7])
  macError=true
  assert.deepEqual(cmd('id'),['FAIL unavailable identity'])
  macError=false
  ram=2<<20
  assert.equal(cmd('id')[0],'FAIL')
  ram=0
  flash=0
  assert.equal(cmd('id')[0],'FAIL')
  for(const bad of ['', 'i\rd','id\0','a'.repeat(80)+'id','id id','screen\r!']) assert.deepEqual(cmd(bad),['FAIL malformed'])
  raw('i');online=false;board.step();online=true
  assert.deepEqual(cmd('d'),['FAIL unknown'])
  assert.match(cmd('safe')[0],/unverified/)
  const blocked=s3?'screen light beep radio-id radio-rx ir-loop dock':name==='test-joy'?'stick':'card'
  for(const c of (blocked+' id-read id-write').split(' ')) assert.match(cmd(c)[0],/^FAIL blocked/)
  if(s3){
    assert.deepEqual(inputs,[[4,5],[5,5],[6,5],[7,5],[15,5],[2,5],[16,5],[48,1]])
    high=true
    assert.deepEqual(cmd('seat'),['empty (high)'])
    high=false
    assert.deepEqual(cmd('seat'),['magnet near (low), unverified, dock off'])
    mv=1300
    assert.deepEqual(cmd('batt'),[1300,3900])
    for(mv of [0,1601]) assert.deepEqual(cmd('batt'),[mv])
    assert.match(cmd('ir-rx')[0],/^FAIL ir-rx/)
    ir=()=>0
    assert.match(cmd('ir-rx')[0],/^FAIL ir-rx/)
    // Synthetic active-low NEC input, including micros() rollover.
    function frame(bytes,leader=4500) {
      let edge=us+5000, index=0
      const edges=[edge,edge+=9000,edge+=leader]
      for(const byte of bytes) for(let i=0;i<8;i++)
        edges.push(edge+=560,edge+=byte&(1<<i)?1690:560)
      edges.push(edge+560)
      ir=t=>{ while(t>=edges[index]) index++; return +(index%2===0) }
      return cmd('ir-rx')
    }
    us=2**32-18000
    assert.deepEqual(frame([0x3a,0xc5,0x81,0x7e]),[0x3a,0x81])
    assert.match(frame([0x3a,0xc5,0x81,0x7f])[0],/^FAIL ir-rx/)
    assert.match(frame([0xff,0],2250)[0],/^FAIL ir-rx/)
    assert.match(frame([0xff,0])[0],/^FAIL ir-rx/)
    let start=now
    key=t=>[-1,4,-1,5,-1,6,-1,7,-1,15,-1,2,-1,16,-1][Math.floor((t-start)/40)]
    assert.deepEqual(cmd('keys'),['PASS keys'])
    // One missed sample during a long Up press is not a second press.
    start=now
    key=t=>{
      const elapsed=t-start
      if(elapsed>=80 && elapsed<85) return -1
      return [-1,4,4,-1,5,-1,6,-1,7,-1,15,-1,2,-1,16,-1][Math.floor(elapsed/40)]
    }
    assert.deepEqual(cmd('keys'),['PASS keys'])
    // A stable release between two Up presses must still fail.
    start=now
    key=t=>[-1,4,-1,4,-1][Math.floor((t-start)/40)]
    assert.deepEqual(cmd('keys'),['FAIL keys held, simultaneous or repeated'])
    key=()=>4
    assert.match(cmd('keys')[0],/^FAIL keys/)
    key=()=>-1
    assert.deepEqual(cmd('keys'),[0])
  } else assert.deepEqual(inputs,[])
  assert.deepEqual(outputs,inactive)
  console.log(name,'simulated boot and commands passed')
}
for(const board of ['test-jaeger','test-joy','test-rfid']) simulate(board)
for(const fault of [false,'unit','preload','direction','slot','mac']) simulate('pocketpuh',fault)
for(const fault of ['preload','direction']) simulate('test-jaeger',fault)
console.log('Default startup, identity and fail-closed paths passed')
