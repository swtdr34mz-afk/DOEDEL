"""Helpers of the scene: places, materials with short names, meshes from arrays (from DROEHNT)"""
import os,math,numpy as np,cv2,bpy,common as C,maps as Q
from common import *
s=C.reset(8); s.view_settings.view_transform='Raw'; s.view_settings.look='None'; pi=math.pi; st=Q.st; TILT=math.radians(13); DIST=34.
def U(px,py,z=0.):
    a,b=(px-750)/(100*DIST),(480-py)/(100*DIST); ct,st_=math.cos(TILT),math.sin(TILT); d=(a,st_+b*ct,-ct+b*st_); t=(z-ct*DIST)/d[2]; return a*t,-st_*DIST+d[1]*t
# ---------------------------------------------------------------- materials with short names
class M:
    def __init__(m,name): m.m=bpy.data.materials.new(name); m.m.use_nodes=True; m.nt=m.m.node_tree; m.b=m.nt.nodes['Principled BSDF']
    def n(m,k,**v):
        q=m.nt.nodes.new('ShaderNode'+k)
        for a,x in v.items(): setattr(q,a,x)
        return q
    def L(m,a,b): m.nt.links.new(a,b)
    def put(m,sock,v): (m.L(v,sock) if hasattr(v,'node') else setattr(sock,'default_value',(*v,1) if isinstance(v,tuple) and len(v)==3 and sock.type=='RGBA' else v))
    def set(m,**v):
        for a,x in v.items(): m.put(m.b.inputs[a.replace('_',' ')],x)
        return m
    def at(m,name): q=m.n('Attribute'); q.attribute_name=name; return q.outputs['Fac']
    def op(m,o,a,b=0.): q=m.n('Math',operation=o); m.put(q.inputs[0],a); m.put(q.inputs[1],b); return q.outputs[0]
    def rng(m,v,a,b,c=0.,d=1.): q=m.n('MapRange'); m.put(q.inputs[0],v); [m.put(q.inputs[i+1],x) for i,x in enumerate((a,b,c,d))]; return q.outputs[0]
    def mix(m,f,a,b,mode='MIX'): q=m.n('Mix',data_type='RGBA',blend_type=mode); m.put(q.inputs[0],f); m.put(q.inputs[6],a); m.put(q.inputs[7],b); return q.outputs[2]
    def noise(m,scale,stretch=(1,1,1),det=6,ro=.6,dist=0.,vec=None):
        mp=m.n('Mapping'); mp.inputs['Scale'].default_value=stretch; m.L(vec or m.n('TexCoord').outputs['Object'],mp.inputs[0]); q=m.n('TexNoise'); q.inputs['Scale'].default_value=scale; q.inputs['Detail'].default_value=det; q.inputs['Roughness'].default_value=ro; q.inputs['Distortion'].default_value=dist; m.L(mp.outputs[0],q.inputs['Vector']); return q.outputs['Fac']
    def cells(m,scale,feature='DISTANCE_TO_EDGE',vec=None): q=m.n('TexVoronoi',feature=feature); q.inputs['Scale'].default_value=scale; m.L(vec or m.n('TexCoord').outputs['Object'],q.inputs['Vector']); return q.outputs['Distance']
    def bump(m,h,k=.3,d=.02,normal=None): q=m.n('Bump'); q.inputs['Strength'].default_value=k; q.inputs['Distance'].default_value=d; m.L(h,q.inputs['Height']); (m.L(normal,q.inputs['Normal']) if normal else None); return q.outputs[0]
    def ramp(m,f,cols): q=m.n('ValToRGB'); e=q.color_ramp.elements; e[0].position,e[0].color=cols[0][0],(*cols[0][1],1); e[1].position,e[1].color=cols[-1][0],(*cols[-1][1],1); [setattr(e.new(p),'color',(*c,1)) for p,c in cols[1:-1]]; m.L(f,q.inputs[0]); return q.outputs[0]
    def uv(m):
        if not hasattr(m,'_uv'): v=m.n('CombineXYZ'); m.L(m.at('cu'),v.inputs[0]); m.L(m.at('cv'),v.inputs[1]); m._uv=v.outputs[0]
        return m._uv
    def picture(m,A,colour=False):      # A: rows x columns x 3, first row = cv 1. -> colour, (r, g, b)
        A=np.clip(A,0,1); B=(np.where(A<=.0031308,A*12.92,1.055*A**(1/2.4)-.055) if colour else A)*255; f='/tmp/dr_%d_%d.png'%(os.getpid(),len(bpy.data.images)); cv2.imwrite(f,(B[...,::-1]+.5).astype('u1'),[cv2.IMWRITE_PNG_COMPRESSION,1]); im=bpy.data.images.load(f); im.colorspace_settings.name='sRGB' if colour else 'Non-Color'; im.pack(); os.remove(f)
        t=m.n('TexImage',image=im,extension='EXTEND',interpolation='Cubic' if not colour else 'Linear'); m.L(m.uv(),t.inputs[0]); sp=m.n('SeparateColor'); m.L(t.outputs[0],sp.inputs[0]); return t.outputs[0],sp.outputs
