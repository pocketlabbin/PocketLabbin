const fs=require('node:fs')
const svg=fs.readFileSync('../../brand/jaeger-bear.svg','utf8')
const path=svg.match(/ d="([^"]+)"/)[1]
if(!/^([MLZ0-9. ]+)$/.test(path)) throw Error('Review changed SVG')
const polygons=path.split('Z').filter(Boolean).map(p=>p.slice(1).split('L').map(s=>s.split(' ').map(Number)))
const rows=[]
for(let row=0;row<48;row++){
  let bits=0n
  for(let col=0;col<48;col++){
    const x=(col+.5)*200/48,y=(row+.5)*200/48
    let inside=false
    for(const polygon of polygons) polygon.forEach(([a,b],i)=>{
      const [c,d]=polygon[(i+1)%polygon.length]
      if((b>y)!=(d>y) && x<a+(y-b)*(c-a)/(d-b)) inside=!inside
    })
    if(inside) bits|=1n<<BigInt(col)
  }
  rows.push('0x'+bits.toString(16).padStart(12,'0')+'ULL')
}
const header='#pragma once\n// Generated from brand/jaeger-bear.svg by node tests/bear.cjs --write\nnamespace colour { constexpr unsigned long long bear[]={\n'+rows.join(',\n')+'\n}; }\n'
if(process.argv.includes('--write')) fs.writeFileSync('src/bear.hpp',header)
else require('node:assert/strict').equal(fs.readFileSync('src/bear.hpp','utf8').replaceAll('\r',''),header)
