"""listening example 2: the Scottish one, the leaps before and after (JUICE). Usage: tools/build.sh, then demo3.py OUT.wav"""
import sys;sys.path.insert(0,'tools')
from demo2 import *
P['juice']=24
NEW=dict(SCOT,juice=.95,wood=.70)
SC=[g_,A,B,Cs,D,Ee,Fs,G,H]
def run(p,n,L):
    """how he gets from p to n: up = a slur through the holes just below, down = he falls a hole too far and comes back, the same tone again = a low cut"""
    i=SC.index(n);j=SC.index(p) if p in SC else i
    if L<.5:return []
    if i>j+1:return [(SC[k],.062) for k in range(max(j+1,i-2),i)]
    if i==j:return [(SC[max(0,i-1)],.070)]
    if i<j:return [(SC[max(0,i-1)],.066)] if i>0 else []
    return [(SC[max(0,i-2)],.060)]
def line(seq,t,q,ornf,rng,p=None):
    ev=[]
    for n,L,k in seq:
        L=L*q*(1+.018*rng.normal());e=t+L;t+=.010*rng.normal()
        for m,x in ornf(p,n,L,k):ev.append((t,'on',m));t+=x*(1+.14*rng.normal())
        ev.append((t,'on',n));t=e;p=n
    return ev,t
def part(new,seq,q,strike=2.6):
    rng=np.random.default_rng(4);ev=[(.2,'bag',.80),(.8,'bag',1.)];t=strike
    f=(lambda p,n,L,k:run(p,n,L)) if new else (lambda p,n,L,k:orn(k,n))
    ev+=[(t,'on',A),(t+.002,'gate',1.)];t+=.9
    e,t=line(seq,t,q,f,rng,A);return ev+e+[(t,'gate',0.),(t+.02,'bag',0.)],t
if __name__=='__main__':
    a=tune[1:10];b=[(A,1.6,'g'),(Ee,1.8,'d'),(D,1.6,'t'),(H,2.2,'d')]+tune[1:16]+[(D,4.5,"t")]
    ev,T=part(0,a,.84);x=render(ev,T+1.6,**SCOT);ev2,T2=part(1,b,.92);y=render(ev2,T2+3,**NEW)
    r=lambda z:np.sqrt((z[4*48000:9*48000]**2).mean());y*=r(x)/r(y);z=np.concatenate([x,y]);print('before 0 ..',round(len(x)/48000,1),'after ..',round(len(z)/48000,1),'peaks',abs(x).max(),abs(y).max(),np.isnan(z).any());z=z/abs(z).max()*.8;wavfile.write(sys.argv[1],48000,(z*32767).astype('i2'))
