"""The panel as it will look in use, from renders of scene.py: writing, values, what glows. draft.py OUT.png (scottish|german) IN.exr [IN.exr Y ...]"""
import sys,os,math,re,numpy as np,cv2,OpenEXR
from PIL import Image,ImageDraw,ImageFont
from scipy import ndimage as nd
H_=os.path.dirname(os.path.abspath(__file__)); sys.path.insert(0,H_); import maps as Q; F=H_+'/fonts/'; GER=sys.argv[2]=='german'; W,H=1500,960; k=4; z=np.zeros((H,W,3),'f4')
for f,y in zip(sys.argv[3::2],sys.argv[4::2]): q=OpenEXR.File(f).channels(); q=q['RGBA' if 'RGBA' in q else 'RGB'].pixels[...,:3].astype('f4'); K=q.shape[1]/W; q=cv2.resize(q,(W,round(q.shape[0]/K)),interpolation=cv2.INTER_AREA) if K!=1 else q; z[int(y):int(y)+q.shape[0]]=q
src=open(H_+'/scene.py').read(); g_=lambda n:eval(re.search(r'\b'+n+r'=(\([^)]*\)|\[[^\]]*\]|[\d.]+)',src)[1]); KX=[588+159*i for i in range(6)]; KY,BIG,SW,DSW,BRO,HEAD,BZ,DY,TY=[g_(n) for n in ('KY','BIG','SW','DSW','BRO','HEAD','BZ','DY','TY')]
T,DIST=math.radians(13),34.; ct,s_=math.cos(T),math.sin(T)
def U(px,py,h=0.): a,b=(px-750)/(100*DIST),(480-py)/(100*DIST); d=(a,s_+b*ct,-ct+b*s_); t=(h-ct*DIST)/d[2]; return a*t,-s_*DIST+d[1]*t
def P(x,y,h): v=(x,y+s_*DIST,h-ct*DIST); dep=v[1]*s_-v[2]*ct; return 750+100*DIST*x/dep,480-100*DIST*(v[1]*ct+v[2]*s_)/dep
mx,my=U(*BRO,BZ); on=lambda n,R,h=BZ+.02:P(mx+R*math.sin(math.radians(30*n)),my+R*math.cos(math.radians(30*n)),h)
SANS,NAME='AlegreyaSansSC-ExtraBold','Chango-Regular'; font=lambda n,s:ImageFont.truetype(F+n+'.ttf',int(s*k)); new=lambda:Image.new('L',(W*k,H*k),0); down=lambda im:np.asarray(im.resize((W,H),Image.LANCZOS)).astype('f4')/255
def put(im,x,y,t,s,sp=0,anchor='m',f=SANS,v=255):
    d=ImageDraw.Draw(im); f=font(f,s); w=[d.textlength(q,font=f)+sp*k for q in t]; w[-1]-=sp*k; X=x*k-(sum(w)/2 if anchor=='m' else 0); b=f.getbbox('H'); oy=(b[1]+b[3])/2
    for q,a in zip(t,w):
        if q.isdigit() or q=='\u2212': h=font('Alegreya-Droehnt',s); bh=h.getbbox('H'); d.text((X,y*k-(bh[1]+bh[3])/2),q,font=h,fill=v)
        else: d.text((X,y*k-oy),q,font=f,fill=v)
        X+=a
    return sum(w)/k
LIT=np.array([1.,.215,.013]); FOIL=np.array([.80,.76,.67]) if not GER else np.array([.86,.60,.29]); add=np.zeros((H,W),'f4'); white=np.zeros((H,W),'f4'); fib=Q.field((H,W),5,5,3,3); wear=Q.field((H,W),2.2,2.2,8,3); yy,xx=np.mgrid[0:H,0:W].astype('f4'); rg=np.random.default_rng(2)
def inlay(z,m,col,gain=1.5,floor=.46):
    lum=nd.gaussian_filter(z.max(-1),14); L=(floor+.9*lum/(lum+.22))[...,None]; edge=np.clip(nd.shift(m,(-1.0,-.8),order=1)-m,0,1)[...,None]; z=z*(1-.6*edge); return z*(1-m[...,None])+m[...,None]*col*(1+.10*fib[...,None])*L*gain
