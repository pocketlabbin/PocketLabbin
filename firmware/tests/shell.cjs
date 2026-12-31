const fs=require('node:fs'), assert=require('node:assert/strict'), z=require('node:zlib')
const bytes=fs.readFileSync('build/shell.wasm')
const mod=new WebAssembly.Module(bytes)
assert.deepEqual(WebAssembly.Module.imports(mod),[])
const u=new WebAssembly.Instance(mod).exports
const dir='build/preview'
fs.mkdirSync(dir,{recursive:true})
const svg=fs.readFileSync('../../brand/jaeger-bear.svg','utf8').trim()
const font=fs.readFileSync('font/font.woff2')
assert.equal(font.toString('ascii',0,4),'wOF2')
const brand=svg.match(/<title>(.+) bear<\/title>/)[1]
const html=fs.readFileSync('tests/preview.html','utf8').replace('__WASM__',bytes.toString('base64'))
  .replaceAll('__FONT__',font.toString('base64'))
  .replace('__BEAR__',svg).replace('__LICENCE__',()=>fs.readFileSync('font/font-licence.txt','utf8')).replaceAll('__NAME__',brand)
assert(html.includes(font.toString('base64')))
assert.doesNotMatch(html,/__(FONT|BEAR|WASM|NAME|LICENCE)__/)
fs.writeFileSync(dir+'/index.html',html)
function word(n){const b=Buffer.alloc(4);b.writeUInt32BE(n>>>0);return b}
function chunk(tag,data){
  const all=Buffer.concat([Buffer.from(tag),data])
  return Buffer.concat([word(data.length),all,word(z.crc32(all))])
}
function png(file,frames,cols=1,zoom=1){
  const width=240*cols*zoom,height=135*Math.ceil(frames.length/cols)*zoom
  const body=Buffer.alloc(height*(1+3*width))
  for(let y=0;y<height;y++)for(let x=0;x<width;x++){
    const i=Math.floor(x/zoom),j=Math.floor(y/zoom)
    const frame=frames[Math.floor(j/135)*cols+Math.floor(i/240)]
    if(!frame)continue
    const p=frame[(j%135)*240+i%240], k=y*(1+3*width)+1+x*3
    body[k]=Math.round((p>>11)*255/31)
    body[k+1]=Math.round(((p>>5)&63)*255/63)
    body[k+2]=Math.round((p&31)*255/31)
  }
  fs.writeFileSync(dir+'/'+file+'.png',Buffer.concat([Buffer.from('89504e470d0a1a0a','hex'),
    chunk('IHDR',Buffer.concat([word(width),word(height),Buffer.from([8,2,0,0,0])])),
    chunk('IDAT',z.deflateSync(body)),chunk('IEND',Buffer.alloc(0))]))
}
let t=0xfffffe00
const frames=[]
function render(delta=0){
  t+=delta
  const frame=new Uint16Array(u.memory.buffer,u.paint(t),240*135).slice()
  assert.equal(u.valid(),1)
  return frame
}
function save(name){
  const f=render(250)
  assert(new Set(f).size>=2,name+' is blank')
  frames.push(f)
  png(name,[f])
  return f
}
function key(k){u.input(k,t);render()}
function explore(){
  key(1);key(6)
  assert.equal(u.page(),7);assert.equal(u.size(),6)
}
function settings(){
  key(0);key(0);key(6)
  assert.equal(u.page(),2);assert.equal(u.size(),5)
}
function more(row=0){
  settings();key(0);key(2)
  assert.equal(u.page(),8)
  for(let i=0;i<row;i++)key(1)
}
assert.equal(u.failures(),0)
u.boot(t,0)
save('boot')
render(349);assert.equal(u.page(),0)
render(1);assert.equal(u.page(),1)
const black=save('home')
assert.equal(u.size(),6)
key(1);render(100);assert.equal(u.focus(),500)
render(100);assert.equal(u.focus(),1000)
key(7);assert.equal(u.overlay(),2);save('help');key(3)
key(0);assert.equal(u.row(),0)
settings()
key(2);assert.equal(u.value(0),1)
const bone=save('settings')
assert.notEqual(black[0],bone[0])
const easyRows=[0,1,5,3], moreRows=[9,2,4,6,7,8,10,11,12]
function visit(rows){
  for(const [row,id] of rows.entries()){
    assert.equal(u.row(),row)
    key(7);assert.equal(u.overlay(),2);key(3)
    const old=u.value(id)
    key(6)
    if(id<=6||id===9){assert.equal(u.overlay(),0);assert.notEqual(u.value(id),old);key(5);assert.equal(u.value(id),old)}
    else {assert.equal(u.overlay(),1);key(3)}
    key(1)
  }
}
visit(easyRows)
assert.equal(u.row(),4);key(5);assert.equal(u.page(),1);key(2);assert.equal(u.page(),2)
key(0);key(2);assert.equal(u.page(),8);assert.equal(u.size(),9)
visit(moreRows);save('more')
key(3);assert.equal(u.page(),2);assert.equal(u.row(),4)
key(1);assert.equal(u.row(),0)
key(5);assert.equal(u.value(0),0)
key(3);u.dock(1,t);assert.equal(u.size(),6)
key(0);key(0);key(4);assert.equal(u.page(),4)
const joystick=render(180)
u.dock(2,t);assert.equal(u.page(),1);key(2);assert.equal(u.page(),4)
assert.notDeepEqual(joystick,render(180))
key(2);assert.equal(u.overlay(),1);save('reader')
u.dock(0,t);assert.equal(u.page(),1);assert.equal(u.size(),6)
u.boot(t,1);render(600);assert.equal(u.page(),3)
save('dev')
key(2);const original=render(899)
assert.notDeepEqual(original,render(800))
key(3);key(3)
u.status(10,100,1,1)
save('charging')
explore();key(1);key(1);key(1);key(2);save('usb')
png('overview',frames,2,2)
// One minute before local midnight. Invalid charge estimates never show full.
u.boot(t,0);u.status(1109,100,0,0)
const full=render(600)
assert.equal(u.minutes(),1439)
u.status(1110,255,0,0)
const unknown=render()
assert.equal(u.minutes(),0)
u.status(1110,100,0,0)
const midnight=render()
assert.notDeepEqual(full,midnight)
assert.notDeepEqual(unknown,midnight)
u.status(1110,0,0,0)
const empty=render()
assert.notDeepEqual(unknown,empty)
// Check the fill independently from the percentage label.
for(let x=215;x<228;x++){
  const pos=7*240+x
  assert.notEqual(midnight[pos],empty[pos])
  assert.equal(unknown[pos],empty[pos])
}
// Right opens Settings, Left cycles backwards. Reduce motion leaves the long
// serial legible without auto-scrolling and survives a simulated reboot.
settings();key(1);key(1);key(1);key(5)
assert.equal(u.value(3),1)
key(0);assert.equal(u.focus(),2000)
u.boot(t,0);render(500);key(3);render(900);assert.equal(u.page(),3)
key(2)
const still=render()
assert.deepEqual(still,render(1700))
key(7);assert.equal(u.overlay(),2)
key(7);assert.equal(u.overlay(),1)
key(3);key(3);settings();key(1);key(1);key(1);key(6)
assert.equal(u.value(3),0)
key(1);key(2);assert.equal(u.page(),8)
key(6);assert.equal(u.minutes(),1110)
key(5);assert.equal(u.minutes(),0)
for(let i=0;i<1000;i++){
  if(i%11===0)u.dock(i%3,t)
  key((i*31+i%9)%8)
  render(i%61)
}
console.log('Colour shell passed. Open build/preview/index.html')
// Smoke test the actual embedded script in an offline canvas stand-in.
const nodes={},listeners={}
let canvas,clock=100
function element(id){
  return nodes[id]??={
    setAttribute(name,value){this[name]=String(value)},getContext(){return {
      createImageData:()=>({data:new Uint8ClampedArray(240*135*4)}),
      putImageData:img=>{canvas=Buffer.from(img.data)}
    }}
  }
}
const buttons=[...html.matchAll(/<button\b[^>]* data-(k|b|axis|view)="([^"]+)"/g)].map(([,name,value])=>({
  dataset:{[name]:value},setAttribute(){},classList:{add(){},remove(){}}
}))
const document={getElementById:element,querySelector:element,
  querySelectorAll:selector=>buttons.filter(b=>selector==='[data-'+Object.keys(b.dataset)[0]+']')}
