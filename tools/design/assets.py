"""The plugin's pictures from the renders of scene.py: assets.py DIR ../../res/gui     (DIR: a.exr b.exr c.exr d.exr, joined by join.py from the shares a.. to d..)
panel.jpg 200 % at rest with everything that is written, lit.jpg the same with everything alight; german.jpg, german-lit.jpg the other pipe; src/Keys.h = where things are.
mist_s00.jpg .. mist_g28.jpg: the cord with its tassels, MIST from 0 to 1, colour beside its mask; free.jpg: where the cloth lies free, the Scot's above the German's (DIR/mist: the single shares s.., g.., k, h).
What turns (the grain of the caps, the pointers) and what changes (the brooch, the display) is drawn by the plugin."""
import sys,os,math,re,glob,numpy as np,cv2,OpenEXR
from PIL import Image,ImageDraw,ImageFont
from scipy import ndimage as nd
D,OUT=sys.argv[1],sys.argv[2]; H_=os.path.dirname(os.path.abspath(__file__)); sys.path.insert(0,H_); import maps as Q; F=H_+'/fonts/'; K=2; W,H=1500*K,960*K; S=2; k=S*K; os.makedirs(OUT,exist_ok=True)
load=lambda n:OpenEXR.File(f'{D}/{n}.exr').channels()['RGBA'].pixels[...,:3].astype('f4')
src=open(H_+'/scene.py').read(); g_=lambda n:eval(re.search(r'\b'+n+r'=(\([^)]*\)|\[[^\]]*\]|[\d.]+)',src)[1]); KX=[588+159*i for i in range(6)]; assert '588+159*i' in src and '652+92*i' in src; KY,BIG,SW,DSW,BRO,HEAD,BZ,DY,TY,AZ=[g_(n) for n in ('KY','BIG','SW','DSW','BRO','HEAD','BZ','DY','TY','AZ')]
T,DIST=math.radians(13),34.; ct,s_=math.cos(T),math.sin(T)
def U(px,py,h=0.): a,b=(px-750)/(100*DIST),(480-py)/(100*DIST); d=(a,s_+b*ct,-ct+b*s_); t=(h-ct*DIST)/d[2]; return a*t,-s_*DIST+d[1]*t
def P(x,y,h): v=(x,y+s_*DIST,h-ct*DIST); dep=v[1]*s_-v[2]*ct; return 750+100*DIST*x/dep,480-100*DIST*(v[1]*ct+v[2]*s_)/dep
mx,my=U(*BRO,BZ); on=lambda n,R,h=BZ+.02:P(mx+R*math.sin(math.radians(30*n)),my+R*math.cos(math.radians(30*n)),h)
SANS,NAME='Alegreya-Droehnt','Chango-Regular'; font=lambda n,s:ImageFont.truetype(F+n+'.ttf',int(s*k)); new=lambda:Image.new('L',(W*S,H*S),0); down=lambda im:cv2.resize(np.asarray(im),(W,H),interpolation=cv2.INTER_AREA).astype('f4')/255
def put(im,x,y,t,s,sp=0,anchor='m',f=SANS,v=255):
    d=ImageDraw.Draw(im); f=font(f,s); w=[d.textlength(q,font=f)+sp*k for q in t]; w[-1]-=sp*k; X=x*k-(sum(w)/2 if anchor=='m' else 0); b=f.getbbox('H'); oy=(b[1]+b[3])/2
    for q,a in zip(t,w): d.text((X,y*k-oy),q,font=f,fill=v); X+=a
