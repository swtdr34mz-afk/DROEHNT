"""the listening example of the BASS DRONE FLUTE. Usage: tools/build.sh, then demo_bass.py OUT.wav"""
import demo
from demo import *
D=28  # E1, 41 Hz
g=lambda k,v=.6:(.11,k,v)
phrases=[
 [(3.6,40,.84)],[(3.4,47,.80)],[g(50),(3.4,52,.84)],
 [g(50),(2.4,52,.84),(.5,55,.80),(.5,52,.76),(.7,50,.74),(2.8,47,.80)],
 [(.5,47,.72),(.5,50,.76),(.5,52,.80),g(57),(2.2,55,.86),(.6,52,.78),(.5,50,.74),(.6,47,.76),(.6,43,.76),(6.0,40,.88)]]
def events(phrases,D):
    ev=[];t=.3
    for i,p in enumerate(phrases):
        ev.append((t+.012,'on',1,D,.80))
        for j,(d,k,v) in enumerate(p): last=j==len(p)-1; ev+=[(t,'on',0,k,v),(t+d+(0 if last else .015),'off',0,k)]; t+=d
        if i==len(phrases)-1: ev+=[(t-4.6+x,'warble',float(np.interp(x,[0,.8,3.2,4.2],[0,.6,.6,0]))) for x in np.arange(0,4.22,.03)]
        ev.append((t+.04,'off',1,D)); t+=1.0
    return ev,t
B=dict(inst=2,beat=12,level=1.0,vol=.36,room=.32,size=.70,vibhz=4.0)
if __name__=='__main__':
    ev,t=events(phrases,D); x=render(ev,t+3,**B); a=render(ev,t+3,**{**B,'level':0}); d=x-a
    from scipy.signal import butter,sosfilt
    spk=butter(2,90,'hp',fs=48000,output='sos'); r=lambda y:round(20*np.log10(y.std()+1e-9),1)
    print('len',round(t+3,1),'peak',abs(x).max(),'nan',np.isnan(x).any(),'step',abs(np.diff(x,axis=0)).max(),'dc',x.mean())
    for i in range(0,int(t),3): z=slice(i*48000,(i+3)*48000); print(i,'mel',r(a[z]),'drone',r(d[z]),'| small speaker',r(sosfilt(spk,a[z],axis=0)),r(sosfilt(spk,d[z],axis=0)))
    z=d[48000*1:48000*4].mean(1);S=20*np.log10(abs(np.fft.rfft(z*np.hanning(len(z))))+1e-9);f=np.fft.rfftfreq(len(z),1/48000);f0=41.203;b=lambda q:S[(f>q*.98)&(f<q*1.02)].max();print('drone overtones',[round(float(b(f0*k)-b(f0)),1) for k in range(1,11)])
    x=x/abs(x).max()*.8;wavfile.write(sys.argv[1],48000,(x*32767).astype('i2'))
