"""blender -b -P build_all.py -- [models|world|people|tex|sound|icons|map ...]   writes everything the game needs into Art/Export"""
import sys,os; HERE=os.path.dirname(os.path.abspath(__file__)); sys.path.insert(0,HERE)
import people,world,sound,json; from people import *; from mathutils import Vector
A=sys.argv[sys.argv.index('--')+1:] if '--' in sys.argv else []; do=lambda k:not A or k in A; EX=os.path.join(HERE,'..','Export'); DATA=os.path.join(HERE,'..','..','Lantern','Content','Data'); os.makedirs(EX,exist_ok=True)
bpy.ops.wm.read_factory_settings(use_empty=True); P,RG=all_people()
if do('models'): [export(f(),EX) for f in ALL.values()]
if do('people'): [export(c,EX,uv=3.0) for c in P.values()]
if do('people') or do('rigs'): json.dump(RG,open(os.path.join(DATA,'rigs.json'),'w'))
if do('world'): export(world.terrain(),EX,.35); export(world.water(),EX,.35)
if do('world') or do('layout'): L=world.layout(); json.dump(L,open(os.path.join(DATA,'layout.json'),'w'),separators=(',',':')); print('LAYOUT',{k:len(v) for k,v in L['props'].items()})
def img(name,a,noncolor=True):
    h,w=a.shape[:2]; i=bpy.data.images.new(name,w,h,alpha=True); i.colorspace_settings.name='Non-Color'; b=np.ones((h,w,4),np.float32); b[...,:a.shape[2]]=a; i.pixels.foreach_set(b[::-1].ravel()); i.filepath_raw=os.path.join(EX,name+'.png'); i.file_format='PNG'; i.save()
if do('tex'):
    N=1024; r=np.random.RandomState(11); y,x=np.mgrid[0:N,0:N]/N; h=np.zeros((N,N)); wrap=lambda d:(d+.5)%1-.5
    for _ in range(46): a,b=r.randint(1,9,2)*r.choice([-1,1],2); h+=np.sin(2*np.pi*(a*x+b*y)+r.rand()*6.28)*.9/(abs(a)+abs(b))
    for _ in range(26):   # finger prints
        cx,cy,s,t=r.rand(),r.rand(),.05+.035*r.rand(),r.rand()*3.14; dx,dy=wrap(x-cx),wrap(y-cy); u=dx*np.cos(t)+dy*np.sin(t); v=-dx*np.sin(t)+dy*np.cos(t); d=np.hypot(u*1.35,v-.25*s)+.10*u*np.sin(v*30); m=np.exp(-((u/s)**2+(v/(1.35*s))**2)**2); h+=m*(.20*np.sin(2*np.pi*d*118)-.55)
    for _ in range(40):   # tool marks
        cx,cy,t,l,w=r.rand(),r.rand(),r.rand()*3.14,.02+.06*r.rand(),.0015+.002*r.rand(); dx,dy=wrap(x-cx),wrap(y-cy); u=dx*np.cos(t)+dy*np.sin(t); v=-dx*np.sin(t)+dy*np.cos(t)+u*u*2; h-=.45*np.exp(-(u/l)**4-(v/w)**2)
    f=np.fft.fft2(r.normal(size=(N,N))); k=np.hypot(*np.meshgrid(np.fft.fftfreq(N)*N,np.fft.fftfreq(N)*N)); fine=np.real(np.fft.ifft2(f*np.exp(-(k/90)**2)*(k>14))); h+=.10*fine/fine.std()
    gx=(np.roll(h,-1,1)-np.roll(h,1,1))*7; gy=(np.roll(h,-1,0)-np.roll(h,1,0))*7; n=np.stack([-gx,-gy,np.ones_like(h)],-1); n/=np.linalg.norm(n,axis=-1)[...,None]; img('T_ClayN',n*.5+.5); q=(h-h.min())/(h.max()-h.min()); 
    c=np.real(np.fft.ifft2(np.fft.fft2(r.normal(size=(N,N)))*np.exp(-(k/11)**2))); c=c/c.std(); cr=np.exp(-(c/.07)**2); c2=np.real(np.fft.ifft2(np.fft.fft2(r.normal(size=(N,N)))*np.exp(-(k/26)**2))); c2/=c2.std(); cr=np.maximum(cr,.7*np.exp(-(c2/.06)**2)); img('T_ClayM',np.stack([q,cr,np.clip(c*.25+.5,0,1)],-1))   # height, cracks, blotches
    w,hh=1024,768; g=np.real(np.fft.ifft2(np.fft.fft2(r.normal(size=(hh,w)))*np.exp(-(np.hypot(*np.meshgrid(np.fft.fftfreq(w)*w,np.fft.fftfreq(hh)*hh))/60)**2))); g/=g.std(); yy,xx=np.mgrid[0:hh,0:w]; e=np.minimum.reduce([xx,yy,w-1-xx,hh-1-yy])-10-5*np.sin(xx/37.)*np.sin(yy/29.)-2.5*g; al=np.clip(e/2.5,0,1); base=np.array([.965,.905,.80])*(1+.018*g[...,None]+.01*r.normal(size=(hh,w))[...,None])*(1-.14*np.exp(-np.clip(e,0,None)/26))[...,None]; img('T_Paper',np.concatenate([np.clip(base,0,1),al[...,None]],-1))
    s=256; yy,xx=np.mgrid[0:s,0:s]/s-.5; d=(np.abs(xx)**4+np.abs(yy)**4)**.25; al=np.clip((.46+.008*np.sin(np.arctan2(yy,xx)*5)-d)*90,0,1); shade=np.clip(1-.55*(np.clip(d/.46,0,1)**7)+.12*(-yy-xx),0,1.1); img('T_Clay',np.concatenate([np.repeat((.9*shade)[...,None],3,-1).clip(0,1),al[...,None]],-1))