const pad=document.querySelectorAll('[data-k]')
assert.deepEqual(pad.map(b=>Number(b.dataset.k)).sort(),[0,1,2,3,4,5,6,7])
const tap=k=>pad.find(b=>Number(b.dataset.k)===k).onclick()
function runPreview(localStorage,reduce=false){
  const script=html.match(/<script>([\s\S]+?)<\/script>/)[1]
  require('node:vm').runInNewContext(script,{
    localStorage,document,atob,TextDecoder,performance:{now:()=>clock},requestAnimationFrame(){},
    matchMedia:q=>({matches:reduce && q==='(prefers-reduced-motion: reduce)'}),
    addEventListener:(name,fn)=>listeners[name]=fn
  })
}
function spokenHome(row){
  assert(nodes.spoken.textContent.startsWith(brand+'. '+row+'.'),nodes.spoken.textContent)
}
runPreview()
assert(new Set(canvas).size>2)
nodes.dev.onclick()
nodes.wifi.onclick()
nodes.charge.onclick()
assert.match(nodes.spoken.textContent,/Charging not fitted/)
nodes.charging.onclick()
clock+=3601
listeners.keydown({key:'ArrowUp',preventDefault(){}})
assert.match(nodes.spoken.textContent,/Dev mode.*CSV log.*Wi-Fi on.*Charging/)
listeners.keydown({key:'Enter',target:{tagName:'BUTTON'},preventDefault(){assert.fail('native button intercepted')}})
listeners.keydown({key:'H',preventDefault(){}})
assert.match(nodes.spoken.textContent,/USB export locked.*Back to close/i)
// The status fixture is still on. Tool views must announce only demo state.
nodes.boot.onclick()
clock+=600
for(const key of ['ArrowDown','Enter','ArrowDown','ArrowDown','Enter','Enter'])
  listeners.keydown({key,preventDefault(){}})
assert.match(nodes.spoken.textContent,/Wireless.*Not connected.*Offline demo/)
assert.doesNotMatch(nodes.spoken.textContent,/Wi-Fi on/)
nodes.boot.onclick()
tap(4) // Skip the splash without opening Play.
spokenHome('Play')
tap(1);tap(4)
assert.match(nodes.spoken.textContent,/Explore.*Radio/i)
tap(7)
const helpText=nodes.spoken.textContent
tap(3)
assert.notEqual(nodes.spoken.textContent,helpText)
listeners.keydown({key:'?',preventDefault(){}})
assert.equal(nodes.spoken.textContent,helpText)
tap(3);tap(5)
spokenHome('Explore')

