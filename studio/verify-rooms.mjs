// Exercise the generated geometry as data, with no WebGL or browser process.
import {readFileSync} from 'node:fs'
import assert from 'node:assert/strict'
const cache=new URL('./node_modules/atlas.local.json',import.meta.url)
const {atlas}=JSON.parse(readFileSync(cache,'utf8'))
globalThis.document={querySelector:q=>{
    assert.equal(q,'#payload')
    return {textContent:JSON.stringify({atlas}),remove(){}}
}}
const {bays}=await import('./core.js')
const {roomGeometry}=await import('./rooms.js')
const {specialized}=await import('./fixtures.js')
const variant=b=>(specialized.has(b.id)?b.hull+'-':'')+b.id
const unique=new Map(bays.map(b=>[variant(b),b]))
let assembled=0,enlarged=0,cases=0
const drawings=[new Set(),new Set()]
for(const [key,b] of unique){
    const counts=[]
    for(const close of [false,true]){
        const g=roomGeometry(b.id,b.hull,close)
        const lo=g.boundingBox.min.toArray(),hi=g.boundingBox.max.toArray()
        assert.ok(lo.every(x=>x>=-.5001)&&hi.every(x=>x<=.5001),'Outside service box '+key)
        const n=g.attributes.position.count
        assert.ok(n>=36&&n%3===0,'Triangle count '+key)
        for(const name of ['color','normal','position']){
            const data=g.attributes[name].array
            assert.equal(data.length,n*3)
            for(let j=0;j<data.length;j++)if(!Number.isFinite(data[j]))throw Error('Non-finite '+key+' '+name)
        }
        drawings[Number(close)].add(Buffer.from(g.attributes.position.array.buffer).toString("base64"))
        counts.push(n/3)
    }
    assert.ok(counts[1]>counts[0],'No inspection fittings '+key)
    assembled+=counts[0];enlarged+=counts[1];cases++
}
assert.equal(new Set(bays.map(b=>b.id)).size,36)
console.log(cases,'distinct service drawing keys for',bays.length,'allocations')
console.log(assembled,'assembled triangles /',enlarged,'inspection triangles')
console.log(drawings[0].size,'different assembled shapes /',drawings[1].size,'different inspection shapes')
assert.ok(drawings.every(items=>items.size>=36))

