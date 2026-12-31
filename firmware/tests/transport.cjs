const fs=require('node:fs'),assert=require('node:assert/strict')
const mod=new WebAssembly.Module(fs.readFileSync('build/transport.wasm'))
const schema=n=>JSON.parse(fs.readFileSync('protocol/'+n+'.schema.json','utf8'))
const request=schema('request'),reply=schema('reply')
for(const doc of [request,reply])assert.equal(doc.$schema,'https://json-schema.org/draft/2020-12/schema')
// Offline checker for the precise keyword subset used in these schemas.
function matches(s,v){
  for(const k of Object.keys(s))assert(['$schema','type','const','enum','oneOf','minimum','maximum','pattern','maxLength','required','properties','additionalProperties'].includes(k))
  if(s.oneOf)return s.oneOf.filter(x=>matches(x,v)).length===1
  if('const'in s)return v===s.const
  if(s.enum)return s.enum.includes(v)
  if(s.type==='null')return v===null
  if(s.type==='integer')return Number.isInteger(v)&&v>=s.minimum&&v<=s.maximum
  if(s.type==='string')return typeof v==='string'&&v.length<=s.maxLength&&new RegExp(s.pattern).test(v)
  assert.equal(s.type,'object')
  assert.equal(s.additionalProperties,false)
  return !!v&&typeof v==='object'&&!Array.isArray(v)&&s.required.every(k=>Object.hasOwn(v,k))&&
    Object.keys(v).every(k=>Object.hasOwn(s.properties,k)&&matches(s.properties[k],v[k]))
}
// Validate the canonical wire form before accepting data for a pending query.
// JSON.parse alone would silently discard duplicate keys.
function accept(line,pending){
  if(!['identify','discover'].includes(pending)||Buffer.byteLength(line)>511)return null
  let v
  try{v=JSON.parse(line)}catch{return null}
  if(JSON.stringify(v)!==line || !matches(reply,v))return null
  if(v.error)return v
  if(v.op!==pending)return null
  const shape=reply.oneOf.find(s=>s.properties.op?.const===pending)
  const ordered=(value,fields)=>Object.keys(value).join(',')===fields.join(',')
  if(!ordered(v,shape.required))return null
  if(v.brick&&!ordered(v.brick,shape.properties.brick.oneOf.find(s=>s.type==='object').required))return null
  return v
}
const lines=fs.readFileSync('protocol/fixtures.jsonl','utf8').trimEnd().split(/\r?\n/)
const fixtures=lines.map((line,i)=>{
  const v=JSON.parse(line)
  assert(matches(i===0||i===2?request:reply,v))
  assert.equal(JSON.stringify(v),line)
  if(i!==0&&i!==2)assert.deepEqual(accept(line,v.op||'identify'),v)
  return v
})
const [query,id,scan,empty,stick,reader,bad,invalid,timeout,oversize,otherSlot,maximum]=fixtures
assert.equal(oversize.error,'frame_too_large')
assert.equal(accept(lines[1],'discover'),null)
assert.equal(accept(lines[3],'identify'),null)
assert.equal(accept(lines[1],null),null)
for(const line of [lines[4].replace('"max_ma":50','"max_ma":0'),
  lines[4].replace('"link":"uart","baud":115200','"baud":115200,"link":"uart"'),
  lines[4].replace('"serial":','"serial":1,"serial":'),lines[4]+'\0',lines[4].slice(1)])
  assert.equal(accept(line,'discover'),null)
const identify=lines[0]+'\n',discover=lines[2]+'\n'
for(const v of [{...query,extra:0},{...scan,op:'dump'},null,[]])assert(!matches(request,v))
for(const v of [{...id,serial:'fake'},{...id,slot:'app0'},{...id,edition:'PRO'},{...empty,simulation:false},
  ...[{kind:'other'},{link:'spi'},{baud:9600},{serial:513},{serial:'JS-00513-2'},{serial:''},{max_ma:301},{max_ma:0},{x:1}]
    .map(extra=>({...stick,brick:{...stick.brick,...extra}}))])assert(!matches(reply,v))