// Game fixtures run the exact C++ shell with both physical stick rotations.
function play(i,slow=false){
  u.boot(t,0);render(600)
  key(4);assert.equal(u.page(),5)
  for(let j=0;j<i;j++)key(1)
  key(2);assert.equal(u.phase(),0)
  if(slow)key(6)
  key(slow?4:2);assert.equal(u.phase(),1)
}
play(0)
const shots=[render(700)]
u.dock(1,t)
const gesture=(x,y,b)=>{t+=120;u.gesture(x,y,b,t);render()}
gesture(900,0,0);assert.equal(u.basket(),4)
gesture(0,0,2);assert.equal(u.phase(),2)
gesture(0,0,1);assert.equal(u.phase(),1)
u.dock(0,t);assert.equal(u.phase(),2)
render(30000);assert.equal(u.progress(),0)
u.dock(3,t);assert.equal(u.phase(),2);key(2)
gesture(900,0,0);assert.equal(u.basket(),3)
u.dock(2,t);assert.equal(u.phase(),2)
key(1);key(2);assert.equal(u.progress(),0)
let points=0
for(let i=0;i<30;i++){
  const lane=u.fruit()
  const dest=lane<0?-1-lane:lane
  for(let n=0;n<6 && u.basket()!==dest;n++)key(u.basket()<dest?6:5)
  assert.equal(u.basket(),dest)
  render(1300)
  points+=lane>=0?1:-1
  assert.equal(u.progress(),i+1)
}
assert.equal(u.phase(),3);assert.equal(u.gameScore(),points)
play(0,true);render(2099);assert.equal(u.progress(),0);render(1);assert.equal(u.progress(),1)
key(3);key(1);key(1);key(2);assert.equal(u.page(),5);assert.equal(u.phase(),-1)
key(3);assert.equal(u.page(),1)
play(1);render(60000);assert.equal(u.phase(),3);assert(!u.win())
play(1,true);render(90000);assert.equal(u.phase(),1)
key(0);assert.equal(u.moves(),0)
shots.push(render(180))
const route=s=>{for(const ch of s)key(({D:1,U:0,R:6,L:5})[ch])}
route('DDDDDDRRRRUURRURRRUUURRRRR')
assert.equal(u.lights(),7)
route('LDDDDDRD');assert(u.win());assert.equal(u.moves(),34)
play(2)
shots.push(render(180))
key(u.direction(0));assert.equal(u.gameScore(),0)
for(let n=1;n<=12;n++){
  render(n*760)
  for(let i=0;i<n;i++)key(u.direction(i))
  assert.equal(u.gameScore(),n)
}
assert(u.win())
play(2,true);render(1250);key(u.direction(0)===1?0:1);assert.equal(u.phase(),3);assert(!u.win())
play(2);key(7)
const instructions=render(180)
assert.deepEqual(instructions,render(3000))
key(7);key(3);shots.push(render(180))
png('games',shots,2,2)
play(0,true);render(63000);assert.equal(u.phase(),3);assert.equal(u.progress(),30)
for(const grip of [1,3]){
  const sign=grip===1?1:-1
  play(1,true);u.dock(grip,t)
  gesture(0,-900*sign,0);assert.equal(u.moves(),1)
  gesture(0,900*sign,0);assert.equal(u.moves(),2)
  u.dock(0,t);assert.equal(u.phase(),2);key(2);key(6);assert.equal(u.moves(),3)
  play(2);u.dock(grip,t);render(760)
  const [x,y]=({0:[0,900],1:[0,-900],5:[-900,0],6:[900,0]})[u.direction(0)]
  gesture(x*sign,y*sign,0);assert.equal(u.gameScore(),1)
  u.dock(grip===1?3:1,t);assert.equal(u.phase(),2)
  render(3000);assert.equal(u.phase(),2)
}
u.boot(t,0);render(600);u.dock(2,t);assert.equal(u.readerOpen(),0);u.card()
key(1);key(1);key(2);key(2);assert.equal(u.readerOpen(),1)
assert.equal(Buffer.from(u.memory.buffer,u.label(4),11).toString(),'No card yet')
const noCard=render(180);u.card();assert.notDeepEqual(noCard,render())
u.dock(0,t);assert.equal(u.size(),6)
console.log('Three games, both grips, pause, loss and read-only fixture passed')
function toolText(part) {
  const mem=Buffer.from(u.memory.buffer),p=u.label(part)
  return mem.toString('utf8',p,mem.indexOf(0,p))
}
const offlineShots=[];u.status(263,82,0,0)
const toolCases=[
  ['Radio','433 MHz','Not live yet','Made-up -82 dBm','Sending is off'],
  ['Remote','Not live yet','Infrared light','Walls and toys','Sending is off'],
  ['Wireless','Not connected','Not connected','Made-up -58 dBm','No scans or logs'],
  ['Keyboard','Typing is off','None saved','Authorised testing','Sending is off'],
  ['Group','Not connected','3 pretend devices','2 pretend hops','0 sent'],
  ['AI helper','Not connected','No key saved','No prompts saved','0 asked']
]
u.boot(t,0);render(600)
explore()
for(const [app,[title,...details]] of toolCases.entries()){
  assert.equal(u.row(),app)
  key(2);assert.equal(u.page(),6);assert.equal(u.size(),4)
  assert.equal(toolText(0),title)
  key(0);assert.equal(u.row(),3);key(1)
  for(const [row,expected] of details.entries()){
    key(6);assert.equal(u.overlay(),1)
    assert.equal(toolText(3),expected)
    const fixture=render(250)
    u.status(263,82,1,0)
    assert.deepEqual(render(),fixture)
    u.status(263,82,0,0)
    assert.equal(u.readerOpen(),0)
    assert.equal(u.phase(),-1)
    if(row===[0,3,1,0,1,1][app])offlineShots.push(fixture)
    key(7);assert.equal(toolText(3),'Just a demo')
    key(3);assert.deepEqual(render(200),fixture)
    key(2);assert.equal(u.overlay(),0);assert.equal(u.row(),row)
    key(2);assert.deepEqual(render(200),fixture)
    key(3);key(1)
  }
  assert.equal(u.row(),0);key(3)
  assert.equal(u.page(),7);assert.equal(u.row(),app);key(1)
}
png('tools',offlineShots,2,2)
console.log('Six offline menus and 24 read-only fixture details passed')

