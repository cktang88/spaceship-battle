"""Lazy high-detail GLB packets. Store them as text nodes, outside the parsed
application JSON. Reading the document does not inflate every large mesh."""
import base64, csv, json, struct, zlib
from pathlib import Path

HERE=Path(__file__).resolve().parent
MODELS=HERE.parent/'design/models'
CACHE=HERE/'node_modules'/'full-mesh'
ALREADY_FULL={'needle','pod','picket','razor'}

def packet(blob,restore=False):
    """Reversible prefilter for the GLB arrays used by this atlas.

    Differences between successive integer bit patterns are small for adjacent
    model coordinates and indices. Grouping bytes by significance makes long
    runs compress well. There is no quantization, even for floating-point data.
    """
    import numpy as np
    assert blob[:4]==(b'TPK1' if restore else b'glTF')
    size,=struct.unpack_from('<I',blob,12)
    meta=json.loads(blob[20:20+size])
    result=bytearray(blob)
    result[:4]=b'glTF' if restore else b'TPK1'
    views=set()
    for a in meta['accessors']:
        vi=a['bufferView']
        assert vi not in views and not a.get('byteOffset')
        views.add(vi)
        if a['componentType']==5121:continue
        view=meta['bufferViews'][vi]
        offset=28+size+view['byteOffset']
        dtype=np.dtype({5126:'<u4',5125:'<u4',5123:'<u2'}[a['componentType']])
        dim={'VEC3':3,'SCALAR':1,'VEC4':4}[a['type']]
        n=a['count']
        stride=dtype.itemsize*dim
        assert n*stride==view['byteLength'] and not view.get('byteStride')
        if restore:
            raw=np.frombuffer(blob,'u1',n*stride,offset).reshape(stride,n)
            data=np.ascontiguousarray(raw.T).view(dtype).reshape(n,dim)
            cooked=np.cumsum(data,axis=0,dtype=dtype)
        else:
            raw=np.frombuffer(blob,dtype,n*dim,offset).reshape(n,dim)
            delta=np.diff(raw,axis=0,prepend=np.zeros_like(raw[:1]))
            cooked=delta.view('u1').T
        result[offset:offset+n*stride]=cooked.tobytes()
    return bytes(result)

def surface_arrays():
    """Use the film's 1024-wide plating mip plus its source registration masks."""
    import numpy as np
    maps=HERE.parent/'workshop/maps'
    raw=np.fromfile(maps/'plating1.f',dtype='<f4').reshape(1024,1024,5)
    cast=lambda a:np.clip(np.rint(a),0,255).astype(np.uint8)
    plate=cast(raw[:,:,:4]*np.array([170.,255.,255.,255.],np.float32)+np.array([0,128,128,128],np.float32))
    lamps=cast(raw[:,:,4]*510)
    marks=(maps/'marks.b').read_bytes()
    assert len(marks)==2048*1024
    return {'plate':plate.tobytes(),'lamps':lamps.tobytes(),'marks':marks}

def fine_parts():
    CACHE.mkdir(exist_ok=True)
    manifest=MODELS/'Manifest.csv'
    if not manifest.exists():raise FileNotFoundError('Run python3 studio/build.py --full to create the full-resolution models')
    tags=[]
    with manifest.open(encoding='utf-8',newline='') as f:
        rows=list(csv.DictReader(f))
    if len(rows)!=12:raise ValueError('Expected 12 full-detail models')
    for row in rows:
        model=MODELS/row['file']
        k=model.stem
        if k in ALREADY_FULL:continue
        stat=model.stat()
        assert stat.st_size==int(row['bytes'])
        cache=CACHE/f'{k}.tpk1.b64'
        if not cache.exists() or stat.st_mtime_ns>cache.stat().st_mtime_ns:
            b=base64.b64encode(zlib.compress(packet(model.read_bytes()),6))
            tmp=cache.with_suffix('.tmp')
            tmp.write_bytes(b);tmp.replace(cache)
        value=cache.read_text(encoding='ascii')
        tags.append(f'<script type="application/octet-stream" id="fine-{k}" data-triangles="{row["triangles"]}" '
                    f'data-parts="{row["parts"]}" data-joints="{row["joints"]}" '
                    f'data-smooth="{row["smooth_triangles"]}" data-glass="{row["glass_triangles"]}">{value}</script>')
    return '\n'.join(tags)

if __name__=='__main__':
    print('Lazy detail',round(len(fine_parts())/1e6,2),'MB')

