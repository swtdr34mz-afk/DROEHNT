"""The plugin's pictures from the renders of scene.py: assets.py DIR ../../res/gui     (DIR = the .exr files of all jobs in jobs.txt)
panel.jpg 200 % at rest with everything that is written, lit.jpg the same with everything alight; bass.jpg, bass-lit.jpg the strip with the walnut flute; src/Keys.h = where things are.
The knobs' grain and pointers are drawn by the plugin, they turn."""
import sys,os,math,re,numpy as np,cv2,OpenEXR
from PIL import Image,ImageDraw,ImageFont
from scipy import ndimage as nd
D,OUT=sys.argv[1],sys.argv[2]; H_=os.path.dirname(os.path.abspath(__file__)); sys.path.insert(0,H_); import maps as Q; F=H_+'/fonts/'; K=2; W,H=1500*K,960*K; S=2; k=S*K; os.makedirs(OUT,exist_ok=True); st=Q.st
SY,SH=94,358      # the strip: from, height
jobs=[l.split() for l in open(H_+'/jobs.txt') if l.strip()]
def join(what):      # the tiles overlap: soft seams
    A=np.zeros((H,W,3),'f4'); N=np.zeros((H,W,1),'f4')
    for name,pct,spp,wh,x,y,cw,ch in jobs:
        if wh!=what: continue
        t=OpenEXR.File(f'{D}/{wh}_{name}.exr').channels()['RGBA'].pixels[...,:3].astype('f4'); th,tw=t.shape[:2]; X,Y=int(x)*K,int(y)*K; r=lambda n,a,b:np.minimum(np.clip((np.arange(n)+1)/(20*K),0,1) if a else 1,np.clip((n-np.arange(n))/(20*K),0,1) if b else 1)*np.ones(n); m=(r(th,Y>0,Y+th<H-2)[:,None]*r(tw,X>0,X+tw<W-2)[None])[...,None].astype('f4')+1e-4; th,tw=min(th,H-Y),min(tw,W-X); A[Y:Y+th,X:X+tw]+=(t*m)[:th,:tw]; N[Y:Y+th,X:X+tw]+=m[:th,:tw]
    return A/np.maximum(N,1e-9),(N>1e-3).astype('f4')
src=open(H_+'/scene.py').read(); g_=lambda n:eval(re.search(r'\b'+n+r'=(\([^)]*\)|[\d.]+)',src)[1]); KX=[588+159*i for i in range(6)]; assert '588+159*i' in src
KY,BIG,SW,FY,MED,HEAD,HOLES,HY,BLOCK,DSW,DY,TY=[g_(n) for n in ('KY','BIG','SW','FY','MED','HEAD','HOLES','HY','BLOCK','DSW','DY','TY')]; HH=1.30
T,DIST=math.radians(13),34.; ct,s_=math.cos(T),math.sin(T)
def U(px,py,h=0.): a,b=(px-750)/(100*DIST),(480-py)/(100*DIST); d=(a,s_+b*ct,-ct+b*s_); t=(h-ct*DIST)/d[2]; return a*t,-s_*DIST+d[1]*t
def P(x,y,h): v=(x,y+s_*DIST,h-ct*DIST); dep=v[1]*s_-v[2]*ct; return 750+100*DIST*x/dep,480-100*DIST*(v[1]*ct+v[2]*s_)/dep
mx,my=U(MED,FY,HH); on=lambda n,R:P(mx+R*math.sin(math.radians(30*n)),my+R*math.cos(math.radians(30*n)),HH+.02)
SANS,NAME='Alegreya-Droehnt','DelaGothicOne'; font=lambda n,s:ImageFont.truetype(F+n+'.ttf',int(s*k)); new=lambda:Image.new('L',(W*S,H*S),0)
def put(im,x,y,t,s,sp=0,anchor='m',f=SANS,v=255):
    d=ImageDraw.Draw(im); f=font(f,s); w=[d.textlength(q,font=f)+sp*k for q in t]; w[-1]-=sp*k; X=x*k-(sum(w)/2 if anchor=='m' else 0); b=f.getbbox('H'); oy=(b[1]+b[3])/2
    for q,a in zip(t,w): d.text((X,y*k-oy),q,font=f,fill=v); X+=a