// 109.2. Timing, end holds and continuous return, with no unselected drift.
const defaults=0x54000000
assert.equal(u.restore(defaults),1)
for(const [speed,step] of [36,64,20].entries()){
  const packed=defaults|(speed<<8)
  assert(u.restore(packed))
  u.boot(t,1);render(600);key(2)
  const start=render(180)
  assert.deepEqual(start,render(720))
  const run=step*30, end=900+run
  let prior=0
  for(let ms=0;ms<=end*2;ms++){
    const x=u.offset(ms,1)
    assert.equal(u.offset(ms,0),0)
    assert(Math.abs(x-prior)<=1)
    if(ms<=900)assert.equal(x,0)
    if(ms>=end && ms<=end+900)assert.equal(x,30)
    prior=x
  }
  assert.equal(prior,0)
  assert.equal(u.offset(900+step,1),1)
  assert.equal(u.offset(end+900+step,1),29)
  assert.notDeepEqual(start,render(step*3))
  assert.equal(u.preferences(),packed)
}
assert(u.restore(defaults|(1<<6)))
assert.equal(u.offset(2000,1),0)
const fixed=render()
assert.deepEqual(fixed,render(5000))
const bottom=fixed.slice(93*240,109*240)
assert(new Set(bottom).size>1,'serial must wrap onto the last body row')
for(const bad of [0,defaults|2,defaults|(3<<8),defaults|(1<<24),0xffffffff]){
  const before=u.preferences()
  assert.equal(u.restore(bad),0)
  assert.equal(u.preferences(),before)
}
const layouts=[]
for(let theme=0;theme<2;theme++){
  assert(u.restore(defaults|theme))
  for(let i=0;i<toolCases.length;i++){
    u.boot(t,0);render(600);explore()
    for(let j=0;j<Math.min(i,6-i);j++)key(i<=3?1:0)
    key(4)
    assert.equal(u.page(),6)
    assert.equal(toolText(0),toolCases[i][0])
    key(0);key(2)
    const warning=render(180)
    assert.deepEqual(warning,render(5000))
    if(i===0)layouts.push(warning)
  }
  u.boot(t,0);render(600);settings();key(1);key(1);key(1)
  layouts.push(render(250))
  key(2);key(1);key(2);key(1);key(1);key(7)
  assert.match(toolText(3),/Scrolling is paused/)
  assert.match(toolText(4),/Check Less motion/)
  const staticPreview=render()
  assert.deepEqual(staticPreview,render(3000))
  layouts.push(render())
}
png('reading',layouts,3,2)

// Fresh WebAssembly instances share only a simulator preferences record.
let saved=null
function reload(storage){
  runPreview(storage)
  clock+=600
}
const sendKey=key=>listeners.keydown({key,preventDefault(){}})
// A joystick on its own detail page still controls the topmost Quick panel.
runPreview()
clock+=620
buttons.find(b=>b.dataset.b==='1').onclick()
clock+=220
sendKey('Enter')
nodes.quick.onclick()
const stickClick=axis=>{clock+=130;buttons.find(b=>b.dataset.axis===axis).onclick()}
for(let i=0;i<3;i++)stickClick('0,-900,0')
assert.match(nodes.spoken.textContent,/Wi-Fi/i)
stickClick('0,0,1')
assert.equal(nodes.wifi['aria-pressed'],'true')
nodes.normal.onclick()
assert.equal(nodes.wifi['aria-pressed'],'true')
for(const stored of [null,undefined,String(defaults)]){
  runPreview({getItem(){if(stored===undefined)throw Error('blocked');return stored},setItem(){assert.fail('unexpected write')}},true)
  clock+=600
  for(const key of ['ArrowUp','ArrowUp','Enter','ArrowDown','ArrowDown','ArrowDown'])sendKey(key)
  assert.match(nodes.spoken.textContent,stored? /Less motion.*Off/: /Less motion.*On/)
}
const memory={getItem:key=>key==='jaeger.preview.settings.v1'?saved:null,
  setItem:(key,value)=>{assert.equal(key,'jaeger.preview.settings.v1');saved=value}}
