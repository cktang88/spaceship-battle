// Secondary drawings for the single-bay inspection. All dimensions are
// normalized to the schematic service envelope, before metre scaling.
// The silhouette remains legible in the simpler exploded view.
export function fittings({slab,disc,ring,strut},plates,drums,id,hull){
    const signs=[-1,1]
    function box(center,dim,c){slab(...center,...dim,c)}
    function patch(item,axis,side){
        const [center,dim,color]=item
        const a=(axis+1)%3,b=(axis+2)%3
        const u=dim[a]>dim[b]?a:b,v=u===a?b:a
        const w=dim[u],h=dim[v]
        if(w<.17||h<.065||color===6)return
        const at=center[axis]+dim[axis]*.5*side
        if(Math.abs(at)>.48)return
        const hatch=(x,y,du,dv,t,c,off=0)=>{
            const p=center.slice(),d=[0,0,0]
            p[u]+=x*w;p[v]+=y*h
            p[axis]=at+(t*.5+off)*side
            d[u]=du*w;d[v]=dv*h;d[axis]=t
            box(p,d,c)
        }
        // Recessed case outline, hinged end plate, lifting cleats and vent bank.
        const seed=Math.abs(Math.round((at*701+center[u]*383+center[v]*419+Number(id)*29)))
        const lo=color===1?0:1,hi=color===0?5:color
        if(h>.113){
            hatch(-.12,0,.62,.84,.003,lo)
            hatch(-.16,.028,.504,.684,.003,hi,.003)
            hatch(.281,-.019,.069,.498,.004,5)
            hatch(.374,.191,.06,.103,.003,seed%3===0?4:3)
            for(const s of signs)hatch(-.327,s*.34,.068,.071,.004,5,.005)
            if(seed%2===0&&w>.34){
                for(let j=-2;j<=2;j++)hatch(-.135+j*.062,0,.034,.32,.002,6,.006)
            }else{
                hatch(-.032,.084,.15,.175,.002,lo,.006)
                hatch(-.026,.076,.074,.075,.002,2,.008)
            }
        }else{
            hatch(0,0,.817,.514,.004,lo)
            for(const s of signs)hatch(s*.413,0,.037,.684,.003,seed%2?4:3,.004)
        }
    }
    const faceList=[]
    for(const item of plates){
        const [center,dim,c]=item
        if(center[1]<-.369||c===6)continue
        for(let i=0;i<3;i++){
            const area=dim[(i+1)%3]*dim[(i+2)%3]
            if(area<.021)continue
            for(const side of signs){
                if(i===1&&side<0)continue
                const margin=center[i]*side+dim[i]*.5
                if(margin<.004)continue
                faceList.push({item,side,i,rank:area*(1.05+margin)})
            }
        }
    }
    for(const f of faceList.sort((a,b)=>b.rank-a.rank).slice(0,61))patch(f.item,f.i,f.side)
    // Clamps and stepped end caps on pressure and electrical vessels.
    for(const [p,r,w,c,axis] of drums.slice(0,44)){
        if(r<.053||w<.098||c===6)continue
        const a=(axis+1)%3,b=(axis+2)%3
        if(Math.abs(p[a])+r*1.09>.494||Math.abs(p[b])+r*1.09>.494)continue
        const point=p.slice()
        for(const s of signs){
            point[axis]=p[axis]+w*s*.344
            disc(...point,1.067*r,.009,5,axis)
            const end=p[axis]+w*s*.5
            if(Math.abs(end)>.467)continue
            point[axis]=end+s*.004
            disc(...point,.852*r,.008,0,axis)
            point[axis]=end+s*.011
            disc(...point,.68*r,.008,c===3?2:3,axis)
            point[axis]=end+s*.018
            disc(...point,.247*r,.008,4,axis)
        }
    }
    // Parallel dry maintenance paths with breakaway connections.
    for(const s of signs){
        const z=.462*s
        slab(0,-.361,z,.928,.058,.039,0)
        for(let j=0;j<13;j++){
            const x=(j-6)*.071
            slab(x,-.337,z,.052,.022,.055,5)
            if(j===3||j===9)slab(x,-.317,z,.03,.016,.024,4)
        }
        for(const t of signs){
            disc(.467*s,-.361,t*.305,.021,.061,2,0)
            slab(.45*s,-.331,t*.433,.063,.044,.085,1)
        }
        disc(0,-.293,.458*s,.0098,.817,2,0)
        disc(0,-.298,.431*s,.007,.817,5,0)
        for(let k=-4;k<=4;k++)slab(k*.1,-.309,.447*s,.019,.07,.058,k===0?4:0)
        for(const s2 of signs){
            const x=s*.463
            slab(x,-.435,.212*s2,.047,.096,.178,5)
            for(let i=0;i<3;i++)slab(x,-.486,(.16+i*.052)*s2,.043,.01,.028,i===0?4:0)
        }
    }
    if(id==='13'&&hull==='sound'){
        for(let k=0;k<6;k++)for(let q=0;q<4;q++){
            const x=(k-2.5)*.147,y=q*.178-.246
            for(const s of signs){
                for(let j=-1;j<=1;j++)slab(x,y+.005+j*.019,.43*s,.085,.006,.012,5)
                slab(x-.048,y+.052,.424*s,.019,.014,.02,(k+q)%2?4:3)
                slab(x+.023,y+.054,.424*s,.03,.012,.02,6)
                slab(x+.057,y-.016,.429*s,.007,.085,.02,5)
                slab(x-.057,y-.016,.429*s,.007,.085,.02,5)
            }
            if(q===3)for(let i=-2;i<=2;i++){
                slab(x,.398,.124*i,.084,.013,.11,1)
                slab(x,.407,.124*i,.067,.011,.091,(i+k)%3?5:0)
                slab(x+.022,.416,.124*i,.013,.006,.064,i===0?4:2)
            }
        }
    }
    if(id==='25'&&hull==='sound'){
        for(let j=0;j<8;j++)for(const s of signs){
            let x=(j-3.5)*.11
            slab(x,.195,.236*s,.044,.014,.115,0)
            slab(x,.205,.263*s,.032,.014,.045,4)
            slab(x,.205,.194*s,.032,.014,.025,5)
            slab(x,.013,.377*s,.057,.049,.048,5)
        }
        for(const s of signs)disc(.412*s,.018,0,.028,.86,5,2)
    }
    if(id==='26'&&hull==='ark'){
        // Four ward covers. Repeated lines indicate cell banks, without making
        // a count claim about the sample apertures used to draw one bank.
        for(const s of signs)for(const t of signs)for(let j=-3;j<=3;j++){
            const x=.222*s+.044*j,z=.22*t
            slab(x,.381,z,.022,.023,.237,5)
        }
    }
}

