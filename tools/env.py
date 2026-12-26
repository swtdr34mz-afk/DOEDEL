import numpy as np
from scipy.io import wavfile
np.set_printoptions(linewidth=220,suppress=True,precision=1)
def track(n,lo,hi,t0,t1,drone):
    sr,x=wavfile.read(f'own/{n}_m.wav');x=x/32768.;N=4096;H=480;w=np.hanning(N);out=[];c=lo*2**(np.arange(0,1200*np.log2(hi/lo),8)/1200);f=np.fft.rfftfreq(4*N,1/sr);hs=np.arange(1,11)
    idx=np.round(np.outer(c,hs)/f[1]).astype(int);ok=np.ones(idx.shape)
    for d in drone:   # partials that sit on a drone's do not vote
        q=np.outer(c,hs)/d;ok*=(abs(q-np.round(q))*d>9)
    for s in range(int(t0*sr),min(int(t1*sr),len(x)-N),H):
        S=20*np.log10(abs(np.fft.rfft(x[s:s+N]*w,4*N))+1e-6);v=(S[idx]*ok).sum(1)/ok.sum(1).clip(3);j=v.argmax();out.append((s/sr,c[j],v[j]-np.median(v)))
    return sr,x,np.array(out)
if __name__=='__main__':
    for n,lo,hi,t0,t1,dr in(('german',370,950,3.4,46,(110,165)),('scottish',390,980,6,47.5,(117,234))):
        sr,x,T=track(n,lo,hi,t0,t1,dr);ce=1200*np.log2(T[:,1]/440);h,e=np.histogram(ce,bins=np.arange(-300,1400,20));
        print(n,[(int(e[i]+10),int(h[i])) for i in range(len(h)) if h[i]>len(T)*.008])
        # note sequence
        seq=[];cur=None;st=0
        for i,z in enumerate(np.round(ce/100)):
            if z!=cur:
                if cur is not None and i-st>=3:seq.append((int(cur),round((i-st)*.01,2)))
                cur=z;st=i
        print(' ',seq[:70])
        # colour over frequency, relative to each note's own power, only partials away from the drones
        P=[]
        for s0 in range(2,len(T)-2):
            if np.ptp(ce[s0-2:s0+3])>20:continue
            g=T[s0,1];s=int(T[s0,0]*sr);S=abs(np.fft.rfft(x[s:s+4096]*np.hanning(4096),16384));f=np.fft.rfftfreq(16384,1/sr);hh=np.arange(1,int(10000/g));lv=np.array([20*np.log10(S[(f>g*h*.992)&(f<g*h*1.008)].max()+1e-6) for h in hh]);good=np.array([all(abs(g*h/d-round(g*h/d))*d>14 for d in dr) for h in hh]);tot=10*np.log10((10**(lv/10)).sum());P+=[(g*h,l-tot) for h,l,o in zip(hh,lv,good) if o]
        P=np.array(P);b=440*2**(np.arange(-1,27)/6);print('  colour',[(int(a),round(float(np.median(P[(P[:,0]>a*2**(-1/12))&(P[:,0]<a*2**(1/12)),1])),1)) for a in b if ((P[:,0]>a*2**(-1/12))&(P[:,0]<a*2**(1/12))).sum()>20])
    sr,x=wavfile.read('own/german_m.wav');x=x/32768.;y=x[int(2.62*sr):int(3.45*sr)];S=20*np.log10(abs(np.fft.rfft(y*np.hanning(len(y)),1<<18))+1e-9);f=np.fft.rfftfreq(1<<18,1/sr)
    for g in(110,165):
        w=lambda g:sum(S[(f>g*h-1)&(f<g*h+1)].max() for h in(1,2,4,5,7));gg=max(np.arange(g-4,g+4,.05),key=w);lv=np.array([S[(f>gg*h-2.5)&(f<gg*h+2.5)].max() for h in range(1,41)]);print('drone',round(gg,2),lv-lv.max())