for(const invalid of ['','not saved','0000000000','4294967296',String(defaults|3),String(defaults)+' ']){
  nodes.storage.textContent=''
  reload({getItem:()=>invalid,setItem:()=>assert.fail('invalid storage overwritten')})
  assert.match(nodes.storage.textContent,/invalid/)
  sendKey('ArrowUp');sendKey('ArrowUp');sendKey('Enter')
  assert.match(nodes.spoken.textContent,/Colours.*Dark/)
}
reload(memory)
let blurred=0, prevented=0
const target={tagName:'BUTTON',blur(){blurred++}}
listeners.click({target,detail:0});assert.equal(blurred,0)
listeners.click({target,detail:1});assert.equal(blurred,1)
listeners.keydown({key:'ArrowDown',target,preventDefault(){prevented++}})
spokenHome('Explore')
sendKey('Enter')
assert.match(nodes.spoken.textContent,/EXPLORE.*Radio/i)
listeners.keydown({key:'Backspace',target,preventDefault(){prevented++}})
spokenHome('Explore')
assert.equal(blurred,3);assert.equal(prevented,2)
reload(memory)
for(const k of ['ArrowUp','ArrowUp','Enter','Enter','ArrowDown','ArrowDown','ArrowDown','Enter','ArrowDown','Enter','ArrowDown','ArrowDown','Enter'])sendKey(k)
assert.equal(Number(saved),defaults|1|(1<<6)|(1<<8))
sendKey('Backspace');sendKey('Backspace')
spokenHome('Settings')
reload(memory)
for(const k of ['ArrowUp','ArrowUp','Enter'])sendKey(k)
assert.match(nodes.spoken.textContent,/Colours.*Light/)
for(let n=0;n<3;n++)sendKey('ArrowDown')
assert.match(nodes.spoken.textContent,/Less motion.*On/)
for(const k of ['ArrowDown','Enter','ArrowDown','ArrowDown'])sendKey(k)
assert.match(nodes.spoken.textContent,/Scroll speed.*Slow/)
reload({getItem(){throw Error()},setItem(){throw Error()}})
for(const k of ['ArrowUp','ArrowUp','Enter','Enter'])sendKey(k)
assert.match(nodes.storage.textContent,/only until/)
console.log('Both themes, storage reload, all three speeds, static warnings and short paths passed')

// All 13 preference fields retain their positions across the UI change.
const previous=[1,3,2,1,2,1,1,0,0,1,0,0,0]
const legacy=previous.reduce((word,v,i)=>word|(v<<(i*2)),defaults)
assert(u.restore(legacy))
assert.deepEqual(previous.map((_,i)=>u.value(i)),previous)
assert.equal(u.value(13),-1)
assert.equal(u.preferences(),legacy)
for(const theme of [0,1]){
  assert(u.restore(defaults|theme))
  for(let k=0;k<=7;k++){
    u.boot(t,0);render(10);key(k)
    assert.equal(u.page(),k===3?3:1)
    assert.equal(u.row(),0);assert.equal(u.overlay(),0)
  }
  u.warningBoot(t);render(50)
  assert.equal(u.notice(),9)
  for(let k=0;k<=7;k++){key(k);assert.equal(u.notice(),9)}
  u.boot(t,0);render(600)
  for(const title of ['Play','Explore','Bricks','Clock','Settings','Help']){
    assert.equal(toolText(1),title)
    key(1)
  }
  assert.equal(u.row(),0)
  key(0);key(4)
  assert.equal(u.overlay(),1);assert.match(toolText(3),/Up or down/i)
  key(3);key(0);key(0);key(0);key(6)
  assert.equal(u.page(),4);assert.equal(u.attached(),0)
  assert.equal(toolText(1),'Add a brick')
  key(4);assert(!u.readerOpen());assert.equal(u.overlay(),1)
  key(3);key(3);key(0);key(0)
  explore();key(1);key(4);assert.equal(u.page(),6)
  key(5);assert.equal(u.page(),7);assert.equal(u.row(),1)
  key(5);assert.equal(u.page(),1);assert.equal(u.row(),1)
}
// The tint and position dots follow the logical target immediately, but
// text must stay in place at the start of a scroll, even through a wrap.
function rowInk(frame){
  const fill=frame[67*240+6], mask=[]
  for(let y=19;y<115;y++)for(let x=43;x<200;x++){
    const pixel=frame[y*240+x]
    mask.push(pixel!==fill && pixel!==frame[0])
  }
  return mask
}
function selection(frame){
  const tint=frame[67*240+6]
  assert.notEqual(tint,frame[0])
  for(const x of [6,233]){
    assert.equal(frame[52*240+x],frame[0])
    assert.equal(frame[82*240+x],frame[0])
    for(let y=62;y<=72;y++)assert.equal(frame[y*240+x],tint)
  }
  for(let y=52;y<=82;y++)assert(frame[y*240+210]===tint || frame[y*240+227]===tint || frame[y*240+16]===tint)
}
// Icons share a fixed gutter. The logical selection responds before the pixels move.
const icons=[]
for(const theme of [0,1]){
  assert(u.restore(defaults|theme))
  icons.push(new Uint16Array(u.memory.buffer,u.sheet(theme),240*135).slice())
  u.boot(t,0);icons.push(render(600))
  const prior=render()
  key(1);assert.equal(u.row(),1);assert.equal(u.focus(),0)
  assert.deepEqual(rowInk(render()),rowInk(prior))
  render(100);assert.equal(u.focus(),500)
  key(0);assert.equal(u.row(),0);assert.equal(u.focus(),500)
  render(100);assert.equal(u.focus(),250)
  render(100);assert.equal(u.focus(),0)
  key(0);key(0);key(2);icons.push(render(200))
  key(3);u.dock(1,t);key(0);key(0);key(2);icons.push(render(200))
  u.dock(2,t);key(2);icons.push(render(200))
  key(3);assert(u.restore(defaults|theme|64));key(0)
  assert.equal(u.focus(),u.row()*1000)
  const settled=render()
  assert.deepEqual(render(200),settled)
}
png('icons',icons,2,2)
console.log('Icon coverage, 200 ms movement, reversal and instant selection passed')
const scrollFilm=[],dockFilm=[],faultFilm=[]
for(const theme of [0,1]){
  assert(u.restore(defaults|theme))
  u.boot(t,0);render(600)
  for(let i=0;i<10;i++){
    const before=render()
    key(1)
    assert.deepEqual(rowInk(render()),rowInk(before))
    let prev=before
    for(const delay of [0,50,50,50,50]){
      const f=render(delay)
      if(i===3 || i===4)scrollFilm.push(f)
      selection(f)
      if(delay)assert.notDeepEqual(f,prev)
      prev=f
    }
    assert.equal(u.focus(),u.row()*1000)
  }
  for(let i=0;i<39;i++){key(1);render(33)}
  render(200);assert.equal(u.row(),1);assert.equal(u.focus(),1000)
  for(const b of [1,3,2]){
    u.fixture(b,t)
    for(const delta of [0,60,70,79,1]){
      dockFilm.push(render(delta))
      if(delta===79){ // 209 ms. OK cannot activate the row behind Checking.
        key(2);key(4);key(7)
        assert.equal(u.notice(),1);assert.equal(u.page(),1)
        assert.equal(u.row(),1)
      }
      assert.equal(u.attached(),delta===1?(b===2?2:1):0)
      assert.equal(u.notice(),delta===1?(b===2?3:2):1)
    }
    key(2);assert.equal(u.page(),4)
    key(3);assert.equal(u.page(),1);assert.equal(u.row(),1)
  }
  for(const b of [4,5,6,0]){
    u.fixture(b,t);faultFilm.push(render(210))
    assert.equal(u.notice(),b||7);assert(!u.powered());assert(!u.attached())
  }
  render(3000);assert(!u.notice());assert.equal(u.row(),1)
  assert(u.restore(defaults|theme|64))
  u.fixture(1,t);assert.deepEqual(render(),render(160))
  u.fixture(0,t);render(240);assert(!u.attached());assert.equal(u.notice(),7)
}
png('scroll',scrollFilm,5)
png('attachment',dockFilm,5)
png('dock-states',faultFilm,4)
play(1);u.fixture(2,t);assert.equal(u.phase(),2)
render(210);key(2);key(3);assert.equal(u.phase(),2)
u.fixture(8,t);u.fixture(1,t);render(3000);assert.equal(u.notice(),8)
u.fixture(7,t);u.fixture(2,t);key(3);assert.equal(u.notice(),9);assert(!u.powered())
assert(u.restore(defaults))
u.boot(t,0);render(600)
for(let i=0;i<1000;i++){
  const kind=i%3+1
  u.fixture(kind,t);render(210)
  assert.equal(u.attached(),kind===2?2:1);assert.equal(u.size(),6)
  u.fixture(0,t);assert(!u.powered());assert(!u.attached());assert.equal(u.size(),6)
}
render(3000);assert(!u.notice())
console.log('Fixed selector, smooth wrap, both sides, dock priority and 1000 cycles passed')

