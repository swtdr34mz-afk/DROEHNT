"""The panel as it will look in use, from one render of scene.py: writing, values, what glows. draft.py IN.exr OUT.png [bass]"""
import sys,os,math,re,numpy as np,cv2,OpenEXR
from PIL import Image,ImageDraw,ImageFont
from scipy import ndimage as nd
H_=os.path.dirname(os.path.abspath(__file__)); sys.path.insert(0,H_); import maps as Q; F=H_+'/fonts/'; BASS=len(sys.argv)>3; W,H=1500,960; k=4
c=OpenEXR.File(sys.argv[1]).channels(); z=c['RGBA' if 'RGBA' in c else 'RGB'].pixels[...,:3].astype('f4').copy(); z=cv2.resize(z,(W,H),interpolation=cv2.INTER_AREA) if z.shape[1]!=W else z

if len(sys.argv)>4: q=OpenEXR.File(sys.argv[4]).channels()['RGBA'].pixels[...,:3]; z[60:60+q.shape[0]]=q
src=open(H_+'/scene.py').read(); g_=lambda n:eval(re.search(r'\b'+n+r'=(\([^)]*\)|\[[^\]]*\]|[\d.]+)',src)[1]); KX=[588+159*i for i in range(6)]; KY,BIG,SW,FY,MED,HEAD,HH=[g_(n) for n in ('KY','BIG','SW','FY','MED','HEAD')]+[1.30]
T,DIST=math.radians(13),34.; ct,s_=math.cos(T),math.sin(T)
def U(px,py,h=0.): a,b=(px-750)/(100*DIST),(480-py)/(100*DIST); d=(a,s_+b*ct,-ct+b*s_); t=(h-ct*DIST)/d[2]; return a*t,-s_*DIST+d[1]*t
def P(x,y,h): v=(x,y+s_*DIST,h-ct*DIST); dep=v[1]*s_-v[2]*ct; return 750+100*DIST*x/dep,480-100*DIST*(v[1]*ct+v[2]*s_)/dep
mx,my=U(MED,FY,HH); on=lambda n,R,h=HH+.02:P(mx+R*math.sin(math.radians(30*n)),my+R*math.cos(math.radians(30*n)),h)
SANS,NAME='AlegreyaSansSC-ExtraBold','DelaGothicOne'; font=lambda n,s:ImageFont.truetype(F+n+'.ttf',int(s*k)); new=lambda:Image.new('L',(W*k,H*k),0); down=lambda im:np.asarray(im.resize((W,H),Image.LANCZOS)).astype('f4')/255
def put(im,x,y,t,s,sp=0,anchor='m',f=SANS,v=255):
    d=ImageDraw.Draw(im); f=font(f,s); w=[d.textlength(q,font=f)+sp*k for q in t]; w[-1]-=sp*k; X=x*k-(sum(w)/2 if anchor=='m' else 0); b=f.getbbox('H'); oy=(b[1]+b[3])/2
    for q,a in zip(t,w): d.text((X,y*k-oy),q,font=f,fill=v); X+=a
    return sum(w)/k
