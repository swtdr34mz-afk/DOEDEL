"""The panel: a bagpipe seen from very near. SCOTTISH: drones of blackwood with combing, engraved silver and ivory rings, on a woollen tartan pinned with a brooch.
   GERMAN (-german): turned plum wood with wide bells, plaited leather, on black suede. Below lies an apron of leather with the knobs: each is the end of a drone, seen from
   above, in a ring of amber stones that glow as far as it is turned.   python3 scene.py OUTDIR PERCENT SAMPLES WHAT [x y w h [suffix]]
   WHAT: look (values and pointers), panel (nothing lit, no pointers), lit (everything alight).   1 unit = 100 panel units, camera high above, tilted a little"""
import sys,os; sys.path.insert(0,os.path.dirname(os.path.abspath(__file__)))
from kit import *
from mathutils import Vector
out,pct,spp,what=sys.argv[1],int(sys.argv[2]),int(sys.argv[3]),sys.argv[4]; os.makedirs(out,exist_ok=True); GER='german' in what; LOOK='look' in what; EM=0. if 'panel' in what else 1.; fine=pct>70
PULL,THROW=float(os.environ.get('PULL','1')),1.4      # MIST: how far the tassels are pulled out (0..1), below 0: no cord at all
# ---------------------------------------------------------------- places, also read by draft.py
KX=[588+159*i for i in range(6)]; KY=(566,786); VAL=[.46,.70,.80,.95,.60,.72, .40,.55,.50,.40,.52,.66]; BIG=(210,668); BIGV=.62; SW=(84,186,330); HEAD=57; DY=470; DSW=(70,291); TY=907; BRO=(210,268); BZ=1.06; MR=1.24; APR=(20,436,1480,944); STRAP=(12,101)
R1,R2=.60,.66       # a small ring of stones, and its outer edge
if not LOOK: VAL=[EM]*12; BIGV=EM
AMB=(1.,.21,.012); AMBD=(.050,.0125,.0012)
# ---------------------------------------------------------------- materials
SILV=(.80,.775,.73) if not GER else (.60,.385,.185); SILD=(.055,.050,.046) if not GER else (.040,.020,.009)
def metal(name,h=None,dark=None,k=.5,d=.02,ro=(.16,.36) if not GER else (.26,.50)):
    m=M(name); n=m.noise(3.,det=8,ro=.7); f=m.rng(n,.42,.80,0,.55)
    if dark: f=m.op('MAXIMUM',f,dark)
    sc=m.bump(m.noise(26,(1,9,1),det=4),.10,.004); m.set(Base_Color=m.mix(f,SILV,SILD),Metallic=1.,Roughness=m.rng(m.noise(7,det=7,ro=.65),.3,.7,*ro),Normal=m.bump(h,k,d,sc) if h else sc); return m
SIL=metal('silver')
IVO=M('ivory'); q1=IVO.noise(2.6,det=6); q2=IVO.noise(30,(1,1,.12),det=3); IVO.set(Base_Color=IVO.mix(IVO.rng(q1,.35,.75,0,.8),(.80,.63,.40),(.50,.32,.150)),Roughness=IVO.rng(q2,.3,.7,.20,.34),Subsurface_Weight=.22,Subsurface_Radius=(.05,.03,.015),Coat_Weight=.4,Coat_Roughness=.12,Normal=IVO.bump(q2,.06,.004))
def grainwood(name,cols,ro,sc=5.5,st_=(.18,1.6,1.6)): m=M(name); g=m.noise(sc,st_,9,.7,.5); p=m.noise(55,(.05,1,1),3,.7); m.set(Base_Color=m.mix(m.rng(p,.58,.70,0,.6),m.ramp(g,cols),tuple(x*.3 for x in cols[0][1])),Roughness=m.rng(g,.3,.7,*ro),Normal=m.bump(m.op('ADD',m.op('MULTIPLY',g,.4),m.op('MULTIPLY',p,-.4)),.25,.014),Coat_Weight=.7,Coat_Roughness=m.rng(m.noise(2.4,det=6),.35,.7,.05,.20)); return m
BLACK=[(.30,(.0042,.0024,.0017)),(.5,(.0100,.0056,.0038)),(.72,(.026,.0140,.0085))]; PLUM=[(.28,(.060,.0150,.0048)),(.5,(.185,.056,.0145)),(.74,(.36,.135,.036))]
WD=grainwood('capwood',PLUM if GER else BLACK,(.26,.42)); HOLE=M('hole'); HOLE.set(Base_Color=(.0015,.0010,.0008),Roughness=.7)
GEM=M('gem'); gi=GEM.noise(9,det=4,ro=.6); go_=GEM.at('gl'); ob=GEM.n('ObjectInfo'); GEM.set(Base_Color=GEM.mix(GEM.rng(gi,.35,.7),AMBD,(.13,.034,.0035)),Roughness=.05,Coat_Weight=1.,Coat_Roughness=.02,Emission_Color=GEM.mix(GEM.rng(gi,.3,.7),(1.,.135,.006),(1.,.30,.022)),Emission_Strength=GEM.op('MULTIPLY',go_,GEM.op('MULTIPLY',GEM.at('co'),GEM.rng(gi,.3,.7,.55,1.25))))
# ---------------------------------------------------------------- the cloth
SCOT=[ # y left, y right, end x, radius, kind
 (146,136,1424,'bass'),(216,210,1296,'tenor'),(286,288,1176,'tenor'),(370,374,1452,'chanter')]
GERM=[(170,160,1400,'gbass'),(268,270,1236,'gtenor'),(370,374,1452,'gchanter')]
PIPES=GERM if GER else SCOT; X0P=300; ZC=dict(bass=.44,tenor=.42,chanter=.46,gbass=.50,gtenor=.46,gchanter=.46); STOCK=dict(bass=.345,tenor=.335,chanter=.34,gbass=.42,gtenor=.40,gchanter=.36)
def axis(p,X):
    a=U(X0P,p[0],ZC[p[3]]); b=U(p[2],p[1],ZC[p[3]]); return a[1]+(b[1]-a[1])*(X-a[0])/(b[0]-a[0])
def cloth():
    ppu=(250 if fine else 130); x0,x1,y0,y1=-8.3,8.3,-5.6,5.6; w,h=int((x1-x0)*ppu),int((y1-y0)*ppu); X,Y=np.meshgrid(np.linspace(x0,x1,w,dtype='f4'),np.linspace(y1,y0,h,dtype='f4')); m=M('cloth')
    g=lambda a:[a(X_,Y_) for X_,Y_ in [np.meshgrid(np.linspace(x0,x1,1100 if fine else 700,dtype='f4'),np.linspace(y1,y0,760 if fine else 480,dtype='f4'))]][0]
    def height(X,Y):      # folds that run from the brooch, and the cloth drawn over the ends of the pipes
        bx,by=U(*BRO,BZ); d=np.hypot(X-bx,Y-by); a=np.arctan2(Y-by,X-bx); wob=Q.field(X.shape,X.shape[1]/9,X.shape[0]/7,4,2); z=.075*np.exp(-((d-2.3)/1.5)**2)*np.cos(9*a+1.1*wob+.8*d)+.050*np.sin(X*1.15+.55*Y+1.3*wob)*st(1.2,3.,d); z=z*st(.50,1.15,Y)
        lx=U(392,0,.4)[0]; bag=.93*st(lx-.05,lx-1.55,X)**.62*st(.47,.86,Y)*st(4.35,3.75,Y); z=np.maximum(z,bag+.03*wob*st(.2,.8,bag))
        for i,p in enumerate(PIPES):
            r=STOCK[p[3]]+.075; e=lx+.10+.05*np.sin(i*2.1); yy=Y-axis(p,X); k=st(e+.02,e-.42,X); rr=r*(.72+.28*k); ruck=1+.05*k*np.sin(np.arctan2(yy,.3)*13+i)*st(e-.9,e-.1,X); t=ZC[p[3]]+np.sqrt(np.clip((rr*ruck)**2-yy**2,0,9)); z=np.maximum(z,np.where((np.abs(yy)<rr)&(X<e),t,0))
        return z
    n=cv2.GaussianBlur(g(height),(0,0),1.6 if fine else 1.); gx,gy=np.meshgrid(np.linspace(x0,x1,n.shape[1]),np.linspace(y1,y0,n.shape[0]))
    if not GER:
        c,hh,fz=Q.tartan(X+.02*Y+.62,Y+.16,ppu); wear=Q.field(X.shape,1.9*ppu,1.5*ppu,21,4); c=c*(1+.13*wear)[...,None]; col,_=m.picture(c,True); _,a=m.picture(np.stack([np.clip(hh/1.1,0,1),fz,0*fz],-1)); m.set(Base_Color=col,Roughness=.88,Sheen_Weight=.35,Sheen_Roughness=.45,Sheen_Tint=(.55,.45,.40),Specular_IOR_Level=.25,Normal=m.bump(a[0],.75,.020))
    else:
        nap=Q.field(X.shape,.05*ppu,.05*ppu,3,3,.7); strok=Q.field(X.shape,1.5*ppu,.55*ppu,5,4,.6); cr=np.abs(Q.field(X.shape,1.1*ppu,.8*ppu,9,4,.55)); cr=np.exp(-(cr/.045)**2)*st(.2,1.1,Q.field(X.shape,2.*ppu,2.*ppu,11,2)); v=np.clip(.5+.16*nap+.22*strok-.35*cr,0,1); c=Q.ramp(v,[(0,(.0035,.0028,.0026)),(.5,(.0240,.0185,.0155)),(1,(.075,.056,.045))]); col,_=m.picture(c,True); _,a=m.picture(np.stack([np.clip(.5+.13*nap-.35*cr,0,1),nap*0,nap*0],-1)); m.set(Base_Color=col,Roughness=.93,Sheen_Weight=.8,Sheen_Roughness=.35,Sheen_Tint=(.6,.48,.40),Specular_IOR_Level=.2,Normal=m.bump(a[0],.8,.03))
    grid(np.stack([gx,gy,n-.03],-1)[::-1],m,'cloth',cu=((gx-x0)/(x1-x0))[::-1],cv=((gy-y0)/(y1-y0))[::-1])
