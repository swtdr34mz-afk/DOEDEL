import numpy as np,sys
from scipy.io import wavfile
import matplotlib;matplotlib.use('Agg');import matplotlib.pyplot as plt
sr,x=wavfile.read(sys.argv[1]);m=x.mean(1)/32768;fig,ax=plt.subplots(3,1,figsize=(17,12))
ax[0].plot(np.arange(0,len(m),50)/sr,m[::50],lw=.3);ax[0].margins(0)
ax[1].specgram(m,8192,sr,noverlap=7000,vmin=-150,vmax=-40,cmap='magma');ax[1].set_ylim(0,6000)
a=int(float(sys.argv[3])*sr) if len(sys.argv)>3 else int(12.6*sr);ax[2].specgram(m[a:a+int(1.6*sr)],1024,sr,noverlap=960,vmin=-130,vmax=-40,cmap='magma');ax[2].set_ylim(0,6000)
plt.tight_layout();plt.savefig(sys.argv[2],dpi=70)