if do('sound'): sound.all_sounds(EX)
def studio(res,samples=20):
    sc=bpy.context.scene; sc.render.engine='CYCLES'; sc.cycles.samples=samples; sc.cycles.use_denoising=True; sc.render.film_transparent=True; sc.render.resolution_x,sc.render.resolution_y=res; sc.view_settings.view_transform='Standard'
    try: pr=bpy.context.preferences.addons['cycles'].preferences; pr.compute_device_type='OPTIX'; pr.get_devices(); [setattr(d,'use',True) for d in pr.devices]; sc.cycles.device='GPU'
    except Exception as e: print(e)
    w=bpy.data.worlds.new('w'); sc.world=w; w.use_nodes=True; b=next(x for x in w.node_tree.nodes if x.type=='BACKGROUND'); b.inputs[0].default_value=(.8,.85,1,1); b.inputs[1].default_value=.8; s=bpy.data.objects.new('s',bpy.data.lights.new('s','SUN')); s.data.energy=3; s.data.angle=.2; s.rotation_euler=(.5,.6,.6); sc.collection.objects.link(s); c=bpy.data.objects.new('c',bpy.data.cameras.new('c')); sc.collection.objects.link(c); sc.camera=c; return sc,c
if do('icons'):
    sc,cam=studio((256,256)); cam.data.lens=60
    def shoot(name,objs,c,r): v=Vector((1,-.35,.28)).normalized()*r*3.9; cam.location=Vector(c)+v; cam.rotation_euler=(-v).to_track_quat('-Z','Y').to_euler(); sc.render.filepath=os.path.join(EX,'T_I_'+name+'.png'); bpy.ops.render.render(write_still=True); [bpy.data.objects.remove(o,do_unlink=True) for o in objs]
    import preview_rig
    for n in [q for q in ('Orla','Pip','Bastian','Fenna','Moss','Tilly','Dov','Linnet') if os.environ.get('ICON',q)==q]: o,h=preview_rig.rigged(RG[n],P,ALL,n); shoot(n,o,(0,0,h),.36)
    for n in ('Lop','Seed','Moth','Crab','Puff','Ringlet','Gnarl') if 'ICON' not in os.environ else (): o,h=preview_rig.rigged(RG[n],P,ALL,n); hh=RG[n]['height']; shoot(n,o,(0,0,hh*.5 if n not in('Moth','Ringlet') else 0),max(.22,hh*.62))
    for n in ('Shell','Berry','Wax','Felt_','Basket','Chime','Clapper','Memory','Lantern') if 'ICON' not in os.environ else (): o=ALL[n]().build(); bpy.context.view_layer.update(); bb=[Vector(b) for b in o.bound_box]; c=sum(bb,Vector())/8; shoot(n,[o],c,max(o.dimensions)*.62)
if do('map'):
    sc,cam=studio((1024,1024),16); L=json.load(open(os.path.join(DATA,'layout.json'))); world.terrain().build(); world.water().build()
    for m,ps in L['props'].items():
        if m in('Cloud0','Isle','Grass0','Grass1','GrassWood','Pebbles') : continue
        o=ALL[m]().build(); me=o.data; bpy.data.objects.remove(o)
        for q in ps: k=bpy.data.objects.new(m,me); k.location=q[:3]; k.rotation_euler=(0,0,math.radians(q[3])); k.scale=[q[4]*(1.5 if m.startswith(('House','Bell','Bak','Nook','Wind','Sanc')) else 1.15)]*3; sc.collection.objects.link(k)
    cam.data.type='ORTHO'; cam.data.ortho_scale=330; cam.data.clip_end=900; cam.location=(0,0,300); sc.render.filepath=os.path.join(EX,'T_Map.png'); bpy.ops.render.render(write_still=True)
print('ALL DONE')
