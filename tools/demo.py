"""the listening example. Usage: tools/build.sh, then demo.py OUT.wav [name=value ...]"""
import ctypes as C,numpy as np,sys
from scipy.io import wavfile
E=C.CDLL('/tmp/pipes.so');F=C.c_float;V=C.c_void_p;I=C.c_int;PF=C.POINTER(F)
E.mk.restype=V;E.mk.argtypes=[F];E.st.argtypes=[V,I,F];E.set.argtypes=[V];E.on.argtypes=[V,I];E.rn.argtypes=[V,PF,PF,I]
P=dict(drones=0,reed=1,warm=2,life=3,beat=4,wood=5,room=6,size=7,volume=8,sloppy=9,root=20,bag=21,gate=22)
SET=dict(root=62,drones=.62,reed=.46,warm=.70,life=.55,beat=.8,wood=.55,room=.40,size=.52,volume=.32,sloppy=.4)
g_,A,B,Cs,D,Ee,Fs,G,H=-2,0,2,4,5,7,9,10,12
up={A:D,B:D,Cs:D,D:Ee,Ee:Fs,Fs:G}
def orn(k,n):
    if k=='g':return [(G,.036)]
    if k=='d':return ([(G,.034)] if n<G else [])+([(n,.050),(up[n],.034)] if n in up else [(n,.055),(G,.042)])
    if k=='t':return [(g_,.046),(D,.030),(Cs,.042)]            # throw on D
    if k=='b':return [(G,.034),(A,.052),(g_,.036),(A,.046),(g_,.036)]   # birl
    if k=='r':return [(g_,.040),(D,.030),(g_,.040)]           # grip
    return []
q=.90
tune=[(A,1,'g'),(D,2,'t'),(Fs,.5,'g'),(D,.5,''),(Fs,2,'d'),(Ee,1,'g'),(D,2,'r'),(B,1,'g'),(A,2,'b'),(A,1,'g'),
 (D,2,'t'),(Fs,.5,'g'),(D,.5,''),(Fs,2,'d'),(Ee,1,'d'),(H,4.6,'d'),(Fs,.5,''),(H,.5,'g'),
 (H,2,'d'),(Fs,.5,'g'),(D,.5,''),(Fs,2,'d'),(Ee,1,'g'),(D,2,'r'),(B,1,'g'),(A,2,'b'),(A,1,'g'),
 (D,2,'t'),(Fs,.5,'g'),(D,.5,''),(Fs,2,'d'),(Ee,1,'g'),(D,4.4,'t')]
def song(rng=np.random.default_rng(4)):
    ev=[(.25,'bag',.80),(1.15,'bag',1.)];t=3.3
    ev+=[(t,'on',Ee),(t+.002,'gate',1.)];t+=1.6
    for n,d,k in[(A,2.6,'g'),(Ee,2.6,'d'),(H,2.6,'d')]:
        for m,x in orn(k,n):ev.append((t,'on',m));t+=x;d-=x
        ev.append((t,'on',n));t+=d
    for n,d,k in tune:
        d=d*q*(1+.018*rng.normal());e=t+d;t+=.012*rng.normal()
        for m,x in orn(k,n):ev.append((t,'on',m));t+=x*(1+.14*rng.normal())
        ev.append((t,'on',n));t=e
    ev+=[(t,'gate',0.),(t+.02,'bag',0.)];return ev,t+3.2
def render(ev,secs,sr=48000,**over):
    e=E.mk(sr)
    for a,x in {**SET,**over}.items():E.st(e,P[a],x)
    E.set(e);n=int(secs*sr);L=np.zeros(n,'f4');R=np.zeros(n,'f4');at=0
    for q in sorted(ev,key=lambda q:q[0])+[(secs,'end')]:
        to=min(n,int(q[0]*sr))
        while at<to:m=min(16,to-at);E.rn(e,L[at:].ctypes.data_as(PF),R[at:].ctypes.data_as(PF),m);at+=m
        if q[1]=='on':E.on(e,q[2])
        elif q[1]!='end':E.st(e,P[q[1]],q[2])
    return np.stack([L,R],1)
if __name__=='__main__':
    over={a:float(b) for a,b in(z.split('=') for z in sys.argv[2:])};ev,T=song();x=render(ev,T,**over);print('len',round(T,1),'peak',abs(x).max(),'nan',np.isnan(x).any());x=x/abs(x).max()*.8;wavfile.write(sys.argv[1],48000,(x*32767).astype('i2'))
