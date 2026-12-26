"""puts the shares together: join.py DIR OUT.exr FIRSTLETTERS   (places from jobs.txt; an overlap is cut in its middle)"""
import sys,os,glob,numpy as np,OpenEXR
D,out,pre=sys.argv[1:4]; J=[l.split() for l in open(os.path.join(os.path.dirname(os.path.abspath(__file__)),'jobs.txt')) if l.startswith(pre)]; k=int(J[0][1])/100; R=[(*map(int,j[4:8]),j[0]) for j in J]; W=max(x+w for x,y,w,h,_ in R); H=max(y+h for x,y,w,h,_ in R); z=np.zeros((round(H*k),round(W*k),4),'f4'); n=lambda v:round(v*k)
for x,y,w,h,name in R:
    a=OpenEXR.File(glob.glob(D+'/**/*_'+name+'.exr',recursive=True)[0]).channels()['RGBA'].pixels.astype('f4'); l=max([(x+b[0]+b[2])/2 for b in R if b[0]<x<b[0]+b[2] and b[1]==y] or [x]); t=max([(y+b[1]+b[3])/2 for b in R if b[1]<y<b[1]+b[3] and b[0]==x] or [y]); r,q=min(n(x)+a.shape[1],z.shape[1]),min(n(y)+a.shape[0],z.shape[0]); z[n(t):q,n(l):r]=a[n(t)-n(y):q-n(y),n(l)-n(x):r-n(x)]
OpenEXR.File({'compression':OpenEXR.ZIP_COMPRESSION,'type':OpenEXR.scanlineimage},{'RGBA':z.astype('f2')}).write(out)
