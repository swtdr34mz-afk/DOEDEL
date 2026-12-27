"""the tunes of the listening examples as plain keys (no ornaments: GRACE has to find them), for dd_test OUT.wav play SOUND FILE: keys.py scottish|german|split OUT.txt"""
import sys;sys.path.insert(0,'tools')
from demo3 import *
WH={-2:59,0:60,2:62,3:64,4:64,5:65,7:67,8:69,9:69,10:71,12:72}; st={g_:-2,A:0,B:2,Cs:4,D:5,Ee:7,Fs:9,G:10,H:12}
def scottish(q=.92): return [(st[n],L*q) for n,L,k in [(A,.9,''),(A,1.6,'g'),(Ee,1.8,'d'),(D,1.6,'t'),(H,2.2,'d')]+tune[1:16]+[(D,4.5,'t')]]
def german(): e8=.265; return [(7,1.6),(0,1.9),(-2,1.5)]+[(n,L*e8) for n,L,k in a1+[(0,3,'c'),(0,1,'s')]+a1+[(0,4,'c')]+b1+[(0,9,'c')]]
if __name__=='__main__':
    ev=[]; t=.5; seq=scottish() if sys.argv[1]!='german' else german()
    for n,L in seq: ev+=[(t,'on',WH[n]),(t+L*.93,'off',WH[n])]; t+=L
    if sys.argv[1]=='split':
        ev.insert(0,(0,'set','21 1')); b=.5
        for k,L in ((48,4.),(48,4.),(52,4.),(50,4.),(48,4.),(53,4.),(50,4.),(48,8.)): ev+=[(b,'on',k),(min(t,b+L*.97),'off',k)]; b+=L
        ev=[e for e in ev if e[0]<=t+.01]
    open(sys.argv[2],'w').write('\n'.join(f'{a:.3f} {b} {c}' if b!='set' else f'0 set {c}' for a,b,c in ev))