G=lambda a,s:cv2.GaussianBlur(a,(0,0),s) if s<12 else cv2.resize(cv2.GaussianBlur(cv2.resize(a,(a.shape[1]//4,a.shape[0]//4),interpolation=cv2.INTER_AREA),(0,0),s/4),(a.shape[1],a.shape[0]),interpolation=cv2.INTER_LINEAR)
sh=lambda m,dy,dx:cv2.warpAffine(m,np.float32([[1,0,dx],[0,1,dy]]),(m.shape[1],m.shape[0]))
fib=Q.field((H,W),5*K,5*K,3,3).astype('f4'); wear=Q.field((H,W),2.2*K,2.2*K,8,3).astype('f4'); yy,xx=np.mgrid[0:H,0:W].astype('f4'); grain=np.random.default_rng(2).normal(size=(H,W,1)).astype('f4')*.0035
LIT=np.array([1.,.215,.013],'f4')*1.25; WHITE=np.array([1.,.62,.18],'f4'); aces=lambda z:np.clip((z*(2.51*z+.03))/(z*(2.43*z+.59)+.14),0,1)**(1/2.2)
ux,uy=(xx+.5)/W-.5,(yy+.5)/H-.5; vig=1-.36*Q.st(.42,.95,np.sqrt(ux**2*1.1+uy**2*1.05)*1.35)[...,None]
def bloom(z): sm=cv2.resize(np.minimum(np.maximum(z-.60,0),4.),(W//(4*K),H//(4*K)),interpolation=cv2.INTER_AREA); bl=sum(w*cv2.GaussianBlur(sm,(0,0),q) for q,w in ((2.5,.13),(8,.09),(26,.05))); return cv2.resize(bl.astype('f4'),(W,H),interpolation=cv2.INTER_CUBIC)
show=lambda z,bl,v:aces(1.08*np.maximum((z+bl)*v,0)**1.05); grade=lambda z:show(z,bloom(z),vig)+grain
share=lambda n:OpenEXR.File(glob.glob(f'{D}/mist/**/*_{n}.exr',recursive=True)[0]).channels()['RGBA'].pixels[...,:3].astype('f4')
save=lambda im,n,q=90:Image.fromarray((np.clip(im,0,1)*255+.5).astype('u1')).save(OUT+'/'+n,quality=q,subsampling=0)
WORDS=(('OFF',610,TY,20),('LIGHT',686,TY,20),('MEDIUM',785,TY,20),('HEAVY',887,TY,20), ('OFF',1093,TY,20),('LIGHT',1169,TY,20),('WARM',1259,TY,20),('DARK',1346,TY,20), ('SCOTTISH',792,HEAD,20),('GERMAN',898,HEAD,20), ('0',1030,HEAD,19),('\u22121',1070,HEAD,19),('\u22122',1114,HEAD,19)); GWORDS=WORDS[:-3]+(('+1',1030,HEAD,19),('0',1070,HEAD,19),('\u22121',1114,HEAD,19)); MISTW=('MIST',432,868,21); CORD=(290,380,212,490); CN=29; HX1,HX2=332,368
BOX=tuple(slice(a*K,(a+b)*K) for a,b in ((CORD[1],CORD[3]),(CORD[0],CORD[2])))
DRONES=((437.2,131.9),(465.2,203.3),(443.7,275.3)),((568.4,154.0),(565.5,257.3),(565.5,257.3))      # their stones, measured in the pictures
HOLES=((652.0,368.3),(743.7,368.0),(834.9,367.7),(926.8,368.2),(1018.3,368.1),(1110.1,367.6),(1202.5,368.0))
def picture(ger):
    FOIL=np.array([.86,.60,.29] if ger else [.80,.76,.67],'f4'); z,l=load('c' if ger else 'a'),load('d' if ger else 'b'); more=np.maximum(l-z,0); more[more.max(-1)<.0015]=0; del l
    bare=share('gxx' if ger else 'sxx'); e_=np.zeros(bare.shape[:2],'f4'); e_[14:-14,14:-14]=1; e_=cv2.GaussianBlur(e_,(0,0),5)[...,None]; z[BOX]=z[BOX]*(1-e_)+bare*e_; q=slice(440*K,850*K),slice(386*K,496*K); g_2=np.zeros((820,220),'f4'); g_2[16:-16,8:-8]=1; more[q]*=1-cv2.GaussianBlur(g_2,(0,0),4)[...,None]      # the cord hangs in pictures of its own
    # a hole is deep: the light stands in its middle and sinks towards the wall, and it falls on the wood around it
    for (hx,hy),hr in zip(HOLES,(.095,.100,.108,.112,.118,.128,.138)):
        R=hr*(1.12 if ger else 1.)*103; q=slice(int((hy-60)*K),int((hy+60)*K)),slice(int((hx-60)*K),int((hx+60)*K)); r=np.hypot((xx[q]+.5)/K-hx,(yy[q]+.5)/K-hy-.05*R); inside=np.clip((1.14*R-r)/2.,0,1); out=np.clip((r-R)/1.5,0,1)*np.exp(-np.maximum(r-R,0)/7.)
        prof=.16+1.75*np.exp(-(r/(.60*R))**2); more[q]=more[q]*(1+(prof-1)*inside)[...,None]+(np.exp(-(r/(.42*R))**2)*inside)[...,None]*np.array([1.2,.62,.17],'f4')+out[...,None]*(LIT*.05+z[q]*LIT*2.6)
    def inlay(z,m,col,gain=1.5,floor=.46):
        lum=G(z.max(-1),14*K); L=(floor+.9*lum/(lum+.22))[...,None]; edge=np.clip(sh(m,-1.0*K,-.8*K)-m,0,1)[...,None]; z=z*(1-.6*edge); return (z*(1-m[...,None])+m[...,None]*col*(1+.10*fib[...,None])*L*gain).astype('f4')
    # ---- foil, stamped into the leather
    g=new(); tag=Image.open(H_+'/../../res/swtdr34mz-tag.png').convert('RGBA'); a=tag.split()[3]; hh=int(28*k); a=a.resize((int(a.width*hh/a.height),hh),Image.LANCZOS); g.paste(255,(int(44*k),int((HEAD-14)*k)),a)
    for x,t in zip(SW,('SCALE','BLACK KEYS','MPE')): put(g,x+15,TY,t,18.5,.5,'l')
    for x,t in zip(DSW,('HOLD','SPLIT')): put(g,x+15,DY,t,18.5,.5,'l')
    for i,t in enumerate(('REED','WOOD','WARM','JUICE','GRACE','LIFE','BEAT','VIBRATO','BAG','ROOM','SIZE','VOLUME')): put(g,KX[i%6],KY[i//6]-98,t,21,1.3)
    put(g,BIG[0],DY,'DRONES',25,2.2); put(g,990,HEAD,'OCT',19,1.); put(g,540,TY,'SAG',24,1.6); put(g,1016,TY,'TAPE',24,1.6); wd=new(); [put(wd,x,y,t,s,1.) for t,x,y,s in (*(GWORDS if ger else WORDS),MISTW)]; words=down(wd); worn=np.clip(1.0-.55*np.clip(wear-1.15,0,1)+.06*fib,0,1); z=inlay(z,np.maximum(down(g),words)*worn,FOIL)
    # ---- the name: a bag blown up tight. A ridge of light above, shade below, a stitched edge
    n=Image.new('L',(W*S,130*k),0); put(n,552,HEAD+4,'DÖDEL',47,1.5,f=NAME); A=np.asarray(n).astype('f4')/255; d_=nd.distance_transform_edt(A>.5)/k; hgt=np.sqrt(np.clip(1-(1-np.clip(d_/6.5,0,1))**2,0,1)); hgt=nd.gaussian_filter(hgt,.7*k); gy,gx=np.gradient(hgt*6.5,1/k); nz=1/np.sqrt(1+gx**2+gy**2); lx,ly,lz=-.50,-.62,.60; dif=np.clip((-gx*lx-gy*ly+lz)*nz,0,1); hx_,hy_,hz=lx,ly,lz+1; q=math.sqrt(hx_**2+hy_**2+hz**2); sp=np.clip((-gx*hx_-gy*hy_+hz)*nz/q,0,1)**60
    full=lambda a:np.pad(cv2.resize(a.astype('f4'),(W,130*K),interpolation=cv2.INTER_AREA),((0,H-130*K),(0,0))); am=full(A)
    if not ger: yk,xk=np.mgrid[0:130*k,0:W*S].astype('f4')/(100*k); x0=int(400*k); x1=int(700*k); base=np.zeros((130*k,W*S,3),'f4'); base[:,x0:x1]=Q.tartan(xk[:,x0:x1]+.0775,yk[:,x0:x1]+.37,100*k,.0125,5)[0]*2.6; q_=base[:,x0:x1]; lum=q_.sum(-1,keepdims=True); yel=np.clip((q_[...,1:2]-.30)*4,0,1); base[:,x0:x1]=q_*(.42+.58*yel)+(1-yel)*.58*np.array([.40,.020,.022])*(.45+.55*np.clip(lum/.30,0,1.3))
    else: gr=Q.field((130*k,W*S),5*k,1.6*k,5,4)[...,None]; base=np.array([.205,.080,.024])*(1+.13*gr).astype('f4')
    s0=nd.shift(nd.gaussian_filter(am,3.*K),(4*K,3*K),order=1); z=z*(1-.75*s0*(1-am))[...,None]; body=np.stack([full(base[...,i]*(.16+2.3*dif**1.5)*A) for i in range(3)],-1)+full(sp*A)[...,None]*np.array([1.,.93,.82],'f4')*(.28 if ger else .10); z=z*(1-am[...,None])+body
    E=np.exp(-((nd.distance_transform_edt(A<.5)/k-2.2)/.75)**2)*(A<.5); z=inlay(z,full(E),FOIL,1.7,.6)
    # ---- engraved into the silver, gold in the wood: which drone
    b=new(); s1=19.5 if ger else 16
    for t,x,y in (('BASS',508,169),('FIFTH',508,269)) if ger else (('BASS',505,143),('TENOR',560,214),('TENOR',530,286)): put(b,x,y,t,s1,.8)
    if ger: z=z*(1-.62*G(down(b),2.2*K))[...,None]; z=inlay(z,down(b)*worn,FOIL,1.55,.55)
    m=down(b)[...,None]*(0 if ger else 1); z=z*(1-.93*m)+m*np.array([.006,.004,.003],'f4'); z=z+np.clip(sh(m[...,0],1.*K,.7*K)-m[...,0],0,1)[...,None]*z*.8
    # ---- the cord, every place of it: what differs from the bare panel, and a little around it
    bl,v=bloom(z)[BOX],vig[BOX]; base=show(z[BOX],bl,v); far=cv2.GaussianBlur(base,(0,0),14); letters=1-np.clip(cv2.GaussianBlur(cv2.dilate(np.maximum(down(g),words)[BOX],np.ones((13,13))),(0,0),2.5)*1.2,0,1)
    for i in range(CN):
        f=share('%s%02d'%('g' if ger else 's',i)); d_=np.abs(f-bare).max(-1)/(bare.max(-1)+.006); m=(cv2.GaussianBlur(d_,(0,0),1.6)>.20).astype('u1'); m=cv2.morphologyEx(cv2.morphologyEx(m,cv2.MORPH_OPEN,np.ones((3,3))),cv2.MORPH_CLOSE,np.ones((15,15))); n_,l_,st_,_=cv2.connectedComponentsWithStats(m); m=np.isin(l_,[j for j in range(1,n_) if st_[j,4]>.2*st_[1:,4].max()]).astype('u1')
        m=np.clip(cv2.GaussianBlur(cv2.dilate(m,cv2.getStructuringElement(cv2.MORPH_ELLIPSE,(17,17))).astype('f4'),(0,0),3.2)*1.15-.05,0,1)*letters; q=show(z[BOX]*(1-m[...,None])+f*m[...,None],bl,v); w=np.clip(cv2.GaussianBlur((m>0).astype('f4'),(0,0),3)*2,0,1)[...,None]; q=q*w+far*(1-w)
        Image.fromarray((np.clip(np.concatenate([q,np.repeat(m[...,None],3,2)],1),0,1)*255+.5).astype('u1')).save(f"{OUT}/mist_{'g' if ger else 's'}{i:02d}.jpg",quality=86,subsampling=0,optimize=True)
    still=grade(z)
    # ---- everything alight: the stones and the holes of the other render, the words from inside
    l=z*(1-.9*words[...,None])+more+(1.35*words+.30*G(words,3*K)+.40*G(words,8*K))[...,None]*LIT+.30*words[...,None]*WHITE; return still,grade(l)
for ger,n in ((0,'panel'),(1,'german')): a,b=picture(ger); save(a,n+'.jpg'); save(b,'lit.jpg' if not ger else 'german-lit.jpg')
# ---- where the mist can lie: thinner where something stands in it
F_=[share(n)[...,0] for n in ('kxx','hxx')]; F_=[np.clip(a,0,1)*(.30+.70*Q.st(.45,1.,cv2.GaussianBlur(np.clip(a,0,1),(0,0),7*K))) for a in F_]; fy,fx=np.mgrid[0:F_[0].shape[0],0:W].astype('f4')/K; fy+=90; t_=np.clip(((fx-330)*100+(fy-404)*36)/(100**2+36**2),0,1); d_=np.hypot(fx-330-100*t_,fy-404-36*t_); F_=[a*Q.st(16,70,d_)*(1-Q.st(372,436,fy)*(1-Q.st(24,120,np.minimum(fx,1500-fx)))) for a in F_]      # none where the cord comes out of the dark, and it ends softly beside the apron
Image.fromarray((np.concatenate(F_)*255+.5).astype('u1')).save(OUT+'/free.jpg',quality=88)
# ---- where things are
def axis(px,py,big): h=AZ+.05; R=.70 if big else .335; x,y=U(px,py,h); return P(x,y,h+.96*(.52*R+.20))
AX=[axis(KX[i%6],KY[i//6],False) for i in range(12)]+[axis(*BIG,True)]; mid=[P(*U(KX[i%6],KY[i//6],AZ+.05),AZ+.09) for i in range(12)]+[P(*U(*BIG,AZ+.05),AZ+.09)]; f=lambda v:', '.join('%.1ff'%q for q in v); xs=lambda v:f(a for a,b in v); ys=lambda v:f(b for a,b in v); TONES,NOTES=[on(i,1.035,BZ+.04) for i in range(12)],[on(i,.815) for i in range(12)]; 
open(H_+'/../../src/Keys.h','w').write(f'''/* made by tools/design/assets.py: where things are on the panel */
#pragma once
static constexpr float KNOB_X[6] = {{ {f(KX)} }}, KNOB_Y[2] = {{ {f(KY)} }}, BIG_X = {BIG[0]:.1f}f, BIG_Y = {BIG[1]:.1f}f, RING_X[13] = {{ {xs(mid)} }}, RING_Y[13] = {{ {ys(mid)} }}, AXIS_X[13] = {{ {xs(AX)} }}, AXIS_Y[13] = {{ {ys(AX)} }},
    BEAD_X[5] = {{ {f((*SW,*DSW))} }}, BEAD_Y[5] = {{ {f([TY]*3+[DY]*2)} }}, DRONE_X[2][3] = {{ {{ {xs(DRONES[0])} }}, {{ {xs(DRONES[1])} }} }}, DRONE_Y[2][3] = {{ {{ {ys(DRONES[0])} }}, {{ {ys(DRONES[1])} }} }},
    DISC_X = {P(mx,my,BZ+.02)[0]:.1f}f, DISC_Y = {P(mx,my,BZ+.02)[1]:.1f}f, TONE_X[12] = {{ {xs(TONES)} }}, TONE_Y[12] = {{ {ys(TONES)} }}, NOTE_X[12] = {{ {xs(NOTES)} }}, NOTE_Y[12] = {{ {ys(NOTES)} }},
    HOLE_X[7] = {{ {xs(HOLES)} }}, HOLE_Y[7] = {{ {ys(HOLES)} }}, WORD_X[14] = {{ {f(q[1] for q in (*WORDS,MISTW))} }}, WORD_Y[14] = {{ {f(q[2] for q in (*WORDS,MISTW))} }}, HEAD_Y = {HEAD:.1f}f;
static constexpr int CORD[4] = {{ {', '.join(map(str,CORD))} }}, CORDS = {CN};      /* the pictures of the cord */
'''); print(open(H_+'/../../src/Keys.h').read())