cloth()
# ---------------------------------------------------------------- pipes: turned on a lathe. A part = (length, what it is, radius at both ends)
def wave(kind,t,n,r0,r1):      # radius and material (0 wood, 1 silver, 2 ivory) along a part, t 0..1, n = length in units
    b=r0+(r1-r0)*t; z=0*t
    if kind=='comb': return b-.020*(1-np.abs(np.sin(t*n/.062*pi))**.6),z
    if kind=='bead': return r0+(r1-r0)*np.sqrt(np.clip(1-(2*t-1)**2,0,1)),z
    if kind=='cove': return r0-(r0-r1)*np.sqrt(np.clip(1-(2*t-1)**2,0,1))**1.4,z
    if kind=='ferrule': return b+.010*np.maximum(np.exp(-((t*n-.030)/.017)**2),np.exp(-(((1-t)*n-.030)/.017)**2)),z+1
    if kind=='slide': return b,z+1
    if kind=='mount': return r0+(r1-r0)*np.clip(1-np.abs(2*t-1)**5.,0,1)**.5-.035*np.exp(-((t-.5)/.13)**2)*0,z+2
    if kind=='ivring': return r0+(r1-r0)*np.sqrt(np.clip(1-(2*t-1)**2,0,1)),z+2
    if kind=='bell': return r0+(r1-r0)*t**2.3,z
    if kind=='lip': return r0+.035*np.sqrt(np.clip(1-(2*t-1)**2,0,1)),z
    return b,z
FIT={
 'tenor':[(1.10,'plain',.335,.330),(.10,'bead',.335,.385),(.46,'ferrule',.335,.335),(1.05,'slide',.185,.185),(.17,'mount',.30,.455),(.36,'ferrule',.340,.340),(.07,'bead',.31,.36),(1.30,'comb',.315,.300),(.09,'bead',.30,.345),(.62,'swell',.285,.285),(.09,'bead',.30,.340),(.16,'cove',.30,.215),(.09,'bead',.30,.340),(1.05,'comb',.300,.300),(.10,'bead',.30,.35),(.95,'swell2',.275,.300),(.12,'ivring',.31,.40),(.42,'cup',.33,.33),(.17,'mount',.33,.43)],
 'bass':[(1.02,'plain',.345,.340),(.10,'bead',.345,.395),(.46,'ferrule',.345,.345),(.90,'slide',.185,.185),(.17,'mount',.30,.465),(.34,'ferrule',.345,.345),(.07,'bead',.32,.37),(1.12,'comb',.325,.315),(.09,'bead',.315,.36),(.30,'swell',.30,.30),(.40,'ferrule',.33,.33),(.86,'slide',.185,.185),(.17,'mount',.30,.455),(.36,'ferrule',.335,.335),(.07,'bead',.31,.36),(1.30,'comb',.315,.310),(.09,'bead',.31,.35),(.14,'cove',.31,.225),(.09,'bead',.31,.35),(1.15,'comb',.310,.305),(.10,'bead',.30,.35),(.80,'swell2',.275,.300),(.12,'ivring',.31,.40),(.40,'cup',.33,.33),(.17,'mount',.33,.43)],
 'chanter':[(1.00,'plain',.340,.335),(.10,'bead',.34,.39),(.40,'ferrule',.345,.345),(.10,'mount',.27,.36),(.34,'swell2',.215,.285),(.08,'bead',.28,.32),(.10,'cove',.28,.225),(.08,'bead',.25,.285),(.12,'cove',.25,.215),(6.95,'plain',.215,.330),(.10,'bead',.33,.365),(.14,'cove',.34,.30),(.16,'mount',.36,.62),(.20,'plain',.34,.325)],
 'gbass':[(1.05,'plain',.42,.41),(.07,'lip',.41,0),(.10,'cove',.41,.33),(.12,'bead',.36,.43),(1.10,'swell',.355,.355),(.09,'bead',.36,.41),(.07,'cove',.36,.30),(.12,'bead',.35,.40),(.62,'swell2',.31,.38),(.10,'lip',.40,0),(.70,'pin',.19,.19),(.10,'lip',.42,0),(.62,'swell2r',.42,.34),(.08,'cove',.35,.29),(.11,'bead',.35,.41),(1.25,'swell',.345,.345),(.10,'bead',.35,.41),(.07,'cove',.35,.29),(.10,'bead',.34,.38),(.55,'swell2',.30,.35),(.10,'lip',.37,0),(1.75,'bell',.28,.59),(.09,'lip',.59,0)],
 'gtenor':[(1.05,'plain',.40,.39),(.07,'lip',.39,0),(.10,'cove',.39,.31),(.12,'bead',.34,.41),(.92,'swell',.335,.335),(.09,'bead',.34,.39),(.07,'cove',.34,.28),(.12,'bead',.33,.38),(.50,'swell2',.29,.36),(.10,'lip',.38,0),(.62,'pin',.18,.18),(.10,'lip',.40,0),(.60,'swell2r',.40,.32),(.08,'cove',.33,.27),(.11,'bead',.33,.39),(.90,'swell',.325,.325),(.10,'bead',.33,.38),(.07,'cove',.33,.27),(.10,'bead',.31,.35),(1.55,'bell',.26,.53),(.09,'lip',.53,0)],
 'gchanter':[(1.10,'plain',.36,.35),(.10,'lip',.36,0),(.30,'swell2r',.40,.27),(.10,'bead',.28,.34),(.08,'cove',.28,.21),(.10,'bead',.25,.29),(6.6,'plain',.215,.300),(.10,'bead',.30,.35),(.08,'cove',.31,.27),(.10,'bead',.30,.345),(1.60,'bell',.285,.64),(.09,'lip',.64,0)]}
