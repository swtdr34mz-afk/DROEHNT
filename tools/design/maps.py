"""Everything that is painted by numbers: wood, leather, tree slices, what is burnt in. Linear colours, places in panel units / 100"""
import numpy as np, cv2, math
from scipy import ndimage as nd
pi=math.pi
st=lambda a,b,x:(lambda t:t*t*(3-2*t))(np.clip((np.asarray(x,'f4')-a)/(b-a),0,1))
def field(shape,cx,cy,seed,oct=4,ro=.5):      # smooth noise around 0, spread about 1; cx, cy = size of its biggest lumps in pixels
    r=np.random.default_rng(seed); h,w=shape; z=np.zeros(shape,'f4'); a=1.; n=0.
    for _ in range(oct):
        gx,gy=max(3,int(w/cx)+4),max(3,int(h/cy)+4); g=r.normal(size=(gy,gx)).astype('f4'); mx,my=np.meshgrid((np.arange(w)/cx+1).astype('f4'),(np.arange(h)/cy+1).astype('f4')); z+=a*cv2.remap(g,mx,my,cv2.INTER_CUBIC,borderMode=cv2.BORDER_REFLECT); n+=a*a; a*=ro; cx=max(cx/2,1.); cy=max(cy/2,1.)
    return z/math.sqrt(n)*1.35
def lines(shape,n,L,seed,ang=.03,w=1,lo=.2,shift=4):
    r=np.random.default_rng(seed); z=np.zeros(shape,'f4'); h,wd=shape
    for _ in range(n): x,y=r.uniform(0,wd),r.uniform(0,h); l=L*r.uniform(.25,1.6); a=r.normal(0,ang); cv2.line(z,(int(x*16),int(y*16)),(int((x+l*math.cos(a))*16),int((y+l*math.sin(a))*16)),float(r.uniform(lo,1)),w,cv2.LINE_AA,shift)
    return z
lerp=lambda a,b,t:np.asarray(a,'f4')*(1-t[...,None])+np.asarray(b,'f4')*t[...,None]
def ramp(t,stops): x=[s[0] for s in stops]; return np.stack([np.interp(t,x,[s[1][i] for s in stops]) for i in range(3)],-1).astype('f4')
KINDS=dict(
 cherry=dict(cols=[(0,(.115,.030,.0058)),(.35,(.27,.082,.0145)),(.62,(.43,.155,.030)),(1,(.60,.255,.062))],pore=(.045,.012,.003),freq=4.3,curl=.55),
 walnut=dict(cols=[(0,(.011,.0045,.0024)),(.35,(.030,.0120,.0058)),(.65,(.068,.029,.0130)),(1,(.135,.064,.030))],pore=(.004,.002,.001),freq=5.0,curl=1.05))
def board(X,Y,Z,kind,seed,ppu):
    """a board cut from a trunk: X along it. -> colour, height, roughness 0..1"""
    k=KINDS[kind]; sh=X.shape; f=lambda a,b,s,o=4,r=.5:field(sh,a*ppu,b*ppu,seed*100+s,o,r)
    yc=.25+.45*np.sin(X*.20+seed)+.10*f(4.5,2.2,1,2); zc=.55-.135*np.abs(X-1.2-1.7*(seed%3))**1.25+.13*f(4.2,2.,2,2); R=np.hypot(Y-yc,(Z-zc)*1.0)+.016*f(2.6,.16,3,3); p=R*k['freq']+.30*f(7,1.8,4,2); fr=p-np.floor(p); ring=fr**2.2*(1-st(.93,1.,fr)); own=np.sin(np.floor(p)*12.9898)*43758.5453; own=own-np.floor(own)
    fib=f(.95,.010,5,3,.7); fine=f(.35,.0055,6,2,.7); patch=f(1.9,.6,7,3); curl=f(.16,1.3,8,2,.4)*st(-.2,1.2,f(2.6,1.2,9,2))
    t=.60-.36*ring*(.55+.45*own)+.105*fib+.060*fine+.080*patch+.050*k['curl']*curl+.05*(own-.5); c=ramp(np.clip(t,0,1),k['cols'])
    area=sh[0]*sh[1]/ppu**2; po=lines(sh,int(area*95),.085*ppu,seed+1,.02); po=np.maximum(po*.8,lines(sh,int(area*70),.045*ppu,seed+2,.02)*.6)*(.35+.65*st(.1,.8,fr)); c=lerp(c,k['pore'],np.clip(po*.62,0,1))
    ray=lines(sh,int(area*30),.05*ppu,seed+3,.03,1); c=c*(1+.10*ray[...,None])
    gum=np.zeros(sh,'f4'); r=np.random.default_rng(seed+4)
    for _ in range(int(area*.55)): x,y=r.uniform(0,sh[1]),r.uniform(0,sh[0]); l=ppu*r.uniform(.02,.13); cv2.ellipse(gum,(int(x),int(y)),(max(1,int(l)),max(1,int(ppu*r.uniform(.004,.010)))),r.normal(0,3),0,360,float(r.uniform(.4,1)),-1,cv2.LINE_AA)
    c=lerp(c,np.array(k['pore'])*1.2,np.clip(gum*.8,0,1)); h=.5+.05*fib-.16*po-.04*ring+.05*curl; ro=np.clip(.5+.16*patch+.22*po-.10*curl,0,1); return c,h,ro