// Verify the actual pixel relationship, including header and footer. The two
// panels must meet without leaking across either edge of the viewport.
const slides=[],pulses=[]
function checkBadge(frame,to){
  for(let i=0;i<to.length;i++)if(frame[i]!==to[i]){
    const x=i%240,y=Math.floor(i/240)
    assert(x>=12 && x<36 && y>=52 && y<79,'motion outside selected badge')
  }
}
function transitionFrames(k,forward){
  const from=render(300)
  key(k)
  const film=[render(),render(45),render(45),render(45),render(45)]
  assert.deepEqual(film[0],from)
  const to=render(250)
  assert.notDeepEqual(from,to)
  // The selected badge may hop in the last 40 ms of entry. Only that
  // region may differ at 180 ms, when the panels have finished sliding.
  checkBadge(film[4],to)
  for(let y=0;y<135;y++){
    const a=y*240
    // Illustrations animate independently within the incoming detail strip.
    if(y>=93 && y<=111 && u.page()===6 && u.overlay()===1){
      const edge=forward?0:120
      assert.deepEqual(film[2].slice(a+edge,a+edge+120),from.slice(a+120-edge,a+240-edge))
      continue
    }
    assert.deepEqual(film[2].slice(a,a+120),(forward?from:to).slice(a+120,a+240))
    assert.deepEqual(film[2].slice(a+120,a+240),(forward?to:from).slice(a,a+120))
  }
  return film
}
// Both ends of every list wrap in one press.
function wraps(){
  assert.equal(u.row(),0)
  key(0);assert.equal(u.row(),u.size()-1);render(205)
  key(1);assert.equal(u.row(),0);render(205)
}
for(const theme of [0,1]){
  assert(u.restore(defaults|theme))
  // Deliberately cross the 32-bit timer boundary during entry.
  t=0xffffffff-600-300-60
  u.boot(t,0);render(600)
  key(1)
  slides.push(...transitionFrames(2,true))
  wraps()
  transitionFrames(2,true)
  transitionFrames(4,true)
  transitionFrames(7,true)
  transitionFrames(3,false)
  transitionFrames(3,false)
  transitionFrames(3,false)
  slides.push(...transitionFrames(3,false))
  key(0);wraps();key(1)
  for(const delay of [5,30,75,100,155,176]){
    const homeFrame=render(300)
    key(2);const partial=render(delay)
    key(3);assert.equal(u.page(),1)
    assert.deepEqual(render(),partial)
    checkBadge(render(delay),homeFrame)
    assert.deepEqual(render(300),homeFrame)
  }
  key(2);render(30);key(2);key(4)
  assert.equal(u.overlay(),1);assert.equal(u.page(),6)
  render(180);key(3);render(70)
  u.fixture(7,t);const blocked=render()
  assert.equal(u.notice(),9);assert.deepEqual(render(200),blocked)
  u.boot(t,1);render(600);wraps()
  u.boot(t,0);render(600);key(0);key(0)
  transitionFrames(2,true);wraps()
  key(1);render(200);key(6)
  const lift=[render(),render(38),render(37),render(37),render(38)]
  pulses.push(...lift)
  checkBadge(lift[0],lift[4]);assert.notDeepEqual(lift[0],lift[2])
  u.boot(t,0);render(600)
  transitionFrames(2,true);wraps()
  transitionFrames(2,true);transitionFrames(3,false)
  play(0);render(250);key(3);render(200)
  key(0);render(205);key(1);render(205)
  assert(u.restore(defaults|theme|64))
  u.boot(t,0);render(600);wraps()
  for(const k of [1,2,2,4,7,3,3,3,3]){
    key(k);assert.deepEqual(render(),render(180))
  }
}
png('page-slides',slides,5)
png('value-motion',pulses,5)
console.log('Wrap dividers, page geometry, setting edits, immediate reversals and safety interruption passed')

