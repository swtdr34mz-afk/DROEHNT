"""The panel: a double flute of cherry wood, seen from very near, on dark tooled leather. Every knob sits on a slice of a branch; one of its rings was let in with
   turquoise resin and glows as far as the knob is turned. The leather is tooled with the rings a drone would draw into sand.
   python3 scene.py OUTDIR PERCENT SAMPLES WHAT [x y w h [suffix]]     WHAT: look (with values and pointers), panel (nothing lit, no pointers), lit (the same with everything alight);
   with -bass the walnut flute with golden blocks. The plugin cuts its lights out of `lit` and turns grain and pointer itself (assets.py, jobs.txt)   1 unit = 100 panel units, camera high above, tilted a little"""
import sys,os; sys.path.insert(0,os.path.dirname(os.path.abspath(__file__)))
import numpy as np, common as C, maps as Q, cv2; from common import *
out,pct,spp,what=sys.argv[1],int(sys.argv[2]),int(sys.argv[3]),sys.argv[4]; os.makedirs(out,exist_ok=True); BASS='bass' in what; LOOK='look' in what; EM=0. if 'panel' in what else 1.; fine=pct>70; pi=math.pi; st=Q.st
s=C.reset(8); s.view_settings.view_transform='Raw'; s.view_settings.look='None'; TILT=math.radians(13); DIST=34.
def U(px,py,z=0.):
    a,b=(px-750)/(100*DIST),(480-py)/(100*DIST); ct,st_=math.cos(TILT),math.sin(TILT); d=(a,st_+b*ct,-ct+b*st_); t=(z-ct*DIST)/d[2]; return a*t,-st_*DIST+d[1]*t
# ---------------------------------------------------------------- places, also read by draft.py
KX=[588+159*i for i in range(6)]; KY=(560,784); VAL=[.40,.50,.52,.50,.0,.72, .42,.55,.50,.30,.34,.66]; BIG=(210,664); BIGV=.62; SW=(741,860,1029); DSW=(50,292); DY=474; TY=905; FY=240; MED=622; HOLES=(806,884,962,1076,1154,1232); HY=.72; BLOCK=112; HW,HH=1.48,1.30; MR=1.24; HEAD=59
if not LOOK: VAL=[EM]*12; BIGV=EM
RS,RB=.715,1.66; GS,GB=.49,1.185      # the slices, and the rings of resin in them
# ---------------------------------------------------------------- materials with short names
class M:
    def __init__(m,name): m.m=bpy.data.materials.new(name); m.m.use_nodes=True; m.nt=m.m.node_tree; m.b=m.nt.nodes['Principled BSDF']
    def n(m,k,**v):
        q=m.nt.nodes.new('ShaderNode'+k)
        for a,x in v.items(): setattr(q,a,x)
        return q
    def L(m,a,b): m.nt.links.new(a,b)
    def put(m,sock,v): (m.L(v,sock) if hasattr(v,'node') else setattr(sock,'default_value',(*v,1) if isinstance(v,tuple) and len(v)==3 and sock.type=='RGBA' else v))
    def set(m,**v):
        for a,x in v.items(): m.put(m.b.inputs[a.replace('_',' ')],x)
        return m
    def at(m,name): q=m.n('Attribute'); q.attribute_name=name; return q.outputs['Fac']
    def op(m,o,a,b=0.): q=m.n('Math',operation=o); m.put(q.inputs[0],a); m.put(q.inputs[1],b); return q.outputs[0]
    def rng(m,v,a,b,c=0.,d=1.): q=m.n('MapRange'); m.put(q.inputs[0],v); [m.put(q.inputs[i+1],x) for i,x in enumerate((a,b,c,d))]; return q.outputs[0]
    def mix(m,f,a,b,mode='MIX'): q=m.n('Mix',data_type='RGBA',blend_type=mode); m.put(q.inputs[0],f); m.put(q.inputs[6],a); m.put(q.inputs[7],b); return q.outputs[2]
    def noise(m,scale,stretch=(1,1,1),det=6,ro=.6,dist=0.,vec=None):
        mp=m.n('Mapping'); mp.inputs['Scale'].default_value=stretch; m.L(vec or m.n('TexCoord').outputs['Object'],mp.inputs[0]); q=m.n('TexNoise'); q.inputs['Scale'].default_value=scale; q.inputs['Detail'].default_value=det; q.inputs['Roughness'].default_value=ro; q.inputs['Distortion'].default_value=dist; m.L(mp.outputs[0],q.inputs['Vector']); return q.outputs['Fac']
    def cells(m,scale,feature='DISTANCE_TO_EDGE',vec=None): q=m.n('TexVoronoi',feature=feature); q.inputs['Scale'].default_value=scale; m.L(vec or m.n('TexCoord').outputs['Object'],q.inputs['Vector']); return q.outputs['Distance']
    def bump(m,h,k=.3,d=.02,normal=None): q=m.n('Bump'); q.inputs['Strength'].default_value=k; q.inputs['Distance'].default_value=d; m.L(h,q.inputs['Height']); (m.L(normal,q.inputs['Normal']) if normal else None); return q.outputs[0]
    def ramp(m,f,cols): q=m.n('ValToRGB'); e=q.color_ramp.elements; e[0].position,e[0].color=cols[0][0],(*cols[0][1],1); e[1].position,e[1].color=cols[-1][0],(*cols[-1][1],1); [setattr(e.new(p),'color',(*c,1)) for p,c in cols[1:-1]]; m.L(f,q.inputs[0]); return q.outputs[0]
    def uv(m):
        if not hasattr(m,'_uv'): v=m.n('CombineXYZ'); m.L(m.at('cu'),v.inputs[0]); m.L(m.at('cv'),v.inputs[1]); m._uv=v.outputs[0]
        return m._uv
    def picture(m,A,colour=False):      # A: rows x columns x 3, first row = cv 1. -> colour, (r, g, b)
        A=np.clip(A,0,1); B=(np.where(A<=.0031308,A*12.92,1.055*A**(1/2.4)-.055) if colour else A)*255; f='/tmp/dr_%d_%d.png'%(os.getpid(),len(bpy.data.images)); cv2.imwrite(f,(B[...,::-1]+.5).astype('u1'),[cv2.IMWRITE_PNG_COMPRESSION,1]); im=bpy.data.images.load(f); im.colorspace_settings.name='sRGB' if colour else 'Non-Color'; im.pack(); os.remove(f)
        t=m.n('TexImage',image=im,extension='EXTEND',interpolation='Cubic' if not colour else 'Linear'); m.L(m.uv(),t.inputs[0]); sp=m.n('SeparateColor'); m.L(t.outputs[0],sp.inputs[0]); return t.outputs[0],sp.outputs