def attr(me,name,v): a=me.attributes.new(name,'FLOAT','POINT'); a.data.foreach_set('value',np.asarray(v,'f4').ravel())
def put(me,name,par=None,loc=(0,0,0),rot=(0,0,0),scale=1.): o=bpy.data.objects.new(name,me); s.collection.objects.link(o); o.location=loc; o.rotation_euler=rot; o.scale=(scale,)*3; o.parent=par; return o
def grid(V,m,name,wrap=False,smooth=True,keep=None,par=None,**at):      # V: rows x columns x 3
    ny,nx=V.shape[:2]; me=bpy.data.meshes.new(name); c=np.arange(nx if wrap else nx-1); i=(np.arange(ny-1)[:,None]*nx+c).ravel(); j=(np.arange(ny-1)[:,None]*nx+(c+1)%nx).ravel(); q=np.stack([i,j,j+nx,i+nx],1)
    if keep is not None: q=q[keep.ravel()[q].all(1)]
    me.vertices.add(ny*nx); me.vertices.foreach_set('co',V.reshape(-1).astype('f4')); me.loops.add(q.size); me.loops.foreach_set('vertex_index',q.ravel().astype('i4')); me.polygons.add(len(q)); me.polygons.foreach_set('loop_start',np.arange(0,q.size,4,dtype='i4')); me.update(); me.polygons.foreach_set('use_smooth',np.full(len(q),smooth)); me.materials.append(m.m if isinstance(m,M) else m)
    for k,v in at.items(): attr(me,k,v)
    return put(me,name,par)
def flat(outlines,h,bev,m,name,par=None,seg=3):      # a sheet with holes, h thick, its edges rounded; lies in x,y around z 0
    cu=bpy.data.curves.new(name,'CURVE'); cu.dimensions='2D'; cu.fill_mode='BOTH'; cu.extrude=max(0,h/2-bev); cu.bevel_depth=bev; cu.bevel_resolution=seg; cu.offset=-bev
    for P in outlines: sp=cu.splines.new('POLY'); sp.points.add(len(P)-1); sp.points.foreach_set('co',np.concatenate([np.asarray(P,'f4'),np.zeros((len(P),1)),np.ones((len(P),1))],1).astype('f4').ravel()); sp.use_cyclic_u=True
    o=bpy.data.objects.new(name,cu); s.collection.objects.link(o); dg=bpy.context.evaluated_depsgraph_get(); me=bpy.data.meshes.new_from_object(o.evaluated_get(dg)); bpy.data.objects.remove(o); me.materials.clear(); me.materials.append(m.m if isinstance(m,M) else m)
    for p in me.polygons: p.use_smooth=True
    me.set_sharp_from_angle(angle=math.radians(35)); return put(me,name,par)
circle=lambda cx,cy,rx,ry,n=96:[(cx+rx*math.cos(2*pi*i/n),cy+ry*math.sin(2*pi*i/n)) for i in range(n)]
def rrect(x0,y0,x1,y1,r,n=8): return [(cx+r*math.cos(a),cy+r*math.sin(a)) for cx,cy,q in ((x1-r,y1-r,0),(x0+r,y1-r,1),(x0+r,y0+r,2),(x1-r,y0+r,3)) for a in [(q+i/n)*pi/2 for i in range(n+1)]]