const out=['',''],sizes=[64,20]
function sink(link){return (ptr,n)=>{
  assert(n>0&&n<=sizes[link])
  out[link]+=Buffer.from(u.memory.buffer,ptr,n).toString('utf8')
}}
const u=new WebAssembly.Instance(mod,{env:{usbOut:sink(0),bleOut:sink(1),strlen:p=>{const m=new Uint8Array(u.memory.buffer);let n=0;while(m[p+n])n++;return n}}}).exports
const buffer=()=>Buffer.from(u.memory.buffer,u.buffer(),65)
let now=0xfffffe00
function send(link,text,size=sizes[link]){
  const bytes=Buffer.from(text)
  for(let i=0;i<bytes.length;i+=size){
    const part=bytes.subarray(i,i+size)
    part.copy(buffer())
    u.push(link,now,part.length)
  }
}
function expect(link,...values){
  let raw=out[link];out[link]=''
  for(const v of values){
    const end=raw.indexOf('\n')
    assert(end>=0&&end<512,raw)
    const actual=accept(raw.slice(0,end),v.op||'identify')
    assert.deepEqual(actual,v)
    raw=raw.slice(end+1)
  }
  assert.equal(raw,'')
}
for(const link of [0,1]){
  for(let n=1;n<=sizes[link];n++){
    send(link,identify+discover,n);expect(link,id,empty)
  }
  for(let i=1;i<identify.length;i++){
    send(link,identify.slice(0,i));expect(link)
    send(link,identify.slice(i));expect(link,id)
  }
  for(const x of ['',lines[0]+' ','x'.repeat(511),'not json','☃',lines[2].replace('discover','brick'),
    lines[0].replace('identify','identify","op":"discover'),JSON.stringify({...query,args:[1]}),
    JSON.stringify({...scan,protocol:'proto_v2'}),JSON.stringify({op:'identify',protocol:'proto_v1'})]){
    send(link,x+'\n'+identify);expect(link,bad,id)
  }
  for(const x of ['x'.repeat(512),'x'.repeat(5000),lines[0]+'\0']){
    send(link,x+'\n'+identify);expect(link,invalid,id)
  }
  send(link,identify.slice(0,-1)+'\r\n');expect(link,id)
  send(link,'x'.repeat(510)+'\r\n'+'x'.repeat(511)+'\r\n');expect(link,bad,invalid)
  send(link,lines[0]+'\r\r\n'+lines[2]+'\rX\n');expect(link,bad,bad)
  send(link,identify.slice(0,-1));now+=1000;send(link,'\n'+discover);expect(link,timeout,empty)
  send(link,identify.slice(0,-1));now+=999;send(link,'\n');expect(link,id)
  send(link,'{');u.tick(now+=999);expect(link)
  send(link,'"');u.tick(++now);expect(link,timeout)
  send(link,identify+discover);expect(link,empty)
  send(link,'{');u.disconnect(link);send(link,identify);expect(link,id)
  u.push(link,now,sizes[link]+1);expect(link,invalid)
  send(link,'\n'+identify);expect(link,id)
  u.missing(link,now,0);expect(link)
  send(link,'{');u.missing(link,now,1);expect(link,invalid)
  u.missing(link,now,1);expect(link)
  u.disconnect(link);u.activeSlot(1);send(link,identify);expect(link,otherSlot);u.activeSlot(0)
}
send(0,identify.slice(0,4));send(1,discover);expect(1,empty);expect(0)
send(0,identify.slice(4));expect(0,id)
function both(value){
  for(const link of [0,1]){send(link,discover,3);expect(link,value)}
}
function qualify(){
  u.removeBrick();u.retry(now)
  for(let i=0;i<=20;i++)u.seat(now+=10,0)
  both(empty);u.seat(now+=10,0)
}
// Brick serial 513 prints as JS-0000513-x or RF-0000513-x; see src/unit_code.hpp.
const hello=(kind,serial=513,max=50)=>u.hello(now,kind,serial,max)
for(const bad of [[1,0,50],[1,10000000,50],[4,513,50],[0,513,50],[1,513,0],[1,513,301]]){
  qualify();u.hello(now,...bad);both(empty)
}
qualify();hello(1);hello(1,514);both(empty)       // a swapped brick cuts
for(const [kind,v] of [[1,stick],[2,reader]]){
  qualify();both(empty)
  hello(kind);both(v)
  u.seat(now+=100,0);u.alive(now);both(v)
  if(kind===1)u.removeBrick()
  else now+=101                                    // Hall sample too old
  both(empty)
}
// The last byte, not the start of a fragmented request, determines freshness.
for(const link of [0,1]){
  qualify();hello(2,9999999,300);both(maximum)
  send(link,discover.slice(0,-1))
  u.seat(now+=100,0)
  send(1-link,discover);expect(1-link,maximum)
  now+=101
  send(link,'\n');expect(link,empty)
  both(empty)
}
// Ping replies may be up to 2 s apart while the Hall sensor keeps sampling.
qualify();hello(1)
for(let i=0;i<200;i++)u.seat(now+=10,0)
both(stick)
u.seat(now+=10,0);both(empty)
qualify();hello(1)
send(0,discover.slice(0,-1));send(1,discover.slice(0,-1))
u.removeBrick()
for(const link of [0,1]){send(link,'\n');expect(link,empty)}
console.log('USB/BLE query fragments, schemas, isolation, discovery and timeout recovery passed')