const powerFilm=[]
for(const theme of [0,1]){
  assert(u.restore(defaults|theme))
  u.boot(t,0);render(600)
  for(const [n,m,k] of [[82,1,12],[82,2,13],[82,3,14],[100,4,15],[82,5,16],[82,6,17],[21,0,0],[20,0,10],[10,0,11]]){
    u.powerEvent(n,m,t);assert.equal(u.notice(),k)
    if(k)powerFilm.push(render(200))
  }
  u.fixture(2,t);render(211);assert(u.powered())
  u.powerEvent(10,0,t);assert.equal(u.notice(),3)
  u.powerEvent(5,0,t);assert.equal(u.notice(),8);assert(!u.powered())
  powerFilm.push(render(200));powerFilm.push(render(1600))
  assert(u.off(t));key(2);assert(u.off(t))
  u.fixture(7,t);assert.equal(u.notice(),9)
}
png('power',powerFilm,5)
console.log('Battery thresholds, prototype USB, simulated charger and critical stop passed')

for(const theme of [0,1]){
  const strip=[]
  assert(u.restore(defaults|theme));u.boot(t,0);render(600)
  explore()
  for(let i=0;i<6;i++){
    key(2)
    for(let j=0;j<4;j++){
      key(2);strip.push(render(),render(90),render(110))
      assert.deepEqual(render(400),strip.at(-1))
      key(3);key(1)
    }
    key(3);key(1)
  }
  png('tools-'+theme,strip,6)
}

const quickShots=[]
// Notices must not send keys or sample data to controls obscured by a lock.
assert(u.restore(defaults))
u.boot(t,0);render(600);settings()
u.systemView(5,t,0);u.powerEvent(20,0,t);key(6)
assert.equal(u.view(),5);assert.equal(u.value(0),0);key(4)
u.quick(t);u.powerEvent(10,0,t);key(1)
assert.equal(u.quickRow(),0);assert.equal(u.row(),0)
u.boot(t,0);render(600);u.fixture(2,t);render(211);key(2)
assert(u.readerOpen())
u.systemView(5,t,0);assert(!u.readerOpen());u.card(t);key(4)
assert(u.readerOpen());assert.equal(toolText(4),'No card yet')
u.boot(t,0);render(600);key(0);key(2);key(7);key(3)
assert.equal(u.overlay(),0);assert.equal(u.row(),5)
assert(u.restore(defaults|(1<<12)))
u.boot(t,0);render(600);more(2);key(7)
assert.equal(toolText(4),'Check Power saving')
// Clock: presets, pause, finish while elsewhere, laps, reset and restart.
{
  const wait=ms=>{for(const end=t+ms;t<end;)render(Math.min(50,end-t))}
  const clockRow=row=>{for(let i=0;i<3;i++)key(1);key(2);for(let i=0;i<row;i++)key(1);key(2)}
  assert(u.restore(defaults));u.boot(t,0);render(600)
  clockRow(0);assert.equal(u.leftMs(),60000)
  key(5);assert.equal(u.leftMs(),3600000);key(6);key(6);assert.equal(u.leftMs(),120000)
  key(2);wait(1000);const left=u.leftMs();assert(left<=119000 && left>118000)
  key(6);assert(u.leftMs()>118000);key(2);const held=u.leftMs();wait(5000);assert.equal(u.leftMs(),held)
  key(2);key(3);key(3);wait(held+100);assert.equal(u.leftMs(),0);assert(u.timeUp());assert.equal(u.page(),1)
  key(2);key(2);key(1);assert.equal(u.leftMs(),120000);assert(!u.timeUp());key(3);key(3)
  u.boot(t,0);render(600);clockRow(1);key(0);assert.equal(u.lapCount(),0)
  key(2);wait(1000);key(0);wait(500);key(0);assert.equal(u.lapCount(),2)
  const run=u.elapsedMs();assert(run>=1500 && run<2500);key(1);assert.equal(u.lapCount(),2)
  key(2);key(1);assert.equal(u.elapsedMs(),0);assert.equal(u.lapCount(),0)
  u.boot(t,0);render(600);clockRow(2);const seen=new Set
  for(let i=0;i<200;i++){key(2);wait(50);seen.add(u.dieFace())}
  assert.deepEqual([...seen].sort(),[1,2,3,4,5,6])
  // Every zone survives saving. Records from before the zone list still load.
  for(let z=0;z<16;z++){
    const saved=(defaults^(((z&3)<<18)|((z>>2)<<27)))>>>0
    assert(u.restore(saved));assert.equal(u.preferences()>>>0,saved)
  }
  assert(!u.restore((defaults^(1<<29))>>>0));assert(u.restore(defaults));u.boot(t,0);render(600)
}
for(const theme of [0,1]){
  assert(u.restore(defaults|theme));u.boot(t,0);render(600);key(1)
  u.quick(t);assert.equal(u.quickRow(),0)
  for(let i=0;i<6;i++){
    assert.equal(u.quickRow(),i)
    const old=u.quickText(1);key(i%2?4:2);assert.notEqual(old,u.quickText(1))
    quickShots.push(render(220));key(1)
  }
  assert.equal(u.quickRow(),0);key(3);assert.equal(u.row(),1)
  assert.equal(u.quickRow(),-1);assert.equal(u.value(6),1)
}
png('quick',quickShots,3)