HX=[652+92*i for i in range(7)]; HR=(.095,.100,.108,.112,.118,.128,.138)
def pipe(k,p):
    kind=p[3]; zc=ZC[kind]; ax,ay=U(X0P,p[0],zc); bx,by=U(p[2],p[1],zc); L=math.hypot(bx-ax,by-ay); al=math.atan2(by-ay,bx-ax); parts=FIT[kind]; tot=sum(q[0] for q in parts); ppu=230 if fine else 120; n=int(L*ppu*1.3); x=np.linspace(0,L,n); R=np.zeros(n); mt=np.zeros(n); cb=np.zeros(n); sc_=L/tot; at=0; spans=[]
    for ln,w,r0,r1 in parts:
        e=at+ln*sc_; q=(x>=at)&(x<e+1e-9); cb[q]=w=='comb'; t=(x[q]-at)/(e-at)
        if w=='swell': rr,mm=r0+.030*np.sin(t*pi),0*t
        elif w=='swell2': rr,mm=r0+(r1-r0)*Q.st(0,1,t),0*t
        elif w=='swell2r': rr,mm=r0+(r1-r0)*Q.st(0,1,t),0*t
        elif w=='pin': rr,mm=np.full_like(t,r0),0*t
        elif w=='cup': rr,mm=r0-.025*np.sin(t*pi),0*t
        else: rr,mm=wave(w,t,e-at,r0,r1)
        R[q]=rr; mt[q]=mm; spans.append((w,at,e)); at=e
    R=np.maximum(R,.02); per=2*pi*.34; na_=int(per*ppu); a=np.linspace(0,2*pi,na_,dtype='f4'); X_,A=np.meshgrid(x.astype('f4'),a); Rr=R[None].astype('f4'); Y_,Z_=Rr*np.cos(A),Rr*np.sin(A); c,h,ro=Q.board(X_+k*3.1,Y_*1.0+.3*k,Z_+.55,'plum' if GER else 'blackwood',30+k,ppu)
    sm=np.convolve(np.pad(R,30,'edge'),np.ones(61)/61,'valid'); cav=np.clip((sm-R)/.022,0,1)[None]; edge=np.clip((R-sm)/.022,0,1)[None]; met=np.repeat((mt==1)[None].astype('f4'),na_,0); iv=np.repeat((mt==2)[None].astype('f4'),na_,0); mf=Q.field(X_.shape,.5*ppu,.4*ppu,60+k,4)
    if GER:      # rings burnt in with a wire on the lathe, wear where hands go
        burn=np.zeros(n); r_=np.random.default_rng(k)
        for w,s0,e in spans:
            if w in('swell','bell','plain','swell2','swell2r'):
                for u in ((.10,.90) if w!='bell' else (.10,.16,.84,.90)): burn=np.maximum(burn,np.exp(-((x-(s0+u*(e-s0)))/.012)**2))
            if w=='pin': burn=np.maximum(burn,.55*((x>s0)&(x<e))*(.5+.5*np.sign(np.sin(x/.022*pi))))
        c=Q.lerp(c,(.010,.0040,.0018),np.clip(burn[None]*.92+cav*.75,0,1)*np.ones_like(X_)); c=c*(1+.35*edge*(.5+.5*Q.st(-.5,1,mf)))[...,None]; h=h-.5*burn[None]
    else: c=Q.lerp(c,(.0016,.0011,.0009),cav*.8*np.ones_like(X_)); c=Q.lerp(c,(.040,.026,.018),.55*edge*Q.st(-.3,1.2,mf))
    # silver: engraved with a plait between two lines, the ground cut dark
    eng=np.zeros_like(X_); hs=np.full_like(X_,.5)
    for w,s0,e in spans:
        if w in('ferrule','slide'):
            q=(x>=s0)&(x<e); u=(x[q]-s0)/(e-s0); ln=e-s0; v=np.repeat(((u-.5)*2*(ln/max(ln-.13,.1)))[None],na_,0).astype('f4')
            if w=='ferrule': H,G=Q.plait(A[:,q]/(2*pi)*(6 if ln<.55 else 5),v/ .92,3,.60,.25); ins=(np.abs(v)<.97); H=np.where(ins,H,1.); G=np.where(ins,G,0); lin=np.exp(-((np.abs(v)-1.02)/.05)**2); eng[:,q]=np.clip((1-H)**2.2*ins+.7*G+lin*.9,0,1); hs[:,q]=.25+.6*H-.25*G-.4*lin
            else: rn=np.minimum(np.abs(u*ln-.10),np.abs((1-u)*ln-.10)); lin=np.exp(-(rn/.012)**2); eng[:,q]=lin[None]*.9; hs[:,q]=(.6-.4*lin)[None]
    ivc=Q.ramp(np.clip(.62+.20*mf-.55*cav,0,1),[(0,(.16,.085,.034)),(.45,(.46,.33,.19)),(1,(.68,.57,.42))]); c=Q.lerp(c,ivc,iv); tarn=np.clip(Q.st(.5,2.,mf)*.5+cav*.6,0,1); c=Q.lerp(c,np.array(SILV)*np.ones(3),met); c=Q.lerp(c,SILD,met*np.clip(eng+tarn*.7,0,1)); hh=np.where(met>.5,hs,np.where(iv>.5,.5,h*.6+.2)); rgh=np.where(met>.5,.35+.35*tarn-.1*edge,np.where(iv>.5,.32,np.where(cb[None]>.5,.62,ro*.8)))
    scr=Q.lines(X_.shape,int(L*26),.35*ppu,80+k,1.2,1)*.5; hh=hh-.10*scr
    m=M('pipe%d'%k); col,_=m.picture(c[::-1],True); _,a_=m.picture(np.stack([hh,rgh,met],-1)[::-1]); _,b_=m.picture(np.stack([iv,np.repeat(cb[None].astype('f4'),na_,0),met],-1)[::-1]); m.set(Base_Color=col,Metallic=a_[2],Roughness=m.rng(a_[1],0,1,.12,.62),Normal=m.bump(a_[0],.55,.030),Coat_Weight=m.op('MULTIPLY',m.op('SUBTRACT',1.,m.op('MAXIMUM',a_[2],m.op('MULTIPLY',b_[1],.88))),.62),Specular_IOR_Level=m.op('SUBTRACT',.5,m.op('MULTIPLY',b_[1],.22)),Coat_Roughness=m.rng(m.noise(2.2,det=7),.35,.7,.06,.22),Subsurface_Weight=m.op('MULTIPLY',b_[0],.2),Subsurface_Radius=(.05,.03,.015))
    na=110; a=np.linspace(0,2*pi,na); keep=np.ones((na,n),bool); V=np.stack([np.repeat(x[None],na,0),R[None]*np.cos(a)[:,None],R[None]*np.sin(a)[:,None]],-1); cu=np.repeat((x/L)[None],na,0); cv=np.repeat((a/(2*pi))[:,None],n,1); ry=.0; hp=[]
    if 'chanter' in kind:
        # finer round the holes, then cut out
        a=np.unique(np.concatenate([np.linspace(0,2*pi,90),np.linspace(pi/2-.75,pi/2+.75,120)])); na=len(a); V=np.stack([np.repeat(x[None],na,0),R[None]*np.cos(a)[:,None],R[None]*np.sin(a)[:,None]],-1); cu=np.repeat((x/L)[None],na,0); cv=np.repeat((a/(2*pi))[:,None],n,1); keep=np.ones((na,n),bool); ca,sa=math.cos(al),math.sin(al)
        for hx,hr in zip(HX,HR): u=(U(hx,p[0]+(p[1]-p[0])*(hx-X0P)/(p[2]-X0P),zc+.25)[0]-ax)/ca; hp.append((u,hr*(1.12 if GER else 1.))); keep&=~((np.hypot(V[...,0]-u,V[...,1])<hp[-1][1]+.004)&(V[...,2]>0))
    o=grid(V[::-1],m,'pipe',keep=keep[::-1],cu=cu[::-1],cv=cv[::-1]); o.location=(ax,ay,zc); o.rotation_euler=(0,0,al)
    wl=M('well%d'%k); wl.set(Base_Color=(.010,.0045,.0025),Roughness=.5,Emission_Color=AMB,Emission_Strength=wl.op('MULTIPLY',wl.at('gl'),wl.rng(wl.noise(7,det=3),.3,.7,.75*EM,1.5*EM)))
    for j,(u,hr) in enumerate(hp):
        rl=lambda xx:np.interp(xx,x,R); t=np.linspace(0,2*pi,120,endpoint=False); rows=[]
        for q,dz in ((hr+.030,.0008),(hr+.018,-.002),(hr+.008,-.010),(hr,-.026),(hr-.003,-.05)): xx,yy=u+q*np.cos(t),q*np.sin(t); rows.append(np.stack([xx,yy,np.sqrt(np.clip(rl(xx)**2-yy**2,0,9))+dz],-1))
        W=np.array(rows)[::-1]; q=grid(W,m,'lip',True,cu=W[...,0]/L,cv=np.arctan2(W[...,2],W[...,1])/(2*pi)); q.parent=o; r_=rl(u); on=(j>=4) or not LOOK
        W=np.array([np.stack([u+q_*np.cos(t),q_*np.sin(t),np.full_like(t,r_+dz)],-1) for q_,dz in ((hr-.003,-.045),(hr-.004,-.09),(hr-.006,-.14),(hr-.02,-.15),(.001,-.152))])[::-1]; q=grid(W,wl,'well',True,gl=np.repeat(np.array([1.5,.60,.24,.08,0])[:,None],120,1)*(1. if on else 0.)); q.parent=o
    # the open end of a drone: a bore
    if 'chanter' not in kind:
        t=np.linspace(0,2*pi,90,endpoint=False); re=R[-1]; W=np.array([np.stack([np.full_like(t,L+dx),q_*np.cos(t),q_*np.sin(t)],-1) for q_,dx in ((re,0),(re*.96,.02),(re*.84,.02),(re*.72,-.02),(re*.42 if not GER else re*.50,-.10 if not GER else -.5),(re*.36 if not GER else .2,-.4 if not GER else -1.2))]); q=grid(W,IVO if not GER else m,'end',True,cu=np.full((6,90),.985),cv=np.repeat((t/(2*pi))[None],6,0)); q.parent=o
    elif 'chanter' in kind:
        t=np.linspace(0,2*pi,90,endpoint=False); re=R[-1]; W=np.array([np.stack([np.full_like(t,L+dx),q_*np.cos(t),q_*np.sin(t)],-1) for q_,dx in ((re,0),(re*.94,.02),(re*.8,.0),(re*.6,-.10),(re*.5,-.5))]); q=grid(W,m,'end',True,cu=np.full((5,90),.99),cv=np.repeat((t/(2*pi))[None],5,0)); q.parent=o
    return o,spans,(ax,ay,al,zc,x,R)
