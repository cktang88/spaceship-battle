import {readFileSync,readdirSync} from 'node:fs'
import path from 'node:path'
import validator from 'gltf-validator'
import assert from 'node:assert/strict'
import {unzlibSync} from 'fflate'
import {restoreGLB} from './packing.js'
const dir=process.argv[2] || 'design/models'
const files=readdirSync(dir).filter(x=>x.endsWith('.glb')).sort()
if(files.length!==12) throw new Error('Expected twelve models')
const results=[]
const page=readFileSync(new URL('./Atlas.html',import.meta.url),'utf8')
const payload=JSON.parse(page.split('<script type="application/json" id="payload">')[1].split('</script>')[0])
function unpack(key){
  const text=payload[key]??page.split('id="'+key+'"')[1].split('>')[1].split('</script>')[0]
  const blob=Buffer.from(restoreGLB(unzlibSync(Buffer.from(text,'base64'))))
  assert.equal(blob.subarray(0,4).toString(),'glTF')
  assert.equal(blob.readUInt32LE(8),blob.length)
  return blob
}
const database=JSON.parse(Buffer.from(unzlibSync(Buffer.from(payload.atlas,'base64'))).toString('utf8'))
for(const entry of database.ships){
  const b=unpack(entry.key)
  const n=b.readUInt32LE(12)
  const g=JSON.parse(b.subarray(20,20+n).toString())
  const smooth=g.meshes.flatMap(m=>m.primitives).filter(p=>'NORMAL' in p.attributes)
  const tris=smooth.reduce((t,p)=>t+g.accessors[p.indices].count/3,0)
  assert.equal(tris,entry.smooth_triangles)
}
unpack('rackpod')
for(const file of files) {
  const b=readFileSync(path.join(dir,file))
  const key=file.slice(0,-4)
  const full=page.includes('id="fine-'+key+'"')?'fine-'+key:key
  assert.ok(b.equals(unpack(full)),key+' GLB restored by browser differs from standalone')
  const {issues,info}=await validator.validateBytes(new Uint8Array(b),{uri:file,maxIssues:400})
  const r={file,triangles:info.totalTriangleCount,animations:info.animationCount,errors:issues.numErrors,warnings:issues.numWarnings,infos:issues.numInfos,hints:issues.numHints}
  console.log(Object.values(r).join('  '))
  if(issues.messages.length) {
    console.log(JSON.stringify(issues.messages.slice(0,3)))
    if(issues.numErrors||issues.numWarnings)process.exitCode=1
  }
  results.push(r)
}
console.log('Browser packet reader reconstructs all 12 full meshes byte for byte.')
console.log(JSON.stringify(results.map(k=>k.triangles).reduce((a,b)=>a+b,0))+' triangles checked')
