// Interpretive mechanisms at a common unit depth. The *envelopes*, masses,
// clearances and anchor poses are read separately from the general arrangement.
// These drawings identify each system's role, not certified interiors.
import {BoxGeometry,CylinderGeometry,SphereGeometry,TorusGeometry,BufferGeometry,BufferAttribute,
    Matrix4,Quaternion,Vector3,Color,Mesh,MeshStandardMaterial,DoubleSide} from 'three'
import {sysBy,families} from './core.js'
import {specialized,roleFit,fittings} from './fixtures.js'

const box=new BoxGeometry(1,1,1).toNonIndexed()
const drum=new CylinderGeometry(1,1,1,16).toNonIndexed()
const bell=new CylinderGeometry(.65,1,1,16).toNonIndexed()
const bulb=new SphereGeometry(1,12,8).toNonIndexed()
const wheel=new TorusGeometry(.85,.12,6,24).toNonIndexed()
const X=new Vector3(1,0,0),Y=new Vector3(0,1,0),Z=new Vector3(0,0,1)
const qx=new Quaternion().setFromUnitVectors(Y,X),qz=new Quaternion().setFromUnitVectors(Y,Z)
const ringx=new Quaternion().setFromUnitVectors(Z,X),ringy=new Quaternion().setFromUnitVectors(Z,Y)
const base=new Quaternion()
const cache=new Map(), closeups=new Map()
export const roomKeys={
    '01':'Thrust bell and load rings', '02':'Coupled mounting cradle', '03':'Four steering jets',
    '04':'Parallel converter cores', '05':'Isolated feed blocks', '06':'Collector and branch pipes',
    '07':'Four thermal combs', '08':'Two impulse coffers', '09':'Bead reservoirs',
    '10':'Six switch islands', '11':'Breakaway bus pair', '12':'Staggered wall stack',
    '13':'Flight racks', '14':'Recessed recovery trough', '15':'Nested launch doors',
    '16':'Embodiment clamps', '17':'Press and stock bed', '18':'Returnable pallets',
    '19':'Isolated seed cases', '20':'Aligned field coils', '21':'Tidal coupling ring',
    '22':'Gimbal and azimuth collar', '23':'Patch manifold', '24':'Overlapping ceramic plates',
    '25':'Rail control and transfer', '26':'Refuge banks', '27':'Water and air loops',
    '28':'Transfer couches', '29':'Countermand vaults', '30':'Fusion desks',
    '31':'Baffled mirrors', '32':'Three-axis sensor pair', '33':'Directional relay array',
    '34':'Freefall fiducial', '35':'Witness compartments', '36':'Parting spars'
}
export function roomGeometry(id,hull='sound',detail=false){
    const key=specialized.has(id)?hull+'-'+id:id
    const bank=detail?closeups:cache
    if(bank.has(key))return bank.get(key)
    const positions=[],colors=[],plates=[],drums=[]
    let collect=detail
    const hue=new Color(families[sysBy[id].family])
    const palette=[new Color(0x243142),hue.clone().multiplyScalar(.42),hue,hue.clone().lerp(new Color(0xffffff),.42),new Color(0xe3ceac),new Color(0x526275),new Color(0x151e29)]
    function add(g,p,sz,paint=1,q=base){
        const m=new Matrix4().compose(new Vector3(...p),q,new Vector3(...sz)),v=new Vector3()
        const rgb=palette[paint]
        const src=g.getAttribute('position')
        for(let i=0;i<src.count;i++){
            v.fromBufferAttribute(src,i).applyMatrix4(m)
            positions.push(v.x,v.y,v.z);colors.push(rgb.r,rgb.g,rgb.b)
        }
    }
    function slab(x,y,z,w,h,d,c=1){
        add(box,[x,y,z],[w,h,d],c)
        if(collect)plates.push([[x,y,z],[w,h,d],c])
    }
    function disc(x,y,z,r,len,c=2,axis=0){
        add(drum,[x,y,z],[r,len,r],c,[qx,base,qz][axis])
        if(collect)drums.push([[x,y,z],r,len,c,axis])
    }
    function sphere(x,y,z,r,c=2){add(bulb,[x,y,z],[r,r,r],c)}
    function ring(x,y,z,r,c=2,axis=0){
        add(wheel,[x,y,z],[r,r,r],c,[ringx,ringy,base][axis])
    }
    function strut(a,b,w=.023,c=5){
        const p=new Vector3(...a),v=new Vector3(...b),len=p.distanceTo(v)
        const q=new Quaternion().setFromUnitVectors(Y,v.clone().sub(p).normalize())
        add(drum,p.lerp(v,.5).toArray(),[w,len,w],c,q)
    }
    const signs=[-1,1],full=[-.33,0,.33],banks=[-.33,-.11,.11,.33]
    slab(0,-.428,0,.986,.092,.925,0)
    for(const d of signs){
        slab(0,-.341,d*.39,.94,.095,.057,1)
        slab(d*.396,-.429,0,.086,.123,.974,2)
        for(const f of signs)slab(d*.443,-.23,f*.438,.071,.378,.071,5)
    }
    const tools={slab,disc,sphere,ring,strut}
    if(!roleFit(id,hull,tools))switch(+id){
        case 1:
            add(bell,[-.12,.037,0],[.39,.66,.39],1,qx)
            disc(-.452,.037,0,.313,.019,6)
            ring(-.465,.037,0,.331,2)
            for(let i=0;i<6;i++)ring(.04*i,.037,0,.327-.011*i,i%2?2:0)
            disc(.314,.037,0,.201,.25,5)
            break
        case 2:
            disc(0,.009,0,.21,.92,5)
            for(const d of signs){
                ring(d*.346,.009,0,.394,2)
                for(const f of signs)strut([-.431,-.369,d*.364],[f*.361,.291,d*.191],.033,3)
                slab(d*.34,.18,0,.09,.1,.73,1)
            }
            break
        case 3:
            for(const d of signs)for(const f of signs){
                const x=d*.235,z=f*.221
                disc(x,-.131,z,.151,.43,5,1)
                add(bell,[x,.222,z],[.187,.307,.187],2,new Quaternion().setFromAxisAngle(X,Math.PI))
                disc(x,.377,z,.135,.032,6,1)
            }
            break
        case 4:
            for(const d of signs){
                disc(0,.04,d*.225,.198,.788,1)
                for(let i=0;i<8;i++)ring((i-3.5)*.102,.04,d*.225,.217,i===3?4:i%2?2:5)
                for(const f of signs)slab(.34*f,-.024,.225*d,.077,.689,.4,0)
            }
            break
        case 5:
            for(const d of signs)for(const f of signs){
                const z=.224*f,y=.165*d+.05
                for(const x of [-.216,.216]){
                    slab(x,y,z,.364,.302,.353,1)
                    slab(x,y+.148,z,.28,.033,.27,2)
                    slab(x,y,z+f*.186,.03,.243,.04,3)
                }
            }
            break
        case 6:
            disc(0,.084,0,.117,.92,3)
            for(let i=0;i<6;i++){
                const x=(i-2.5)*.142
                ring(x,.084,0,.15,1)
                disc(x,.084,0,.042,.84,2,2)
                for(const s of signs)disc(x,-.099,.349*s,.047,.407,1,1)
            }
            break
        case 7:
            for(const s of signs)for(const f of signs){
                const x=s*.227,z=f*.216
                slab(x,.06,z,.424,.461,.372,0)
                for(let i=-3;i<=3;i++)slab(x+i*.056,.047,z,.028,.683,.388,i%2?2:1)
            }
            break
        case 8:
            for(const s of signs){
                const x=.237*s
                slab(x,0,0,.407,.628,.768,1)
                for(let i=-3;i<=3;i++)slab(x,.03,.106*i,.454,.708,.036,i?2:3)
                slab(x,.394,0,.071,.052,.794,0)
            }
            break
        case 9:
            for(const s of signs)for(const z of [-.27,.27]){
                const x=.209*s
                disc(x,-.022,z,.171,.613,1,1)
                ring(x,.195,z,.187,2,1)
                sphere(x,.234,z,.161,3)
                disc(x,.396,z,.063,.079,5,1)
            }
            break
        case 10:
            for(const x of full)for(const s of signs){
                slab(x,0,.207*s,.27,.58,.357,1)
                slab(x,.305,.207*s,.22,.049,.236,2)
                for(let j=0;j<4;j++)slab(x,.35,s*(.125+.053*j),.147,.046,.018,j===0?4:0)
            }
            break
        case 11:
            for(const s of signs){
                const z=.234*s
                for(const f of signs)slab(0,f*.134,z,.918,.084,.211,2)
                for(const x of banks)slab(x,-.031,z,.076,.573,.315,5)
                for(const x of [-.334,.334])disc(x,.203,z,.085,.246,3,1)
            }
            break
        case 12:
            for(let i=-4;i<=4;i++){
                const y=i%2?-.021:.061
                slab(i*.1,y,0,.05,.674,.741,i%2?5:2)
                slab(i*.1,y+.321,0,.083,.041,.722,3)
            }
            break
        case 13:
            for(let k=0;k<6;k++)for(let q=0;q<4;q++){
                const x=(k-2.5)*.147,y=q*.178-.246
                slab(x,y,0,.127,.156,.819,(q+k)%3?1:0)
                for(const s of signs){
                    slab(x,y,.414*s,.109,.086,.023,6)
                    slab(x,y-.042,.435*s,.101,.016,.027,3)
                }
                if(q===3)slab(x,.371,0,.107,.04,.68,2)
            }
            break
        case 14:
            slab(0,-.215,0,.924,.193,.788,6)
            for(const s of signs){
                slab(0,.007,s*.335,.927,.482,.143,1)
                slab(0,.259,s*.325,.877,.063,.071,3)
            }
            for(let j=-4;j<=4;j++)disc(j*.098,-.081,0,.047,.552,2,2)
            break
        case 15:
            for(const x of full){
                for(const s of signs){
                    slab(x,.051,.374*s,.108,.688,.081,2)
                    slab(x,-.011+.314*s,0,.108,.066,.762,1)
                }
                for(const y of [-.14,0,.14])slab(x+.031,y,.423,.061,.054,.026,3)
            }
            break
        case 16:
            for(const x of banks){
                disc(x,-.051,0,.088,.533,1,1)
                sphere(x,.253,0,.099,3)
                for(const s of signs){
                    strut([x,-.338,s*.29],[x,.217,s*.154],.038,2)
                    slab(x,.235,.165*s,.115,.169,.097,5)
                }
            }
            break
        case 17:
            slab(0,-.176,0,.889,.242,.668,5)
            for(const s of signs)slab(.358*s,.017,-.268,.106,.67,.116,2)
            slab(0,.329,0,.881,.113,.736,1)
            disc(0,.152,0,.151,.322,5,1)
            slab(0,.006,0,.408,.063,.473,4)
            break
        case 18:
            for(let x of full)for(let y of [-.169,.158])for(let z of [-.202,.202]){
                slab(x*.868,y,z,.265,.26,.328,1)
                slab(x*.868,y,z,.042,.283,.361,2)
                slab(x*.868,y-.15,z,.297,.031,.357,5)
            }
            break
        case 19:
            for(const x of full)for(const z of [-.272,0,.272]){
                const q=x*.893
                slab(q,-.129,z,.268,.429,.257,0)
                disc(q,.128,z,.11,.157,1,1)
                ring(q,.223,z,.127,2,1)
                sphere(q,.215,z,.082,4)
            }
            break
        case 20:
            for(let i=-3;i<=3;i++){
                ring(i*.124,0,0,.418,i%2?1:2)
                if(i%2)ring(i*.124,0,0,.311,3)
            }
            for(const s of signs)disc(0,0,s*.392,.028,.893,4)
            break
        case 21:
            ring(0,.014,0,.434,2);ring(0,.014,0,.428,1,2)
            sphere(0,.014,0,.232,6)
            for(const s of signs)ring(s*.221,.014,0,.291,4)
            break
        case 22:
            disc(0,-.174,0,.268,.29,0,1)
            ring(0,-.034,0,.39,2,1)
            for(const s of signs){
                slab(0,.109,s*.304,.364,.317,.071,2)
                disc(0,.21,s*.327,.096,.107,3,2)
            }
            disc(.06,.181,0,.124,.74,5)
            ring(.417,.181,0,.157,3)
            break
        case 23:
            disc(0,.007,0,.206,.642,1,1)
            ring(0,.328,0,.258,3,1)
            for(let i=0;i<6;i++){
                const x=Math.cos(i*Math.PI/3)*.357,z=Math.sin(i*Math.PI/3)*.357
                disc(x,-.033,z,.085,.468,2,1)
                strut([x,.131,z],[0,.182,0],.039,5)
            }
            break
        case 24:
            for(let i=-2;i<=2;i++)for(let j=-1;j<=1;j++){
                const x=.176*i,z=.255*j
                const y=.062-.062*Math.abs(j)-.056*Math.abs(i)
                slab(x,y,z,.166,.294,.239,1)
                slab(x,y+.171,z,.169,.046,.239,(i+j)%2?2:3)
            }
            break
        case 25:
            for(const s of signs){
                slab(0,-.081,.236*s,.941,.114,.127,5)
                for(let j=0;j<8;j++){
                    let x=(j-3.5)*.11
                    slab(x,.071,.236*s,.086,.197,.256,2)
                    slab(x,.164,.236*s,.06,.053,.192,3)
                }
            }
            break
        case 26:
            for(const x of full)for(const z of [-.22,.22])for(const y of [-.124,.209]){
                disc(x*.901,y,z,.132,.221,1)
                ring(x*.901+.094,y,z,.142,2)
                disc(x*.901+.123,y,z,.081,.024,3)
            }
            break
        case 27:
            for(const s of signs){
                const x=.213*s
                disc(x,.013,0,.175,.697,1,2)
                sphere(x,.013,.241,.175,2);sphere(x,.013,-.241,.175,2)
                for(const f of signs)ring(x,.013,.208*f,.201,3,2)
                disc(x,.267,0,.04,.681,5,2)
            }
            for(const f of signs)disc(0,.267,.25*f,.04,.497,5)
            break
        case 28:
            for(const s of signs){
                const z=.209*s
                slab(0,-.087,z,.819,.273,.313,1)
                for(const j of banks)ring(j,.042,z,.167,j===.33?3:2)
                slab(-.243,.012,z,.224,.139,.203,5)
            }
            break
        case 29:
            for(const s of signs){
                const x=.234*s
                slab(x,0,0,.407,.679,.74,0)
                for(const f of signs)slab(x,0,.38*f,.337,.57,.044,1)
                for(let i=-2;i<=2;i++)slab(x,i*.098,.409,.223,.024,.052,i?2:4)
                slab(x,.357,0,.361,.042,.637,2)
            }
            break
        case 30:
            for(const x of banks){
                slab(x,.011,0,.15,.66,.721,1)
                for(let i=-3;i<=3;i++)slab(x,.104*i,0,.186,.023,.76,i%2?2:5)
                slab(x,.336,0,.171,.061,.117,3)
            }
            break
        case 31:
            disc(-.146,.031,0,.314,.55,1)
            add(bell,[.205,.031,0],[.343,.294,.343],5,new Quaternion().setFromUnitVectors(Y,X.clone().negate()))
            disc(.347,.031,0,.277,.024,6)
            ring(.367,.031,0,.303,2)
            sphere(.364,.031,0,.075,3)
            break
        case 32:
            for(const s of signs){
                const x=.361*s
                disc(x,-.015,0,.059,.636,1,1)
                sphere(x,.24,0,.104,3)
                for(const f of signs)strut([x,.195,0],[0,-.321,f*.301],.019,2)
            }
            disc(0,.166,0,.022,.721,5)
            break
        case 33:
            for(const x of full){
                disc(x,-.047,0,.037,.496,2,1)
                add(bell,[x,.241,0],[.153,.137,.153],5,new Quaternion().setFromAxisAngle(X,Math.PI))
                ring(x,.309,0,.142,2,1)
                disc(x,.372,0,.019,.176,3,1)
            }
            break
        case 34:
            sphere(0,0,0,.086,3)
            for(let i=0;i<3;i++)ring(0,0,0,.25+i*.077,i%2?3:2,i)
            break
        case 35:
            for(const s of signs){
                const z=.232*s
                slab(0,0,z,.776,.611,.328,1)
                for(let i=-2;i<=2;i++)slab(i*.14,.021,z,.043,.66,.386,2)
                slab(0,.371,z,.167,.061,.228,3)
            }
            break
        case 36:
            for(const s of signs){
                slab(s*.139,.023,0,.083,.683,.766,1)
                for(const f of signs)for(const y of [-.14,.171])disc(s*.267,y,f*.193,.073,.364,5)
                slab(0,.311,.253*s,.3,.059,.091,4)
                slab(0,-.211,.253*s,.3,.059,.091,4)
            }
            break
    }
    if(detail){collect=false;fittings(tools,plates,drums,id,hull)}
    const g=new BufferGeometry()
    g.setAttribute('position',new BufferAttribute(new Float32Array(positions),3))
    g.setAttribute('color',new BufferAttribute(new Float32Array(colors),3))
    g.computeVertexNormals();g.computeBoundingBox()
    if(Math.max(...g.boundingBox.max.toArray(),...g.boundingBox.min.toArray().map(y=>-y))>.5001)
        throw new Error(`System ${id} exceeds allocated volume`)
    if(detail&&bank.size>=4){
        const oldest=bank.keys().next().value
        bank.get(oldest).dispose();bank.delete(oldest)
    }
    bank.set(key,g)
    return g
}
export function roomMesh(bay){
    const mat=new MeshStandardMaterial({flatShading:true,vertexColors:true,roughness:.61,metalness:.26,side:DoubleSide})
    const obj=new Mesh(roomGeometry(bay.id,bay.hull),mat)
    obj.position.set(bay.x_m,bay.y_m,bay.z_m)
    obj.scale.set(bay.dx_m,bay.dy_m,bay.dz_m)
    obj.rotation.x=bay.roll*Math.PI/180
    obj.name=bay.room;obj.userData.id=bay.id
    return obj
}
