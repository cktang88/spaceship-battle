// Inspection materials. Keep the vehicle finish in three-dimensional local
// coordinates and reserve the prefabricated tile pattern for the two stations.
import * as THREE from 'three'
import {unpack} from './core.js'

// Uniforms share one lighting state across hulls, articulated parts and LODs.
// build.py reads six sources directly from heavens.inl and radiometry.inl.
export const portLight={value:false}
const sources=__RAN_LIGHT__
const portUniforms={
    ranSky:portLight,
    ranDirections:{value:sources.map(p=>new THREE.Vector3(...p[0]))},
    ranFluxes:{value:sources.map(p=>new THREE.Vector3(...p[1]))},
    ranVariance:{value:new Float32Array(sources.map(p=>p[2]))}
}
const keys=['sound','tender','picket','needle','pod','ark','judge','writ','thorn','razor','gate','dock']
const sign={
    sound:[-.397,.046,.157,0],judge:[-.263,.119,.271,1],
    tender:[.184,.076,.219,5],picket:[-.29,.13,.21,6],pod:[-.106,.166,.247,7]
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
    maps={surfacePlate:load('plate',1024,1024,true),surfaceMarks:load('marks',2048,1024)}
    return maps
}
// Same cell hash, cubic interpolation and derivative as src/finish.inl.
// Components are object space d(field)/d(position), followed by field value.
const inputs=`
varying vec3 objectPoint;
uniform mat3 normalMatrix;
uniform sampler2D surfacePlate;
uniform sampler2D surfaceMarks;
uniform vec4 coating;
uniform vec4 marking;
uniform vec3 hullDimensions;
uniform vec3 skin;
uniform bool ranSky;
uniform vec3 ranDirections[6];
uniform vec3 ranFluxes[6];
uniform float ranVariance[6];
// GGX / joint Smith response for the measured visible finishes. Use the
// registered source variance, with irradiance divided by pi as in the film.
vec3 ranLight(vec3 n,vec3 v,float slot,vec3 albedo,float rough,float metal,float visibility){
    vec3 f=vec3(.04);
    float fraction=0.;
    if(slot==2.)f=vec3(.086);
    if(slot==1.)f=vec3(.069);
    if(slot==0.||slot==6.)f=vec3(.056);
    if(slot==11.||slot==12.)f=vec3(.102);
    if(slot==3.||slot==4.)f=vec3(.034);
    if(slot==14.)f=vec3(.019);
    if(slot==7.||slot==8.){
        fraction=metal;
        f=mix(f,slot==7.?vec3(.912,.623,.519):vec3(1.,.732,.353),metal);
    }
    vec3 a=clamp(albedo,vec3(0.),vec3(.94))*(1.-fraction);
    if(slot==13.)a*=.116;
    if(slot==3.||slot==4.||slot==14.||slot==15.){
        float cap=1.-.643*exp(-4.*(rough-.188));
        a*=min(1.,cap/max(.00001,max(a.r,max(a.g,a.b))));
    }
    vec3 light=vec3(0.);
    float nv=max(.0002,dot(n,v));
    for(int j=0;j<6;j++){
        vec3 l=ranDirections[j];
        float nl=dot(n,l);
        if(nl<=0.)continue;
        vec3 h=(l+v)*inversesqrt(max(dot(l+v,l+v),1.e-12));
        float nh=clamp(dot(n,h),0.,1.);
        float a2=min(1.,rough*rough*rough*rough+ranVariance[j]);
        float den=(1.-nh*nh)+nh*nh*a2;
        float D=a2/(den*den);
        float gl=nl*sqrt(nv*nv*(1.-a2)+a2);
        float gv=nv*sqrt(nl*nl*(1.-a2)+a2);
        float G=.5/(gl+gv+(j==0?0.:.00001));
        vec3 F=f+(1.-f)*pow(1.-clamp(dot(v,h),0.,1.),5.);
        vec3 rho=a*(1.-(j==0?F:f));
        light+=ranFluxes[j]*nl*(rho+F*(D*G))*(j==0?visibility:1.);
    }
    return light;
}
float coatCell(ivec3 i) {
    uvec3 a=uvec3(i);
    highp uint v=a.x*132517u+a.y*7191773u+a.z*195328593u;
    v^=v>>16u;v*=0x7feb352du;v^=v>>15u;v*=0x846ca68bu;v^=v>>16u;
    return float(v>>8u)*(1./16777216.);
}
vec4 finishField(vec3 p){
    ivec3 i=ivec3(floor(p));
    vec3 u=fract(p),v=u*u*(3.-2.*u);
    float a=coatCell(i),b=coatCell(i+ivec3(1,0,0));
    float c=coatCell(i+ivec3(0,1,0)),d=coatCell(i+ivec3(1,1,0));
    float e=coatCell(i+ivec3(0,0,1)),f=coatCell(i+ivec3(1,0,1));
    float g=coatCell(i+ivec3(0,1,1)),h=coatCell(i+ivec3(1,1,1));
    float ab=mix(a,b,v.x),cd=mix(c,d,v.x),ef=mix(e,f,v.x),gh=mix(g,h,v.x);
    float z0=mix(ab,cd,v.y),z1=mix(ef,gh,v.y);
    vec3 slope=6.*u*(1.-u)*vec3(mix(mix(b-a,d-c,v.y),mix(f-e,h-g,v.y),v.z),
              mix(cd-ab,gh-ef,v.z),z1-z0);
    return vec4(slope,mix(z0,z1,v.z)-.5);
}
float diminish(float edge0,float edge1,float x){return 1.-smoothstep(edge1,edge0,x);}
`
// Three.js supplies camera-space normals. Keep the view-space normal on
// the visible side close to the silhouette. This preserves real edge facets.
const silhouette='if (normal.z<0.0003) normal=normalize(vec3(normal.xy,0.0003));'
const shading=`
    vec3 px=dFdx(objectPoint),py=dFdy(objectPoint);
    vec3 geometric=normalize(cross(px,py));
    vec3 dominant=abs(geometric);
    float cosine=abs((normalMatrix*geometric).z);
    float metre=max(length(px),length(py))*max(.001,cosine);
    float id=coating.x,slot=coating.y;
    bool mobile=id<9.5;
    bool fixedArea=slot>17.5 || slot==13. || slot==14. || slot==15. || slot==17.;
    if(!fixedArea && mobile){
        vec3 p=objectPoint;
        float span=coating.z, footprint=metre/sqrt(max(.075,cosine));
        vec3 org=vec3(9.823*id+4.37,13.069,-1.805);
        mat3 xf=mat3(.8,.48,.36,-.6,.64,.48,0.,-.6,.8);
        if(id==3. && (slot==0.||slot==1.||slot==5.||slot==6.)){
            roughnessFactor-=.047*diminish(-12.,-18.,p.x);
            if(metre<.27){
                float detail=diminish(.27,.022,metre);
                float b=finishField(p*vec3(1.23,8.74,8.76)+vec3(-4.19,42.5,37.64)).w*detail;
                diffuseColor.rgb*=1.+.124*b;
                roughnessFactor=clamp(roughnessFactor+.048*b,.208,.73);
            }
        }
        if(footprint<span*1.2){
            vec4 a=finishField(xf*(p/span)+org);
            float gain=diminish(1.2*span,.31*span,footprint);
            float mixRatio=a.w*gain;
            vec3 slope=transpose(xf)*a.xyz*(.00115*gain);
            float band=mixRatio;
            if(footprint<.297*span){
                float detail=diminish(.297*span,.069*span,footprint);
                vec4 b=finishField(p*vec3(1.43,6.73,6.73)/span+vec3(31.46,19.22,27.73));
                band+=b.w*(detail*.62);
                slope+=b.xyz*vec3(.00024,.00113,.00113)*detail;
            }
            if(footprint<.68){
                float fade=diminish(.68,.094,footprint);
                vec4 c=finishField(xf*(p*vec3(.83,3.71,3.71))+org);
                slope+=transpose(xf)*c.xyz*vec3(.00051,.00228,.00228)*fade;
                band+=c.w*(fade*.26);
                roughnessFactor+=c.w*fade*.038;
                if(footprint<.093){
                    float fine=diminish(.093,.012,footprint);
                    vec4 d=finishField(p*vec3(22.8,13.2,15.2)+org);
                    slope+=d.xyz*vec3(.0036,.0021,.0024)*fine;
                    band+=d.w*(fine*.41);
                }
            }
            // The broad service sweep on a large ceramic sheet changes
            // gloss and slope together. It leaves no panel boundaries.
            if(span>=17. && skin.z==1. && footprint<8.9){
                float transfer=diminish(8.9,1.55,footprint);
                vec3 along=vec3(p.x-.162*p.z+.31*p.y,p.y+.19*p.z,p.z-.024*p.x);
                vec4 mid=finishField(along*vec3(.023,.097,.095)+org);
                float amplitude=(slot==2.||slot==3.||slot==4.)?.56:1.;
                float blend=mid.w*transfer*amplitude;
                roughnessFactor+=.074*blend;
                slope+=mid.xyz*vec3(.00035,.00163,.00151)*transfer;
                band+=1.63*blend;
                float halo=smoothstep(.24,.41,mid.w+.58*mixRatio)*transfer;
                diffuseColor.rgb*=1.+vec3(.068,.053,.030)*halo;
                roughnessFactor-=.064*halo;
                if(footprint<2.8){
                    float scan=diminish(2.8,.38,footprint);
                    vec3 fine=along*vec3(.081,.463,.392)+org;
                    vec4 lay=finishField(fine+vec3(1.78,1.23,-.614)*mid.w);
                    float mottled=scan*lay.w*amplitude;
                    band+=.94*mottled;
                    roughnessFactor+=.083*mottled;
                    slope+=lay.xyz*vec3(.00021,.00111,.00113)*scan;
                }
            }
            diffuseColor.rgb*=(1.+skin.x*band)*(1.+vec3(.015,-.003,-.026)*mixRatio);
            roughnessFactor=clamp(roughnessFactor+skin.y*band,.22,.89);
            vec3 grad=normalMatrix*(slope*skin.z);
            normal=normalize(normal+normal*dot(normal,grad)-grad);
        }
    }else if(!fixedArea){
        bool endFace=dominant.x>max(dominant.y,dominant.z);
        bool topFace=dominant.y>max(dominant.x,dominant.z);
        vec3 du=endFace?vec3(0.,0.,1.):vec3(1.,0.,0.);
        vec3 dv=topFace?vec3(0.,0.,1.):vec3(0.,1.,0.);
        vec2 at=vec2(dot(du,objectPoint),dot(dv,objectPoint))/coating.z+vec2(.019*id,.54);
        vec2 turn=vec2(1.73)+vec2(at.y,-at.x)*.227;
        float footprint=2048.*metre/(coating.z*sqrt(max(.193,cosine)));
        float visibility=diminish(608.,112.,footprint);
        vec4 t=texture2D(surfacePlate,at);
        vec4 b=texture2D(surfacePlate,turn);
        diffuseColor.rgb*=mix(1.,t.r*1.5*mix(.95,b.r*1.5,.73),.8*visibility);
        roughnessFactor=clamp(roughnessFactor+(.39*t.a+.19*b.a-.291)*visibility,.188,.9);
        vec2 slope=(t.gb-vec2(.502))+.81*(b.bg-vec2(.502))*vec2(-1.,1.);
        normal=normalize(normal-normalMatrix*(du*slope.x+dv*slope.y)*.41*visibility);
    }
    // Rán's escorts keep their lateral apertures cold. The central
    // alignment line occupies a narrow strip, well inside the drive.
    // The GLB carries the radiance at the peak and a baked emissive map.
    // Use the analytic profile in WebGL to cover subpixel widths.
    if((id==1.||id==2.) && (slot==18.||slot==19.) && objectPoint.x<-.409*hullDimensions.x){
        vec3 face=id==1.?vec3(-52.,120.42,113.44):vec3(-22.87,55.02,41.55);
        diffuseColor.rgb=vec3(.0104,.0136,.0173);
        float footprint=max(.019,metre/face.y);
        float y=abs(objectPoint.y-face.x)/face.y;
        float stripe=diminish(.057+footprint,abs(.057-footprint),y)*min(1.,.057/footprint);
        float edge=diminish(.555+footprint,.403-footprint,abs(objectPoint.z)/face.z);
        totalEmissiveRadiance*=abs(objectPoint.z)>62.?0.:stripe*edge;
    }
    if(id==3. && slot==19.){
        float strip=abs(objectPoint.y+.36);
        totalEmissiveRadiance*=.09+.91*diminish(.85,.59,strip);
    }
    if((id==4.||id==5.)&&slot==22.){
        float u=atan(objectPoint.z,objectPoint.y)*((id==4.?43.:92.)/6.2831853);
        if(id==4.&&abs(objectPoint.x)<19.)u=objectPoint.x*.278;
        float cell=fract(u+.03);
        float resolve=diminish(2.45,.29,metre);
        totalEmissiveRadiance*=mix(1.,(.39+.53*smoothstep(.02,.19,cell)*diminish(.99,.76,cell))/.79,resolve);
    }
    // The only mobile hull with a tiled finish is the local, exposed
    // liner of the carrier's master throat. The rest stays continuous.
    if(id==0. && slot==0. && dominant.x>.998 && abs(objectPoint.x+4016.)<4.){
        vec2 q=(objectPoint.yz+vec2(74.872,0.))*vec2(1.026,.975);
        float radius=length(q);
        if(radius>219. && radius<386.){
            float fade=smoothstep(219.,250.,radius)*diminish(386.,365.,radius)*diminish(18.,3.,metre);
            int band=int(floor((radius-253.)/39.));
            float sector=6.2831853/32.;
            float angle=atan(q.y,q.x)/sector+.5*float(band);
            float side=(.5-abs(fract(angle)-.5))*radius*sector;
            float end=(.5-abs(fract((radius-253.)/39.)-.5))*39.;
            float seed=coatCell(ivec3((int(floor(angle))+16)&31,band,0));
            float tile=(.69+.55*seed)*(.24+.76*smoothstep(.47,2.74+.33*max(metre,1.6),min(side,end)));
            float oxide=diminish(366.,260.,radius)*(.76+.23*seed);
            diffuseColor.rgb*=mix(vec3(1.),tile*(1.-oxide*vec3(.045,.167,.337)),fade);
            roughnessFactor=mix(roughnessFactor,.53+.21*seed,fade);
        }
    }
    // Registration masks are in the as-built frame. Each hull gets only the
    // one registered text zone and its opposite-side counterpart.
    if(marking.w>=0. && dominant.z>.85 && !fixedArea){
        vec3 pos=objectPoint/hullDimensions;
        vec2 labelUV=(pos.xy-marking.xy)*vec2(1.,-16.*hullDimensions.y/hullDimensions.x)/marking.z+vec2(.5);
        if(pos.z<0.)labelUV.x=1.-labelUV.x;
        if(all(greaterThan(labelUV,vec2(0.)))&&all(lessThan(labelUV,vec2(1.)))){
            float ink=texture2D(surfaceMarks,vec2(labelUV.x,(labelUV.y+marking.w)*.125)).r;
            vec3 pigment=coating.w>.5?vec3(.04):vec3(.69,.64,.53);
            diffuseColor.rgb=mix(diffuseColor.rgb,pigment,ink*.74*opacity);
        }
    }
`
const returnLight=`
    // Broad response to a dim inspection sky. This is reflected light, kept
    // separate from the low-load emission of the working faces.
    vec3 direction=inverseTransformDirection(reflect(vec3(0.,0.,-1.),normal),viewMatrix);
    float intensity=smoothstep(-.92,.98,direction.y);
    vec3 incidence=mix(vec3(.009,.012,.017),vec3(.11,.14,.18),intensity);
    float edge=pow(1.-clamp(normal.z,0.,1.),5.);
    vec3 f0=mix(vec3(.04),diffuseColor.rgb,metalnessFactor);
    vec3 reflection=f0+(1.-f0)*edge;
    reflectedLight.indirectSpecular+=incidence*reflection*(1.-.67*roughnessFactor)*opacity;
`
const yardScene=`
    if(ranSky){
        float sunlit=dot(normalMatrix*geometric,mat3(viewMatrix)*ranDirections[0])>0.?1.:0.;
        #if defined(USE_SHADOWMAP) && NUM_DIR_LIGHT_SHADOWS > 0
            DirectionalLightShadow q=directionalLightShadows[0];
            if(receiveShadow&&sunlit>0.)
                sunlit=getShadow(directionalShadowMap[0],q.shadowMapSize,q.shadowIntensity,q.shadowBias,
                        q.shadowRadius,vDirectionalShadowCoord[0]);
        #endif
        outgoingLight=totalEmissiveRadiance+ranLight(
            inverseTransformDirection(normal,viewMatrix),
            inverseTransformDirection(vec3(0.,0.,1.),viewMatrix),
            slot,diffuseColor.rgb,roughnessFactor,metalnessFactor,sunlit);
    }
`
// Neutral monitor at unit exposure. THREE applies the sRGB transfer once,
// after this shoulder and before premultiplication.
const monitor=`
    if(ranSky){
        vec3 x=max(gl_FragColor.rgb,vec3(0.));
        gl_FragColor.rgb=min(x,vec3(.52))+.48*(1.-exp(-max(x-.52,vec3(0.))/.48));
    }else{
        #include <tonemapping_fragment>
    }
`
export function finish(m,key,dimensions,pivot,smooth){
    const p=m.pbrMetallicRoughness
    // The carrier drive coasts in the viewer. Its inspection GLB keeps
    // the 0.12 working sample. For these faces the renderer's gain is linear
    // in throttle, so the 0.004 coast state is 1/30 of that visible return.
    // Gannet uses a distinct nonlinear channel and keeps its own sample.
    const slot=m.extras.filmMaterial
    const coast=slot===19&&key==='sound'?1/30:1
    const glow=m.emissiveFactor?coast*(m.extensions?.KHR_materials_emissive_strength?.emissiveStrength||1):0
    const base=new THREE.Color().fromArray(p.baseColorFactor)
    const mat=new THREE.MeshStandardMaterial({
        flatShading:!smooth,side:THREE.DoubleSide,vertexColors:true,roughness:p.roughnessFactor,
        color:base,metalness:p.metallicFactor,emissive:new THREE.Color().fromArray(m.emissiveFactor||[0,0,0]),
        emissiveIntensity:glow
    })
    mat.name=m.name
    mat.userData={color:base.clone(),emission:glow,alignment:m.extras.alignmentReturn,aperture:m.extras.aperture_m}
    mat.customProgramCacheKey=()=>'tare-continuous-v2'
    mat.onBeforeCompile=shader=>{
        const index=keys.indexOf(key),white=slot===3||slot===4
        const span=Math.max(...dimensions)
        const scale=key==='gate'?927:key==='dock'?THREE.MathUtils.clamp(span*.056,35,480):THREE.MathUtils.clamp(.026*span,1.44,115)
        const work=[7,8,10,11,12].includes(slot)
        Object.assign(shader.uniforms,surfaceMaps(),portUniforms,{
            partOffset:{value:new THREE.Vector3(...pivot)},
            coating:{value:new THREE.Vector4(index,slot,scale,white?1:0)},
            skin:{value:new THREE.Vector3(work?.195:white||slot===2?.101:.163,work?.111:.068,work?1.7:1)},
            marking:{value:new THREE.Vector4(...(sign[key]||[0,0,1,-1]))},
            hullDimensions:{value:new THREE.Vector3(...dimensions)}
        })
        shader.vertexShader='varying vec3 objectPoint;\nuniform vec3 partOffset;\n'+shader.vertexShader.replace(
            '#include <begin_vertex>', '#include <begin_vertex>\nobjectPoint=position+partOffset;')
        shader.fragmentShader=inputs+shader.fragmentShader
        shader.fragmentShader=shader.fragmentShader
            .replace('#include <normal_fragment_maps>','#include <normal_fragment_maps>\n'+shading+silhouette)
            .replace('#include <aomap_fragment>','#include <aomap_fragment>\n'+returnLight)
            .replace('#include <opaque_fragment>',yardScene+'\n#include <opaque_fragment>')
            .replace('#include <tonemapping_fragment>',monitor)
    }
    return mat
}
