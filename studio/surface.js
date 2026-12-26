// A reduced version of src/shading.inl, still locked to the object frame.
// A single shared plating mip supplies albedo, two slopes and roughness.
// Lamps and hull lettering use separate masks from the production buffers.
import * as THREE from 'three'
import {unpack} from './core.js'

const keys=['sound','tender','picket','needle','pod','ark','judge','writ','thorn','razor','gate','dock']
const sign={
    sound:[-.397,.046,.157,0],judge:[-.263,.119,.271,1],
    tender:[.184,.076,.219,5],picket:[-.29,.13,.21,6],pod:[-.144,.09,.247,7]
}
let maps
function surfaceMaps(){
    if(maps)return maps
    const load=(name,w,h,rgba=false)=>{
        const tex=new THREE.DataTexture(unpack(name),w,h,rgba?THREE.RGBAFormat:THREE.RedFormat)
        tex.wrapS=tex.wrapT=name==='marks'?THREE.ClampToEdgeWrapping:THREE.RepeatWrapping
        tex.magFilter=THREE.LinearFilter
        tex.minFilter=THREE.LinearMipmapLinearFilter
        tex.generateMipmaps=true
        tex.needsUpdate=true
        return {value:tex}
    }
    maps={surfacePlate:load('plate',1024,1024,true),surfaceLamps:load('lamps',1024,1024),surfaceMarks:load('marks',2048,1024)}
    return maps
}
const inputs=`
varying vec3 objectPoint;
uniform sampler2D surfacePlate;
uniform sampler2D surfaceMarks;
uniform sampler2D surfaceLamps;
uniform vec4 panel;
uniform vec4 marking;
uniform vec3 hullDimensions;
uniform vec3 serviceColor;
uniform float custodySpan;
`
// Shading normals may reach the geometric silhouette. The production camera
// and the orthographic inspection camera both keep them on the visible side.
const silhouette='if (normal.z<0.0003) normal=normalize(vec3(normal.xy,0.0003));'
const shading=`
    vec3 px=dFdx(objectPoint), py=dFdy(objectPoint);
    vec3 dominant=abs(normalize(cross(px,py)));
    bool endFace=dominant.x>max(dominant.y,dominant.z);
    bool topFace=dominant.y>max(dominant.x,dominant.z);
    vec2 st=(endFace?objectPoint.zy:topFace?objectPoint.xz:objectPoint.xy)/panel.x;
    vec2 ax=(endFace?px.zy:topFace?px.xz:px.xy)/panel.x;
    vec2 ay=(endFace?py.zy:topFace?py.xz:py.xy)/panel.x;
    vec2 first=st+vec2(panel.y,.54);
    vec2 second=vec2(1.73)+st.yx*.227;
    float footprint=2048.*max(length(px),length(py))/panel.x;
    float showPlate=1.-smoothstep(112.,608.,footprint);
    vec4 t=texture2D(surfacePlate,first);
    vec4 b=texture2D(surfacePlate,second);
    float a=t.r*1.5*mix(.95,b.r*1.5,.73);
    diffuseColor.rgb*=mix(1.,a,panel.z*showPlate);
    roughnessFactor=clamp(roughnessFactor+(.39*t.a+.19*b.a-.291)*showPlate,.188,.9);
    vec2 slope=(t.gb-vec2(.502))+.81*(b.bg-vec2(.502));
    vec2 tilted=vec2(dot(slope,ax),dot(slope,ay))/max(.0000001,max(length(ax),length(ay)));
    normal=normalize(normal-vec3(tilted,0.)*(.41*showPlate));
    float pin=(texture2D(surfaceLamps,first).r+1.1*texture2D(surfaceLamps,second).r)*.5;
    totalEmissiveRadiance+=serviceColor*(pin*showPlate*opacity);
    // The dark custody shells reflect a cool sky rim and the light inside
    // the lease socket. These terms follow the falloffs in shading.inl.
    if(custodySpan>0.){
        float edge=1.-clamp(normal.z,0.,1.);
        vec3 reflected=reflect(vec3(0.,0.,-1.),normal);
        float skyBounce=.38+.62*smoothstep(-.27,.91,reflected.y);
        vec3 environment=vec3(.007,.012,.022)*skyBounce*(1.-.53*roughnessFactor);
        vec3 rim=vec3(.017,.024,.036)*pow(edge,2.37);
        float intake=exp(-10.38*length(objectPoint/custodySpan-vec3(.181,0.,0.)));
        vec3 equipment=vec3(1.,.124,.017)*intake*.061*(.29+.71*pow(edge,5.));
        totalEmissiveRadiance+=opacity*(environment+rim+equipment);
    }
    if(marking.w>=0.&&dominant.z>.85){
        vec3 pos=objectPoint/hullDimensions;
        vec2 labelUV=(pos.xy-marking.xy)*vec2(1.,-16.*hullDimensions.y/hullDimensions.x)/marking.z+vec2(.5);
        if(pos.z<0.)labelUV.x=1.-labelUV.x;
        if(all(greaterThan(labelUV,vec2(0.)))&&all(lessThan(labelUV,vec2(1.)))){
            float ink=texture2D(surfaceMarks,vec2(labelUV.x,(labelUV.y+marking.w)*.125)).r;
            vec3 pigment=panel.w>.5?vec3(.04):vec3(.69,.64,.53);
            diffuseColor.rgb=mix(diffuseColor.rgb,pigment,ink*.74*opacity);
        }
    }
`
export function finish(m,key,dimensions,pivot,smooth){
    const p=m.pbrMetallicRoughness
    const glow=m.extensions?.KHR_materials_emissive_strength?.emissiveStrength||0
    const base=new THREE.Color().fromArray(p.baseColorFactor)
    const mat=new THREE.MeshStandardMaterial({
        flatShading:!smooth,side:THREE.DoubleSide,vertexColors:true,roughness:p.roughnessFactor,
        color:base,metalness:p.metallicFactor,emissive:new THREE.Color().fromArray(m.emissiveFactor||[0,0,0]),
        emissiveIntensity:glow
    })
    mat.name=m.name
    mat.userData={color:base.clone(),emission:glow}
    const slot=m.extras.filmMaterial
    const paint=slot<13
    if(!paint&&!smooth)return mat
    // Share shader programs across all hulls. Instance constants stay on the
    // material, including the original pivot of any independently moving part.
    mat.customProgramCacheKey=()=>paint?'tare-plate-v1':'tare-normal-v1'
    mat.onBeforeCompile=shader=>{
        if(paint){
            const index=keys.indexOf(key),white=slot===3||slot===4
            const span=Math.max(...dimensions)
            const scale=key==='gate'?927:key==='needle'||key==='razor'?32:THREE.MathUtils.clamp(span*.056,35,480)
            const signal=index>=6&&index<=9?[2.8,.59,.1036]:key==='ark'?[3.6,2.016,.468]:[2.736,3.132,3.6]
            Object.assign(shader.uniforms,surfaceMaps(),{
                partOffset:{value:new THREE.Vector3(...pivot)},
                custodySpan:{value:index>=6&&index<=9?span:0},
                panel:{value:new THREE.Vector4(scale,.019*index,white?.84:1.1,white?1:0)},
                serviceColor:{value:new THREE.Vector3(...signal)},
                marking:{value:new THREE.Vector4(...(sign[key]||[0,0,1,-1]))},
                hullDimensions:{value:new THREE.Vector3(...dimensions)}
            })
            shader.vertexShader='varying vec3 objectPoint;\nuniform vec3 partOffset;\n'+shader.vertexShader.replace(
                '#include <begin_vertex>', '#include <begin_vertex>\nobjectPoint=position+partOffset;')
            shader.fragmentShader=inputs+shader.fragmentShader
        }
        shader.fragmentShader=shader.fragmentShader.replace(
            '#include <normal_fragment_maps>','#include <normal_fragment_maps>\n'+(paint?shading:'')+silhouette)
    }
    return mat
}