LIT=np.array([.03,.86,.74]); add=np.zeros((H,W),'f4'); white=np.zeros((H,W),'f4'); fib=Q.field((H,W),5,5,3,3); yy,xx=np.mgrid[0:H,0:W].astype('f4'); xx+=.5; yy+=.5; rg=np.random.default_rng(2)
# ---- gold, stamped into the leather
g=new(); tag=Image.open(H_+'/../../res/swtdr34mz-tag.png').convert('RGBA'); a=tag.split()[3]; hh=int(28*k); a=a.resize((int(a.width*hh/a.height),hh),Image.LANCZOS); g.paste(255,(int(44*k),int((HEAD-14)*k)),a)
for x,t in zip(SW,('SCALE','BLACK KEYS','HOLD','MPE')): put(g,x+18,HEAD,t,18.5,.5,'l')
for i,t in enumerate(('AIR','WOOD','EDGE','LIFE','SLIDE','VOLUME','BEAT','VIBRATO','RATE','WARBLE','ROOM','SIZE')): put(g,KX[i%6],KY[i//6]-95,t,21,1.3)
put(g,BIG[0],BIG[1]-190,'DRONE',27,2.6)
TONES=(('OFF',62),('ROOT',146),('FIFTH',240),('OCTAVE',346))
for t,x in TONES:
    if t!='ROOT': put(g,x,890,t,20,1.)
d=ImageDraw.Draw(g); hx1,hx2=332,368
for x in (hx1,hx2): d.ellipse([(x-13.5)*k,(HEAD-13.5)*k,(x+13.5)*k,(HEAD+13.5)*k],outline=235,width=int(1.8*k))
put(g,hx1,HEAD,'?',21); X,Y=hx2-7.6,HEAD-6.4; q=lambda p:[((X+u*.95)*k,(Y+v*.95)*k) for u,v in p]; d.polygon(q([(1.2,3.6),(11.8,3.6),(11.8,8.4),(11,10.8),(9.6,11.9),(8,12.2),(5,12.2),(3.4,11.9),(2,10.8),(1.2,8.4)]),fill=235); d.rounded_rectangle([*q([(.4,2.2)])[0],*q([(12.6,4)])[0]],.7*k,fill=235); d.arc([*q([(9.6,4.4)])[0],*q([(15.2,8.6)])[0]],-95,95,fill=235,width=int(1.5*k))
def inlay(z,m,col,gain=1.5,floor=.46):
    lum=nd.gaussian_filter(z.max(-1),14); L=(floor+.9*lum/(lum+.22))[...,None]; edge=np.clip(nd.shift(m,(-1.0,-.8),order=1)-m,0,1)[...,None]; z=z*(1-.6*edge); return z*(1-m[...,None])+m[...,None]*col*(1+.10*fib[...,None])*L*gain
z=inlay(z,down(g)*np.clip(1.02+.10*fib,0,1),np.array([.90,.64,.31]))
# ---- the name: heavy as a drone, its rings around it
nx=549; n=Image.new('L',(W*k,130*k),0); put(n,nx,HEAD+3,'DRÖHNT',42,2.0,f=NAME); A=np.asarray(n).astype('f4')/255; D=nd.distance_transform_edt(A<.5)/k; full=lambda a:np.pad(cv2.resize(a,(W,130),interpolation=cv2.INTER_AREA),((0,H-130),(0,0)))
z=inlay(z,full(A),np.array([.96,.74,.40]),1.75,.62); e=np.clip(full(A)-nd.shift(full(A),(1.0,.7),order=1),0,1); z=z+e[...,None]*np.array([.6,.5,.3])*.5
for r_,v in ((4.2,.62),(8.2,.34),(12.2,.16)): l=full(np.exp(-((D-r_)/.62)**2)*(D>1)); add+=v*l; white+=.05*v*l
# ---- burnt into the flute: which one is played
def flute_text(x,y,t,lit,s=23):
    global z,add,white
    b=new(); put(b,x,y,t,s,1.8); m=np.clip(down(b)*(1.1+.12*fib),0,1); halo=(nd.gaussian_filter(m,2.6)*.8)[...,None]; z=z*(1-.95*m[...,None])*(1-halo*np.array([.40,.55,.65]))
    if not lit and BASS: z=inlay(z,down(b)*.9,np.array([.62,.42,.21]),1.5,.6)
    if lit: add+=.95*m*(.8+.2*fib)+.30*nd.gaussian_filter(m,3.)+.24*nd.gaussian_filter(m,8); white+=.18*m
flute_text(1044,176,'DRONE FLUTE',not BASS); flute_text(1196,176,'BASS',BASS)
# ---- what glows
def bead(x,y,r,v):
    global add,white; q=np.hypot(xx-x,yy-y); s=q<r*6; add[s]+=v*(.95*np.exp(-(q[s]/(r*.92))**4)*(.55+.45*np.clip((yy[s]-y)/r*.5+.6,0,1.2))+.24*np.exp(-q[s]/(r*1.35))); white[s]+=v*.34*np.exp(-((q[s])/(r*.42))**2)
for x,v in zip(SW,(1,0,0,1)): bead(x,HEAD-1,7.0,.95*v)
TN=['C','C#','D','D#','E','F','F#','G','G#','A','A#','B']; ROOT=4; tones=[(ROOT+t)%12 for t in (0,3,5,7,10)]; now=11 if not BASS else 7
for t in tones: bead(*on(t,1.023),4.6 if t!=now else 6.6,.85 if t!=now else 1.35)
t_=new(); put(t_,1290,HEAD,'INIT',25,2.2); put(t_,1424,HEAD,'SAVE',17,.9); d=ImageDraw.Draw(t_); [d.polygon([((x-s*5)*k,(HEAD-7)*k),((x-s*5)*k,(HEAD+7)*k),((x+s*6)*k,HEAD*k)],fill=255) for x,s in ((1186,-1),(1384,1))]
cx,cy=P(mx,my,HH+.02); put(t_,cx,cy-13,'PENTA',31,1.4); put(t_,146,890,'ROOT',20,1.); t=down(t_); add+=.95*t+.26*nd.gaussian_filter(t,3)+.36*nd.gaussian_filter(t,8); white+=.22*t
b=new(); dim=new(); put(b,cx,cy+12,'MINOR',18,1.4); put(b,cx,cy+32,'ON E',16,.8)
for i,t in enumerate(TN): put(b if i in tones else dim,*on(i,.795),t,17.5 if i in tones else 15.5,.2)
z=inlay(z,down(b),np.array([1.,.76,.42]),1.7,.62); z=inlay(z,down(dim)*.55,np.array([.62,.42,.22]),1.4,.5)
rr=new(); x,y=on(ROOT,.795); ImageDraw.Draw(rr).ellipse([(x-12.5)*k,(y-12.5)*k,(x+12.5)*k,(y+12.5)*k],outline=255,width=int(1.6*k)); z=inlay(z,down(rr),np.array([1.,.72,.36]),1.7,.6)
z=z+add[...,None]*LIT*1.25+white[...,None]*np.array([.55,1.,.92])
# ---- the resin throws its light on wood and leather; then the eye: what is bright spreads a little
tq=np.clip(z[...,1]-1.6*z[...,0]-.05,0,1.2); sm=cv2.resize(tq,(W//4,H//4),interpolation=cv2.INTER_AREA); sp=sum(w*cv2.GaussianBlur(sm,(0,0),s1) for s1,w in ((2.,.30),(6.,.34),(18.,.26))); sp=cv2.resize(sp,(W,H),interpolation=cv2.INTER_CUBIC)[...,None]; z=z+sp*(np.array([.010,.115,.100])+z*np.array([.10,.55,.50]))
b=np.minimum(np.maximum(z-.55,0),4.); small=cv2.resize(b,(W//4,H//4),interpolation=cv2.INTER_AREA); bl=sum(w*cv2.GaussianBlur(small,(0,0),s1) for s1,w in ((2.5,.10),(8,.07),(26,.05))); z=z+cv2.resize(bl,(W,H),interpolation=cv2.INTER_CUBIC)
ux,uy=xx/1500-.5,yy/960-.5; st=Q.st; vig=1-.42*st(.42,.95,np.sqrt(ux**2*1.1+uy**2*1.05)*1.35); aces=lambda z:np.clip((z*(2.51*z+.03))/(z*(2.43*z+.59)+.14),0,1)**(1/2.2); im=aces(1.08*np.maximum(z*vig[...,None],0)**1.05)
Image.fromarray((np.clip(im+rg.normal(size=(H,W,1))*.0035,0,1)*255+.5).astype('u1')).save(sys.argv[2])
