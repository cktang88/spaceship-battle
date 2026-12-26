#pragma once
// The Gannet is an unmanned two-channel shear drive. Draw in actual metres.
// X toward the cutting edge. The two lateral folds carry the hot backs,
// leaving a cold central spine for the timing line. No cabin or intake.
// Design reference in design/concepts/Gannet-Shear.png.
namespace shear {
struct Yard {
    Build &b;
    bool near,mid;
    using Row=vector<V>;
    // Separate landing, tangent, bevel and closing return. A flat thrust
    // surface gets a real edge highlight at grazing incidence, even with
    // all specular textures disabled. Different coating IDs remain separate.
    void quad(V a,V c,V d,V e,Paint f){b.face(a,c,d,e,f);}
    void pair(const Row& a,const Row& c,const vector<Paint>& f,bool close=false){
        int n=a.size();assert(c.size()==a.size());
        for(int j=0;j<(close?n:n-1);j++){
            int k=(j+1)%n;
            quad(a[j],c[j],c[k],a[k],f[std::min<int>(j,f.size()-1)]);
        }
    }
    static V find(V a,V c,V d,float u){return mix(mix(a,c,u),mix(c,d,u),u);}
    // Weld neighbouring samples only along the changing curvature of a
    // return. Adjacent facet columns still have independent normals.
    void smooth(const vector<Row>& bank,const vector<Paint>& paint,bool closed=false){
        int n=bank.front().size();
        auto &mesh=b.m();
        for(int j=0;j<(closed?n:n-1);j++){
            int k=(j+1)%n;
            int u=mesh.push(bank[0][j]),v=mesh.push(bank[0][k]);
            for(size_t a=1;a<bank.size();a++){
                int t=mesh.push(bank[a][j]),w=mesh.push(bank[a][k]);
                mesh.quad(u,t,w,v,paint[std::min<int>(j,paint.size()-1)]);
                u=t;v=w;
            }
        }
    }
    void rounded(const vector<Row>& row,const vector<Paint>& paint,float bevel,bool closed=false){
        vector<Row> bank{row.front()};
        int divisions=near?9:mid?4:1;
        for(size_t j=1;j<row.size();++j){
            auto &r=row[j];
            if(!mid||j+1==row.size()){bank.push_back(r);continue;}
            Row a=r,c=r;
            for(size_t k=0;k<r.size();++k){
                V v=row[j-1][k]-r[k],w=row[j+1][k]-r[k];
                a[k]+=v*std::min(.36f,bevel/std::max(.00001f,length(v)));
                c[k]+=w*std::min(.36f,bevel/std::max(.00001f,length(w)));
            }
            bank.push_back(a);
            for(int i=1;i<=divisions;i++){
                Row cur=r;
                for(size_t k=0;k<cur.size();++k)cur[k]=find(a[k],r[k],c[k],float(i)/divisions);
                bank.push_back(cur);
            }
        }
        smooth(bank,paint,closed);
    }
    // Datum stamped on the aft coupon. Real dimensions are 286 mm
    // for the serial and 414 x 164 mm for the survey pad.
    void calibration(V o,V x,V normal,float s){
        V n=unit(normal),u=unit(x),v=unit(cross(n,u));
        if(v.z*s<0)v=-v;
        auto at=[&](float x,float y){return o+x*u+y*v+.001f*n;};
        Paint matt(FROST,.59f);
        auto l=[&](float x0,float y0,float x1,float y1){stripe(at(x0,y0),at(x1,y1),.012f,.012f,n,matt);};
        // K7 is a yard recovery class. Read from behind the foil.
        l(.143f,.01f,-.143f,.01f);l(-.039f,.02f,.143f,.184f);l(.005f,.066f,-.143f,.183f);
        l(.143f,.253f,.143f,.420f);l(.143f,.416f,-.143f,.30f);
        stripe(at(0,.568f),at(0,.982f),.082f,.082f,n,Paint(ORANGE,.7f));
        for(int i=0;i<2;i++)
            stripe(at(.098f-.2f*i,.571f),at(.098f-.2f*i,.98f),.011f,.011f,n,INK);
    }
    void cap(Row r,Paint f){
        V c=O;
        for(auto q:r)c+=q/float(r.size());
        int n=r.size();
        for(int i=0;i<n;i++)quad(r[i],r[(i+1)%n],c,c,f);
    }
    // A low superposed strip over one ruled surface. Tapered half-widths
    // and endpoints are distances along that surface, specified in metres.
    void stripe(V a,V c,float w0,float w1,V n,Paint f){
        V d=unit(c-a),l=unit(cross(n,d));
        quad(a-l*w0,c-l*w1,c+l*w1,a+l*w0,f);
    }
    void crosshair(V a,V u,V v,float r,float w,Paint mat){
        u=unit(u);v=unit(v);
        auto l=[&](V x,V y){quad(a-x*r-y*w,a+x*r-y*w,a+x*r+y*w,a-x*r+y*w,mat);};
        l(u,v);l(v,u);
    }
    // Coordinates are constrained by the aperture rectangle. The centre
    // section is continuous, including the chin. Side booms are absent.
    Row keel(float x,float hi,float floor,float z,float shoulder,float edge,float s){
        return {{x,hi,0},{x,hi-.055f*z,s*z*.475f},
                {x,mix(hi,shoulder,.48f),s*z*.672f},{x,shoulder,s*z*.924f},
                {x,edge,s*z},{x,mix(edge,floor,.52f),s*z*.951f},
                {x,floor+.17f*(hi-floor),s*z*.741f},{x,floor,s*z*.457f},{x,floor,0}};
    }
    Row rim(float s,float x,float h,float w,float clip){
        auto q=[&](float y,float z){return V(x,y-.36f,s*z);};
        return {q(h,0),q(h,.475f*w),q(h,.78f*w),q(h,w-clip),
                q(h-clip,w),q(-h+clip,w),q(-h,w-clip),q(-h,.457f*w),q(-h,0)};
    }
    Row trim(const Row& a,float x,float p){
        Row c;
        for(auto v:a)c.push_back(V(x,(v.y+.36f)*p-.36f,v.z*p));
        return c;
    }
    void spine(float s){
        Row a=keel(-18.56,2.04,-2.88,8.31,1.12,-.28,s);
        Row d=keel(18.91,.16,-.39,.323,.053,-.155,s);
        // Fibre reinforced ceramic shell. Only the optical edge, cutting
        // chine and thermal seam have a different material family.
        vector<Row> rows={a,keel(-17.72,2.39,-3.13,8.62,1.31,-.24,s),
            keel(-9.63,3.65,-4.12,6.64,1.14,-.35,s),keel(-7.45,3.77,-4.2,6.17,1.21,-.19,s),
            keel(3.36,2.56,-2.79,4.02,.91,-.04,s),
            keel(12.83,1.17,-1.24,2.01,.43,-.14,s),
            keel(16.78,.63,-.78,.91,.26,-.08,s),d};
        vector<Paint> skin={Paint(STEEL,.71),Paint(STEEL,.62),Paint(IRON,1.15),
            INK,BLACK,Paint(IRON,.89),Paint(IRON,1.15),Paint(IRON,1.38)};
        rounded(rows,skin,.165f);
        pair(d,keel(19,.117,-.344,.273,.031,-.145,s),{TITANIUM});
        Row tip=keel(19,.117,-.344,.273,.031,-.145,s);
        cap(tip,BLACK);
        Row lip=trim(a,-18.847,.956);
        Row inner=rim(s,-18.97,1.432,7.366,.396);
        rounded({a,lip,inner},{Paint(IRON,1.42),Paint(IRON,1.33),IRON,
                Paint(STEEL,.56),IRON,INK,IRON,IRON},.112f);
        if(mid){
            // Tangent edge around the top of the recess, against a 19 cm
            // undercut. The measured faces remain clear below y=.51 m.
            Row e0={{-18.792f,1.338f,0},{-18.792f,1.335f,3.55f*s},{-18.792f,1.309f,5.585f*s}};
            Row e1={{-18.905f,1.293f,0},{-18.905f,1.288f,3.537f*s},{-18.905f,1.275f,5.55f*s}};
            Row e2={{-18.932f,1.168f,0},{-18.932f,1.157f,3.511f*s},{-18.932f,1.139f,5.51f*s}};
            for(auto row:{&e0,&e1,&e2})for(V &pt:*row)pt+=V(-.065f,.158f,0);
            rounded({e0,e1,e2},{Paint(STEEL,1.05f)},.068f);
            auto cut=e2;
            for(auto &v:cut)v+=V(.211,-.056,0);
            pair(e2,cut,{BLACK});
            pair(cut,e0,{INK});
            pair({e2[2],cut[2]}, {e1[2],e0[2]}, {IRON});
        }
        Row seal=rim(s,-19,1.353,7.283,.376);
        rounded({inner,seal},{Paint(STEEL,.924f)},.043f);
        Row r1=rim(s,-18.916,1.267,7.244,.314);
        pair(seal,r1,{IRON});
        Row end=rim(s,-16.66,1.051,7.058,.179);
        pair(r1,end,{BLACK,BLACK,BLACK,INK,GRILLE,INK,BLACK,BLACK});
        // Each working plane is measured from the fitted faces at run
        // time. The rear dust collector is 786 mm inside the recess.
        Row back=end;
        for(auto &q:back)q.x+=.786f;
        pair(end,back,{SEAM});
        cap(back,SEAM);
        // Two emissive returns and guide edges bound the rectangle. Their run of BLUE
        // triangles gives the exact active field extent to the metrology
        // code. Within the plane the generated field can carry force over
        // empty space. Physical collimators are recessed *behind* the plane.
        auto plane=[&](float z0,float z1,float h0,float h1){
            quad({-16.66,h0,z0*s},{-16.66,h1,z0*s},
                 {-16.66,h1,z1*s},{-16.66,h0,z1*s},BLUE);
        };
        plane(.5f,6.75f,-1.23f,-1.158f);
        plane(.5f,6.75f,.438f,.51f);
        int cells=near?72:mid?36:12;
        for(int i=0;i<cells;i++){
            float u=.5f+i*6.25f/cells;
            // The area integral of 72 seven-millimetre guides stays
            // the same when a distant strip represents two or six.
            plane(u+.011f,u+.011f+.504f/cells,-.935f,.126f);
        }
        if(mid){
            float step=6.25f/cells;
            for(int i=0;i<cells;i++){
                float z0=.5f+step*i,z1=z0+step;
                // Behind the plane a refractory anode, a deep slit and
                // a projecting guide tongue flanked by cooled returns.
                auto wall=[&](float z,float x,float zl,float xl,float h0,float h1,Paint mat){
                    quad(V(x,h0,z*s),V(x,h1,z*s),V(xl,h1,zl*s),V(xl,h0,zl*s),mat);
                };
                wall(z0,-16.651f,z0+.007f,-16.657f,-1.156f,.436f,IRON);
                wall(z0+.007f,-16.657f,z0+.011f,-16.659f,-1.155f,.435f,Paint(STEEL,1.24f));
                wall(z0+.019f,-16.655f,z1-.025f,-16.081f,-1.158f,.438f,Paint(BLACK,.71f));
                wall(z1-.003f,-16.21f,z1,-16.651f,-1.158f,.438f,INK);
                if(near){
                    float dz=.037f;
                    wall(z0+.007f,-16.656f,z0+.007f+dz,-16.435f,-1.138f,-.932f,GRILLE);
                    wall(z0+.007f,-16.656f,z0+.007f+dz,-16.435f,.127f,.424f,GRILLE);
                    for(float y:{-.91f,.128f})
                        b.rod(V(-16.649,y,s*(z0+.008f)),V(-16.649,y,s*(z1-.008f)),.007,IRON,10);
                }
            }
        }
        // Bifurcated septum and its two abrasion rails.
        auto sep=[&](float x,float h,float w){
            return Row{{x,h-.36f,0},{x,h-.36f,s*w},{x,-h-.36f,s*w},{x,-h-.36f,0}};
        };
        Row c=sep(-18.942,1.36,.075);
        pair(c,sep(-18.736,1.32,.146),{INK,STEEL,INK});
        pair(sep(-18.736,1.32,.146),sep(-16.64,1.116,.499),{BLACK});
        cap(c,STEEL);
        if(!mid)return;
        for(float d0:{-1.f,1.f}){
            // Cooler lips and vanes back the floor and roof outside the
            // guaranteed 6.25 x 1.74 m clear field. They turn away from
            // the active rectangle to eliminate clipping in a side view.
            for(int i=0;i<(near?72:18);i++){
                float dz=6.25f/(near?72:18);
                float z=.5f+(i+.5f)*dz;
                auto rib=[&](float x,float h,float lower,float a,float w){
                    V p(x,h*d0-.36f,s*(z+a)),v=Z*w,u=Y*(d0*lower);
                    return Row{p-v,p+v,p+v+u,p-v+u};
                };
                Row top=rib(-16.664,.923,.16,0,dz*.31f);
                Row belt=rib(-17.067,.992,.145,.012,dz*.19f);
                Row tip=rib(-18.24,1.174,.10,.071,dz*.053f);
                vector<Paint> col={Paint(STEEL,.95f-.11f*(i%4==0)),INK,BLACK,IRON};
                pair(top,belt,col,true);pair(belt,tip,col,true);cap(tip,IRON);
                if(near){
                    Row edge=rib(-17.068,.991,.012,.012,dz*.188f);
                    pair(edge,rib(-17.119,1.000,.018,.015,dz*.169f),{TITANIUM,IRON,INK,IRON},true);
                }
            }
        }
        if(!near)return;
        for(int i=0;i<5;i++){
            Row q=rim(s,-18.80f+.407f*i,1.246f-.038f*i,7.223f-.033f*i,.298f-.019f*i);
            Row r=q;
            for(auto &v:r)v.x+=.056f;
            pair(q,r,{GRILLE,INK,INK,BLACK,GRILLE,INK,IRON});
            auto es=q;
            for(auto &v:es)v.x+=.006f;
            pair(q,es,{STEEL});
        }
    }
    struct Edge{float x,y,h,in,knee,outer,bend;};
    Row foil(Edge e,float s){
        auto pt=[&](float y,float z){return V(e.x,e.y+y,z*s);};
        const float outer=e.outer;
        const float shoe=mix(e.in,e.knee,.57f);
        float h=e.h;
        return {pt(.18f*h,e.in),pt(.91f*h,shoe-.08f),pt(h,shoe),
                pt(1.12f*h,e.knee),pt(e.bend+.16f*h,outer-.177f),
                pt(e.bend+.119f*h,outer-.058f),pt(e.bend,outer),
                pt(e.bend-.147f*h,outer-.095f),pt(-.771f*h,e.knee),
                pt(-.96f*h,shoe),pt(-.16f*h,e.in)};
    }
    void fold(float s){
        // The hinge centre is along the kink. Both sides descend 0.7 m.
        const Edge table[]={
            {-18.37,-.29,.55,7.36,9.60,13,-.64},
            {-17.11,-.14,.92,7.54,9.77,12.967,-.76},
            {-13.47,-.22,1.25,6.61,9.19,12.07,-.51},
            {-8.31,-.3,1.55,5.12,7.932,10.74,-.28},
            {.23,-.17,1.36,3.84,6.11,8.02,-.172},
            {5.65,-.112,.918,2.89,4.615,6.161,-.092},
            {11.44,-.13,.575,1.89,2.88,3.864,-.03},
            {16.71,-.074,.306,.678,1.015,1.448,-.07},
            {18.83,-.051,.073,.126,.217,.445,-.008}};
        vector<Row> rows;
        for(auto &e:table)rows.push_back(foil(e,s));
        vector<Paint> material={INK,IRON,Paint(STEEL,.62),Paint(IRON,1.26),INK,
            Paint(STEEL,.74),IRON,Paint(INK,.891),Paint(BLACK,1.51),BLACK,SEAM};
        for(int i=0;i<8;++i){
            auto p=material;
            if(i==0){p[2]=IRON;p[3]=IRON;}
            if(i==3||i==4){p[3]=Paint(CHAR,.89);p[7]=Paint(RADIATOR,.55);}
            if(i==5){p[3]=Paint(BLACK,.92);p[7]=Paint(RADIATOR,.52);}
            if(i==7){p[2]=INK;p[3]=IRON;p[4]=STEEL;}
            pair(rows[i],rows[i+1],p,true);
        }
        cap(rows.front(),IRON);cap(rows.back(),BLACK);
        if(!mid)return;
        // Conjugate tips protect the two independent feed circuits. At a
        // distance their silhouette is one fine step, never a picket fence.
        int teeth=near?36:16;
        for(int i=0;i<teeth;i++){
            auto edge=[&](float u,float d,float x){
                V o=mix(rows[0][3],rows[0][4],u);o.y-=d;
                o.x-=x;
                return o;
            };
            float a0=i/float(teeth),c0=(i+1)/float(teeth);
            auto section=[&](float y){
                float h=.028f+.016f*(i%6==2);
                return Row{edge(a0,y,-.14f),edge(a0,y,.061f),edge(mix(a0,c0,.612f),y,.178f+h),
                       edge(c0,y,.061f),edge(c0,y,-.14f)};
            };
            auto upper=section(.031f),lower=section(.102f);
            pair(upper,lower,{BLACK,Paint(STEEL,.75),IRON,BLACK,SEAM},true);
            cap(upper,IRON);cap(lower,BLACK);
        }
        // Align in the actual triangulated wing plane. Optical cross marks
        // locate the two thermal coupons for non-contact yard inspection.
        // A--C is the actual quad diagonal. Place the inks on A-C-D.
        // The opposite skew triangle A-B-D is not part of the surface.
        V a=rows[2][3],r=rows[2][4],q=rows[3][4];
        V n=unit(cross(r-a,q-r));
        if(n.y<0)n=-n;
        V k=unit(q-r),d=unit(cross(n,k));
        V mark=a+(r-a)*.538f+(q-r)*.21f+n*.001f;
        crosshair(mark,k,d,.225f,.013f,Paint(FROST,.69f));
        V o=rows[1][3],x=rows[2][4]-rows[1][4],z=rows[1][4]-o;
        V mil=unit(cross(x,z));if(mil.y<0)mil=-mil;
        calibration(o+x*.16f+z*.30f,x,mil,s);
        if(!near)return;
        // Two separate drop hinges. No raised detail on the working carbon.
        for(int j=2;j<=5;j++){
            V c=rows[j][3],f=rows[j+1][3];
            V y=unit(f-c);
            V v=unit(rows[j][4]-c);
            V n=unit(cross(y,v));
            if(n.y<0)n=-n;
            stripe(c+n*.006f,f+n*.006f,.028f,.026f,n,BLACK);
            for(int i=0;i<2;i++){
                V center=mix(c,f,.22f+.592f*i);
                M R=orient(y,n);
                for(int e=0;e<11;e++){
                    V p=center+y*(.065f*(e-5))+.035f*n;
                    b.cyl(p,.046,.057,e%2?INK:IRON,R,26);
                    b.ring(p-y*.022f,.047,.006,.005,STEEL,R,30);
                }
                b.cyl(center+n*.035f,.032,.786,STEEL,R,28);
                for(float t:{-1.f,1.f}){
                    V c=center+y*(.36f*t)+n*.035f;
                    b.ring(c,.056,.011,.058,INK,R,32);
                    b.ring(c+y*.032f*t,.052,.009,.007,TITANIUM,R,32);
                    b.cyl(c+y*.038f*t,.035,.011,IRON,R,24);
                    V post=c+y*.078f*t;
                    b.rod(post-n*.13f,post+n*.012f,.052,INK,30);
                    b.rod(post+n*.011f,post+n*.019f,.027,STEEL,22);
                    b.rod(c,post,.034,GRILLE,18);
                }
            }
        }
        for(int j=3;j<=5;j++){
            V k=rows[j][4],f=rows[j+1][4],c=rows[j][3];
            V ax=unit(f-k),n=unit(cross(c-k,ax));
            if(n.y<0)n=-n;
            V in=unit(cross(n,ax));if(dot(in,c-k)<0)in=-in;
            for(int i=0;i<3;i++){
                V q=.018f*n+(.019f+.031f*i)*in;
                stripe(k+q,f+q,.007,.007,n,i==0?IRON:GRILLE);
            }
        }
    }
    void chine(float s){
        // Vertical stereo baseline. The narrow cap at each end determines
        // the 9 m packed height. Aft tips separate from the drive recess.
        auto crest=[&](float x,float a,float y,float w){
            return Row{{x,y,0},{x,y-.04f,w*.54f*s},{x,y-.119f,w*.74f*s},
                    {x,a+.15f,w*s},{x,a-.23f,w*s},{x,a-.23f,0}};
        };
        auto shoe=[&](float x,float h,float z,float a){
            return Row{{x,h,0},{x,h+.064f,z*.35f*s},{x,h+.29f,z*.77f*s},{x,a,z*s},{x,a+.18f,0}};
        };
        vector<Row> a{crest(-18.163,1.98,2.13,2.681),crest(-14.26,2.871,3.44,3.28),
            crest(-8.84,3.356,4.427,3.51),crest(-6.84,3.31,4.50,3.32),
            crest(-.51,2.53,3.32,2.54),crest(5.44,2.025,2.641,1.675),
            crest(14.033,.746,1.053,.692),crest(17.56,.23,.335,.292)};
        vector<Row> c{shoe(-15.03,-3.545,1.12,-3.01),shoe(-8.9,-4.408,1.84,-3.46),
            shoe(-7.22,-4.5,1.932,-3.75),shoe(1.25,-3.332,1.45,-2.7),
            shoe(9.28,-2.064,.721,-1.512),shoe(16.031,-.944,.418,-.73)};
        for(size_t j=0;j+1<a.size();++j)
            pair(a[j],a[j+1],{j==2?Paint(STEEL,.6f):Paint(STEEL,.71f),Paint(STEEL,.865),j==4?GLASS:IRON,SEAM,IRON});
        for(size_t j=0;j+1<c.size();++j)
            pair(c[j],c[j+1],{j==1?GLASS:IRON,Paint(STEEL,.78),INK,BLACK});
        for(auto r:{a.front(),a.back(),c.front(),c.back()})cap(r,INK);
        if(!mid)return;
        for(int j:{2,4,5}){
            V l=a[j][2],r=a[j+1][2],w=a[j][3],q=a[j+1][3];
            // Sealed frame around the optical path, two coating bands.
            V n=unit(cross(r-l,w-l));if(n.z*s<0)n=-n;
            V along=unit(r-l);
            float dx=length(r-l);
            for(float side:{-1.f,1.f}){
                float u=.5f+side*(.5f-.07f/dx);
                V t=mix(l,r,u),v=mix(w,q,u);
                stripe(t+n*.014f,v+n*.014f,.023f,.031f,n,STEEL);
            }
            stripe(l+.024f*n,r+.024f*n,.018f,.013f,n,BLACK);
            if(near){
                stripe(l+.028f*n,r+.028f*n,.006f,.006f,n,TITANIUM);
                for(int i=0;i<3;i++){
                    V c=mix(w,l,.22f+.21f*i)+n*.019f;
                    stripe(c,c+along*.065f,.011,.011,n,FROST);
                }
            }
        }
    }
    void run(){
        b.stat();
        for(float s:{-1.f,1.f}){spine(s);fold(s);chine(s);}
    }
};
}
inline void Build::wedge(){shear::Yard{*this,rich,fine}.run();}
