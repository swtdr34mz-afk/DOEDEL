import sys;sys.path.insert(0,'tools')
import numpy as np
from demo import *
from meas import hnr
from scipy.io import wavfile
r=lambda y:20*np.log10(np.sqrt((y**2).mean())+1e-12)
def bands(y,sr):
    S=abs(np.fft.rfft(y*np.hanning(len(y))))**2;f=np.fft.rfftfreq(len(y),1/sr);t=S.sum();return [round(10*np.log10(S[(f>=a)&(f<b)].sum()/t+1e-12),1) for a,b in((20,120),(120,300),(300,800),(800,1600),(1600,2500),(2500,4000),(4000,8000),(8000,16000))]
over={a:float(b) for a,b in(z.split('=') for z in sys.argv[1:])}
ev,T=song();full=render(ev,T,**over);dro=render([q for q in ev if q[1]!='gate'],T,**over);mel=full-dro
s=slice(5*48000,54*48000);print('chanter vs drones dB',round(r(mel[s])-r(dro[s]),1),'peak',abs(full).max(),'crest',round(20*np.log10(abs(full).max())-r(full[s]),1))
print('bands 20 120 300 800 1.6k 2.5k 4k 8k 16k');print(' mix    ',bands(full[s].mean(1),48000));print(' chanter',bands(mel[s].mean(1),48000));print(' drones ',bands(dro[s].mean(1),48000))
sr,d=wavfile.read('ref/ghb/FS_GHB_lowA.wav');print(' real lowA',bands(d.astype(float)[sr:3*sr],sr))
# dry chanter: steadiness and pitch
ev2=[(0,'bag',1.)]+[(0,'on',0),(.01,'gate',1.)];t=2.;st=[0,2,4,5,7,9,10,12]
R=[1,9/8,5/4,4/3,3/2,5/3,7/4,2]
for k in st[1:]:ev2.append((t,'on',k));t+=2.
o={**over,'room':0,'drones':-3};y=render(ev2,t,**o).mean(1).astype(float)
for i,k in enumerate(st):
    z=y[int((2*i+.5)*48000):int((2*i+1.9)*48000)];g=440*2**((62-69)/12)*R[i];tt=np.arange(len(z))/48000;lev=[];
    for h in range(1,9):
        c=z*np.exp(-2j*np.pi*g*h*tt);w=np.hanning(1200);c=np.convolve(c,w/w.sum(),'same')[1200:-1200:64];lev.append((20*np.log10(abs(c)+1e-9)).std())
        if h==1:ce=np.diff(np.unwrap(np.angle(c)))*48000/64/2/np.pi/g*1731
    print(k,'cents',round(ce.mean(),2),'std',round(ce.std(),2),'HNR',round(hnr(z[:24000],48000,g*2**(ce.mean()/1731*1.0)),1),'lev std',np.round(lev,1))
# clicks: energy above 9 kHz in 1 ms windows, against its median
from scipy.signal import butter,sosfilt
q=sosfilt(butter(6,9000,'hp',fs=48000,output='sos'),full[:,0].astype(float));e=np.sqrt((q[:len(q)//48*48].reshape(-1,48)**2).mean(1));m=np.sqrt((full[s]**2).mean());i=e.argsort()[::-1][:5];print('>9k bursts dB rel mix',[(round(j/1000,2),round(20*np.log10(e[j]/m),1)) for j in i],'median',round(20*np.log10(np.median(e)/m),1))