def waves(X,Y,srcs,lam):      # rings around several places, as they add up
    z=0
    for x,y,a in srcs: d=np.hypot(X-x,Y-y); z=z+a*np.cos(2*pi*d/lam)
    return z
def treeslice(n,seed,R,rgroove,wg,vals=None,big=False,kind=0):
    """a slice of a branch, n x n pixels over +-R*1.15: colour, height, roughness, resin 0..1, angle 0..1 along the 270 degrees, outline"""
    r=np.random.default_rng(seed); q=R*1.15; y,x=np.mgrid[0:n,0:n].astype('f4'); X=(x-n/2+.5)/n*2*q; Y=-(y-n/2+.5)/n*2*q; T=np.arctan2(X,Y); D=np.hypot(X,Y); ph=r.uniform(0,6.28,9); am=r.normal(size=9)
    wob=lambda t:(.030*am[0]*np.cos(2*t+ph[0])+.022*am[1]*np.cos(3*t+ph[1])+.012*am[2]*np.cos(5*t+ph[2])+.008*am[3]*np.cos(7*t+ph[3])); out=lambda t:R*(.965+np.clip(wob(t),-.06,.045))
    O=out(T); u=D/O; ppu=n/(2*q); f=lambda a,s,o=3,ro=.5:field((n,n),a*ppu,a*ppu,seed*50+s,o,ro)
    s=u*(1+(wob(T)*.8)*(1-u))+ .006*f(.12*max(1,R),1)+.010*f(.5*max(1,R),2,2); N=(13 if not big else 24); s=np.maximum(s,0); p=(s**.80)*N+.25*f(.9,3,1); fr=p-np.floor(p); own=np.sin(np.floor(p)*12.9898+seed)*43758.5453; own=own-np.floor(own); ring=fr**2.6*(1-st(.90,1,fr))
    A=[((.38,.130,.028),(.135,.032,.0058),(.050,.0115,.0025)),((.30,.118,.034),(.085,.0255,.0066),(.034,.0095,.0028)),((.43,.175,.045),(.165,.049,.0100),(.066,.0170,.0036))][kind]; heart=st(.62,.30,s+.05*f(.4,4,2)); c=lerp(A[0],A[1],heart*.86); c=lerp(c,A[2],np.clip(ring*(.45+.55*own),0,1)); c*=(1+.10*f(.25,5))[...,None]*(1+.035*f(.03,6,2))[...,None]
    # rays and the cracks from drying
    ra=np.zeros((n,n),'f4'); c0=n/2
    for _ in range(620 if big else 330): t=r.uniform(-pi,pi); a=r.uniform(.12,.9)*R; b=min(a+r.uniform(.05,.35)*R,R*.95); cv2.line(ra,*[(int((c0+q_*math.sin(t)*ppu)*16),int((c0-q_*math.cos(t)*ppu)*16)) for q_ in (a,b)],float(r.uniform(.2,1)),1,cv2.LINE_AA,4)
    c=c*(1+.13*ra[...,None]); cr=np.zeros((n,n),'f4')
    for _ in range(r.integers(2,5)+3*big):
        t=r.uniform(-pi,pi); a0=r.uniform(.55,.8)*R; m=26; pts=[]; tt=t
        for i in range(m): d=a0+(R*1.02-a0)*i/(m-1); tt+=r.normal(0,.007); pts.append((d,tt))
        for i in range(m-1): w=max(1,int(round((.004+.020*(i/m)**1.6*R)*ppu))); cv2.line(cr,*[(int((c0+d*math.sin(e)*ppu)*16),int((c0-d*math.cos(e)*ppu)*16)) for d,e in (pts[i],pts[i+1])],1.,w,cv2.LINE_AA,4)
    c=lerp(c,(.010,.004,.002),np.clip(cr*.93,0,1)); saw=field((n,n),n*.6,2.2*ppu/100,seed+9,2)
    bark=st(.915,.945,u+.012*f(.05,7)); c=lerp(c,(.030,.014,.008),bark); cam=st(.88,.905,u)*(1-bark); c=lerp(c,A[0],cam*.55)
    # the ring that was let in with resin follows the wood
    g=rgroove*(1+.8*(O/R-.965))+.007*f(.55,8,2)*min(1,R); d=(D-g)/(wg/2); arc=(T+math.radians(135))/math.radians(270); end=np.minimum(arc,1-arc)*math.radians(270)*g; w_=1+.07*f(.22,9,2); m=st(1.08,.92,np.abs(d)/w_)*st(-.010,.010,end+.012*0); m=np.where(end<0,0,m)
    h=.60+-.10*ring-.35*cr+.02*ra; h=h*(1-bark)+(.40+.17*f(.045,11,3))*bark; lip=np.exp(-((np.abs(d)-1.12)/.20)**2)*(end>0); c=lerp(c,(.016,.006,.003),np.clip(lip*.75,0,1)); h=h*(1-m)+m*(.50+.10*np.clip(1-d*d,0,1)); return dict(c=c,h=h,m=m,arc=np.clip(arc,0,1),bark=bark,out=out,ro=np.clip(.45+.12*f(.2,12)+.25*bark,0,1),q=q,core=np.clip(1-np.abs(d),0,1))