for(const theme of [0,1]){
  const shots=[]
  assert(u.restore(defaults|theme))
  for(let i=1;i<=25;i++){
    u.boot(t,0);render(600);u.systemView(i,t,61)
    assert.equal(u.view(),i)
    shots.push(render(200))
    if(i===5){key(2);key(7);assert.equal(u.view(),5);key(4);assert(!u.view())}
    if(i===21){render(900);assert.equal(u.view(),23)}
    if(i===22){render(900);assert.equal(u.page(),0)}
    if(i===24){
      key(1);key(4);assert.equal(u.page(),6);assert.equal(toolText(0),'Remote')
      key(3);assert.equal(u.page(),7);assert.equal(u.row(),1)
      key(3);assert.equal(u.page(),1);assert.equal(u.row(),1)
    }
  }
  png('system-'+theme,shots,5)
}

u.boot(t,0);render(600);u.fixture(2,t);render(211);key(3)
u.systemView(24,t,0);key(0);key(2);assert(u.readerOpen())
u.fixture(0,t);u.systemView(24,t,0);assert.equal(u.view(),24)
key(3);assert(!u.view())
const outcomes=[]
for(const theme of [0,1]){
  assert(u.restore(defaults|theme))
  for(const target of [0,1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16,17,18,19,20,24,25,26,27,28]){
    for(const b of [1,2,3,4,5,6,7,8]){
      u.boot(t,0);render(600)
      if(target===26)play(0)
      else if(target===27){explore();key(2);key(1);key(2)}
      else if(target===28)u.powerEvent(20,0,t)
      else if(target)u.systemView(target,t,32)
      u.fixture(b,t);render(211)
      assert.equal(u.notice(),[0,2,3,2,4,5,6,9,8][b])
      if(b<7){u.powerEvent(5,0,t);assert.equal(u.notice(),8)}
      assert(!u.powered());u.fixture(7,t);assert.equal(u.notice(),9)
      outcomes.push(render(200))
    }
  }
}
console.log(outcomes.length,'overlay combinations passed')

u.boot(t,0);render(600);explore();key(2);key(2);render(250)
const startBench=performance.now()
for(let i=0;i<1000;i++)u.paint(t+i)
console.log('Shell bytes',u.shellBytes(),'mean warm WASM frame ms',((performance.now()-startBench)/1000).toFixed(3))
let seed=1729
for(let i=0;i<5000;i++){
  seed=(Math.imul(seed,1664525)+1013904223)>>>0
  if(i%101===0)u.boot(t,0)
  else if(i%17===0)u.systemView(seed%26,t,seed%101)
  else if(i%13===0)u.fixture(seed%7,t)
  else if(i%29===0)u.quick(t)
  else u.input((seed>>>8)%8,t)
  t+=seed%173;u.paint(t);assert(u.valid())
}
console.log('5000 mixed input and timer checks passed')

assert(u.appCount()>0)
const kitFrames=[]
for(let i=0;i<u.appCount();i++){
  u.boot(t,0);render(600)
  assert(u.launch(i,t));kitFrames.push(render())
  key(7);assert.deepEqual(render(),kitFrames.at(-1))
  key(4);kitFrames.push(render());key(3);key(3);assert.equal(u.activeApp(),-1)
  assert(u.launch(i,t));u.corruptApp();render();assert.equal(u.activeApp(),-1)
}
png('kit',kitFrames,2)

const appId=i=>{const mem=Buffer.from(u.memory.buffer),p=u.appName(i,1);return mem.toString('utf8',p,mem.indexOf(0,p))}
for(let i=0;i<u.appCount();i++){
  u.boot(t,0);render(600)
  if(appId(i)==='timer'){
    u.loadApp(i,31);assert.equal(u.appValue(i),30)
    u.launch(i,t);key(0);assert.equal(u.appValue(i),35)
    key(2);const initial=render();assert.notDeepEqual(initial,render(1200))
    key(2);const paused=render();assert.deepEqual(paused,render(3000))
    key(3);u.boot(t,0);render(600);assert.equal(u.appValue(i),35)
  }
  if(appId(i)==='stick'){
    assert(u.launch(i,t));gesture(900,0,0);assert.equal(u.appX(),0)
    u.fixture(1,t);render(211);key(3);gesture(900,0,0);assert.equal(u.appX(),900)
    u.fixture(0,t);assert.equal(u.appX(),0)
    u.powerEvent(5,0,t);assert.equal(u.activeApp(),-1)
  }
}
console.log('App registry, timer settings, invalid state and qualified stick tests passed')

for(const kind of [9,10,11]){
  u.boot(t,0);render(600);u.fixture(kind,t)
  render(210);assert(u.powered());assert(u.isolatedLink())
  assert.equal(u.attached(),kind===11?1:0)
  render(kind===11?2000:250);assert(u.powered())
  render(1);assert(!u.powered());assert(!u.isolatedLink());assert(!u.attached())
  assert.equal(u.notice(),18)
  render(4000);assert(!u.powered())
}
console.log('Hall false positive, silent and lost UART reply paths passed')
u.boot(t,0);render(600);u.fixture(12,t);render(210);render(251)
for(let i=0;i<10;i++){u.fixture(1,t);render(220);assert(!u.powered());assert(!u.attached())}
u.fixture(0,t);u.fixture(1,t);render(210);assert.equal(u.attached(),1)
