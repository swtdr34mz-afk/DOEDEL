import cv2, numpy as np
P=cv2.imread('/home/claude/doedel/docs/panel.png')[:,:,:3]; X0,Y0,X1,Y1=380,440,500,862
R=P[Y0:Y1,X0:X1].copy(); h,w=R.shape[:2]
# the cords and tassels out of the picture
m=np.full((h,w),cv2.GC_BGD,np.uint8); poly=np.array([[2,0],[52,0],[86,150],[90,200],[92,350],[60,352],[56,402],[6,402],[6,250],[20,238],[22,110]],np.int32)
cv2.fillPoly(m,[poly],cv2.GC_PR_FGD); g=cv2.GaussianBlur(R,(0,0),1).max(2); m[(m==cv2.GC_PR_FGD)&(g<34)]=cv2.GC_PR_BGD
cv2.grabCut(R,m,None,np.zeros((1,65)),np.zeros((1,65)),6,cv2.GC_INIT_WITH_MASK)
a=((m==1)|(m==3)).astype(np.uint8); a=cv2.morphologyEx(a,cv2.MORPH_CLOSE,np.ones((5,5))); n,l,s,_=cv2.connectedComponentsWithStats(a); a=np.isin(l,[i for i in range(1,n) if s[i,4]>250]).astype(np.uint8)
pm=np.zeros((h,w),np.uint8); cv2.fillPoly(pm,[np.array([[2,0],[66,0],[70,100],[66,160],[74,205],[20,205],[26,170],[24,100]],np.int32)],1); q_=((cv2.GaussianBlur(R,(0,0),1.6).max(2)>33)&(pm>0)).astype(np.uint8); q_=cv2.morphologyEx(cv2.morphologyEx(q_,cv2.MORPH_CLOSE,np.ones((9,5))),cv2.MORPH_OPEN,np.ones((4,4))); CL=np.array([[8,0],[20,15],[32,40],[42,90],[48,140],[46,165]],np.int32); CR=np.array([[33,0],[46,15],[61,40],[64,90],[60,120],[54,140],[56,165]],np.int32); q2=np.zeros((h,w),np.uint8); cv2.polylines(q2,[CL],0,1,14); cv2.polylines(q2,[CR],0,1,14); q2&=(cv2.GaussianBlur(R,(0,0),1.3).max(2)>29).astype(np.uint8); a=np.maximum(np.maximum(a,q_),cv2.morphologyEx(q2,cv2.MORPH_CLOSE,np.ones((7,5))))
A=cv2.GaussianBlur(a.astype(np.float32),(0,0),.8)
cv2.imwrite('a.png',a*255)
# leather underneath: light from the surroundings, grain from a free piece
row=cv2.GaussianBlur(P.astype(np.float32),(0,0),3)[Y0:Y1,482:498].mean(1,keepdims=True); row=cv2.GaussianBlur(row,(0,0),14,borderType=cv2.BORDER_REPLICATE); light=np.repeat(row,w,1)
G=P[640:668,500:1440].astype(np.float32); G=G-cv2.GaussianBlur(G,(0,0),5); rng=np.random.default_rng(3); grain=np.zeros_like(light); ww=np.zeros((h,w,1),np.float32); win=np.minimum(np.minimum(np.arange(28),27-np.arange(28))/7+.02,1).astype(np.float32)[:,None,None]
for y in range(-14,h,20):
    x=rng.integers(0,940-w); q=G[:,x:x+w]; a0_,b0_=max(0,y),min(h,y+28); k=slice(a0_-y,b0_-y); grain[a0_:b0_]+=q[k]*win[k]; ww[a0_:b0_]+=win[k]**2
grain/=np.sqrt(ww+1e-6)
yy_,xx_=np.mgrid[0:h,0:w].astype(np.float32); X=xx_+X0; Y=yy_+Y0
free=(np.hypot(X-210,Y-668)>183)&(np.hypot(X-586,Y-566)>80)&(np.hypot(X-586,Y-786)>80)&(X<494)&(Y>454); W=cv2.GaussianBlur(cv2.erode(free.astype(np.uint8),np.ones((5,5))).astype(np.float32),(0,0),2.5)[...,None]
clean=R*(1-W)+(light+grain)*W
def panel(pull,mist,glow):
    out=P.astype(np.float32).copy()
    if pull>=1: return out
    up=int(round((1-pull)*92)); yy,xx=np.mgrid[0:h,0:w].astype(np.float32)
    # the cord always leaves the edge at the same place
    def two(y): return tuple(float(np.interp(y,C[:,1],C[:,0])) for C in (CL,CR))
    if up>0:
        T0=12; dl,dr=two(T0); sl,sr_=two(T0+up); k=(sr_-sl)/(dr-dl); f=np.clip(1-(yy-T0)/78,0,1); f=f*f*(3-2*f); sh=f*((sl+(xx-dl)*k)-xx)
    else: sh=0
    mx,my=xx+sh,yy+up
    S=cv2.remap(R.astype(np.float32),mx,my,cv2.INTER_LINEAR,borderMode=cv2.BORDER_REPLICATE); Al=cv2.remap(A,mx,my,cv2.INTER_LINEAR,borderValue=0)[...,None]*np.clip((yy-11)/4,0,1)[...,None]; S=S*(.62+.38*np.clip((yy-11)/45,0,1))[...,None]
    shd=cv2.GaussianBlur(cv2.warpAffine(Al[...,0],np.float32([[1,0,9],[0,1,8]]),(w,h)),(0,0),6)[...,None]
    edge=np.clip(yy/3,0,1)[...,None]
    r=clean*(1-.55*shd); r=r*(1-Al)+S*Al; keep=np.minimum(np.minimum(xx,w-1-xx)/6,1)[...,None]; r=R*(1-keep)+r*keep; out[Y0:Y1,X0:X1]=r
    return out
