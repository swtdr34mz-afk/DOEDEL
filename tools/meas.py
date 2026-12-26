import numpy as np,sys,glob
from scipy.io import wavfile
def f0(x,sr,guess):
    n=len(x);w=np.hanning(n);S=abs(np.fft.rfft(x*w,4*n));f=np.fft.rfftfreq(4*n,1/sr)
    best=(0,guess)
    for c in np.arange(-150,151,1.):
        g=guess*2**(c/1200);v=sum(np.log(S[max(0,int(round(g*h/f[1]))-2):int(round(g*h/f[1]))+3].max()+1) for h in range(1,13))
        if v>best[0]:best=(v,g)
    return best[1]
def harm(x,sr,g,N=40):
    n=len(x);w=np.hanning(n);S=abs(np.fft.rfft(x*w,2*n));f=np.fft.rfftfreq(2*n,1/sr);o=[]
    for h in range(1,N+1):
        a=(f>g*(h-.12))&(f<g*(h+.12));o.append(20*np.log10(S[a].max()+1e-9) if a.any() and g*h<sr*.45 else -200)
    return np.array(o)
def hnr(x,sr,g):  # periodic vs rest
    T=sr/g;n=len(x);k=np.arange(int(4*T),n);y=np.interp(k-T*4,np.arange(n),x);r=x[k]-y;return 10*np.log10((x[k]**2).mean()/((r**2).mean()/2+1e-12))
if __name__=='__main__':
    for p in sorted(glob.glob('ref/ghb/*.wav')):
        sr,x=wavfile.read(p);x=x.astype(float);n=len(x);y=x[int(n*.3):int(n*.3)+int(sr*1.0)]
        S=abs(np.fft.rfft(y*np.hanning(len(y))));f=np.fft.rfftfreq(len(y),1/sr)
        print(p.split('/')[-1],round(n/sr,2),'peaks',sorted(np.round(f[np.argsort(S)[-6:]],0).tolist()))