P3=[pipe(i,p) for i,p in enumerate(PIPES)]
def onpipe(i,u,up=0.):      # a place on pipe i, u along it: x, y, z of its middle, radius
    ax,ay,al,zc,x,R=P3[i][2]; return ax+u*math.cos(al),ay+u*math.sin(al),zc,float(np.interp(u,x,R))
# ---------------------------------------------------------------- cords
def thread(name,c1,c2,ro=.5,sh=.5): m=M(name); m.set(Base_Color=m.mix(m.rng(m.op('SINE',m.op('ADD',m.op('MULTIPLY',m.at('gx'),1.),m.op('MULTIPLY',m.at('gy'),2.))),-.4,.9),c1,c2),Roughness=ro,Sheen_Weight=sh,Normal=m.bump(m.op('SINE',m.op('ADD',m.op('MULTIPLY',m.at('gx'),1.),m.op('MULTIPLY',m.at('gy'),2.))),.6,.010)); return m
SILK=[thread('silk1',(.0060,.030,.0165),(.017,.085,.045),.42,.9),thread('silk2',(.0060,.030,.0165),(.017,.085,.045),.42,.9),thread('silk3',(.20,.105,.018),(.50,.30,.070),.38,.8)]
LEA=M('lace'); n1=LEA.noise(22,det=7,ro=.7); LEA.set(Base_Color=LEA.mix(LEA.rng(LEA.noise(2.5,det=6),.3,.72),(.0050,.0036,.0030),(.020,.0130,.0095)),Roughness=.52,Sheen_Weight=.25,Normal=LEA.bump(n1,.4,.02),Coat_Weight=.15,Coat_Roughness=.3)
def frame(P):
    P=np.asarray(P,'f8'); D=np.gradient(P,axis=0); D/=np.linalg.norm(D,axis=1)[:,None]+1e-9; N=np.zeros_like(P); v=np.array([.01,.02,1.]); 
    for i in range(len(P)): v=v-D[i]*v.dot(D[i]); v/=np.linalg.norm(v)+1e-9; N[i]=v
    return P,D,N,np.cross(D,N)
def rope(P,r=.05,pitch=.34,mats=SILK,closed=False,name='rope',off=0.):
    P,D,N,B=frame(P); d=off+np.concatenate([[0],np.cumsum(np.linalg.norm(np.diff(P,axis=0),axis=1))]); a=np.linspace(0,2*pi,14,endpoint=False)
    for k,m in enumerate(mats):
        th=2*pi*(d/pitch+k/len(mats)); rs=r*.56; C_=P+(N*np.cos(th)[:,None]+B*np.sin(th)[:,None])*r*.52; _,D2,N2,B2=frame(C_); V=C_[:,None]+rs*(N2[:,None]*np.cos(a)[None,:,None]+B2[:,None]*np.sin(a)[None,:,None]); grid(V,m,name,True,gx=np.repeat((d/.018)[:,None],14,1),gy=np.repeat(a[None],len(P),0))
def braid(P,w=.15,t=.055,pitch=.42,name='braid',off=0.):      # three flat laces
    P,D,N,B=frame(P); d=off+np.concatenate([[0],np.cumsum(np.linalg.norm(np.diff(P,axis=0),axis=1))]); a=np.linspace(0,2*pi,18,endpoint=False); e=2/4.; c,s_=np.sign(np.cos(a))*np.abs(np.cos(a))**e,np.sign(np.sin(a))*np.abs(np.sin(a))**e
    for k in range(3):
        th=2*pi*(d/pitch+k/3); C_=P+B*(np.sin(th)*w*.52)[:,None]+N*(np.sin(2*th)*t*.55)[:,None]; _,D2,N2,B2=frame(C_); N2=N-D2*(N*D2).sum(1)[:,None]; N2/=np.linalg.norm(N2,axis=1)[:,None]; B2=np.cross(D2,N2); grid(C_[:,None]+B2[:,None]*(c*w*.30)[None,:,None]+N2[:,None]*(s_*t*.5)[None,:,None],LEA,name,True)
def spline(W,n=500):
    from scipy.interpolate import CubicSpline
    W=np.array(W,'f8'); d=np.concatenate([[0],np.cumsum(np.linalg.norm(np.diff(W,axis=0),axis=1))]); return CubicSpline(d,W)(np.linspace(0,d[-1],n))
def wind(i,u,turns,w,r,fn=rope,**k):      # wound round a pipe
    x,y,z,R=onpipe(i,u); al=P3[i][2][2]; t=np.linspace(0,2*pi*turns,int(110*turns)); s_=(t/(2*pi*turns)-.5)*w; RR=R+r*.9; fn(np.stack([x+s_*math.cos(al)-RR*np.cos(t)*math.sin(al),y+s_*math.sin(al)+RR*np.cos(t)*math.cos(al),z+RR*np.sin(t)],-1),r,**k) if fn is rope else fn(np.stack([x+s_*math.cos(al)-RR*np.cos(t)*math.sin(al),y+s_*math.sin(al)+RR*np.cos(t)*math.cos(al),z+RR*np.sin(t)],-1),**k)
def tassel(x,y,z,L=.95,r=.14,down=(0.04,-1.),seed=None):
    r_=np.random.default_rng(int(x*100)%997 if seed is None else seed); d=np.array([*down,0.]); d/=np.linalg.norm(d); sd=np.array([-d[1],d[0],0]); a=np.linspace(0,2*pi,9,endpoint=False); h=np.array([x,y,z])
    prof=[(.03,0),(.075,.02),(.105,.07),(.100,.13),(.070,.175),(.082,.19),(.082,.225),(.066,.24)]; t=np.linspace(0,2*pi,40,endpoint=False); V=np.array([h+d*q+sd*np.cos(t)[:,None]*k+np.array([0,0,1.])*np.sin(t)[:,None]*k for k,q in prof]); grid(V,SILK[2],'head',True,gx=np.repeat(t[None]*14,8,0),gy=np.repeat(np.arange(8)[:,None]*2.,40,1))
    for i in range(150):
        ph=r_.uniform(0,2*pi); q=math.sqrt(r_.uniform(0,1)); s0=.066*q; s1=r*q*r_.uniform(.8,1.25); l=L*r_.uniform(.88,1.04); u=np.linspace(0,1,16); wv=r_.normal(0,.010)*np.sin(u*5+ph); C_=h+d*(.22+u*l)[:,None]+sd*((s0+(s1-s0)*u**.7)*math.cos(ph)+wv)[:,None]+np.array([0,0,1.])*np.maximum((s0+(s1-s0)*u**.7)*math.sin(ph)*.7+ -.55*z*u**1.3,.02-z)[:,None]; _,D,N,B=frame(C_); w=.0085; grid(C_[:,None]+w*(N[:,None]*np.cos(a)[None,:,None]+B[:,None]*np.sin(a)[None,:,None]),SILK[0 if i%5 else 2],'fringe',True,gx=np.repeat(u[:,None]*60,9,1),gy=np.repeat(a[None],16,0))
