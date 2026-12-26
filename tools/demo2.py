"""listening example 1 of DOEDEL: the Scottish one, then the German one as a baritone. Usage: tools/build.sh, then demo2.py OUT.wav"""
import sys;sys.path.insert(0,'tools')
import demo as d
from demo import *
P['kind']=23
SCOT=dict(kind=0,root=70,drones=.60,reed=.46,warm=.80,life=.55,beat=.8,wood=.60,room=.40,size=.52,volume=.32,sloppy=.4)
GER=dict(kind=1,root=57,drones=.60,reed=.50,warm=.35,life=.65,beat=1.0,wood=.55,room=.36,size=.46,volume=.32,sloppy=.5)
def scot(rng=np.random.default_rng(4)):
    ev=[(.25,'bag',.80),(1.0,'bag',1.)];t=2.9;ev+=[(t,'on',Ee),(t+.002,'gate',1.)];t+=1.7
    for n,L,k in[(A,1.9,'g'),(H,1.9,'d')]:
        for m,x in orn(k,n):ev.append((t,'on',m));t+=x;L-=x
        ev.append((t,'on',n));t+=L
    for n,L,k in tune[:17]:
        if n==H and L>4:L=3.4
        L=L*.84*(1+.018*rng.normal());e=t+L;t+=.012*rng.normal()
        for m,x in orn(k,n):ev.append((t,'on',m));t+=x*(1+.14*rng.normal())
        ev.append((t,'on',n));t=e
    return ev+[(t,'gate',0.),(t+.02,'bag',0.)],t+1.9
a1=[(0,2,'c'),(7,2,'h'),(7,1,'s'),(5,1,''),(3,1,''),(5,1,''),(7,2,'h'),(3,1,''),(5,1,''),(2,2,'c'),(-2,2,''),(0,2,'c'),(7,2,'h'),(8,1,''),(7,1,''),(5,1,'h'),(7,1,''),(3,1,'c'),(2,1,''),(-2,1,''),(2,1,'')]
b1=[(12,2,'s'),(10,1,''),(8,1,''),(7,2,'h'),(8,1,''),(10,1,''),(7,1,'h'),(5,1,''),(3,1,''),(5,1,''),(7,3,'h'),(7,1,'s'),(5,1,''),(7,1,''),(8,1,'h'),(5,1,''),(7,1,'h'),(3,1,''),(5,1,''),(2,1,'c'),(3,1,''),(2,1,''),(-2,1,''),(2,1,'')]
def ger(rng=np.random.default_rng(9)):
    G=lambda k,n:{'c':[(7,.040),(10,.036)],'h':[(12,.040)],'s':[(-2,.045)]}.get(k,[])      # crushed fifth, a quick top note, a cut to the lowest tone
    ev=[(.2,'bag',1.22),(1.0,'bag',1.)];t=2.6;ev+=[(t,'on',7),(t+.002,'gate',1.)];t+=1.6
    seq=[(0,1.9,'c'),(-2,1.5,'')]
    e8=.265;seq+=[(n,L*e8,k) for n,L,k in a1+[(0,3,'c'),(0,1,'s')]+a1+[(0,4,'c')]+b1+[(0,9,'c')]]
    for i,(n,L,k) in enumerate(seq):
        if i>1 and L<.3:L*=1.06 if i%2 else .95
        e=t+L*(1+.02*rng.normal())
        for m,x in G(k,n):ev.append((t,'on',m));t+=x*(1+.18*rng.normal())
        ev.append((t,'on',n));t=e
    return ev+[(t,'gate',0.),(t+.03,'bag',0.)],t+2.6
if __name__=='__main__':
    ev,T=scot();x=render(ev,T,**SCOT);ev2,T2=ger();y=render(ev2,T2,**GER)
    r=lambda z:np.sqrt((z[4*48000:-3*48000]**2).mean());y*=r(x)/r(y)*1.05;z=np.concatenate([x,y]);print('scottish 0 ..',round(T,1),'german ..',round(T+T2,1),'peaks',abs(x).max(),abs(y).max(),np.isnan(z).any());z=z/abs(z).max()*.8;wavfile.write(sys.argv[1],48000,(z*32767).astype('i2'))
    b=lambda y:(lambda S,f:[round(float(10*np.log10(S[(f>=a)&(f<c)].sum()/S.sum()+1e-12)),1) for a,c in((20,120),(120,300),(300,800),(800,1600),(1600,2500),(2500,4000),(4000,8000),(8000,16000))])(abs(np.fft.rfft(y*np.hanning(len(y))))**2,np.fft.rfftfreq(len(y),1/48000))
    for nm,w,e,S,TT in(('scottish',x,ev,SCOT,T),('german',y,ev2,GER,T2)):
        dr=render([q for q in e if q[1]!='gate'],TT,**S);full=render(e,TT,**S);q=slice(5*48000,int((TT-4)*48000));print(nm,'mix',b(w[q].mean(1)),'\n   chanter',b((full-dr)[q].mean(1)),'over drones',round(float(20*np.log10((full-dr)[q].std()/dr[q].std())),1))
