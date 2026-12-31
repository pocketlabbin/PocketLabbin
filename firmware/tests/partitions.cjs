const fs=require('node:fs')
const assert=require('node:assert/strict')
const crypto=require('node:crypto')
const images = process.argv.includes('--images')
const digest=b=>crypto.createHash('sha256').update(b).digest('hex')
const results={}
const config=fs.readFileSync('platformio.ini','utf8')
assert.deepEqual([...config.matchAll(/^default_envs *= *([^\r\n]*)/gm)].map(m=>m[1]),['pocketpuh'])
assert(!config.includes('BOARD_HAS_PSRAM'))
for(const target of ['pocketpuh','test-jaeger','test-joy','test-rfid']){
  const brick=['test-joy','test-rfid'].includes(target)
  const flash=brick?4<<20:8<<20, slot=brick?0x140000:0x300000, chip=brick?5:9
  const rows=brick?[
    ['nvs','data','nvs',0x9000,0x5000],['otadata','data','ota',0xe000,0x2000],
    ['app0','app','ota_0',0x10000,slot],['app1','app','ota_1',0x150000,slot],
    ['spiffs','data','spiffs',0x290000,0x160000],['coredump','data','coredump',0x3f0000,0x10000]
  ]:fs.readFileSync('pocketpuh.csv','ascii').trim().split(/\r?\n/)
    .filter(l=>!l.startsWith('#')).map(l=>l.split(','))
  assert.equal(rows.length,brick?6:5)
  let end=0x9000
  for(const [name,type,sub,offset,size] of rows){
    assert.equal(Number(offset),end,name)
    assert.equal(end%(type==='app'?65536:4096),0)
    assert(Number(size)>0 && Number(size)%4096===0)
    end+=Number(size)
    assert(end<=flash)
  }
  for(const [i,n] of ['ota_0','ota_1'].entries()){
    const row=rows[2+i]
    assert.deepEqual(row.slice(0,3),[brick?'app'+i:n,'app',n])
    assert.equal(Number(row[4]),slot)
  }
  assert.equal(rows[1][2],'ota')
  assert.deepEqual(rows.slice(0,2).map(([name,type,sub,start,length])=>
    [name,type,sub,Number(start),Number(length)]),[
      ['nvs','data','nvs',0x9000,0x5000],['otadata','data','ota',0xe000,0x2000]
    ])
  if(!images) continue
  const read = file => fs.readFileSync('build/target/'+target+'/'+file)
  const table = read('partitions.bin')
  assert.equal(table.length,0xc00)
  const subtypes={nvs:2,ota:0,ota_0:0x10,ota_1:0x11,spiffs:0x82,coredump:3}
  for(const [i,row] of rows.entries()){
    const pos=i*32
    assert.equal(table.readUInt16LE(pos),0x50aa)
    assert.equal(table[pos+2],row[1]==='app'?0:1)
    assert.equal(table[pos+3],subtypes[row[2]])
    assert.equal(table.readUInt32LE(pos+28),0)
    assert.equal(table.readUInt32LE(pos+4),Number(row[3]))
    assert.equal(table.readUInt32LE(pos+8),Number(row[4]))
    assert.equal(table.toString('ascii',pos+12,pos+28).replace(/\0.*$/,''),row[0])
  }
  // Table checksum and erased tail must immediately follow the listed rows.
  const endRows=32*rows.length
  assert.equal(table.readUInt16LE(endRows),0xebeb)
  assert(table.subarray(endRows+2,endRows+16).every(b=>b===255))
  assert.deepEqual(table.subarray(endRows+16,endRows+32),
      crypto.createHash('md5').update(table.subarray(0,endRows)).digest())
  assert(table.subarray(endRows+32).every(b=>b===255))
  const image=read('firmware.bin')
  if (target==='pocketpuh') {
    const elf=read('firmware.elf')
    for(const entry of ['frame','key','sync','boot'])
      assert(elf.includes('jaeger_ui_'+entry+'\0'), 'Missing linked UI '+entry)
    for(const text of ['Pocket Orchard','Scroll speed','Card reader'])
      assert(image.includes(text), 'Missing UI content in flash: '+text)
  }
  assert(image.length>256 && image.length<=slot)
  assert(image.includes(target==='pocketpuh'?'JAEGER':target))
  const bootloader=read('bootloader.bin')
  assert(bootloader.length<=0x8000)
  for (const part of [image,bootloader]) {
    assert.equal(part[0],0xe9)
    assert.equal(part[23],1)
    assert.equal(part[2],2,"DIO flash")
    assert.equal(part[3],brick?0x2f:0x3f,"flash capacity and 80 MHz")
    assert.equal(part.readUInt16LE(12),chip,"image chip")
    assert.equal(digest(part.subarray(0,-32)),part.subarray(-32).toString("hex"))
  }
  results[target]={bytes:image.length,flash,slot,free:slot-image.length,sha256:digest(image)}
}
if(images){
  assert.equal(new Set(Object.values(results).map(r=>r.sha256)).size,4)
  fs.writeFileSync('build/image-review.json',JSON.stringify(results,null,2)+'\n')
  console.log(results)
}
console.log('Dual OTA layouts passed'+(images?' with compiled table and image checks':''))