W3=lambda px,py,z:(*U(px,py,z),z)
def find(i,w,k=0): return [(a+b)/2 for q,a,b in P3[i][1] if q==w][k]
for i,p in enumerate(PIPES):      # each pipe is tied into the bag
    u=(U(388,0,ZC[p[3]])[0]-P3[i][2][0]); wind(i,u+.03,5.2,.34,.036) if not GER else wind(i,u+.02,3.9,.35,.05,rope,mats=[LEA]*3,pitch=.30)
if not GER:
    c0,c1,c2=find(0,'cove'),find(1,'cove'),find(2,'cove')
    for i,c in ((0,c0),(1,c1),(2,c2)): wind(i,c,2.6,.11,.034)
    a,b,c=onpipe(0,c0),onpipe(1,c1),onpipe(2,c2)
    rope(spline([(a[0]+.03,a[1]-.24,a[2]+.10),(a[0]+.10,a[1]-.42,.18),(b[0]+.42,b[1]+.42,.20),(b[0]+.06,b[1]+.27,b[2]+.13)]),.040); rope(spline([(b[0]-.04,b[1]-.27,b[2]+.12),(b[0]+.02,b[1]-.36,.22),(c[0]+.20,c[1]+.40,.22),(c[0]+.04,c[1]+.26,c[2]+.14)]),.040)
    rope(spline([(a[0]-.04,a[1]-.26,a[2]+.10),(a[0]+.28,a[1]-.52,.10),W3(1318,164,.07),W3(1346,196,.10),W3(1348,226,.16)]),.040); rope(spline([(a[0]-.0,a[1]-.24,a[2]+.12),(a[0]+.40,a[1]-.47,.12),W3(1362,160,.07),W3(1400,190,.10),W3(1403,216,.16)]),.040); tassel(*W3(1348,228,.16),.52,.12,(.04,-1.)); tassel(*W3(1403,218,.16),.55,.12,(-.02,-1.))
else:
    for i,k in ((0,2),(1,2)): wind(i,find(i,'cove',k),2.4,.20,.05,rope,mats=[LEA]*3,pitch=.30)
    a,b=onpipe(0,find(0,'swell',1)),onpipe(1,find(1,'swell',1)); 
    for i,dx in ((0,-.30),(1,.10)): 
        u=find(i,'swell',1)+dx; x,y,z,R=onpipe(i,u); t=np.linspace(0,2*pi,260); braid(np.stack([x+.01*np.sin(3*t),y+(R+.035)*np.cos(t),z+(R+.035)*np.sin(t)],-1))
    a,b=onpipe(0,find(0,'swell',1)-.30),onpipe(1,find(1,'swell',1)+.10); braid(spline([(a[0],a[1]-.33,a[2]+.10),(a[0]+.06,a[1]-.46,.30),(b[0]-.05,b[1]+.44,.30),(b[0],b[1]+.32,b[2]+.12)]))
    for px,py,l in ((1288,226,.62),(1350,232,.66)):      # the plugs that hang from them, on a lace
        x0=onpipe(0,U(px-40,0,.5)[0]-P3[0][2][0]); lace=spline([(x0[0],x0[1]-x0[3]+.02,x0[2]+.05),(x0[0]+.03,x0[1]-x0[3]-.10,.12),W3(px+6,py+14,.06),W3(px,py+34,.10)],200); rope(lace,.020,.12,[LEA]*2); x,y,z=W3(px,py+30,.12); o=link(lathe([(.03,0),(.085,.02),(.10,.06),(.085,.10),(.060,.14),(.066,.18),(.105,.24),(.100,.30),(.045,l),(.02,l+.02)],WD.m,40),'plug',None,(x,y,z),(pi/2,0,.0)); o.rotation_euler=(pi/2+.06,0,math.radians(3))
# ---------------------------------------------------------------- what hangs over the apron between the knobs: MIST. The cord runs through, always on the same way; what hangs on it comes along
def drawn(W,fn,*a,**k):
    P=spline(W,2000); d=np.concatenate([[0],np.cumsum(np.linalg.norm(np.diff(P,axis=0),axis=1))]); off=(1-PULL)*THROW; e=d[-1]-off; n=int(np.searchsorted(d,e)); E=np.array([np.interp(e,d,P[:,i]) for i in range(3)]); P=np.concatenate([P[:n],E[None]]); fn(P[::4] if (len(P)-1)%4==0 else np.concatenate([P[::4],E[None]]),*a,off=off,**k); return E
if PULL<0: pass
elif not GER:
    for W,dz,down,at in (([W3(330,404,.62),W3(380,420,.42),W3(424,446,.20),W3(446,500,.17),W3(438,570,.17),W3(444,640,.20)],.04,(.02,-1.),(444,640)),([W3(330,410,.56),W3(372,432,.36),W3(406,462,.18),W3(424,520,.17),W3(430,600,.17),W3(418,690,.20)],.06,(-.03,-1.),(418,690))): x,y,z=drawn(W,rope,.050); tassel(x,y,.20+dz,1.15,.17,down,int(U(*at,.20+dz)[0]*100)%997)
else:
    for W,oy,r in (([W3(330,404,.62),W3(380,420,.42),W3(428,446,.20),W3(448,500,.15),W3(440,580,.15),W3(446,660,.17)],-.04,.03),([W3(330,410,.56),W3(372,432,.36),W3(404,462,.18),W3(422,520,.15),W3(430,610,.15),W3(418,706,.17)],-.04,-.05)): x,y,z=drawn(W,braid,.17); o=link(lathe([(.03,0),(.10,.02),(.125,.07),(.10,.12),(.072,.17),(.080,.22),(.130,.30),(.126,.38),(.055,1.36),(.02,1.40)],WD.m,48),'plug',None,(x,y+oy,.20),(pi/2,0,r))
# ---------------------------------------------------------------- leather: the apron and the strap, tooled
def leather(name,box_,r,z0,tool,seed):      # straight on the picture, so a trapeze under the camera
    OL=np.array([U(a_,b_,z0) for a_,b_ in rrect(box_[0],box_[1],box_[2],box_[3],r*100)]); ax,by=OL.min(0); bx,ay=OL.max(0); ppu=200 if fine else 120; w,h=int((bx-ax)*ppu),int((ay-by)*ppu); X,Y=np.meshgrid(np.linspace(ax,bx,w,dtype='f4'),np.linspace(ay,by,h,dtype='f4')); z=tool(X,Y); cl=Q.field(X.shape,2.2*ppu,1.7*ppu,seed,5); sc=Q.lines(X.shape,int(w*h/ppu**2*1.6),.5*ppu,seed+1,1.2,1)**2; dust=np.zeros_like(X); rg=np.random.default_rng(seed+2)
    for i in range(int(w*h/ppu**2*20)): cv2.circle(dust,(int(rg.uniform(0,w)*8),int(rg.uniform(0,h)*8)),int(8*rg.uniform(.3,.9)),float(rg.uniform(.15,1)),-1,cv2.LINE_AA,3)
    ed=np.zeros((h+4,w+4),'u1'); cv2.fillPoly(ed,[np.round(np.stack([(OL[:,0]-ax)*ppu+2,(ay-OL[:,1])*ppu+2],1)).astype('i4')],1); ed=cv2.distanceTransform(ed,cv2.DIST_L2,5)[2:-2,2:-2]/ppu; m=M(name); _,a=m.picture(np.stack([np.clip(.5+.4*z,0,1),.5+.16*cl,np.clip(sc*.7+dust*.6,0,1)],-1)); _,e=m.picture(np.stack([st(.10,.0,ed),z*0,z*0],-1)); H,CL,US=a
    lo,hi,wr,dk=((.0040,.0036,.0038),(.0092,.0082,.0084),(.048,.043,.041),(.0014,.0012,.0013)) if not GER else ((.0270,.0105,.0044),(.0580,.0245,.0100),(.170,.085,.038),(.0060,.0026,.0013)); worn=m.op('MULTIPLY',m.rng(H,.58,.85),m.rng(CL,.35,.7,.25,1.)); worn=m.op('MAXIMUM',worn,m.op('MULTIPLY',e[0],.55)); base=m.mix(m.rng(CL,.25,.75),lo,hi); base=m.mix(m.op('MULTIPLY',worn,.6),base,wr); base=m.mix(m.rng(H,.44,.20),base,dk); base=m.mix(m.op('MULTIPLY',US,.45),base,(.12,.105,.09))
    g=m.op('ADD',m.op('MULTIPLY',m.op('POWER',m.cells(17.),.5),.55),m.op('MULTIPLY',m.op('POWER',m.cells(41.),.5),.30)); n=m.bump(g,.38,.016); n=m.bump(H,1.,.085,n); m.set(Base_Color=base,Roughness=m.op('ADD',m.rng(CL,.3,.7,.40,.56),m.op('MULTIPLY',worn,-.10)),Normal=n,Specular_IOR_Level=.55 if GER else .42); T=.10
    o=flat([OL],T,.034,m,name); n_=len(o.data.vertices); co_=np.zeros(n_*3,'f4'); o.data.vertices.foreach_get('co',co_); co_=co_.reshape(-1,3); attr(o.data,'cu',(co_[:,0]-ax)/(bx-ax)); attr(o.data,'cv',(co_[:,1]-by)/(ay-by)); o.location=(0,0,z0-T/2)
