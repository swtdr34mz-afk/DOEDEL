"""overtones (level and phase) of real pipes -> dsp/measured.inc. Source: Great Highland bagpipe, IowaSpaceWizard, freesound pack 29644, CC0. Only numbers are kept, no sound."""
import numpy as np,sys
sys.path.insert(0,'tools')
from scipy.io import wavfile
from meas import f0
D='ref/ghb/FS_GHB_';K=40
NOTES=[('lowG',-2,427),('lowA',0,487),('B',2,548),('C',4,611),('D',5,656),('E',7,737),('F',9,812.3),('highG',10,874.8),('highA',12,982.3)]
def refine(y,sr,g):
    t=np.arange(len(y))/sr
    for _ in range(3):
        num=den=0
        for h in range(1,9):
            z=y*np.exp(-2j*np.pi*g*h*t);n=len(z)//2;w=np.hanning(n);a=(z[:n]*w).sum();b=(z[n:2*n]*w).sum();d=np.angle(b/a)/(2*np.pi*n/sr)/h;W=abs(a)*abs(b);num+=W*d;den+=W
        g+=num/den
    return g
out=['/* written by tools/table.py: level (dB) and phase of every overtone, measured on real pipes (public domain recordings, CC0) */','struct Row { int step; float lv[%d], ph[%d]; };'%(K,K),'static const Row ROWS[] = {']
f=lambda a:', '.join(('%.1f'%x).rstrip('0').rstrip('.')+('f' if '.' in ('%.1f'%x).rstrip('0').rstrip('.') else '') if abs(x)>.04 else '0' for x in a)
p2=lambda a:', '.join('%.2ff'%x for x in a)
for nm,st,g in NOTES:
    sr,x=wavfile.read(D+nm+'.wav');x=x.astype(float);L=[];P=[]
    y=x[int(.6*sr):int(2.8*sr)];g=refine(y[:sr//2],sr,f0(y[:sr//2],sr,g));n=int(sr*.12);w=np.hanning(n);w/=w.sum()
    for s in range(0,len(y)-n,n//2):
        t=(np.arange(n)+s)/sr;c=np.array([(y[s:s+n]*w*np.exp(-2j*np.pi*g*h*t)).sum() if g*h<sr*.46 else 1e-9 for h in range(1,K+1)]);c=c*np.exp(-1j*np.angle(c[0])*np.arange(1,K+1));L.append(abs(c)**2);P.append(c)
    lv=10*np.log10(np.mean(L,0)+1e-9);ph=np.angle(np.mean(P,0));lv-=10*np.log10((10**(lv/10)).sum());out.append('    {%d, {%s},\n        {%s}},'%(st,f(np.maximum(lv,-75)),p2(ph)));print(nm,round(g,2),np.round(lv[:12],1))
out.append('};')
# drones: bass at 122.49 h, two tenors a hair apart near 244.43 h
sr,x=wavfile.read(D+'drone.wav');x=x.astype(float);y=x[2*sr:16*sr];n=len(y);S=abs(np.fft.rfft(y*np.hanning(n),4*n));q=np.fft.rfftfreq(4*n,1/sr)
def pk(hz,w):
    a=(q>hz-w)&(q<hz+w);return 20*np.log10(S[a].max()+1e-9)
M=64;bass=np.array([pk(122.488*h,.10+.012*h) for h in range(1,M+1)]);ten=np.array([pk(244.43*h,.12+.03*h) for h in range(1,M//2+1)])
r=bass[0];bass-=r;ten-=r
for nm,v in(('BASS',bass),('TENOR',ten)):out.append('static const float %s[%d] = {%s};'%(nm,len(v),f(np.maximum(v,-75))));print(nm,np.round(v,1))
open('dsp/measured.inc','w').write('\n'.join(out)+'\n')
