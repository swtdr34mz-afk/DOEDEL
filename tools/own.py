import numpy as np,sys
from scipy.io import wavfile
import matplotlib;matplotlib.use('Agg');import matplotlib.pyplot as plt
fig,ax=plt.subplots(4,1,figsize=(18,18))
for i,n in enumerate(('german','scottish')):
    sr,x=wavfile.read(f'own/{n}_m.wav');x=x/32768.;print(n,round(len(x)/sr,2),'peak',abs(x).max(),'rms',20*np.log10(x.std()))
    S=np.zeros(32769);N=65536
    for s in range(0,len(x)-N,N//2):S+=abs(np.fft.rfft(x[s:s+N]*np.hanning(N)))**2
    f=np.fft.rfftfreq(N,1/sr);t=S.sum();print(' bands',[round(float(10*np.log10(S[(f>=a)&(f<b)].sum()/t+1e-12)),1) for a,b in((20,120),(120,300),(300,800),(800,1600),(1600,2500),(2500,4000),(4000,8000),(8000,16000))])
    d=10*np.log10(S);pk=[j for j in range(3,len(d)-3) if d[j]==d[j-3:j+4].max() and f[j]>40 and f[j]<2600];pk=sorted(pk,key=lambda j:-d[j])[:26];print(' peaks',[(round(float(f[j]),1),round(float(d[j]-d.max()),1)) for j in sorted(pk)])
    ax[2*i].specgram(x,NFFT=8192,Fs=sr,noverlap=7000,vmin=-140,vmax=-40,cmap='magma');ax[2*i].set_ylim(0,1500);ax[2*i].set_title(n)
    ax[2*i+1].specgram(x,NFFT=4096,Fs=sr,noverlap=3500,vmin=-140,vmax=-40,cmap='magma');ax[2*i+1].set_ylim(0,8000)
plt.tight_layout();plt.savefig('/tmp/own.png',dpi=62)