AZ=.10; KN=[(*BIG,1.46)]+[(KX[i%6],KY[i//6],R2) for i in range(12)]
def tool_apron(X,Y):
    z=np.zeros_like(X); bx,by=U(*BIG,AZ); d=np.hypot(X-bx,Y-by); a=np.arctan2(Y-by,X-bx); v=(d-1.605)/.105; H,G=Q.plait(a/(2*pi)*28,v,3,.60,.26); q=st(1.06,.99,np.abs(v)); z+=q*(-.75+1.45*H-.5*G); z-=.9*np.exp(-((np.abs(d-1.605)-.122)/.014)**2)
    cut=st(.0,.03,U(0,452,AZ)[1]-Y)      # the ring runs under the labels' row: it ends there
    for px,py,_ in KN[1:]:
        bx,by=U(px,py,AZ); d=np.hypot(X-bx,Y-by); z-=.8*np.exp(-((d-.715)/.016)**2)+.45*np.exp(-((d-.760)/.010)**2)
    for px,py,rx,ry in [(BIG[0],TY,1.95,.17),(735,TY,2.3,.17),(1220,TY,2.3,.17),(BIG[0],DY,1.95,.17)]+[(x,y-98,.62,.14) for x,y,_ in KN[1:]]: bx,by=U(px,py,AZ); z*=1-st(1.12,.94,np.maximum(np.abs(X-bx)/rx,np.abs(Y-by)/ry))
    return z
def tool_strap(X,Y): c=(U(0,STRAP[0],AZ)[1]+U(0,STRAP[1],AZ)[1])/2; return -.8*np.exp(-((np.abs(Y-c)-.345)/.013)**2)
leather('apron',APR,.22,AZ,tool_apron,31); leather('strap',(-60,STRAP[0],1560,STRAP[1]),.05,AZ,tool_strap,47)
def stitches():
    t=M('thread'); hc=((.42,.37,.28),(.62,.56,.44)) if not GER else ((.24,.15,.07),(.42,.29,.15)); t.set(Base_Color=t.ramp(t.noise(3),[(.3,hc[0]),(.7,hc[1])]),Roughness=.7,Sheen_Weight=.4,Normal=t.bump(t.op('SINE',t.op('ADD',t.op('MULTIPLY',t.at('gx'),230.),t.op('MULTIPLY',t.at('gy'),6.))),.8,.012)); r=np.random.default_rng(7); a=np.linspace(0,2*pi,10,endpoint=False); u=np.linspace(-1,1,17); L_=.068; w=.0165; prof=np.sqrt(np.clip(1-np.abs(u)**3,0,1)); V=np.stack([np.repeat(u[:,None]*L_,10,1),w*prof[:,None]*np.cos(a)[None],.004+w*prof[:,None]*np.sin(a)[None]-.012*(u**2)[:,None]],-1); o=grid(V,t,'stitch',True,gx=np.repeat(u[:,None]*L_,10,1),gy=np.repeat(a[None],17,0)); me=o.data; bpy.data.objects.remove(o); x0,y0,x1,y1=APR[0]+13,APR[1]+12,APR[2]-13,APR[3]-12
    for p,q,n in (((x0+12,y0),(x1-12,y0),76),((x1,y0+12),(x1,y1-12),25),((x1-12,y1),(x0+12,y1),76),((x0,y1-12),(x0,y0+12),25),((-20,STRAP[0]+9),(1520,STRAP[0]+9),82),((-20,STRAP[1]-9),(1520,STRAP[1]-9),82)):
        for i in range(n): f=(i+.5)/n; px,py=p[0]+(q[0]-p[0])*f,p[1]+(q[1]-p[1])*f; b=math.atan2(-(q[1]-p[1]),q[0]-p[0]); x,y=U(px,py,AZ); put(me,'stitch',None,(x+r.normal(0,.002),y+r.normal(0,.002),AZ),(0,0,b+.10+r.normal(0,.03)))
stitches()
def stone(x,y,z,r,on,seat=True,h=.62,par=None):
    t=np.linspace(0,2*pi,26,endpoint=False); q=np.linspace(0,1,9); V=np.array([np.stack([r*np.cos(a*pi/2)*np.cos(t),r*np.cos(a*pi/2)*np.sin(t),np.full_like(t,r*h*np.sin(a*pi/2))],-1) for a in np.minimum(q,.985)]); o=grid(V,GEM,'stone',True,gl=np.full((9,26),float(on)),co=np.repeat((.28+1.25*np.sin(q*pi/2)**2.4)[:,None],26,1)); o.location=(x,y,z); o.parent=par; o.rotation_euler=(0,0,x*7+y*3)
    if seat: link(lathe([(r*1.42,-.004),(r*1.42,.010),(r*1.30,.022),(r*1.10,.026),(r*.98,.018),(r*.96,0)],SIL.m,26),'bezel',None,(x,y,z-.002),par=par)
# ---------------------------------------------------------------- the knobs
def ringplate(x,y,z,R,big):      # the ring a knob stands in: engraved plate, stones, a milled or plaited edge
    ppu=230 if fine else 130; q=R*1.02; n=int(2*q*ppu); yy,xx=np.mgrid[0:n,0:n].astype('f4'); X=(xx-n/2+.5)/n*2*q; Y=-(yy-n/2+.5)/n*2*q; D=np.hypot(X,Y); A=np.arctan2(X,Y); m=M('plate')
    if big: H,G=Q.plait(A/(2*pi)*15,(D-.915)/.135,3,.60,.26); ins=st(1.04,.98,np.abs(D-.915)/.135); eng=ins*np.clip((1-H)**2+.6*G,0,1); hh=.5+ins*(-.28+.6*H-.25*G); 
    else: eng=np.zeros_like(X); hh=np.full_like(X,.5)
    ls=((1.075,1.395,.755) if big else (.405,.625)); lin=sum(np.exp(-((D-l)/.011)**2) for l in ls); eng=np.clip(eng+lin,0,1); hh=hh-.35*lin; dirt=np.clip(Q.field(X.shape,.35*ppu,.35*ppu,int(x*10)%90,4)*.25+.12,0,1)
    if not GER: _,a=m.picture(np.stack([np.clip(hh,0,1),np.clip(eng+dirt*.6,0,1),0*X],-1)); bw=m.n('Tangent',direction_type='RADIAL',axis='Z'); m.set(Base_Color=m.mix(a[1],SILV,SILD),Metallic=1.,Roughness=m.rng(m.noise(6,det=7),.3,.7,.22,.40),Anisotropic=.55,Tangent=bw.outputs[0],Normal=m.bump(a[0],.55,.022))
    else:
        c,h,ro=Q.board(X*1.2+x,Y+y,np.full_like(X,1.2),'walnut',int(abs(x*7+y*3))%60+3,ppu); c=c*1.25; c=Q.lerp(c,(.0035,.0016,.0010),np.clip(eng*.9,0,1)); c=c*(1+.5*(hh-.5))[...,None]; col,_=m.picture(c,True); _,a=m.picture(np.stack([np.clip(hh*.8+h*.2,0,1),ro,0*X],-1)); m.set(Base_Color=col,Roughness=m.rng(a[1],.2,.9,.30,.52),Normal=m.bump(a[0],.6,.030),Coat_Weight=.55,Coat_Roughness=.16)
    t=np.linspace(0,2*pi,200,endpoint=False); V=np.array([np.stack([r_*np.sin(t),r_*np.cos(t),np.full_like(t,z_)],-1) for r_,z_ in ((.001,.05),(R*.5,.05),(R*.97,.05),(R*.995,.035),(R,.0))]); o=grid(V[:,::-1],m,'plate',True,cu=.5+V[:,::-1,0]/(2*q),cv=.5+V[:,::-1,1]/(2*q)); o.location=(x,y,z)
    if not GER:
        w=.062 if big else .044; t=np.linspace(0,2*pi,1500 if big else 700); pt=2*pi*R/round(2*pi*R/(w*3.3)); q0=len(bpy.data.objects)
        for ww,rr,zz in ((w,R-.02,.075),) if not big else ((w,R-.02,.080),(.026,1.110,.055)): rope(np.stack([x+rr*np.cos(t),y+rr*np.sin(t),np.full_like(t,z+zz)],-1),ww,2*pi*rr/round(2*pi*rr/(ww*3.3)),[SIL,SIL],True,'wire')
    else:
        t=np.linspace(0,2*pi,1200 if big else 520); n_=round(2*pi*R/(.40 if big else .30)); w=.13 if big else .095
        for k in range(3): th=t*n_+2*pi*k/3; C_=np.stack([(R-.03+np.sin(th)*w*.52)*np.cos(t),(R-.03+np.sin(th)*w*.52)*np.sin(t),.075+np.sin(2*th)*.026],-1); _,D2,_,_=frame(C_); N=np.array([0,0,1.])-D2*D2[:,2:3]; N/=np.linalg.norm(N,axis=1)[:,None]; B=np.cross(D2,N); a_=np.linspace(0,2*pi,14,endpoint=False); e=.5; c_,s_=np.sign(np.cos(a_))*np.abs(np.cos(a_))**e,np.sign(np.sin(a_))*np.abs(np.sin(a_))**e; q_=grid(C_[:,None]+B[:,None]*(c_*w*.30)[None,:,None]+N[:,None]*(s_*.024)[None,:,None],LEA,'plaited',True); q_.location=(x,y,z)
PT=M('mark'); PT.set(Base_Color=(.30,.09,.008),Roughness=.08,Coat_Weight=1.,Coat_Roughness=.02,Emission_Color=(1.,.235,.014),Emission_Strength=1.5)
def cap(x,y,z,R,val,k):
    r=np.random.default_rng(k+300); H=.52*R+.20; I=IVO.m if not GER else WD.m
    if not GER: prof=[(1.02,0,0),(1.02,.06,0),(.99,.09,0),(.955,.12,0),(.995,.16,0),(.995,.20,0),(.955,.24,0),(.995,.28,0),(.995,.32,0),(.955,.36,0),(.995,.40,0),(.995,.44,0),(.955,.48,0),(.99,.52,0),(.99,.56,1),(1.03,.60,1),(1.03,.68,1),(1.0,.72,2),(1.045,.76,2),(1.05,.86,2),(1.02,.95,2),(.95,1.0,2),(.80,1.0,2),(.74,.975,2),(.72,.95,1),(.70,.955,1),(.66,.945,0),(.55,.86,0),(.40,.80,0),(.30,.785,1),(.285,.80,1),(.25,.80,1),(.235,.77,3),(.22,.45,3),(.004,.40,3)]
    else: prof=[(.80,0,0),(.80,.10,0),(.86,.13,0),(.88,.18,0),(.86,.23,0),(.78,.26,0),(.76,.32,0),(.80,.42,0),(.88,.56,0),(.97,.72,0),(1.04,.84,0),(1.065,.91,0),(1.05,.97,0),(1.00,1.0,0),(.94,1.0,4),(.915,.985,4),(.90,.985,0),(.80,.955,0),(.785,.94,4),(.77,.94,4),(.755,.945,0),(.62,.87,0),(.48,.77,0),(.36,.66,4),(.345,.64,4),(.33,.62,0),(.25,.48,3),(.22,.30,3),(.004,.25,3)]
    BU=globals().setdefault('BU',grainwood('burnt',[(.3,(.0030,.0014,.0009)),(.5,(.0060,.0026,.0015)),(.7,(.012,.005,.0025))],(.4,.6))); o=link(lathe([(a*R,z+b*H,c) for a,b,c in prof],None,120,[WD.m,SIL.m,IVO.m,HOLE.m,BU.m],24),'cap',None,(x,y,0),(r.normal(0,.006),r.normal(0,.006),0)); o.rotation_euler[2]=math.radians(135-270*val) if LOOK else 0.
    if LOOK:
        zz=lambda q_:z+H*np.interp(q_/R,[.36,.48,.62,.72,.80,.95,1.02],[.66,.77,.87,.95,1.,1.,.95] if not GER else [.66,.77,.87,.92,.955,1.,.99]); L0,L1=(.735*R,1.005*R) if not GER else (.46*R,.97*R); w=(.066 if not GER else .052)*R+.010; b=np.linspace(0,2*pi,28,endpoint=False); rows=[]
        for s_,h in ((1.12,-.012),(1.,.010),(.8,.018),(.4,.023),(.02,.024)): yy=np.where(np.sin(b)>0,L1-w,L0+w)+w*s_*np.sin(b); rows.append(np.stack([w*s_*np.cos(b),yy,zz(yy)+h],-1))
        grid(np.array(rows),PT,'mark',True).parent=o; bed=[]
        for s_,h in ((1.62,-.010),(1.55,.0045),(1.1,.0055)): yy=np.where(np.sin(b)>0,L1-w,L0+w)+w*s_*np.sin(b); bed.append(np.stack([w*s_*np.cos(b),yy,zz(yy)+h],-1))
        grid(np.array(bed),HOLE,'bed',True).parent=o
def knob(k,px,py,val):
    big=k==0; R=1.46 if big else R2; x,y=U(px,py,AZ+.05); ringplate(x,y,AZ,R,big); n=31 if big else 19; rs=1.235 if big else .520; sr=.066 if big else .038
    for i in range(n):
        f=i/(n-1); a=math.radians(-135+270*f); stone(x+rs*math.sin(a),y+rs*math.cos(a),AZ+.052,sr,(1. if f<=val+.001 and val>.004 else 0.) if LOOK else EM)
    cap(x,y,AZ+.05,.70 if big else .335,val,k)
knob(0,*BIG,BIGV)
for i in range(12): knob(i+1,KX[i%6],KY[i//6],VAL[i])
# ---------------------------------------------------------------- the brooch: tones and scale
def brooch():
    bx,by=U(*BRO,BZ); ppu=230 if fine else 140; RO=1.50; q=RO*1.02; n=int(2*q*ppu); yy,xx=np.mgrid[0:n,0:n].astype('f4'); X=(xx-n/2+.5)/n*2*q; Y=-(yy-n/2+.5)/n*2*q; D=np.hypot(X,Y); A=np.arctan2(X,Y); v=(D-1.365)/.105; H,G=Q.plait(A/(2*pi)*20,v,3,.60,.26); ins=st(1.05,.98,np.abs(v)); lin=np.exp(-((np.abs(v)-1.13)/.09)**2); eng=np.clip(ins*((1-H)**2+.6*G)+lin*.9,0,1); hh=.5+ins*(-.28+.6*H-.25*G)-.35*lin; dirt=np.clip(Q.field(X.shape,.4*ppu,.4*ppu,5,4)*.25+.12,0,1); m=M('brooch'); _,a=m.picture(np.stack([np.clip(hh,0,1),np.clip(eng+dirt*.5,0,1),0*X],-1)); m.set(Base_Color=m.mix(a[1],SILV,SILD),Metallic=1.,Roughness=m.rng(m.noise(6,det=7),.3,.7,*((.18,.36) if not GER else (.28,.52))),Normal=m.bump(a[0],.6,.030)); t=np.linspace(0,2*pi,260,endpoint=False); V=np.array([np.stack([r_*np.sin(t),r_*np.cos(t),np.full_like(t,z_)],-1) for r_,z_ in ((1.20,-.02),(1.21,.055),(1.225,.075),(1.25,.085),(1.365,.105),(1.47,.085),(1.49,.07),(1.50,.045),(1.50,-.06))]); o=grid(V[:,::-1],m,'brooch',True,cu=.5+V[:,::-1,0]/(2*q),cv=.5+V[:,::-1,1]/(2*q)); o.location=(bx,by,BZ)
    c,h,ro=Q.board(X*1.1,Y,np.full_like(X,1.5),'blackwood' if not GER else 'walnut',11,ppu); c=c*(.85 if not GER else .62)*(1-.35*st(.62,.58,D))[...,None]; ln=np.maximum(st(.016,.008,np.abs(D-.60)),st(.012,.005,np.abs(D-1.165))); m=M('face'); col,_=m.picture(c,True); _,a=m.picture(np.stack([h,ro,ln],-1)); m.set(Base_Color=m.mix(a[2],col,SILV),Metallic=a[2],Roughness=m.rng(a[1],.2,.9,.26,.44),Normal=m.bump(a[0],.10,.010),Coat_Weight=.30,Coat_Roughness=.24,Specular_IOR_Level=.30); V=np.array([np.stack([r_*np.sin(t),r_*np.cos(t),np.full_like(t,.02)],-1) for r_ in (.001,.4,.8,1.21)]); o=grid(V[:,::-1],m,'face',True,cu=.5+V[:,::-1,0]/(2*q),cv=.5+V[:,::-1,1]/(2*q)); o.location=(bx,by,BZ)
    for k in range(12): a=math.radians(30*k); on=k in (10,0,2,3,5,7,8) if not GER else k in (9,11,0,2,4,5,7); stone(bx+1.035*math.sin(a),by+1.035*math.cos(a),BZ+.022,.044,(1. if on else 0.) if LOOK else EM)
    # the pin goes under the ring and through the cloth
    a=math.radians(-32); p=np.array([[s_*math.cos(a),s_*math.sin(a)] for s_ in (-1.95,1.95)]); 
    for s0,s1,z in ((-2.02,-1.44,.0),(1.44,1.86,-.04)):
        t=np.linspace(0,1,40); r_=np.where(t<.0,.05,.052) if s0<0 else .05*(1-t**3*.9); th=np.linspace(0,2*pi,20,endpoint=False); s_=s0+(s1-s0)*t; C_=np.stack([bx+s_*math.cos(a),by+s_*math.sin(a),BZ+z+0*t-(.16*t if s0>0 else 0)],-1); _,D2,N,B=frame(C_); grid(C_[:,None]+(np.broadcast_to(r_,t.shape))[:,None,None]*(N[:,None]*np.cos(th)[None,:,None]+B[:,None]*np.sin(th)[None,:,None]),SIL,'pin',True)
    x,y=bx-2.02*math.cos(a),by-2.02*math.sin(a); stone(x,y,BZ+.03,.105,(.0 if LOOK else 0.),True,.8)
brooch()
# ---------------------------------------------------------------- lamps, studs, the window
for x,y_ in [(x,TY) for x in SW]+[(x,DY) for x in DSW]: a,b=U(x,y_,AZ); stone(a,b,AZ,.070,(1. if x in (84,330,70) else 0.) if LOOK else EM)
for i,u in enumerate([find(j,'ferrule' if not GER else 'swell',0)+(.42 if GER else 0) for j in range(len(PIPES)-1)]): x,y,z,R=onpipe(i,u); stone(x,y,z+R-.006,.085,1. if LOOK else EM,True,.75)
for px,py in ((APR[0]+26,APR[1]+25),(APR[2]-26,APR[1]+25),(APR[0]+26,APR[3]-25),(APR[2]-26,APR[3]-25)): a,b=U(px,py,AZ); link(lathe([(.105,0),(.105,.012),(.096,.022),(.080,.050),(.050,.072),(.020,.080),(.004,.081)],SIL.m,36),'stud',None,(a,b,AZ-.004))
a,b=U(1162,HEAD+20,AZ),U(1456,HEAD-20,AZ); w,h=b[0]-a[0],b[1]-a[1]; GL=M('glass'); GL.set(Base_Color=(.0030,.0020,.0014),Roughness=.06,Coat_Weight=1.,Coat_Roughness=.03)
o=flat([rrect(-w/2-.05,-h/2-.05,w/2+.05,h/2+.05,.10),rrect(-w/2,-h/2,w/2,h/2,.06)],.07,.018,SIL,'frame'); o.location=((a[0]+b[0])/2,(a[1]+b[1])/2,AZ+.025); o=flat([rrect(-w/2-.02,-h/2-.02,w/2+.02,h/2+.02,.07)],.03,.004,GL,'window'); o.location=((a[0]+b[0])/2,(a[1]+b[1])/2,AZ+.012)
# ---------------------------------------------------------------- light: one lamp behind on the left; day for the Scot, candles for the German
K1,K2,K3=((1.,.93,.84),(.50,.68,1.),(1.,.82,.66)) if not GER else ((1.,.80,.56),(.55,.66,1.),(1.,.66,.40))
area((-9.5,12.5,11.),(-.5,-.3,.2),3.2,3.2,2700,K1); area((13.,3.,9.),(2.,-1.,.3),4.,4.,470,K2); area((1.,-13.,8.),(0,-2.,.2),9.,2.,210,K3)
def sky(name,loc,sx,sy,col,e,maploc,sc):
    k=bpy.data.materials.new(name); k.use_nodes=True; nt=k.node_tree; nt.nodes.clear(); L=nt.links.new; n=nt.nodes.new; em=n('ShaderNodeEmission'); tc=n('ShaderNodeTexCoord'); gr=n('ShaderNodeTexGradient'); gr.gradient_type='SPHERICAL'; mp=n('ShaderNodeMapping'); mp.inputs['Location'].default_value=maploc; mp.inputs['Scale'].default_value=sc; mv=n('ShaderNodeMath'); mv.operation='MULTIPLY'; mv.inputs[1].default_value=e; o_=n('ShaderNodeOutputMaterial'); L(tc.outputs['Object'],mp.inputs[0]); L(mp.outputs[0],gr.inputs[0]); L(gr.outputs['Fac'],mv.inputs[0]); em.inputs[0].default_value=(*col,1); L(mv.outputs[0],em.inputs[1]); L(em.outputs[0],o_.inputs[0])
    me=bpy.data.meshes.new(name); me.from_pydata([(-sx,-sy,0),(sx,-sy,0),(sx,sy,0),(-sx,sy,0)],[],[(0,1,2,3)]); me.materials.append(k); q=put(me,name,None,loc); q.visible_camera=False; q.visible_diffuse=False; q.visible_shadow=False
sky('sky',(-2.,9.,17.),16,11,K1,1.9,(.35,-.1,0),(.11,.16,1)); world((.030,.040,.055) if not GER else (.045,.038,.034),.5)
cam=bpy.data.cameras.new('c'); cam.sensor_width=36; cam.lens=36*DIST/15.; co=bpy.data.objects.new('c',cam); s.collection.objects.link(co); s.camera=co; co.location=(0,-math.sin(TILT)*DIST,math.cos(TILT)*DIST); co.rotation_euler=(TILT,0,0); cam.dof.use_dof=True; cam.dof.focus_distance=DIST-.5; cam.dof.aperture_fstop=3.2
r=s.render; r.resolution_x=1500; r.resolution_y=960; r.resolution_percentage=pct; s.cycles.max_bounces=6; s.cycles.glossy_bounces=3; s.cycles.diffuse_bounces=3; s.cycles.transmission_bounces=2; s.cycles.blur_glossy=.4; s.cycles.sample_clamp_indirect=6; s.cycles.use_adaptive_sampling=True; s.cycles.adaptive_threshold=.015; s.cycles.denoising_prefilter='ACCURATE'; s.cycles.denoising_input_passes='RGB_ALBEDO_NORMAL'; suf=''
if len(sys.argv)>8: x,y,w,h=map(float,sys.argv[5:9]); r.use_border=True; r.use_crop_to_border=True; r.border_min_x=x/1500; r.border_max_x=(x+w)/1500; r.border_min_y=1-(y+h)/960; r.border_max_y=1-y/960; suf=sys.argv[9] if len(sys.argv)>9 else ''

if 'mask' in what:      # white where the cloth lies free: there the mist drifts
    def flat(n,v): m=bpy.data.materials.new(n); m.use_nodes=True; t=m.node_tree; t.nodes.clear(); e=t.nodes.new('ShaderNodeEmission'); e.inputs[0].default_value=(v,v,v,1); o=t.nodes.new('ShaderNodeOutputMaterial'); t.links.new(e.outputs[0],o.inputs[0]); return m
    B_,W_=flat('black',0.),flat('white',1.)
    for o in s.objects:
        if o.type=='MESH' and o.visible_camera: o.data.materials.clear(); o.data.materials.append(W_ if o.name.startswith('cloth') else B_)
    s.world.node_tree.nodes.clear(); s.cycles.max_bounces=0
r.image_settings.color_mode='RGBA'; r.image_settings.file_format='OPEN_EXR'; r.image_settings.color_depth='16'; go(out+'/%s%s.exr'%(what,suf),spp)
