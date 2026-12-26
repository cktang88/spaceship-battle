// Machine the two arrises on each 45 degree chamfer. The flat lands either
// side have a narrow coplanar support strip to contain the normal gradient.
// The old fan and side indices are reused before appending extra triangles.
inline void Build::formEdges(){
    for(auto run:rolls){
        part=run.mesh;
        Mesh &t=m();
        Paint s=t.col[run.first];
        int index=run.first,end=run.first+16*run.rows-4;
        assert(end<=int(t.t.size()));
        auto triangle=[&](int a,int b,int c){
            if(index<end)t.t[index++]={uint(a),uint(b),uint(c)};
            else t.tri(a,b,c,s);
        };
        using Section=array<V,8>;
        auto row=[&](int y){
            Section z;
            std::copy_n(t.p.begin()+run.vertex+8*y,8,z.begin());
            return z;
        };
        array<int,24> previous;
        bool begin=true;
        V center;
        auto section=[&](const Section &v,int reuse=-1){
            array<int,24> loop;
            for(int i=0,n=0;i<8;i++){
                V p=v[i],a=v[(i+7)%8]-p,b=v[(i+1)%8]-p;
                // Cut back by equal distances on the adjoining faces. The
                // bisector then lies at 22.5 degrees in the section plane.
                float d=(hull==POD?.295f:.207f)*std::min(length(a),length(b));
                V u=unit(a)*d,w=unit(b)*d;
                if(!(i&1))loop[n++]=t.push(p+u*1.54f);
                if(reuse>=0){
                    int j=run.vertex+8*reuse+i;
                    t.p[j]=p+u;
                    loop[n++]=j;
                }else loop[n++]=t.push(p+u);
                loop[n++]=t.push(p+w);
                if(i&1)loop[n++]=t.push(p+w*1.54f);
            }
            center=(v[0]+v[4])*.5f;
            if(begin){
                int pole=t.push(center);
                for(int j=0;j<24;j++)triangle(pole,loop[(j+1)%24],loop[j]);
                begin=false;
            }else for(int j=0;j<24;j++){
                int k=(j+1)%24;
                triangle(previous[j],previous[k],loop[k]);
                triangle(loop[k],loop[j],previous[j]);
            }
            previous=loop;
        };
        if(run.shoulders){
            // Round the return from the sloping end into the full beam while
            // leaving the transverse bulkhead and long center panel planar.
            Section a=row(0),b=row(1),c=row(2),d=row(3);
            auto between=[](const Section &q,const Section &r,float f){
                Section t;for(int j=0;j<8;j++)t[j]=mix(q[j],r[j],f);
                return t;
            };
            float h=.27f*length(a[0]-b[0])/length(c[0]-b[0]);
            section(a,0);
            section(between(b,a,.27f),1);
            section(between(b,c,h));
            section(between(b,c,1.48f*h));
            section(between(c,b,1.48f*h));
            section(between(c,b,h));
            section(between(c,d,.27f),2);
            section(d,3);
        }else for(int y=0;y<run.rows;y++)section(row(y),y);
        int pole=t.push(center);
        for(int j=0;j<24;j++)triangle(pole,previous[j],previous[(j+1)%24]);
        assert(index==end);
    }
    stat();
}