# ---- foil, stamped into the leather
g=new(); lit=new(); tag=Image.open(H_+'/../../res/swtdr34mz-tag.png').convert('RGBA'); a=tag.split()[3]; hh=int(28*k); a=a.resize((int(a.width*hh/a.height),hh),Image.LANCZOS); g.paste(255,(int(44*k),int((HEAD-14)*k)),a)
for x,t in zip(SW,('SCALE','BLACK KEYS','MPE')): put(g,x+15,TY,t,18.5,.5,'l')
for x,t in zip(DSW,('HOLD','SPLIT')): put(g,x+15,DY,t,18.5,.5,'l')
for i,t in enumerate(('REED','WOOD','WARM','JUICE','GRACE','LIFE','BEAT','VIBRATO','BAG','ROOM','SIZE','VOLUME')): put(g,KX[i%6],KY[i//6]-98,t,21,1.3)
put(g,BIG[0],DY,'DRONES',25,2.2)
def words(items,y,s=20,sel=()):
    for t,x in items: put(lit if t in sel else g,x,y,t,s,1.)
words((('SCOTTISH',792),('GERMAN',898)),HEAD,20,('GERMAN' if GER else 'SCOTTISH',)); words((('OCT',990),('0',1030),('\u22121',1070),('\u22122',1114)),HEAD,19,('0',))
put(g,540,TY,'SAG',24,1.6); words((('OFF',610),('LIGHT',686),('MEDIUM',785),('HEAVY',887)),TY,20,('OFF',)); put(g,1016,TY,'TAPE',24,1.6); words((('OFF',1093),('LIGHT',1169),('WARM',1259),('DARK',1346)),TY,20,('OFF',))
d=ImageDraw.Draw(g); hx1,hx2=332,368
for x in (hx1,hx2): d.ellipse([(x-13.5)*k,(HEAD-13.5)*k,(x+13.5)*k,(HEAD+13.5)*k],outline=235,width=int(1.8*k))
put(g,hx1,HEAD,'?',21); X,Y=hx2-7.6,HEAD-6.4; q=lambda p:[((X+u*.95)*k,(Y+v*.95)*k) for u,v in p]; d.polygon(q([(1.2,3.6),(11.8,3.6),(11.8,8.4),(11,10.8),(9.6,11.9),(8,12.2),(5,12.2),(3.4,11.9),(2,10.8),(1.2,8.4)]),fill=235); d.rounded_rectangle([*q([(.4,2.2)])[0],*q([(12.6,4)])[0]],.7*k,fill=235); d.arc([*q([(9.6,4.4)])[0],*q([(15.2,8.6)])[0]],-95,95,fill=235,width=int(1.5*k))
z=inlay(z,down(g)*np.clip(1.0-.55*np.clip(wear-1.15,0,1)+.06*fib,0,1),FOIL)
# ---- the name: a bag blown up tight. A ridge of light above, shade below, a stitched edge
nx=552; n=Image.new('L',(W*k,130*k),0); put(n,nx,HEAD+4,'DÖDEL',47,1.5,f=NAME); A=np.asarray(n).astype('f4')/255; D=nd.distance_transform_edt(A>.5)/k; hgt=np.sqrt(np.clip(1-(1-np.clip(D/6.5,0,1))**2,0,1)); hgt=nd.gaussian_filter(hgt,.7*k); gy,gx=np.gradient(hgt*6.5,1/k); nz=1/np.sqrt(1+gx**2+gy**2); lx,ly,lz=-.50,-.62,.60; dif=np.clip((-gx*lx-gy*ly+lz)*nz,0,1); hx_,hy_,hz=lx,ly,lz+1; l=math.sqrt(hx_**2+hy_**2+hz**2); sp=np.clip((-gx*hx_-gy*hy_+hz)*nz/l,0,1)**60
full=lambda a:np.pad(cv2.resize(a.astype('f4'),(W,130),interpolation=cv2.INTER_AREA),((0,H-130),(0,0))); am=full(A); 
if not GER: yk,xk=np.mgrid[0:130*k,0:W*k].astype('f4')/(100*k); x0=int(400*k); x1=int(700*k); base=np.zeros((130*k,W*k,3),'f4'); base[:,x0:x1]=Q.tartan(xk[:,x0:x1]+.0775,yk[:,x0:x1]+.37,100*k,.0125,5)[0]*2.6; q_=base[:,x0:x1]; lum=q_.sum(-1,keepdims=True); yel=np.clip((q_[...,1:2]-.30)*4,0,1); base[:,x0:x1]=q_*(.42+.58*yel)+(1-yel)*.58*np.array([.40,.020,.022])*(.45+.55*np.clip(lum/.30,0,1.3))
else: gr=Q.field((130*k,W*k),5*k,1.6*k,5,4)[...,None]; base=np.array([.205,.080,.024])*(1+.13*gr).astype('f4')
sh=nd.shift(nd.gaussian_filter(am,3.),(4,3),order=1); z=z*(1-.75*sh*(1-am))[...,None]; body=np.stack([full(base[...,i]*(.16+2.3*dif**1.5)*A) for i in range(3)],-1)+full(sp*A)[...,None]*np.array([1.,.93,.82])*(.10 if not GER else .28); z=z*(1-am[...,None])+body
rim=nd.gaussian_filter(A,.4*k); E=np.exp(-((nd.distance_transform_edt(A<.5)/k-2.2)/.75)**2)*(A<.5); z=inlay(z,full(E),FOIL,1.7,.6)
# ---- engraved into the silver, burnt into the wood: which drone
b=new(); s1=16 if not GER else 19
for t,x,y in ((('BASS',505,143),('TENOR',560,214),('TENOR',530,286)) if not GER else (('BASS',516,169),('FIFTH',516,269))): put(b,x,y,t,s1 if t!='TENOR' else 16,.8)
m=down(b)[...,None]; z=z*(1-.93*m)+m*np.array([.006,.004,.003]); z=z+np.clip(nd.shift(down(b),(1.,.7),order=1)-down(b),0,1)[...,None]*z*.8
# ---- the brooch
FL=['C','Db','D','Eb','E','F','Gb','G','Ab','A','Bb','B']; ROOT=9 if GER else 10; tones=[(ROOT+t)%12 for t in ((0,2,4,5,7,9,10) if not GER else (0,2,3,5,7,8,10))]
def note(im,x,y,t,s): (put(im,x,y,t,s,.2) if len(t)==1 else (put(im,x-3.5,y,t[0],s,0),flat(im,x+s*.33,y-s*.08,s)))
def flat(im,x,y,s):      # a proper flat sign
    d=ImageDraw.Draw(im); w=max(1,int(s*.085*k)); x*=k; y*=k; u=s*k; d.line([(x,y-.42*u),(x,y+.30*u)],fill=255,width=w); d.line([(x,y+.02*u),(x+.10*u,y-.045*u),(x+.19*u,y-.02*u),(x+.21*u,y+.07*u),(x+.14*u,y+.18*u),(x,y+.30*u)],fill=255,width=w,joint='curve')
cx,cy=P(mx,my,BZ+.02); put(lit,cx,cy-14,'HIGHLAND' if not GER else 'MINOR',20.5 if not GER else 29,.6); b=new(); dim=new(); put(b,cx,cy+11,'PURE',18,1.4)
if GER: put(b,cx,cy+32,'ON A',16,.8)
else: put(b,cx-4,cy+32,'ON B',16,.8); flat(b,cx+16.5,cy+31,16)
for i,t in enumerate(FL): note(b if i in tones else dim,*on(i,.815),t,18.5 if i in tones else 16)
z=inlay(z,down(b),FOIL*1.05,1.8,.66); z=inlay(z,down(dim)*.60,FOIL*.62,1.4,.5); rr=new(); x,y=on(ROOT,.815); ImageDraw.Draw(rr).ellipse([(x-14)*k,(y-14)*k,(x+14)*k,(y+14)*k],outline=255,width=int(1.6*k)); z=inlay(z,down(rr),FOIL*1.05,1.7,.6)
# ---- what glows
put(lit,1290,HEAD,'INIT',25,2.2); put(lit,1424,HEAD,'SAVE',17,.9); d=ImageDraw.Draw(lit); [d.polygon([((x-s*5)*k,(HEAD-7)*k),((x-s*5)*k,(HEAD+7)*k),((x+s*6)*k,HEAD*k)],fill=255) for x,s in ((1186,-1),(1384,1))]
t=down(lit); z=z*(1-.9*t[...,None]); add+=1.35*t+.30*nd.gaussian_filter(t,3)+.40*nd.gaussian_filter(t,8); white+=.30*t
z=z+add[...,None]*LIT*1.25+white[...,None]*np.array([1.,.62,.18])
b=np.minimum(np.maximum(z-.60,0),4.); small=cv2.resize(b,(W//4,H//4),interpolation=cv2.INTER_AREA); bl=sum(w*cv2.GaussianBlur(small,(0,0),s1) for s1,w in ((2.5,.13),(8,.09),(26,.05))); z=z+cv2.resize(bl,(W,H),interpolation=cv2.INTER_CUBIC)
ux,uy=(xx+.5)/1500-.5,(yy+.5)/960-.5; vig=1-.36*Q.st(.42,.95,np.sqrt(ux**2*1.1+uy**2*1.05)*1.35); aces=lambda z:np.clip((z*(2.51*z+.03))/(z*(2.43*z+.59)+.14),0,1)**(1/2.2); im=aces(1.08*np.maximum(z*vig[...,None],0)**1.05)
Image.fromarray((np.clip(im+rg.normal(size=(H,W,1))*.0035,0,1)*255+.5).astype('u1')).save(sys.argv[1])