def attr(me,name,v): a=me.attributes.new(name,'FLOAT','POINT'); a.data.foreach_set('value',np.asarray(v,'f4').ravel())
def put(me,name,par=None,loc=(0,0,0),rot=(0,0,0),scale=1.): o=bpy.data.objects.new(name,me); s.collection.objects.link(o); o.location=loc; o.rotation_euler=rot; o.scale=(scale,)*3; o.parent=par; return o
def grid(V,m,name,wrap=False,smooth=True,keep=None,par=None,**at):      # V: rows x columns x 3
    ny,nx=V.shape[:2]; me=bpy.data.meshes.new(name); c=np.arange(nx if wrap else nx-1); i=(np.arange(ny-1)[:,None]*nx+c).ravel(); j=(np.arange(ny-1)[:,None]*nx+(c+1)%nx).ravel(); q=np.stack([i,j,j+nx,i+nx],1)
    if keep is not None: q=q[keep.ravel()[q].all(1)]
    me.vertices.add(ny*nx); me.vertices.foreach_set('co',V.reshape(-1).astype('f4')); me.loops.add(q.size); me.loops.foreach_set('vertex_index',q.ravel().astype('i4')); me.polygons.add(len(q)); me.polygons.foreach_set('loop_start',np.arange(0,q.size,4,dtype='i4')); me.update(); me.polygons.foreach_set('use_smooth',np.full(len(q),smooth)); me.materials.append(m.m if isinstance(m,M) else m)
    for k,v in at.items(): attr(me,k,v)
    return put(me,name,par)
def flat(outlines,h,bev,m,name,par=None,seg=3):      # a sheet with holes, h thick, its edges rounded; lies in x,y around z 0
    cu=bpy.data.curves.new(name,'CURVE'); cu.dimensions='2D'; cu.fill_mode='BOTH'; cu.extrude=max(0,h/2-bev); cu.bevel_depth=bev; cu.bevel_resolution=seg; cu.offset=-bev
    for P in outlines: sp=cu.splines.new('POLY'); sp.points.add(len(P)-1); sp.points.foreach_set('co',np.concatenate([np.asarray(P,'f4'),np.zeros((len(P),1)),np.ones((len(P),1))],1).astype('f4').ravel()); sp.use_cyclic_u=True
    o=bpy.data.objects.new(name,cu); s.collection.objects.link(o); dg=bpy.context.evaluated_depsgraph_get(); me=bpy.data.meshes.new_from_object(o.evaluated_get(dg)); bpy.data.objects.remove(o); me.materials.clear(); me.materials.append(m.m if isinstance(m,M) else m)
    for p in me.polygons: p.use_smooth=True
    me.set_sharp_from_angle(angle=math.radians(35)); return put(me,name,par)