def cloth():      # where the cloth lies free: neither pipes nor brooch, cords, bar or knob panel
    m=np.zeros(P.shape[:2],np.uint8); m[104:436]=1
    cv2.circle(m,(210,267),156,0,-1); cv2.line(m,(40,160),(100,196),0,9); cv2.circle(m,(40,160),16,0,-1)
    for y0,y1,x0,x1 in ((90,184,362,1436),(168,252,362,1306),(238,330,362,1186),(342,410,362,1470),(308,438,1398,1442),(96,412,360,406),(224,304,1336,1366),(208,302,1388,1418)): m[y0:y1,x0:x1]=0
    cv2.line(m,(1335,180),(1351,228),0,7); cv2.line(m,(1388,170),(1403,214),0,7); cv2.fillPoly(m,[np.array([[326,398],[372,398],[450,440],[380,440]],np.int32)],0); cv2.line(m,(330,342),(372,370),0,8)
    return m
def fog(out,k):
    rng=np.random.default_rng(11); H_,W_=P.shape[:2]; f=np.zeros((H_,W_),np.float32)
    for s,am in ((220,1),(110,.6),(50,.33),(24,.16)): n=cv2.GaussianBlur(rng.standard_normal((H_//4,W_//4)).astype(np.float32),(0,0),s/4*1.6,sigmaY=s/4*.55); f+=am*cv2.resize(n/n.std(),(W_,H_))
    f=np.clip(.52+.2*f,0,1); y=np.arange(H_)[:,None]; f*=np.clip((y-100)/150,0.25,1); c=cv2.GaussianBlur(cloth().astype(np.float32),(0,0),3.2)*1.0
    a_=(f*c*k)[...,None]; return out*(1-a_)+np.float32([176,172,160])*a_*.92
from PIL import Image, ImageDraw, ImageFont, ImageFilter
F='/home/claude/doedel/res/gui/Alegreya-Doedel.ttf'
def word(img,t,x,y,size,on):
    im=Image.fromarray(cv2.cvtColor(np.clip(img,0,255).astype(np.uint8),cv2.COLOR_BGR2RGB)); f=ImageFont.truetype(F,size); W=sum(f.getlength(c)+1.4 for c in t)-1.4
    def put(d,col,x):
        for c in t: d.text((x,y),c,font=f,fill=col,anchor='lm'); x+=f.getlength(c)+1.4
    if on>0:
        gl=Image.new('RGB',im.size); put(ImageDraw.Draw(gl),(255,90,10),x-W/2); g=np.asarray(gl.filter(ImageFilter.GaussianBlur(7)),np.float32)*1.9*on+np.asarray(gl.filter(ImageFilter.GaussianBlur(3)),np.float32)*.9*on
        im=Image.fromarray(np.clip(np.asarray(im,np.float32)+g,0,255).astype(np.uint8)); put(ImageDraw.Draw(im),(255,204,120),x-W/2)
    else: put(ImageDraw.Draw(im),(226,221,208),x-W/2)
    return cv2.cvtColor(np.asarray(im),cv2.COLOR_RGB2BGR).astype(np.float32)
a0=word(panel(0,0,0),'MIST',432,868,21,0); a1=word(fog(panel(1,.7,1),.72),'MIST',432,868,21,1)
cv2.imwrite('mock0.png',np.clip(a0,0,255)); cv2.imwrite('mock1.png',np.clip(a1,0,255))

a=cv2.imread('mock0.png'); b=cv2.imread('mock1.png'); g=np.full((26,1500,3),8,np.uint8)
cv2.imwrite('/home/claude/pipe/DOEDEL-MIST-Idee.jpg',np.vstack([a[12:946],g,b[12:946]]),[cv2.IMWRITE_JPEG_QUALITY,93])
