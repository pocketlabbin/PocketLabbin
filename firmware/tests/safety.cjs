const fs=require('node:fs')
const assert=require('node:assert/strict')
const moduleBytes=fs.readFileSync('build/safety.wasm')
const board=new WebAssembly.Instance(new WebAssembly.Module(moduleBytes),{env:{
  memset:(p,v,n)=>{new Uint8Array(board.memory.buffer,p,n).fill(v);return p},
  memcpy:(p,q,n)=>{new Uint8Array(board.memory.buffer).copyWithin(p,q,q+n);return p}
}}).exports
for(const name of ['permits','budgets','handoff','deadlines','identities','sequence','failures','unplug','pocketMagnet','turnedBrick','silentBrick','hallRemoval','stuckSensor','wire']){
  const line=board[name]()
  assert.equal(line,0,name+' failed at tests/safety.cpp:'+line)
  console.log('Safety simulation passed',name)
}
