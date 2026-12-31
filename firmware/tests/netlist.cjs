// Read the schematic export without writing to the board team's checkout.
const fs=require('node:fs'),assert=require('node:assert/strict')
const netlist=fs.readFileSync('../../phase-b/electrical/prototype/main-board.net','utf8')
const pins=Object.fromEntries([...fs.readFileSync('src/pins.hpp','utf8')
  .matchAll(/^constexpr unsigned (\w+) = (\d+);/gm)].map(m=>[m[1],Number(m[2])]))
function check(text){
  const actual={},pads=new Set()
  for(const net of text.split(/\n\s*\(net\s*\n/).slice(1)){
    const name=net.match(/\(name "([^"]+)"/)[1]
    for(const m of net.matchAll(/\(ref "U1"\)\s*\(pin "(\d+)"\)\s*\(pinfunction "([^"]+)"/g)){
      const fn=m[2],io=fn.match(/^IO(\d+)_(\d+)$/)
      if(!io&&!fn.startsWith('USB_D'))continue
      const n=io?Number(io[1]):({'USB_D-_23':19,'USB_D+_24':20})[fn]
      assert(Number.isInteger(n),fn)
      assert.equal(fn.split('_').at(-1),m[1])
      assert(!pads.has(m[1]),'Duplicate U1 pad '+m[1]);pads.add(m[1])
      if(name.startsWith('unconnected-'))continue
      if(name==='BOOT'){assert.equal(n,0);continue}
      assert(!Object.hasOwn(actual,name),'Duplicate signal '+name)
      actual[name]=n
    }
  }
  assert.deepEqual(actual,pins)
  assert.equal(actual.CHG_N,34)
  assert.equal(Object.keys(actual).length,33)
}
check(netlist)
assert.throws(()=>check(netlist.replaceAll('"IO34_29"','"IO33_29"')))
assert.throws(()=>check(netlist.replaceAll('"USB_D+_24"','"USB_D-_24"')))
console.log('U1 netlist agrees on all 33 mapped signals including USB and CHG_N')