down=lambda im:cv2.resize(np.asarray(im),(W,H),interpolation=cv2.INTER_AREA).astype('f4')/255
G=lambda a,s:cv2.GaussianBlur(a,(0,0),s) if s<12 else cv2.resize(cv2.GaussianBlur(cv2.resize(a,(a.shape[1]//4,a.shape[0]//4),interpolation=cv2.INTER_AREA),(0,0),s/4),(a.shape[1],a.shape[0]),interpolation=cv2.INTER_LINEAR)
sh=lambda m,dy,dx:cv2.warpAffine(m,np.float32([[1,0,dx],[0,1,dy]]),(m.shape[1],m.shape[0]))
fib=Q.field((H,W),5*K,5*K,3,3).astype('f4'); yy,xx=np.mgrid[0:H,0:W].astype('f4'); xx=(xx+.5)/K; yy=(yy+.5)/K; grain=np.random.default_rng(2).normal(size=(H,W,1)).astype('f4')*.0035
LIT=np.array([.03,.86,.74],'f4')*1.25; WHITE=np.array([.55,1.,.92],'f4'); aces=lambda z:np.clip((z*(2.51*z+.03))/(z*(2.43*z+.59)+.14),0,1)**(1/2.2)
half=lambda a:cv2.resize(a,(W//(4*K),H//(4*K)),interpolation=cv2.INTER_AREA); full=lambda a:cv2.resize(a.astype('f4'),(W,H),interpolation=cv2.INTER_CUBIC)
def spill(z): sm=half(np.clip(z[...,1]-1.6*z[...,0]-.05,0,1.2)); sp=full(sum(w*cv2.GaussianBlur(sm,(0,0),q) for q,w in ((2.,.30),(6.,.34),(18.,.26))))[...,None]; return sp*(np.array([.010,.115,.100],'f4')+z*np.array([.10,.55,.50],'f4'))
def bloom(z): sm=half(np.minimum(np.maximum(z-.55,0),4.)); return full(sum(w*cv2.GaussianBlur(sm,(0,0),q) for q,w in ((2.5,.10),(8,.07),(26,.05))))
vig=1-.42*st(.42,.95,np.sqrt((xx/1500-.5)**2*1.1+(yy/960-.5)**2*1.05)*1.35)[...,None]; grade=lambda z:aces(1.08*np.maximum(z*vig,0)**1.05)
save=lambda im,n,q=90:Image.fromarray((np.clip(im,0,1)*255+.5).astype('u1')).save(OUT+'/'+n,quality=q,subsampling=0)
def inlay(z,m,col,gain=1.5,floor=.46):
    lum=G(z.max(-1),14*K); L=(floor+.9*lum/(lum+.22))[...,None]; edge=np.clip(sh(m,-1.0*K,-.8*K)-m,0,1)[...,None]; z=z*(1-.6*edge); return z*(1-m[...,None])+m[...,None]*np.array(col,'f4')*(1+.10*fib[...,None])*L*gain
NAMES=((1044,176,'DRONE FLUTE'),(1196,176,'BASS')); OY=230; OCTS=((1112,OY,'0'),(1160,OY,'\u22121'),(1207,OY,'\u22122')); OLAB=(1062,OY,'OCT'); WORDS=(('OFF',62),('ROOT',146),('FIFTH',240),('OCTAVE',346), ('OFF',610),('LIGHT',686),('MEDIUM',785),('HEAVY',887), ('OFF',1093),('LIGHT',1169),('WARM',1259),('DARK',1346)); GROUPS=(('SAG',539),('TAPE',1015)); HOLE_=[P(U(p,FY,HH)[0],my-HY,HH) for p in HOLES]; DROP=[on(i,1.023) for i in range(12)]
# ---- what is written on the leather, the same in all pictures
g=new(); tag=Image.open(H_+'/../../res/swtdr34mz-tag.png').convert('RGBA'); a=tag.split()[3]; hh=int(28*k); a=a.resize((int(a.width*hh/a.height),hh),Image.LANCZOS); g.paste(255,(int(44*k),int((HEAD-14)*k)),a)
for x,t in zip(SW,('SCALE','BLACK KEYS','MPE')): put(g,x+18,HEAD,t,18.5,.5,'l')
for x,t in zip(DSW,('HOLD','2 HANDS')): put(g,x+17,DY,t,18.5,.5,'l')
for t,x in GROUPS: put(g,x,TY,t,24,1.8)
for i,t in enumerate(('AIR','WOOD','EDGE','LIFE','SLIDE','VOLUME','BEAT','VIBRATO','RATE','WARBLE','ROOM','SIZE')): put(g,KX[i%6],KY[i//6]-95,t,21,1.3)
put(g,BIG[0],DY,'DRONE',27,2.6); gold=down(g)*np.clip(1.02+.10*fib,0,1); wd=new(); [put(wd,x,TY,t,20,1.) for t,x in WORDS]; words=down(wd); gold=np.maximum(gold,words*np.clip(1.02+.10*fib,0,1))
n=Image.new('L',(W*S,130*k),0); put(n,549,HEAD+3,'DRÖHNT',42,2.0,f=NAME); A=np.asarray(n).astype('f4')/255; DI=nd.distance_transform_edt(A<.5)/k; fl=lambda a:np.pad(cv2.resize(a.astype('f4'),(W,130*K),interpolation=cv2.INTER_AREA),((0,H-130*K),(0,0))); name=fl(A); rings=sum(v*fl(np.exp(-((DI-r_)/.62)**2)*(DI>1)) for r_,v in ((4.2,.62),(8.2,.34),(12.2,.16)))
def picture(bass):
    s_='-bass' if bass else ''; (z,n0),(l,_)=join('panel'+s_),join('lit'+s_); more=np.maximum(l-z,0); more[more.max(-1)<.0015]=0
    z=inlay(z,gold,(.90,.64,.31)); z=inlay(z,name,(.96,.74,.40),1.75,.62); e=np.clip(name-sh(name,1.0*K,.7*K),0,1)[...,None]; z=z+e*np.array([.30,.25,.15],'f4')+rings[...,None]*(LIT+.05*WHITE)
    add=np.zeros((H,W),'f4'); white=np.zeros((H,W),'f4'); un=np.zeros((H,W),'f4')
    for x,y,t in (*NAMES,*OCTS,OLAB):      # burnt into the cherry; gold in the walnut
        b=new(); put(b,x,y,t,23 if y<OY else 21,1.8); m=np.clip(down(b)*(1.1+.12*fib),0,1); halo=(G(m,2.6*K)*.8)[...,None]; dark=z*(1-.95*m[...,None])*(1-halo*np.array([.40,.55,.65],'f4')); z=inlay(dark,down(b)*.9,(.62,.42,.21),1.5,.6) if bass else dark; un=np.maximum(un,m) if bass else un
        if t=='OCT': continue      # (only says what the figures are)
        add+=.95*m*(.8+.2*fib)+.30*G(m,3*K)+.24*G(m,8*K); white+=.18*m
    add+=.95*words+.26*G(words,3*K)+.36*G(words,8*K); white+=.22*words
    base=z+spill(z); base=base+bloom(base); still=grade(base)+grain
    def bead(x,y,r,v):
        q0=slice(int(max(0,y-60)*K),int((y+60)*K)),slice(int(max(0,x-60)*K),int((x+60)*K)); q=np.hypot(xx[q0]-x,yy[q0]-y); add[q0]+=v*(.95*np.exp(-(q/(r*.92))**4)*(.55+.45*np.clip((yy[q0]-y)/r*.5+.6,0,1.2))+.24*np.exp(-q/(r*1.35))); white[q0]+=v*.34*np.exp(-(q/(r*.42))**2)
    for x in SW: bead(x,HEAD-1,7.0,.95)
    for x in DSW: bead(x,DY,7.0,.95)
    for x,y in DROP: bead(x,y,6.6,1.35)
    # (the gold of a word that glows is not seen under it)
    under=z*(1-.8*np.maximum(words,un)[...,None]); l=under+more+add[...,None]*LIT+white[...,None]*WHITE; l=l+spill(l); l=l+bloom(l); return still,grade(l)+grain,n0
a,b,_=picture(False); save(a,'panel.jpg'); save(b,'lit.jpg'); c,d,n0=picture(True); cut=slice(SY*K,(SY+SH)*K); assert (n0[cut]>0).all()
# the strip ends as the panel goes on
r=np.clip(np.minimum(np.arange(SH*K),SH*K-1-np.arange(SH*K))/(9.*K),0,1)[:,None,None]; r=r*r*(3-2*r); save(a[cut]*(1-r)+c[cut]*r,'bass.jpg'); save(b[cut]*(1-r)+d[cut]*r,'bass-lit.jpg')
# ---- where things are
def axis(px,py,big): th=.30 if big else .17; R=.78 if big else .325; x,y=U(px,py,th); return P(x,y,th+.50*R+.17-.02)
AX=[axis(KX[i%6],KY[i//6],False) for i in range(12)]+[axis(*BIG,True)]; f=lambda v:', '.join('%.1ff'%q for q in v); bx=U(BLOCK,FY,HH)[0]; MOUTH=[P(bx+2.38,my+q*.70,HH) for q in (-1,1)]; XE=U(1326,FY,HH)[0]+HH*1.12; BORE=[P(XE-.65*1.12,my+q*.70,.65) for q in (-1,1)]
open(H_+'/../../src/Keys.h','w').write('''/* made by tools/design/assets.py: where things are on the panel */
#pragma once
static constexpr float KNOB_X[6] = { %s }, KNOB_Y[2] = { %s }, BIG_X = %.1ff, BIG_Y = %.1ff, AXIS_X[13] = { %s }, AXIS_Y[13] = { %s },
    BEAD_X[5] = { %s }, BEAD_Y[5] = { %s }, DISC_X = %.1ff, DISC_Y = %.1ff, DROP_X[12] = { %s }, DROP_Y[12] = { %s }, HOLE_X[6] = { %s }, HOLE_Y[6] = { %s },
    MOUTH_X[2] = { %s }, MOUTH_Y[2] = { %s }, BORE_X[2] = { %s }, BORE_Y[2] = { %s }, NAME_X[2] = { %s }, NAME_Y = %.1ff, OCT_X[3] = { %s }, OCT_Y = %.1ff, WORD_X[12] = { %s }, WORD_Y = %.1ff, STRIP_Y = %.1ff, STRIP_H = %.1ff;
'''%(f(KX),f(KY),*BIG,f(a for a,b in AX),f(b for a,b in AX),f((*SW,*DSW)),f([HEAD-1]*3+[DY]*2),*P(mx,my,HH+.02),f(a for a,b in DROP),f(b for a,b in DROP),f(a for a,b in HOLE_),f(b for a,b in HOLE_),f(a for a,b in MOUTH),f(b for a,b in MOUTH),f(a for a,b in BORE),f(b for a,b in BORE),f(q[0] for q in NAMES),NAMES[0][1],f(q[0] for q in OCTS),OY,f(q[1] for q in WORDS),TY,SY,SH)); print(open(H_+'/../../src/Keys.h').read())