// Places where the same accounting ID serves distinctly different classes.
export const specialized=new Set(['13','23','25','26','29'])
export function roleFit(id,hull,{slab,disc,ring,strut,sphere}){
    const signs=[-1,1]
    function hood(x,z){
        slab(x,-.176,z,.232,.336,.207,1)
        for(const s of signs){
            slab(x+s*.095,.031,z,.045,.208,.244,5)
            slab(x+s*.084,.16,z,.068,.043,.216,2)
        }
        slab(x,.019,z,.116,.034,.175,6)
    }
    switch(id){
        case '13':
            if(hull==='sound')return false
            if(hull==='judge'){
                for(let j=0;j<8;j++){
                    const y=(j-3.5)*.096+.026
                    const x=(j-3.5)*.024
                    for(const s of signs){
                        slab(x,y,.21*s,.708,.079,.347,j%2?5:1)
                        slab(x+.365,y,.21*s,.024,.053,.286,6)
                        slab(x+.382,y,.21*s,.019,.012,.236,4)
                    }
                }
            }else if(hull==='writ'||hull==='picket'){
                for(const x of [-.29,0,.29])for(const s of signs){
                    const z=.204*s
                    slab(x,-.172,z,.254,.334,.303,1)
                    disc(x,.045,z,.104,.076,0,1)
                    ring(x,.099,z,.124,3,1)
                    if(hull==='writ')sphere(x,.108,z,.074,4)
                }
            }else{
                for(const x of [-.299,0,.299])for(const z of [-.265,0,.265])hood(x,z)
                if(hull==='gate')slab(0,.236,0,.88,.06,.092,3)
            }
            return true
        case '23':
            if(hull==='sound')return false
            if(hull==='tender'){
                for(const s of signs){
                    slab(.28*s,0,0,.174,.714,.689,1)
                    for(let i=-2;i<=2;i++)slab(.268*s,.125*i,0,.233,.053,.757,2)
                }
                disc(0,.067,0,.108,.433,5)
                ring(0,.067,0,.15,4)
            }else if(hull==='pod'){
                slab(0,-.18,0,.361,.35,.288,5)
                slab(0,.035,0,.825,.116,.471,1)
                for(let j=-2;j<=2;j++)slab(.138*j,.134,0,.083,.111,.386,j?2:4)
            }else if(hull==='ark'||hull==='picket'){
                const n=hull==='ark'?3:2
                for(let i=0;i<n;i++){
                    const x=(i-(n-1)/2)*.316
                    slab(x,-.046,0,.246,.568,.496,1)
                    for(let j=-1;j<=1;j++)slab(x,.078,.231*j,.275,.412,.134,j===0?3:2)
                }
            }else{
                const n=hull==='gate'?3:2
                for(let i=0;i<n;i++){
                    const x=(i-(n-1)/2)*.296
                    disc(x,0,0,.221,.143,0)
                    ring(x,0,0,.351,2)
                    ring(x,0,0,.279,3)
                    slab(x,-.21,0,.147,.282,.161,5)
                }
            }
            return true
        case '25':
            if(hull==='sound'){
                slab(0,-.164,0,.773,.155,.102,1)
                for(let j=0;j<8;j++)slab((j-3.5)*.11,-.121,0,.04,.079,.546,0)
                return false
            }
            if(hull==='pod'){
                disc(0,.031,0,.113,.875,1)
                for(const x of [-.34,-.143,.143,.34])ring(x,.031,0,.191,2)
                ring(.394,.031,0,.271,3)
                for(const s of signs)slab(s*.274,-.213,0,.072,.235,.528,5)
            }else if(hull==='ark'){
                for(const s of signs){
                    slab(0,-.112,.18*s,.899,.429,.168,1)
                    for(let i=0;i<6;i++){
                        const x=(i-2.5)*.145
                        disc(x,.073,.304*s,.062,.267,5,2)
                        ring(x,.073,.425*s,.069,3,2)
                        disc(x,.073,.437*s,.046,.016,6,2)
                    }
                }
            }else if(hull==='tender'){
                for(const s of signs)slab(0,-.109,.253*s,.904,.172,.078,5)
                for(const x of [-.261,0,.261]){
                    slab(x,.01,0,.242,.086,.629,1)
                    for(const s of signs)slab(x+.099*s,.09,0,.039,.142,.52,2)
                }
            }else if(hull==='picket'||hull==='writ'){
                slab(0,-.198,0,.922,.232,.383,1)
                disc(0,.037,0,.147,.471,5)
                for(const s of signs){
                    ring(.169*s,.037,0,.16,2)
                    disc(.237*s,.037,0,.091,.051,3)
                    slab(0,-.108,.229*s,.863,.082,.061,2)
                }
            }else if(hull==='judge'){
                for(const x of [-.323,-.108,.108,.323]){
                    slab(x,-.051,0,.183,.573,.585,1)
                    slab(x,.235,0,.158,.065,.411,3)
                    slab(x,-.038,0,.042,.496,.653,2)
                }
                for(const s of signs)slab(0,-.257,.337*s,.842,.088,.051,5)
            }else{
                for(const s of signs){
                    slab(0,-.118,.163*s,.457,.432,.141,5)
                    ring(0,.116,.256*s,.319,2,2)
                    ring(0,.116,.334*s,.301,3,2)
                }
            }
            return true
        case '26':
            if(hull==='ark'){
                for(const s of signs)for(const t of signs){
                    slab(s*.222,-.015,t*.22,.404,.662,.36,0)
                    slab(s*.222,.342,t*.22,.373,.053,.286,2)
                    for(let i=-1;i<=1;i++){
                        slab(.404*s,.18*i,.22*t,.05,.125,.213,1)
                        disc(.44*s,.18*i,.22*t,.04,.03,3)
                    }
                }
            }else if(hull==='gate'){
                disc(0,.032,0,.321,.725,1)
                for(const s of signs){
                    ring(s*.351,.032,0,.354,3)
                    disc(s*.381,.032,0,.254,.046,6)
                    slab(0,-.253,s*.271,.695,.18,.087,5)
                }
            }else if(hull==='pod'){
                slab(0,-.203,0,.906,.27,.63,5)
                for(let j=-1.5;j<2;j++)for(const s of signs){
                    const x=.195*j
                    disc(x,.062,.169*s,.084,.231,1,2)
                    ring(x,.062,.284*s,.093,2,2)
                    sphere(x,.062,.288*s,.078,3)
                }
                for(const s of signs)slab(s*.421,.044,0,.034,.318,.69,2)
            }else{
                for(const x of [-.29,0,.29])for(const z of [-.211,.211]){
                    slab(x,-.041,z,.261,.594,.362,1)
                    ring(x,.151,z,.124,3,1)
                    if(hull==='sound')slab(x,.254,z,.212,.048,.291,2)
                    else disc(x,.266,z,.103,.066,2,1)
                }
            }
            return true
        case '29':
            if(['sound','tender','ark','gate'].includes(hull))return false
            slab(0,-.072,0,.664,.594,.657,0)
            for(const s of signs){
                slab(.327*s,-.041,0,.073,.581,.561,1)
                for(let k=-2;k<=2;k++)slab(.371*s,.092*k,0,.03,.026,.424,k?2:3)
                slab(0,-.058,.347*s,.535,.42,.071,5)
            }
            ring(0,.257,0,.245,3,1)
            disc(0,.26,0,.19,.077,1,1)
            return true
    }
    return false
}

