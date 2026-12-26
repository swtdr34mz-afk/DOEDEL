import struct,numpy as np,os
from scipy.io import wavfile
d=open('ref/PipePlayer/Resources/SoundFonts/FreesoundGHB.sf2','rb').read()
def chunks(b,o,e):
    while o<e-8:
        i=b[o:o+4];n=struct.unpack('<I',b[o+4:o+8])[0];yield i,o+8,n;o+=8+n+(n&1)
R={}
for i,o,n in chunks(d,12,len(d)):
    if i==b'LIST':
        for j,p,m in chunks(d,o+4,o+n):R[j]=(p,m)
smp=np.frombuffer(d,'<i2',R[b'smpl'][1]//2,R[b'smpl'][0]);p,m=R[b'shdr'];os.makedirs('ref/ghb',exist_ok=True)
for q in range(p,p+m-46,46):
    nm,s,e,ls,le,sr,key,cor,_,t=struct.unpack('<20sIIIIIBbHH',d[q:q+46]);nm=nm.split(b'\0')[0].decode().replace(' ','_').replace('/','_')
    x=smp[s:e];wavfile.write(f'ref/ghb/{nm}.wav',sr,x);print(nm,sr,key,cor,round(len(x)/sr,2),'rms',round(float(np.sqrt((x.astype(float)**2).mean())),0))