circle=lambda cx,cy,rx,ry,n=96:[(cx+rx*math.cos(2*pi*i/n),cy+ry*math.sin(2*pi*i/n)) for i in range(n)]
def rrect(x0,y0,x1,y1,r,n=8): return [(cx+r*math.cos(a),cy+r*math.sin(a)) for cx,cy,q in ((x1-r,y1-r,0),(x0+r,y1-r,1),(x0+r,y0+r,2),(x1-r,y0+r,3)) for a in [(q+i/n)*pi/2 for i in range(n+1)]]
RES=(.004,.50,.42); RESD=(.0018,.046,.045); BR=(1.,.66,.27)
BRASS=M('brass'); BRASS.set(Base_Color=BRASS.mix(BRASS.rng(BRASS.noise(3.,det=7,ro=.7),.45,.75,0,.75),BR,(.42,.20,.065)),Metallic=1.,Roughness=BRASS.rng(BRASS.noise(9,det=6),.3,.7,.16,.36),Normal=BRASS.bump(BRASS.noise(60,(1,12,1),det=3),.06,.003))
# ---------------------------------------------------------------- the leather
SL=[(*BIG,RB)]+[(KX[i%6],KY[i//6],RS) for i in range(12)]; LAB=[(x,y-96,.66) for x,y,_ in SL[1:]]+[(BIG[0],DY,1.9),(BIG[0],TY,1.75),(735,TY,2.3),(1220,TY,2.3)]
def leather():
    ppu=200; x0,x1,y0,y1=-8.4,8.4,-5.7,5.7; w,h=int((x1-x0)*ppu),int((y1-y0)*ppu); X,Y=np.meshgrid(np.linspace(x0,x1,w,dtype='f4'),np.linspace(y1,y0,h,dtype='f4')); z=np.zeros_like(X); hollow=np.zeros_like(X)
    wob=Q.field(X.shape,1.6*ppu,1.6*ppu,2,2)*.022
    for px,py,R in SL: a,b=U(px,py,0); d=np.hypot(X-a,Y-b)+wob-R; big=R>1; z+=np.exp(-np.clip(d,0,9)/(1.05 if big else .34))*np.cos(2*pi*(d+.02)/(.215 if big else .172))*st(-.1,.02,d)*(1.15 if big else 1.)
    calm=np.ones_like(X)
    for px,py,q in LAB: a,b=U(px,py,0); calm*=1-.86*st(1.25,.75,np.hypot((X-a)/q,(Y-b)/.17))
    top=U(750,100)[1]; calm*=st(top+.12,top-.25,Y); z=np.tanh(z*1.1)*calm; pit=np.zeros_like(X)
    for i,(p,q) in enumerate((((19,17),(1481,17)),((19,943),(1481,943)),((19,17),(19,943)),((1481,17),(1481,943)))): (ax,ay),(bx,by)=U(*p),U(*q); d=np.abs(X-ax) if i>1 else np.abs(Y-ay); ins=(Y<U(0,17)[1]+.02)&(Y>U(0,943)[1]-.02) if i>1 else (X>U(19,17)[0]-.02)&(X<U(1481,17)[0]+.02); hollow=np.maximum(hollow,np.exp(-(d/.040)**2)*ins)
    sc=Q.lines(X.shape,230,.55*ppu,5,1.2,1)**2; dust=np.zeros_like(X); r=np.random.default_rng(4)
    for i in range(2600): cv2.circle(dust,(int(r.uniform(0,w)*8),int(r.uniform(0,h)*8)),int(8*r.uniform(.3,1.0)),float(r.uniform(.15,1)),-1,cv2.LINE_AA,3)
    cloud=Q.field(X.shape,2.2*ppu,1.7*ppu,9,5)*.16+.5; m=M('leather'); _,a=m.picture(np.stack([.5+.30*z-.38*hollow,cloud,np.clip(sc*.8+dust*.7,0,1)],-1)); H,CL,US=a[0],a[1],a[2]
    worn=m.op('MULTIPLY',m.rng(H,.56,.80),m.rng(CL,.35,.7,.25,1.)); base=m.mix(m.rng(CL,.25,.75),(.0045,.0150,.0190),(.0095,.0300,.0355)); base=m.mix(m.op('MULTIPLY',worn,.75),base,(.034,.060,.062)); base=m.mix(m.rng(H,.42,.20),base,(.0022,.0036,.0046)); base=m.mix(m.op('MULTIPLY',US,.55),base,(.11,.115,.11))
    g=m.op('ADD',m.op('MULTIPLY',m.op('POWER',m.cells(17.),.5),.55),m.op('MULTIPLY',m.op('POWER',m.cells(41.),.5),.30)); n=m.bump(g,.42,.018); n=m.bump(H,1.,.105,n)
    m.set(Base_Color=base,Roughness=m.op('ADD',m.rng(CL,.3,.7,.44,.60),m.op('MULTIPLY',worn,-.10)),Normal=n,Specular_IOR_Level=.55); gx,gy=np.meshgrid(np.linspace(x0,x1,60),np.linspace(y1,y0,40)); grid(np.stack([gx,gy,0*gx],-1)[::-1],m,'leather',cu=((gx-x0)/(x1-x0))[::-1],cv=((gy-y0)/(y1-y0))[::-1])
leather()
def stitches():
    t=M('thread'); t.set(Base_Color=t.ramp(t.noise(3),[(.3,(.30,.24,.15)),(.7,(.46,.39,.27))]),Roughness=.7,Sheen_Weight=.4,Normal=t.bump(t.op('SINE',t.op('ADD',t.op('MULTIPLY',t.at('gx'),230.),t.op('MULTIPLY',t.at('gy'),6.))),.8,.012)); r=np.random.default_rng(7); a=np.linspace(0,2*pi,10,endpoint=False); u=np.linspace(-1,1,17); P=[]
    for p,q,n in (((19,17),(1481,17),73),((1481,17),(1481,943),46),((1481,943),(19,943),73),((19,943),(19,17),46)):
        for i in range(n): f=(i+.5)/n; P.append((p[0]+(q[0]-p[0])*f,p[1]+(q[1]-p[1])*f,math.atan2(-(q[1]-p[1]),q[0]-p[0])))
    L_=.074; w=.0165; prof=np.sqrt(np.clip(1-np.abs(u)**3,0,1)); V=np.stack([np.repeat(u[:,None]*L_,10,1),w*prof[:,None]*np.cos(a)[None],.004+w*prof[:,None]*np.sin(a)[None]-.012*(u**2)[:,None]],-1); o=grid(V,t,'stitch',True,gx=np.repeat(u[:,None]*L_,10,1),gy=np.repeat(a[None],17,0)); me=o.data; bpy.data.objects.remove(o)
    for px,py,b in P: x,y=U(px,py); put(me,'stitch',None,(x+r.normal(0,.002),y+r.normal(0,.002),.0),(0,0,b+.10+r.normal(0,.03)))
stitches()
# ---------------------------------------------------------------- the flute
FX=bpy.data.objects.new('flute',None); s.collection.objects.link(FX); FX.location=(0,U(0,FY,HH)[1],0); FX.rotation_euler=(0,0,math.radians(.0)); fx=lambda px,z=HH:U(px,FY,z)[0]; KIND='walnut' if BASS else 'cherry'; KS=1.12; XE=fx(1326)+HH*KS; xe=lambda z:XE-z*KS; mx=fx(MED); hx=[fx(p) for p in HOLES]; HR=.165 if not BASS else .19; bx=fx(BLOCK); BY=.70; SH=(2.20,2.56,.23)      # the sound hole: from, to, half width
def section(n):
    t=np.linspace(-pi/2,3*pi/2,20001); e=2/4.6; y=HW*np.sign(np.cos(t))*np.abs(np.cos(t))**e; z=HH/2+HH/2*np.sign(np.sin(t))*np.abs(np.sin(t))**e; d=np.concatenate([[0],np.cumsum(np.hypot(np.diff(y),np.diff(z)))]); u=np.linspace(0,d[-1],n); return np.interp(u,d,y),np.interp(u,d,z),u/d[-1],d[-1]
def body():
    ppu=230 if fine else 150; X0,X1=-8.6,XE+.05; y,z,v,per=section(int(ppu*8)); x=np.linspace(X0,X1,int((X1-X0)*ppu),dtype='f4'); X,Y=np.meshgrid(x,y.astype('f4')); Z=np.repeat(z[:,None].astype('f4'),len(x),1); c,h,ro=Q.board(X,Y,Z,KIND,3 if not BASS else 4,ppu); T=Z>HH*.6
    if BASS: c=c*1.45*np.array([1.,.86,.80],'f4')
    # burnt in: what two sounding pipes do to each other
    d=np.hypot(X-mx,Y); w=Q.waves(X,Y,((mx,BY,1.),(mx,-BY,1.)),.185); fade=st(MR+.10,MR+.16,d)*np.exp(-np.clip(d-MR,0,9)/1.15)*st(1.36,1.22,np.abs(Y))*T*st(bx+2.98,bx+3.10,X); 
    for q in hx: fade=fade*st(HR+.10,HR+.22,np.hypot(X-q,Y+HY))
    burn=st(.62,1.25,w+.10*Q.field(X.shape,.1*ppu,.1*ppu,33,2))*st(.03,.30,fade)*(.55+.45*st(.1,.6,fade)); edge=np.zeros_like(X)
    for q in hx: e=np.hypot(X-q,Y+HY)-HR; edge=np.maximum(edge,T*(.9*np.exp(-np.clip(e,0,9)/.030)+.22*np.exp(-np.clip(e,0,9)/.12)))
    # a band of the other wood with a thread of brass on both sides
    b0,b1=XE-HH*KS-.62-.0,XE-HH*KS-.36; band=st(b0-.004,b0+.004,X)*st(b1+.004,b1-.004,X); c2,h2,r2=Q.board(X,Y,Z,'walnut' if not BASS else 'cherry',8,ppu); c=Q.lerp(c,c2[...]*1.0,band); h=h*(1-band)+h2*band; lin=np.maximum(np.exp(-((X-b0)/.022)**4),np.exp(-((X-b1)/.022)**4)); ring=np.exp(-((d-(MR+.012))/.05)**2)*T*.8
    c=Q.lerp(c,(.0060,.0022,.0012),np.clip(np.maximum(np.maximum(burn*.93,edge),ring),0,1)); h=h-.30*burn; h=h*(1-lin)+.55*lin; X_=[(X-X0)/(X1-X0),v]
    m=M('body'); col,_=m.picture(c[::-1],True); _,a=m.picture(np.stack([h,ro,lin],-1)[::-1]); _,g=m.picture(np.stack([st(1.05,1.95,w)*fade,burn,edge],-1)[::-1]); sm=m.noise(1.4,det=7,ro=.66); base=m.mix(a[2],col,BR); lum=m.op('MULTIPLY',g[0],1.35)
    m.set(Base_Color=base,Metallic=a[2],Roughness=m.rng(a[1],.2,.9,.30,.52),Normal=m.bump(a[0],.60,.034),Coat_Weight=m.op('SUBTRACT',.62,m.op('MULTIPLY',g[1],.45)),Coat_Roughness=m.rng(sm,.35,.68,.09,.24),Coat_Normal=m.bump(m.op('ADD',m.op('MULTIPLY',a[0],.5),m.op('MULTIPLY',m.noise(.9,det=2),.5)),.16,.03),Emission_Color=RES,Emission_Strength=m.op('MULTIPLY',m.op('POWER',lum,1.7),1.15*EM))
    nx,na=(2600,760) if fine else (1500,460); y,z,v,_=section(na); u=np.linspace(0,1,nx); ends=xe(z); XX=X0+u[None]*(ends[:,None]-X0); YY=np.repeat(y[:,None],nx,1); ZZ=np.repeat(z[:,None],nx,1); keep=np.ones_like(XX,bool); up=ZZ>HH*.7
    for q in hx: keep&=~((np.hypot(XX-q,YY+HY)<HR+.004)&up)
    for k in (-1,1): keep&=~((XX>bx+SH[0]-.03)&(XX<bx+SH[1]+.03)&(np.abs(YY-k*BY)<SH[2]+.03)&up)
    A=dict(cu=(XX-X0)/(X1-X0),cv=np.repeat(v[:,None],nx,1)); grid(np.stack([XX,YY,ZZ],-1),m,'body',keep=keep,par=FX,**A)
    it=np.argsort(y[z>HH*.6]); vt=lambda yy:np.interp(yy,y[z>HH*.6][it],v[z>HH*.6][it]); zt=lambda yy:np.interp(yy,y[z>HH*.6][it],z[z>HH*.6][it])
    a_=np.linspace(0,2*pi,140,endpoint=False); wl=M('well'); wl.set(Base_Color=(.012,.0045,.0022),Roughness=.6,Emission_Color=RES,Emission_Strength=wl.op('MULTIPLY',wl.at('gl'),wl.rng(wl.noise(6,det=3),.3,.7,.45*EM,1.0*EM)))
    for j,q in enumerate(hx):      # the finger holes: burnt through, the edge worn round
        rows=[]; 
        for rr,dz in ((HR+.050,.0012),(HR+.034,.0012),(HR+.020,-.004),(HR+.008,-.014),(HR,-.030),(HR-.004,-.06)): xx,yy=q+rr*np.cos(a_),-HY+rr*np.sin(a_); rows.append(np.stack([xx,yy,zt(yy)+dz],-1))
        V=np.array(rows)[::-1]; grid(V,m,'lip',True,par=FX,cu=(V[...,0]-X0)/(X1-X0),cv=vt(V[...,1])); on=(j<(3 if BASS else 4)) or not LOOK; g_=[0,.05,.16,.34,1.5]; V=np.array([np.stack([q+rr*np.cos(a_),-HY+rr*np.sin(a_),np.full_like(a_,HH+dz)],-1) for rr,dz in ((HR-.004,-.055),(HR-.005,-.12),(HR-.005,-.19),(HR-.02,-.20),(.001,-.202))])[::-1]; grid(V,wl,'well',True,par=FX,gl=np.repeat(np.array(g_)[::-1][:,None],140,1)*(1. if on else .0)*(.7+.3*np.sin(a_+2))[None])
    # the slanted end with its two bores
    L_=math.hypot(HH*KS,HH); f=L_/HH; oy,oz,_,_=section(220); eg=M('endgrain'); zz_=np.linspace(HH,0,int(HH*420),dtype='f4'); yy_=np.linspace(-HW,HW,int(2*HW*420),dtype='f4'); eY,eZ=np.meshgrid(yy_,zz_); w0=Q.field(eY.shape,170,170,71,3); eR=np.hypot(eY-.55,eZ+.62)+.022*w0; eP=eR*6.2; fr=eP-np.floor(eP); own=np.sin(np.floor(eP)*12.9898)*43758.5453; own=own-np.floor(own); ta=np.arctan2(eY-.55,eZ+.62); ray=Q.field((8,1400),4,3,72,3)[3]; ray=np.interp(ta,np.linspace(-1.6,1.6,1400),ray); dots=np.clip(Q.field(eY.shape,3.2,3.2,73,2)-.9,0,1); tt=np.clip(.66-.46*fr**2.4*(1-st(.90,1,fr))*(.4+.6*own)+.05*ray+.05*w0-.40*dots,0,1); ec=Q.ramp(tt,Q.KINDS[KIND]['cols'])*.80; ecol,_=eg.picture(ec,True); _,ea=eg.picture(np.stack([tt,tt,tt],-1))
    eg.set(Base_Color=ecol,Roughness=.40,Normal=eg.bump(ea[0],.22,.02),Coat_Weight=.5,Coat_Roughness=.16); BRR=.42      # the bore must stay below the floor of the finger holes
    o=flat([list(zip(oy,(oz-HH/2)*f))]+[circle(k*BY,0,BRR,BRR*f) for k in (-1,1)],.075,.032,eg,'end',FX); co_=np.zeros(len(o.data.vertices)*3,'f4'); o.data.vertices.foreach_get('co',co_); co_=co_.reshape(-1,3); attr(o.data,'cu',.5+co_[:,0]/(2*HW)); attr(o.data,'cv',.5+co_[:,1]/L_); n=math.hypot(KS,1); from mathutils import Matrix; o.matrix_local=Matrix.Translation((xe(HH/2)-.026/n,0,HH/2-.026*KS/n))@Matrix(((0,-KS/n,1/n,0),(1,0,0,0),(0,1/n,KS/n,0),(0,0,0,1)))
    for k in (-1,1):
        t=np.linspace(0,2*pi,110,endpoint=False); D=[0,.1,.25,.5,.8,1.2,1.7,2.3,3.0]; V=np.array([np.stack([xe(HH/2+BRR*np.sin(t))-.01-q,k*BY+BRR*np.cos(t),HH/2+BRR*np.sin(t)],-1) for q in D]); bo=M('bore'); bo.set(Base_Color=bo.mix(bo.noise(6,(.2,1,1)),(.030,.010,.004),(.085,.030,.011)),Roughness=.34,Emission_Color=RES,Emission_Strength=bo.op('MULTIPLY',bo.at('gl'),EM)); grid(V,bo,'bore',True,par=FX,gl=np.repeat(np.array([0,0,.010,.03,.09,.25,.62,1.3,2.])[:,None],110,1)*(1. if k<0 else .8))
body()
# ---------------------------------------------------------------- the birds: two blocks, tied on; under each a sheet of brass
WAL=M('dark'); g_=WAL.noise(5.5,(.18,1.6,1.6),9,.7,.5); po=WAL.noise(55,(.05,1,1),3,.7); WAL.set(Base_Color=WAL.mix(WAL.rng(po,.58,.70,0,.7),WAL.ramp(g_,[(.30,(.0100,.0040,.0022)),(.5,(.034,.0135,.0062)),(.72,(.085,.036,.0150))]),(.004,.0018,.001)),Roughness=WAL.rng(g_,.3,.7,.28,.46),Normal=WAL.bump(WAL.op('ADD',WAL.op('MULTIPLY',g_,.4),WAL.op('MULTIPLY',po,-.5)),.35,.02),Coat_Weight=.55,Coat_Roughness=WAL.rng(WAL.noise(2.,det=6),.35,.7,.06,.22))
SEAT=(.98,1.44,.44); GOLDB=M('goldbird'); q_=GOLDB.noise(3.2,det=8,ro=.68); GOLDB.set(Base_Color=GOLDB.mix(GOLDB.rng(q_,.50,.78,0,.8),(.95,.60,.22),(.26,.115,.034)),Metallic=1.,Roughness=GOLDB.rng(q_,.3,.7,.20,.42),Normal=GOLDB.bump(GOLDB.noise(1.6,det=3),.25,.05))
def bird(k):
    t=np.linspace(0,1,26); P=[(0,0),(2.12,0),(2.12,.215),(2.105,.245)]+[(2.105-.54*q,.245+.415*q**.62) for q in t[1:-1]]+[(1.555,.665),(1.48,.660),(1.45,.62),(1.45,SEAT[2]),(.965,SEAT[2]),(.955,.555),(.90,.575)]+[(.90-.90*q,.155+.42*(1-q)**2.1) for q in t[1:]]
    o=flat([P],.86,.034,GOLDB if BASS else WAL,'bird',FX,4); o.rotation_euler=(pi/2,0,math.radians(.7*k)); o.location=(bx,k*BY,HH+.034); 
    q=flat([rrect(.80,-.475,2.80,.475,.07),[(SH[0],-SH[2]),(SH[1],-SH[2]),(SH[1],SH[2]),(SH[0],SH[2])]],.040,.009,BRASS,'nest',FX); q.location=(bx,k*BY,HH+.014)
    for a,b in ((2.70,.385),(2.70,-.385)): z=link(lathe([(.034,0),(.034,.008),(.024,.018),(.004,.022)],BRASS.m,24),'pin',None,(bx+a,k*BY+b,HH+.030),par=FX)
    w=M('mouth'); w.set(Base_Color=(.030,.010,.004),Roughness=.55,Emission_Color=RES,Emission_Strength=w.op('MULTIPLY',w.at('gl'),w.rng(w.noise(3,det=4),.3,.7,.5*EM,1.1*EM))); xs=np.array([SH[0]-.02,SH[0]-.02,SH[0]+.10,SH[1]+.02]); zs=np.array([0,-.42,-.40,.0]); V=np.array([[(bx+a,k*BY+b,HH+z) for b in (-SH[2]-.02,SH[2]+.02)] for a,z in zip(xs,zs)]); grid(V[:,::-1],w,'mouth',smooth=False,par=FX,gl=np.array([[.0]*2,[1.0]*2,[.32]*2,[.0]*2]))
    for b in (-1,1): grid(np.array([[(bx+a,k*BY+b*(SH[2]+.02),HH+z) for a in (SH[0]-.02,SH[1]+.02)] for z in (0,-.45)]),w,'mouth',smooth=False,par=FX,gl=np.array([[0,0],[.22,.04]]))
for k in (-1,1): bird(k)
SU=M('suede'); sc_=(.20,.062,.021); fz=SU.noise(26,det=8,ro=.75); SU.set(Base_Color=SU.mix(SU.rng(SU.noise(2.2,det=6),.3,.72),sc_,tuple(q*1.9 for q in sc_)),Roughness=.88,Sheen_Weight=.55,Sheen_Roughness=.4,Normal=SU.bump(fz,.55,.03))
def ribbon(P,N,w,t,name,par=None,seed=1):      # P: points of the middle, N: which way is up there
    P=np.asarray(P,'f8'); N=np.asarray(N,'f8'); D=np.gradient(P,axis=0); D/=np.linalg.norm(D,axis=1)[:,None]; S=np.cross(D,N); S/=np.linalg.norm(S,axis=1)[:,None]; N=np.cross(S,D); n=len(P); r=Q.field((4,n),n/9,3,seed,2)[1]*.007; r2=Q.field((4,n),n/60,3,seed+5,2)[1]*.0025; a=np.linspace(0,2*pi,28,endpoint=False); e=2/6.; c,s_=np.sign(np.cos(a))*np.abs(np.cos(a))**e,np.sign(np.sin(a))*np.abs(np.sin(a))**e
    V=P[:,None]+S[:,None]*(c[None]*(w/2+r2[:,None])+r[:,None])[...,None]+N[:,None]*((s_[None]*t/2)-.010*np.abs(c)[None]**6)[...,None]; o=grid(V,SU,name,True,par=par); return o
def straps():
    from scipy.spatial import ConvexHull
    y,z,_,_=section(400); pts=np.concatenate([np.stack([y,z],1),np.array([(k*(BY+u*.43),HH+.034+SEAT[2]) for k in (-1,1) for u in (-1,1)])]); h=pts[ConvexHull(pts).vertices]; h=np.concatenate([h,h[:1]]); d=np.concatenate([[0],np.cumsum(np.hypot(*np.diff(h,axis=0).T))]); u=np.linspace(0,d[-1],700); hy,hz=np.interp(u,d,h[:,0]),np.interp(u,d,h[:,1]); k=np.ones(9)/9; f=lambda a:np.convolve(np.concatenate([a[-5:-1],a,a[1:5]]),k,'valid'); hy,hz=f(hy),f(hz); ty,tz=np.gradient(hy),np.gradient(hz); q=np.hypot(ty,tz); ny,nz=tz/q,-ty/q
    if (ny*hy).sum()<0: ny,nz=-ny,-nz
    for i,(x,lift,skew) in enumerate(((1.085,.030,.010),(1.330,.032,-.012),(1.21,.078,.05))):
        if i==2: continue
        P=np.stack([np.full(700,bx+x)+skew*np.sin(u/d[-1]*2*pi),hy+ny*lift,hz+nz*lift],-1); ribbon(P,np.stack([0*ny,ny,nz],-1),.212,.052,'strap',FX,3+i)
straps()
def tails():      # what is left of the strap hangs down between the big slice and the others
    fy=FX.location.y; x0=bx+1.21; r=np.random.default_rng(2)
    for i,(pts,tw) in enumerate((([(330,392,.62),(352,420,.36),(384,446,.05),(420,482,.03),(438,540,.03),(436,620,.05),(446,700,.03),(464,780,.03),(470,850,.04),(464,904,.03)],1),([(338,392,.66),(372,416,.40),(412,434,.10),(450,460,.09),(472,504,.035),(474,566,.06),(458,634,.13),(436,700,.12),(420,752,.05),(413,790,.03)],-1))):
        W=np.array([(*U(a,b,c),c) for a,b,c in pts]); t=np.arange(len(W)); from scipy.interpolate import CubicSpline; q=np.linspace(0,len(W)-1,420); P=CubicSpline(t,W)(q); P[:,2]=np.maximum(P[:,2],.026); roll=.20*np.sin(q*1.7+i*2)*st(1.5,3,q)+tw*.05; D=np.gradient(P,axis=0); S=np.cross(D,(0,0,1.)); S/=np.linalg.norm(S,axis=1)[:,None]; N=np.array([0,0,1.])[None]*np.cos(roll)[:,None]+S*np.sin(roll)[:,None]; P[:,2]+=np.abs(np.sin(roll))*.11; first=st(0,1.2,q)[:,None]; N=N*first+np.array([0,-.95,.3])[None]*(1-first); ribbon(P,N,.235,.050,'tail',None,11+i)
tails()
# ---------------------------------------------------------------- the disc: notes and scale
def disc():
    n=1300 if fine else 760; q=MR*1.02; y,x=np.mgrid[0:n,0:n].astype('f4'); X=(x-n/2+.5)/n*2*q; Y=-(y-n/2+.5)/n*2*q; c,h,ro=Q.board(X*1.1,Y,np.full_like(X,1.5),'walnut',11,n/(2*q)); D=np.hypot(X,Y); R1,R2=.60,1.10
    if BASS: c=c*.55
    c=c*(1-.45*st(R1+.02,R1-.02,D))[...,None]; ln=np.zeros_like(X)
    for R,w in ((R1,.012),(MR-.028,.028)): ln=np.maximum(ln,st(w+.004,w-.004,np.abs(D-R)))
    m=M('disc'); col,_=m.picture(c,True); _,a=m.picture(np.stack([h,ro,ln],-1)); m.set(Base_Color=m.mix(a[2],col,BR),Metallic=a[2],Roughness=m.rng(a[1],.2,.9,.28,.46),Normal=m.bump(a[0],.4,.02),Coat_Weight=.6,Coat_Roughness=m.rng(m.noise(2.2,det=7),.35,.7,.05,.17)); t=np.linspace(0,2*pi,220,endpoint=False); rows=[(.001,.013),(.4,.013),(.9,.013),(MR-.012,.013),(MR-.003,.009),(MR,.0)]; V=np.array([np.stack([a_*np.cos(t),a_*np.sin(t),np.full_like(t,z)],-1) for a_,z in rows])[::-1]; o=grid(V[::-1],m,'disc',True,par=FX,cu=.5+V[::-1][...,0]/(2*q),cv=.5+V[::-1][...,1]/(2*q)); o.location=(mx,0,HH)
    g=M('drop'); g.set(Base_Color=RESD,Roughness=.06,Coat_Weight=1.,Coat_Roughness=.03,Emission_Color=RES,Emission_Strength=.012)
    for k in range(12): a=math.radians(30*k); link(lathe([(.044,0),(.043,.012),(.036,.026),(.022,.036),(.004,.040)],g.m,28),'drop',None,(mx+R2*.93*math.sin(a),R2*.93*math.cos(a),HH+.012),par=FX); link(lathe([(.060,0),(.060,.010),(.054,.016),(.046,.014),(.045,.0)],BRASS.m,28),'seat',None,(mx+R2*.93*math.sin(a),R2*.93*math.cos(a),HH+.012),par=FX)
disc()
# ---------------------------------------------------------------- the slices and their knobs
BK=M('bark'); b1=BK.noise(5.,(1,1,.55),9,.72); b2=BK.cells(6.5); BK.set(Base_Color=BK.ramp(b1,[(.3,(.0065,.0035,.0024)),(.55,(.030,.0165,.0105)),(.75,(.080,.056,.040))]),Roughness=.92,Normal=BK.bump(BK.op('ADD',b1,BK.op('MULTIPLY',BK.op('POWER',b2,.6),.7)),1.,.09))
def slice_(k,px,py,R,G,val):
    big=R>1; n=(1500 if big else 760) if fine else (900 if big else 420); wg=.125 if big else .080; T=Q.treeslice(n,40+k*7,R,G,wg,big=big,kind=(k*2+k//3)%3 if not big else 2); th=.30 if big else .17; ax,ay=U(px,py,th); q=T['q']; lit=st(.004,-.004,T['arc']-val)*T['m']*(1 if val>.004 else 0)
    m=M('slice'); col,_=m.picture(T['c'],True); _,a=m.picture(np.stack([T['h'],T['ro'],T['m']],-1)); _,e=m.picture(np.stack([lit,lit*T['core']**.8,T['bark']],-1)); bub=m.noise(16,det=5,ro=.7); swirl=m.noise(4.5,det=5,ro=.6,dist=1.5); rc=m.mix(m.rng(swirl,.35,.68),RESD,(.004,.17,.155)); m.set(Base_Color=m.mix(a[2],col,rc),Roughness=m.mix(a[2],m.rng(a[1],.2,.9,.36,.62),(.10,.10,.10)),Normal=m.bump(a[0],.42,.040),Coat_Weight=m.mix(a[2],(.45,.45,.45),(1.,1.,1.)),Coat_Roughness=m.mix(a[2],(.20,.20,.20),(.04,.04,.04)),Emission_Color=m.mix(m.op('POWER',e[1],1.5),(.0005,.20,.19),(.09,.95,.78)),Emission_Strength=m.op('MULTIPLY',e[0],m.op('MULTIPLY',m.rng(swirl,.3,.72,.35,1.25),m.op('ADD',.28,m.op('MULTIPLY',m.op('POWER',e[1],1.8),1.5)))))
    t=np.linspace(0,2*pi,260,endpoint=False); O=T['out'](t); r=np.random.default_rng(90+k); ro=[]; XY=lambda f,z,o=0:np.stack([(O*f+o)*np.sin(t),(O*f+o)*np.cos(t),np.broadcast_to(z,t.shape)],-1); rough=Q.field((8,520),12,3,k+7,3)[3][::2][:260]; rough=rough*np.minimum(1,np.minimum(np.arange(260),259-np.arange(260))/8.); 
    V=np.array([XY(f,th) for f in (.001,.3,.6,.8,.92)]+[XY(.945,th-.004)]+[XY(.962,th-.014)]); grid(V[:,::-1],m,'slice',True,cu=.5+V[:,::-1,0]/(2*q),cv=.5+V[:,::-1,1]/(2*q)).location=(ax,ay,0)
    V=np.array([XY(.950,th-.018),XY(.968,th+.000+.008*rough),XY(1.,th-.020+.010*rough,.008*rough),XY(1.02,th*.72,.016*rough),XY(1.03,th*.42,.018*rough),XY(1.02,th*.15,.012*rough),XY(1.,-.02)]); grid(V[:,::-1],BK,'bark',True).location=(ax,ay,0)
    knob(ax,ay,th,.78 if big else .325,val,k)
KN=M('ebony'); g2=KN.noise(4.,(.35,3.,3.),8,.7,.3) if LOOK else KN.rng(KN.noise(3.,(1.,1.,1.),4,.6),0.,1.,.36,.66); KN.set(Base_Color=KN.ramp(g2,[(.3,(.0050,.0026,.0018)),(.55,(.0170,.0078,.0044)),(.75,(.046,.021,.0105))]),Roughness=KN.rng(g2,.3,.7,.24,.40),Normal=KN.bump(g2,.18,.012),Coat_Weight=.65,Coat_Roughness=KN.rng(KN.noise(3.,det=7,ro=.7),.35,.7,.05,.24))
PT=M('mark'); PT.set(Base_Color=(.01,.45,.41),Roughness=.10,Coat_Weight=1.,Coat_Roughness=.03,Emission_Color=(.04,.92,.80),Emission_Strength=1.0)
def knob(x,y,z,R,val,k):
    r=np.random.default_rng(k+300); H=.50*R+.17; a=lambda *p:[(q[0]*R,z+q[1]*H,q[2]) for q in p]; prof=a((1.10,0,0),(1.10,.05,0),(1.07,.10,1),(1.075,.17,1),(1.03,.21,0),(.965,.27,0),(.945,.40,0),(.955,.58,0),(.985,.74,0),(1.0,.84,0),(.995,.91,0),(.97,.965,0),(.93,.995,0),(.885,1.0,1),(.885,1.012,1),(.835,1.012,1),(.835,.995,0),(.79,.985,0),(.65,.945,0),(.45,.915,0),(.2,.900,0),(.004,.898,0))
    o=link(lathe(prof,None,110,[KN.m,BRASS.m],28),'knob',None,(x,y,0),(r.normal(0,.006),r.normal(0,.006),0)); o.rotation_euler[2]=math.radians(135-270*val) if LOOK else 0.; w=.052*R+.007; L0,L1=.30*R,.76*R; n=26; b=np.linspace(0,2*pi,n,endpoint=False); f=lambda s_,h:np.stack([w*s_*np.cos(b),np.where(np.sin(b)>0,L1-w,L0+w)+w*s_*np.sin(b),np.full(n,h)],-1); za=lambda yy:z+H*np.interp(yy/R,[0,.2,.45,.65,.79,.835],[.898,.9,.915,.945,.985,.995]); rows=[]
    for s_,h in ((1.18,-.01),(1.,.012),(.8,.020),(.4,.025),(.02,.026)): v=f(s_,0); v[:,2]=za(v[:,1])+h; rows.append(v)
    if LOOK: q=grid(np.array(rows),PT,'mark',True); q.parent=o
slice_(0,*BIG,RB,GB,BIGV)
for i in range(12): slice_(i+1,KX[i%6],KY[i//6],RS,GS,VAL[i])
# ---------------------------------------------------------------- lamps and the window
LAMP=M('lamp'); LAMP.set(Base_Color=RESD,Roughness=.08,Coat_Weight=1.,Coat_Roughness=.02)
for x,y_ in [(x,HEAD) for x in SW]+[(x,DY+1) for x in DSW]: a,b=U(x,y_); link(lathe([(.075,0),(.074,.02),(.060,.045),(.036,.060),(.004,.066)],LAMP.m,32),'lamp',None,(a,b,.004)); link(lathe([(.108,0),(.108,.016),(.100,.026),(.082,.022),(.077,.0)],BRASS.m,40),'ring',None,(a,b,.0))
a,b=U(1162,HEAD+21),U(1456,HEAD-21); w,h=b[0]-a[0],b[1]-a[1]; GL=M('glass'); GL.set(Base_Color=(.0016,.0030,.0032),Roughness=.06,Coat_Weight=1.,Coat_Roughness=.03)
o=flat([rrect(-w/2-.05,-h/2-.05,w/2+.05,h/2+.05,.10),rrect(-w/2,-h/2,w/2,h/2,.06)],.07,.018,BRASS,'frame'); o.location=((a[0]+b[0])/2,(a[1]+b[1])/2,.025); o=flat([rrect(-w/2-.02,-h/2-.02,w/2+.02,h/2+.02,.07)],.03,.004,GL,'window'); o.location=((a[0]+b[0])/2,(a[1]+b[1])/2,.012)
# ---------------------------------------------------------------- light: one lamp behind on the left, a cold window on the right
area((-9.5,12.5,11.),(-.5,-.3,.2),3.2,3.2,2500,(1.,.86,.68)); area((13.,3.,9.),(2.,-1.,.3),4.,4.,430,(.50,.70,1.)); area((1.,-13.,8.),(0,-2.,.2),9.,2.,190,(1.,.74,.52))
def sky(name,loc,sx,sy,col,e,maploc,sc):
    k=bpy.data.materials.new(name); k.use_nodes=True; nt=k.node_tree; nt.nodes.clear(); L=nt.links.new; n=nt.nodes.new; em=n('ShaderNodeEmission'); tc=n('ShaderNodeTexCoord'); gr=n('ShaderNodeTexGradient'); gr.gradient_type='SPHERICAL'; mp=n('ShaderNodeMapping'); mp.inputs['Location'].default_value=maploc; mp.inputs['Scale'].default_value=sc; mv=n('ShaderNodeMath'); mv.operation='MULTIPLY'; mv.inputs[1].default_value=e; o_=n('ShaderNodeOutputMaterial'); L(tc.outputs['Object'],mp.inputs[0]); L(mp.outputs[0],gr.inputs[0]); L(gr.outputs['Fac'],mv.inputs[0]); em.inputs[0].default_value=(*col,1); L(mv.outputs[0],em.inputs[1]); L(em.outputs[0],o_.inputs[0])
    me=bpy.data.meshes.new(name); me.from_pydata([(-sx,-sy,0),(sx,-sy,0),(sx,sy,0),(-sx,sy,0)],[],[(0,1,2,3)]); me.materials.append(k); q=put(me,name,None,loc); q.visible_camera=False; q.visible_diffuse=False; q.visible_shadow=False
sky('sky',(-2.,9.,17.),16,11,(1.,.86,.68),1.9,(.35,-.1,0),(.11,.16,1)); world((.030,.040,.055),.45)
# ---------------------------------------------------------------- camera
cam=bpy.data.cameras.new('c'); cam.sensor_width=36; cam.lens=36*DIST/15.; co=bpy.data.objects.new('c',cam); s.collection.objects.link(co); s.camera=co; co.location=(0,-math.sin(TILT)*DIST,math.cos(TILT)*DIST); co.rotation_euler=(TILT,0,0); cam.dof.use_dof=True; cam.dof.focus_distance=DIST-.8; cam.dof.aperture_fstop=2.8
r=s.render; r.resolution_x=1500; r.resolution_y=960; r.resolution_percentage=pct; s.cycles.max_bounces=6; s.cycles.glossy_bounces=3; s.cycles.diffuse_bounces=3; s.cycles.transmission_bounces=2; s.cycles.blur_glossy=.4; s.cycles.sample_clamp_indirect=6; s.cycles.use_adaptive_sampling=True; s.cycles.adaptive_threshold=.015; s.cycles.denoising_prefilter='ACCURATE'; s.cycles.denoising_input_passes='RGB_ALBEDO_NORMAL'; suf=''
if len(sys.argv)>8: x,y,w,h=map(float,sys.argv[5:9]); r.use_border=True; r.use_crop_to_border=True; r.border_min_x=x/1500; r.border_max_x=(x+w)/1500; r.border_min_y=1-(y+h)/960; r.border_max_y=1-y/960; suf=sys.argv[9] if len(sys.argv)>9 else ''
r.image_settings.color_mode='RGBA'; r.image_settings.file_format='OPEN_EXR'; r.image_settings.color_depth='16'; go(out+'/%s%s.exr'%(what,suf),spp)
