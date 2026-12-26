// Reconstruct the original byte-exact GLB after zlib expansion. The temporary
// packet differs from the file only in its four-byte tag and array order.
// Work in place with one small scratch array for the largest individual view.
export function restoreGLB(bytes){
    const header=new DataView(bytes.buffer,bytes.byteOffset,bytes.length)
    if(header.getUint32(0,true)!==0x314b5054)throw Error('Unknown geometry packet')
    const n=header.getUint32(12,true)
    const info=JSON.parse(new TextDecoder().decode(bytes.subarray(20,20+n)))
    let scratch=new Uint8Array(0)
    for(const a of info.accessors){
        if(a.componentType===5121)continue
        const T=a.componentType===5123?Uint16Array:Uint32Array
        const cols=a.type==='VEC2'?2:a.type==='VEC3'?3:a.type==='VEC4'?4:1
        const view=info.bufferViews[a.bufferView]
        const start=28+n+view.byteOffset, span=T.BYTES_PER_ELEMENT*cols
        const size=a.count*span, end=start+size
        if(size!==view.byteLength||end>bytes.length)throw Error('Invalid geometry range')
        if(scratch.length<size)scratch=new Uint8Array(size)
        scratch.set(bytes.subarray(start,end))
        for(let j=0,k=0;j<span;j++)
            for(let i=start+j;i<end;i+=span)bytes[i]=scratch[k++]
        const words=new T(bytes.buffer,bytes.byteOffset+start,cols*a.count)
        // Unsigned arithmetic restores the exact bits of every float.
        for(let i=cols;i<words.length;i++)words[i]+=words[i-cols]
    }
    header.setUint32(0,0x46546c67,true)
    return bytes
}
