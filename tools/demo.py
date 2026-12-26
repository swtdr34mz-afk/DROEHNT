"""the listening example. Usage: tools/build.sh, then demo.py OUT.wav"""
import ctypes as C,numpy as np,sys
from scipy.io import wavfile
E=C.CDLL('/tmp/droehnt.so');F=C.c_float;V=C.c_void_p;I=C.c_int;PF=C.POINTER(F)
E.mk.restype=V;E.mk.argtypes=[F];E.st.argtypes=[V,I,F];E.on.argtypes=[V,I,I,F];E.off.argtypes=[V,I,I];E.rn.argtypes=[V,PF,PF,I];E.steps.argtypes=[V,PF,I]
P=dict(inst=0,air=1,vib=2,vibhz=3,wood=4,warm=6,life=7,room=9,size=10,vol=11,reed=16,level=20,beat=21,warble=22,wide=23)
K=dict(inst=1,air=.40,vib=.55,vibhz=4.6,wood=.50,warm=.40,life=.50,room=.34,size=.66,vol=.36,reed=.52,level=.88,beat=6)
D=52  # E3
def g(k,v=.6): return (.085,k,v)
phrases=[
 [(3.0,64,.80)],[(2.8,59,.78)],[g(69),(3.0,71,.84)],                      # single tones, each its own breath
 [g(62),(1.9,64,.84),(.34,67,.80),(.34,64,.74),(.5,62,.72),(2.3,59,.78)],
 [(.38,59,.70),(.38,62,.76),(.38,64,.80),g(69),(1.9,67,.88),(.42,69,.82),(.36,67,.78),(.42,64,.74),g(62),(2.2,64,.80)],
 [(.15,64,.76),(.15,67,.80),(.15,69,.84),(1.5,71,.92),(.17,69,.80),(.17,67,.78),(.17,64,.76),(.17,62,.74),(.7,59,.76),g(57),(.5,59,.72),(.45,55,.72),(4.4,52,.86)]]
ev=[];t=.3
for i,p in enumerate(phrases):
    t0=t; ev.append((t0+.012,'on',1,D,.74))
    for j,(d,k,v) in enumerate(p): last=j==len(p)-1; ev+=[(t,'on',0,k,v),(t+d+(0 if last else .015),'off',0,k)]; t+=d
    if i==5: ev+=[(t-3.2+x,'warble',float(np.interp(x,[0,.5,2.0,2.7],[0,.8,.8,0]))) for x in np.arange(0,2.72,.03)]
    ev.append((t+.03,'off',1,D)); t+=.75
def render(ev,secs,sr=48000,**over):
    e=E.mk(sr)
    for a,x in {**K,**over}.items(): E.st(e,P[a],x)
    s=(F*5)(4,7,9,11,2); E.steps(e,s,5); n=int(secs*sr);L=np.zeros(n,'f4');R=np.zeros(n,'f4');at=0
    def go(to):
        nonlocal at
        while at<to: m=min(64,to-at);E.rn(e,L[at:].ctypes.data_as(PF),R[at:].ctypes.data_as(PF),m);at+=m
    for q in sorted(ev,key=lambda q:q[0]):
        go(int(q[0]*sr))
        if q[1]=='on':E.on(e,*q[2:])
        elif q[1]=='off':E.off(e,*q[2:])
        else:E.st(e,P[q[1]],q[2])
    go(n);return np.stack([L,R],1)
if __name__=='__main__':
    x=render(ev,t+2.5);a=render(ev,t+2.5,level=0);d=x-a
    r=lambda y:20*np.log10(y.std()+1e-9)
    print('len',t+2.5,'peak',abs(x).max(),'nan',np.isnan(x).any(),'mel',r(a),'drone',r(d),'max step',abs(np.diff(x,axis=0)).max())
    for nm,y in(('mel',a),('drone',d)):
        for c,lab in((.8,'n1'),(4.6,'n2')):
            z=y[int(c*48000):int((c+2)*48000)].mean(1);S=20*np.log10(abs(np.fft.rfft(z*np.hanning(len(z))))+1e-9);f=np.fft.rfftfreq(len(z),1/48000)
            f0=(440*2**((( {'n1':64,'n2':59}[lab] if nm=='mel' else D)-69)/12));b=lambda q:S[(f>q*.97)&(f<q*1.03)]
            sel=(f>f0*.97)&(f<f0*1.03);pk=f[sel][S[sel].argmax()]
            print(nm,lab,'cents',round(1200*np.log2(pk/f0),1),'harm',[round(b(f0*h).max()-b(f0).max(),1) for h in range(1,9)],'air>3k',round(10*np.log10((10**(S[f>3000]/10)).sum()/(10**(S/10)).sum()),1))
    x=x/abs(x).max()*.8;wavfile.write(sys.argv[1],48000,(x*32767).astype('i2'))
