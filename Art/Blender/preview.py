"""blender -b -P preview.py -- <sheet> [names...]   pictures of the models, to judge them before they go in the game"""
import sys,os; sys.path.insert(0,os.path.dirname(os.path.abspath(__file__)))
import people; from people import *
from mathutils import Vector
A=sys.argv[sys.argv.index('--')+1:]; sheet=A[0]; names=A[1:]; OUT=os.path.join(os.path.dirname(os.path.abspath(__file__)),'..','Preview')
bpy.ops.wm.read_factory_settings(use_empty=True); sc=bpy.context.scene; P,R=all_people()
def rigged(n,ox,oy):
    r=R[n]; pos={}; 
    for p in r['parts']:
        b=pos.get(p['par'],(0,0,0)); q=tuple(b[i]+p['p'][i] for i in range(3)); pos[p['n']]=q; o=PARTS.get(p['m']) or ALL[p['m']](); k=o.build(); k.location=(q[0]+ox,q[1]+oy,q[2]); k.scale=[p.get('s',1)]*3
        if p.get('flip'): k.scale[1]*=-1
        if p.get('tint'): 
            for ca in k.data.color_attributes: 
                a=np.empty(len(ca.data)*4,np.float32); ca.data.foreach_get('color',a); a=a.reshape(-1,4); a[:,:3]*=rgb(p['tint']); ca.data.foreach_set('color',a.ravel())
x=0; objs=[]; row=[]
if sheet=='rigs': items=names or list(R)
else: items=names or list(ALL)
cols=int(np.ceil(len(items)**.5*1.4)); big=0
if sheet=='rigs':
    for i,n in enumerate(items): rigged(n,-(i//5)*2.4,(i%5)*1.5)
    W_,H_=6.4,2.4*((len(items)-1)//5); c=(-H_/2,3,.55); D=8+H_
else:
    y=0;xx=0;rowd=0; ext=[]
    for i,n in enumerate(items):
        o=ALL[n]().build(); d=o.dimensions; bpy.context.view_layer.update(); lo=min(v[0] for v in o.bound_box); hy=[v[1] for v in o.bound_box]; w=max(hy)-min(hy)
        if i%cols==0 and i: xx-=rowd+1.2; y=0; rowd=0
        o.location=(xx,y-min(hy),0); y+=w+.5; rowd=max(rowd,d[0],d[2]*.75); ext.append((xx,y))
    my=max(e[1] for e in ext); mx=min(e[0] for e in ext); c=(mx/2,my/2,1.2); D=max(my,-mx*1.3+4)*1.35+3
bpy.ops.mesh.primitive_plane_add(size=300); g=bpy.context.object; m=bpy.data.materials.new('g'); m.use_nodes=True; next(x for x in m.node_tree.nodes if x.type=='BSDF_PRINCIPLED').inputs['Base Color'].default_value=(.62,.5,.45,1); g.data.materials.append(m); g.location.z=-.02
cam=bpy.data.objects.new('c',bpy.data.cameras.new('c')); sc.collection.objects.link(cam); sc.camera=cam; cam.data.lens=50; v=Vector((1,-.12,.42)).normalized()*D; cam.location=Vector(c)+v; cam.rotation_euler=(-v).to_track_quat('-Z','Y').to_euler()
s=bpy.data.objects.new('s',bpy.data.lights.new('s','SUN')); s.data.energy=3.2; s.data.angle=.15; s.rotation_euler=(.6,.35,.4); sc.collection.objects.link(s); w=bpy.data.worlds.new('w'); sc.world=w; w.use_nodes=True; b=next((x for x in w.node_tree.nodes if x.type=='BACKGROUND'),None)
if b: b.inputs[0].default_value=(.75,.82,1,1); b.inputs[1].default_value=.7
sc.render.engine='CYCLES'; sc.cycles.samples=24; sc.cycles.use_denoising=True
try:
    pr=bpy.context.preferences.addons['cycles'].preferences; pr.compute_device_type='OPTIX'; pr.get_devices(); [setattr(d,'use',True) for d in pr.devices]; sc.cycles.device='GPU'
except Exception as e: print('gpu',e)
sc.view_settings.view_transform='Standard'; sc.render.resolution_x=1800; sc.render.resolution_y=1100; sc.render.filepath=os.path.join(OUT,sheet+('_'+names[0] if names else '')+'.png'); bpy.ops.render.render(write_still=True); print('DONE')