// Additional armor & service systems conform to the actual ruled panels, including
// the corners of the loft. Keeps the same coordinate frame as the launch doors.
inline void Build::skin(int id){
 if(!rich||id>=SHARD)return;
 float step=id==GATE?10.f:id==SOUND?8.f:id==JUDGE?9.f:id==NEEDLE||id==RAZOR?55.f:id==POD?28.f:13.f;
 float mx=step*step*2.66f;
 Seed a(923104+id);
 for(int ms=0;ms<out.parts.size();ms++){
    part=ms;
    Mesh &t=m();
    size_t original=t.t.size();
    for(size_t i=0;i+1<original;i++){
        Tri f=t.t[i],g=t.t[i+1];if(f.a!=g.c||f.c!=g.a)continue;
        Paint color=t.col[i];
        i++;
        if(color.m>=GLASS||color.m==GRILLE||color.m==RADIATOR)continue;
        V p=t.p[f.a],q=t.p[f.b],b=t.p[f.c],c=t.p[g.b];
        V e=mix(q-p,b-c,.5f),l=mix(c-p,b-q,.5f);
        float W=length(e),H=length(l);
        if(W*H<mx||std::min(W,H)<step*.36f)continue;
        if(dot(unit(q-p),unit(b-c))<.69f||dot(unit(b-q),unit(c-p))<.69f)continue;
        if(std::abs(dot(unit(e),unit(l)))>.69f)continue;
        if(W<H){V tmp=p;p=q;q=b;b=c;c=tmp;swap(W,H);}
        auto sample=[=](float x,float y){return mix(mix(p,q,x),mix(c,b,x),y);};
        float edge=.015f+a.u()*.026f;
        // Fine armor subdivision. Keel-following rows have different pitch.
        int ny=std::max(1,int(H/(step*a.range(.94,1.88))));
        for(int j=0;j<ny;j++){
            int nx=std::max(1,int(W/(step*a.range(1.28,3.26))));
            float h0=mix(edge,1-edge,(j+.035f)/ny),h1=mix(edge,1-edge,(j+.965f)/ny);
            float right=edge;
            for(int n=0;n<nx;n++){
                float le=right;
                right=(n==nx-1)?1.f-edge:(1-2*edge)*(n+1+a.s()*.19f)/nx+edge;
                float w0=mix(le,right,.017f),w1=mix(le,right,.98f);
                if(a.u()<.22)continue;
                V corners[4]={sample(w0,h0),sample(w1,h0),sample(w1,h1),sample(w0,h1)};
                V dx=corners[1]-corners[0],dy=corners[3]-corners[0];
                V N=unit(cross(dx,dy)),U=unit(dx),T=unit(cross(U,N));
                float sx=length(dx),sz=length(dy);
                float e=std::min(step,std::min(sx,sz));
                int choice=a.n(21);
                float height=e*(choice<5?.035f:a.range(.005,.017));
                V d=N*height;
                int j0=t.p.size();
                for(int k=0;k<4;++k){
                    // A folded edge catches the sun along the side of the
                    // plate. Preserve the outer mounting footprint and top
                    // height so adjacent seams and attachment points stay put.
                    V inset=(k==0||k==3?U:-U)+(k<2?-T:T);
                    t.push(corners[k]-d*.13f);
                    t.push(corners[k]+d+inset*(height*.47f));
                }
                Paint face(color.m,color.v()*a.range(.79f,1.15f));
                if(choice==0||choice==1||choice==2)face=Paint(BLACK,.79);
                for(int k=0;k<4;k++){
                    int l=j0+2*k,h=j0+2*((k+1)%4);
                    t.quad(l,h,h+1,l+1,IRON);
                }
                t.quad(j0+1,j0+3,j0+5,j0+7,face);
                V ctr=sample((w0+w1)*.5f,(h0+h1)*.5f)+d;
                M orient(U,N,T);
                if(choice==0||choice==1){
                    int count=std::min(11,2+int(sx/(.54f*e)));
                    for(int r=0;r<count;r++){
                        float raise=e*a.range(.07,.18);
                        V v=ctr+U*(sx*.77f*((r+.5f)/count-.5f))+N*(.44f*raise);
                        cover(v,V(sx*.62f/count,raise,sz*a.range(.33,.79)),pick(a.u()<.5?STEEL:IRON),orient);
                        if(r%4==2)box(v+N*raise*.5f,V(sx*.38f/count,.016f*e,sz*.31f),a.u()>.84?(id>=JUDGE&&id<=RAZOR?RED:LAMP):BLACK,orient);
                    }
                }else if(choice==2){
                    int count=std::min(16,3+int(sx/(.21f*e)));
                    V dims(sx*.84f,e*.093f,sz*.83f);
                    if(id==NEEDLE&&N.y>.9f&&ctr.x<-380)gannetVent(ctr,dims,orient,count,color.m);
                    else grille(ctr,dims,orient,count,color.m);
                }else if(choice==3||choice==4){
                    V v=ctr+U*(sx*.19f);
                    cover(v,V(sx*.38f,e*.078f,sz*.84f),pick(IRON),orient);
                    for(int k=0;k<3;k++)
                        cover(v+T*((k-1)*sz*.218f)+N*(e*.055f),V(sx*.32f,e*.084f,sz*.15f),pick(k==0?STEEL:BLACK),orient);
                    cover(ctr-U*(sx*.24f),V(sx*.22f,e*.063f,sz*.74f),face,orient);
                }else if(choice<10){
                    int count=2+a.n(4);
                    for(int k=0;k<count;k++){
                        V v=ctr+U*(sx*(k*.046f-.32f))+T*(sz*.31f);
                        box(v,V(sx*.029f,e*.015f,sz*.076f),choice==5?(id>=JUDGE&&id<=RAZOR?RED:id==ARK?AMBER:QUIET):INK,orient);
                    }
                }else if(choice==11){
                    float l=sx*.63f;
                    box(ctr+T*sz*.21f,V(l,e*.01f,sz*.076f),a.u()<.2f?COPPER:BLACK,orient);
                }
            }
        }
    }
 }
 stat();
}
