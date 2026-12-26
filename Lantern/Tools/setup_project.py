"""Blender exports -> Unreal assets: textures, sounds, one family of clay materials, meshes, and the (almost empty) map the game fills by itself."""
import unreal as ue, os, glob, json
PRJ=ue.Paths.convert_relative_path_to_full(ue.Paths.project_dir()); EX=os.path.normpath(os.path.join(PRJ,'..','Art','Export')); ONLY=os.environ.get('SETUP','')
AT=ue.AssetToolsHelpers.get_asset_tools(); EL=ue.EditorAssetLibrary; ML=ue.MaterialEditingLibrary; MP=ue.MaterialProperty; FAIL=[]
load=lambda p: ue.load_asset(p) if EL.does_asset_exist(p) else None
def task(src,dst,opt=None):
    t=ue.AssetImportTask(); t.filename=src; t.destination_path=dst; t.destination_name=os.path.splitext(os.path.basename(src))[0]; t.automated=True; t.replace_existing=True; t.save=False
    if opt: t.options=opt
    return t
def stale(t): p=os.path.join(PRJ,'Content',(t.destination_path+'/'+t.destination_name).replace('/Game/','',1)+'.uasset'); return not os.path.exists(p) or os.path.getmtime(p)<os.path.getmtime(t.filename)
def run(ts):
    new=[t for t in ts if stale(t)]; ue.log(f'SETUP importing {len(new)} of {len(ts)}')
    if new: AT.import_asset_tasks(new)
    for t in ts:
        if not EL.does_asset_exist(f'{t.destination_path}/{t.destination_name}'): FAIL.append('missing '+t.filename)
    return new
def textures():
    for t in run([task(f,'/Game/UI' if os.path.basename(f).startswith(('T_I_','T_Map','T_Paper','T_Clay.')) else '/Game/Materials') for f in glob.glob(os.path.join(EX,'T_*.png'))]):
        a=load(f'{t.destination_path}/{t.destination_name}'); n=t.destination_name
        if n=='T_ClayN': a.set_editor_property('compression_settings',ue.TextureCompressionSettings.TC_NORMALMAP); a.set_editor_property('srgb',False)
        elif n=='T_ClayM': a.set_editor_property('compression_settings',ue.TextureCompressionSettings.TC_MASKS); a.set_editor_property('srgb',False)
        else: a.set_editor_property('compression_settings',ue.TextureCompressionSettings.TC_EDITOR_ICON); a.set_editor_property('lod_group',ue.TextureGroup.TEXTUREGROUP_UI)
def sounds():
    run([task(f,'/Game/Sound') for f in glob.glob(os.path.join(EX,'S_*.wav'))])
    for f in glob.glob(os.path.join(EX,'S_*.wav')):
        n=os.path.basename(f)[:-4]; a=load('/Game/Sound/'+n)
        if a: a.set_editor_property('looping',n.startswith('S_Music') or n in('S_Wind','S_Water','S_Crickets','S_Birds','S_HollowAir','S_Glide')); a.set_editor_property('virtualization_mode',ue.VirtualizationMode.PLAY_WHEN_SILENT)
SC=dict(HollowAll=0,GlowMul=1,Night=0,Wind=1,StepTime=0,Rain=0); VC=dict(Sore0=(0,0,0,0),Sore1=(0,0,0,0),SkyTop=(.35,.55,.9,1),SkyLow=(1,.85,.75,1),SunDir=(0,0,1,0),SunCol=(1,.9,.7,1),Player=(0,0,0,0),HollowTint=(.33,.25,.29,1))
def collection():
    p='/Game/Materials/MPC_World'; c=load(p) or AT.create_asset('MPC_World','/Game/Materials',ue.MaterialParameterCollection,ue.MaterialParameterCollectionFactoryNew()); S=[];V=[]
    old={str(x.get_editor_property('parameter_name')) for x in list(c.get_editor_property('scalar_parameters'))+list(c.get_editor_property('vector_parameters'))}
    if old!=set(SC)|set(VC):
        for k,v in SC.items(): x=ue.CollectionScalarParameter(); x.set_editor_property('parameter_name',k); x.set_editor_property('default_value',v); S.append(x)
        for k,v in VC.items(): x=ue.CollectionVectorParameter(); x.set_editor_property('parameter_name',k); x.set_editor_property('default_value',ue.LinearColor(*v)); V.append(x)
        c.set_editor_property('scalar_parameters',S); c.set_editor_property('vector_parameters',V)
    EL.save_loaded_asset(c,False); return c
class Graph:
    def __init__(s,name):
        p='/Game/Materials/'+name; old=load(p); s.m=old or AT.create_asset(name,'/Game/Materials',ue.Material,ue.MaterialFactoryNew()); s.y=0
        if old: ML.delete_all_material_expressions(old)
    def e(s,c,**k):
        x=ML.create_material_expression(s.m,getattr(ue,'MaterialExpression'+c),-900,s.y); s.y+=140
        for a,v in k.items(): x.set_editor_property(a,v)
        return x
    def link(s,a,o,b,i):
        if not ML.connect_material_expressions(a,o,b,i): FAIL.append(f'link {a.get_name()}.{o}->{b.get_name()}.{i}')
    def out(s,a,o,p):
        if not ML.connect_material_property(a,o,p): FAIL.append(f'output {p}')
    def num(s,n,v): return s.e('ScalarParameter',parameter_name=n,default_value=v)
    def vec(s,n,v): return s.e('VectorParameter',parameter_name=n,default_value=ue.LinearColor(*v))
    def col(s,n): return s.e('CollectionParameter',collection=MPC,parameter_name=n)
    def code(s,src,typ,ins,name):
        c=s.e('Custom',code=src,output_type=getattr(ue.CustomMaterialOutputType,'CMOT_FLOAT'+str(typ)),description=name); L=[]
        for n,_,_ in ins: q=ue.CustomInput(); q.set_editor_property('input_name',n); L.append(q)
        c.set_editor_property('inputs',L); [s.link(x,o,c,n) for n,x,o in ins]; return c
    def done(s,**k):
        for a,v in k.items(): s.m.set_editor_property(a,v)
        ML.recompile_material(s.m); EL.save_loaded_asset(s.m,False); return s.m
HOLLOW='float a=All*saturate(1.15-smoothstep(300,900,distance(P,Pl.xyz))*0); float d0=distance(P.xy,S0.xy)+90*sin(P.x*.011+P.y*.007)+60*sin(P.y*.023); float d1=distance(P.xy,S1.xy)+90*sin(P.x*.011+P.y*.007); a=max(a,saturate((S0.w-d0)/350)); a=max(a,saturate((S1.w-d1)/350)); float keep=1-saturate((Pl.w-distance(P,Pl.xyz))/220); return a*Proof*lerp(1,keep,step(1,Pl.w));'
def clay(name,rough,spec,nrm,blend=None,water=False,glow=False,**kw):
    ST=ue.MaterialSamplerType; g=Graph(name); vc=g.e('VertexColor'); wp=g.e('WorldPosition'); t=g.col('StepTime')
    h=g.code(HOLLOW,1,[('P',wp,''),('All',g.col('HollowAll'),''),('S0',g.col('Sore0'),''),('S1',g.col('Sore1'),''),('Pl',g.col('Player'),''),('Proof',g.num('CanHollow',1),'')],'HollowAmount')
    uv=g.e('TextureCoordinate'); u2=g.code('float k=floor(T*6)*Boil; return UV*Tile+float2(frac(k*.371),frac(k*.713))'+('+float2(T*.05,sin(T)*.01)' if water else '')+';',2,[('UV',uv,''),('T',t,''),('Boil',g.num('Boil',0),''),('Tile',g.num('Tile',.8),'')],'Boil')
    n=g.e('TextureSampleParameter2D',parameter_name='N',texture=load('/Game/Materials/T_ClayN'),sampler_type=ST.SAMPLERTYPE_NORMAL); g.link(u2,'',n,'UVs'); m=g.e('TextureSampleParameter2D',parameter_name='M',texture=load('/Game/Materials/T_ClayM'),sampler_type=ST.SAMPLERTYPE_MASKS); g.link(u2,'',m,'UVs')
    fr=g.e('Fresnel',exponent=3.0,base_reflect_fraction=.0)
    c=g.code('float3 c=pow(max(V.rgb,0),2.2)*Tint.rgb; c*=.90+.20*M.r; c=lerp(c,c*float3(1.03,.98,.95),M.b); float l=dot(c,float3(.3,.59,.11)); float3 b=lerp(float3(.075,.052,.066),float3(.20,.165,.075),smoothstep(.45,.8,M.b))*(.55+1.6*l); b=lerp(b,b*float3(.7,1.0,.65),saturate(M.b*2-1.2)); b*=1-.8*M.g; float3 r=lerp(c,b,smoothstep(.02,.75,H+(.25*(M.b-.5))*step(.02,H))); return r+F*r*'+('.0' if water or glow else '.55')+';',3,[('V',vc,''),('Tint',g.vec('Tint',(1,1,1,1)),''),('M',m,''),('H',h,''),('F',fr,'')],'ClayColour')
    if glow:
        g.out(c,'',MP.MP_BASE_COLOR); g.out(g.code('return C*Tint.rgb*G*P*(1-.85*H);',3,[('C',c,''),('Tint',g.vec('GlowTint',(1,1,1,1)),''),('G',g.num('Glow',2.2),''),('P',g.col('GlowMul'),''),('H',h,'')],'Glow'),'',MP.MP_EMISSIVE_COLOR)
    else:
        g.out(c,'',MP.MP_BASE_COLOR)
        if name=='M_Clay': g.out(g.code('return C*Warm;',3,[('C',c,''),('Warm',g.num('Warm',0),'')],'Warmth'),'',MP.MP_EMISSIVE_COLOR)
    g.out(g.code('return saturate(lerp(R+.12*(M.r-.5)-.25*Rain*(R>.5),.36+.3*M.b,saturate(H*1.3)));',1,[('R',g.num('Rough',rough),''),('M',m,''),('H',h,''),('Rain',g.col('Rain'),'')],'Rough'),'',MP.MP_ROUGHNESS); g.out(g.num('Spec',spec),'',MP.MP_SPECULAR)
    g.out(g.code('float3 n=N; n.xy*=S*(1+1.4*H); return normalize(n);',3,[('N',n,'RGB'),('S',g.num('Bump',nrm),''),('H',h,'')],'Bump'),'',MP.MP_NORMAL)
    w=g.code('float s=floor(T*9)/9; float ph=P.x*.006+P.y*.004; float3 o=float3(sin(s*1.9+ph),cos(s*1.5+ph*1.3),0)*A*W*9; o.z-=abs(o.x)*.25; float2 d=P.xy-Pl.xy; float q=A*saturate(1-length(float3(d,(P.z-Pl.z)*.6))/75); o.xy+=normalize(d+.01)*q*26; o.z-=q*12; float k=floor(T*3); o+=H*(float3(sin(P.y*.021+k),cos(P.z*.019+k*1.3),0)*2.2+float3(0,0,-9)*(.5+.5*sin(P.x*.013+P.y*.017)))*Sag;'+(' o.z+=3.5*sin(P.x*.02+s*2)+2.5*sin(P.y*.027+s*1.6);' if water else '')+' return o;',3,[('P',wp,''),('T',t,''),('A',vc,'A'),('W',g.col('Wind'),''),('Pl',g.col('Player'),''),('H',h,''),('Sag',g.num('Sag',1),'')],'WindAndSag'); g.out(w,'',MP.MP_WORLD_POSITION_OFFSET)
    return g.done(used_with_instanced_static_meshes=True,used_with_nanite=True,**kw)
def materials():
    M={'Clay':clay('M_Clay',.72,.35,.55),'Glaze':clay('M_Glaze',.18,.6,.18),'Rock':clay('M_Rock',.88,.25,.95),'Felt':clay('M_Felt',.95,.12,.8),'Glow':clay('M_Glow',.6,.3,.2,glow=True),'Water':clay('M_Water',.12,.65,.45,water=True)}
    g=Graph('M_Sky'); v=g.e('CameraVectorWS'); s=g.code('float3 d=-V; float h=saturate(d.z); float3 c=lerp(Low.rgb,Top.rgb,pow(h,.38)); float sd=dot(d,Sun.xyz); c+=SC.rgb*(pow(saturate(sd),24)*.35+pow(saturate(sd),5)*.12); float disc=smoothstep(.9965,.9972,sd); c=lerp(c,SC.rgb*lerp(3,1.35,N),disc); if(N>.01){float3 q=d*46; float3 i=floor(q); float r=frac(sin(dot(i,float3(12.9,78.2,37.7)))*43758.5); float3 f=frac(q)-.5; float tw=.6+.4*sin(floor(T*4)+r*50); c+=N*tw*step(.93,r)*smoothstep(.22,.05,length(f))*float3(1,.95,.8)*saturate(d.z*4)*1.2;} c=lerp(c,dot(c,.33)*float3(.75,.62,.68)*.55,H*.85); return c;',3,[('V',v,''),('Top',g.col('SkyTop'),''),('Low',g.col('SkyLow'),''),('Sun',g.col('SunDir'),''),('SC',g.col('SunCol'),''),('N',g.col('Night'),''),('T',g.col('StepTime'),''),('H',g.col('HollowAll'),'')],'Sky'); g.out(s,'',MP.MP_EMISSIVE_COLOR); g.done(shading_model=ue.MaterialShadingModel.MSM_UNLIT,two_sided=True,is_sky=True)
    return M
def meshes(M):
    o=ue.FbxImportUI(); o.import_materials=False; o.import_textures=False; o.automated_import_should_detect_type=False; o.import_mesh=True; o.import_as_skeletal=False; o.import_animations=False; o.mesh_type_to_import=ue.FBXImportType.FBXIT_STATIC_MESH; d=o.static_mesh_import_data; d.combine_meshes=True; d.auto_generate_collision=False; d.generate_lightmap_u_vs=False; d.set_editor_property('vertex_color_import_option',ue.VertexColorImportOption.REPLACE)
    fs=glob.glob(os.path.join(EX,'*.fbx')); new=run([task(f,'/Game/Meshes',o) for f in fs]); SUB=ue.get_editor_subsystem(ue.StaticMeshEditorSubsystem)
    for t in new:
        a=load('/Game/Meshes/'+t.destination_name)
        if not a: continue
        for i,s in enumerate(a.static_materials):
            m=M.get(str(s.material_slot_name).split('.')[0]) or M.get(str(s.imported_material_slot_name).split('.')[0])
            if m: a.set_material(i,m)
            else: FAIL.append(f'{a.get_name()} slot {s.material_slot_name}')
        a.get_editor_property('body_setup').set_editor_property('collision_trace_flag',ue.CollisionTraceFlag.CTF_USE_COMPLEX_AS_SIMPLE)
def solid():
    """Every model keeps its full shape for collision, also the ones that were not imported again: people stand on what is seen."""
    SOFT={'Grass0','Grass1','GrassWood','Reed','Flower0','Flower1','Flower2','Pebbles','Shroom2','Bunting','Cloud0','Isle','Bush','BigTulip','BigDaisy','BigBell','FlowerPot','Bell','HollowToy','Stream'}
    for p in EL.list_assets('/Game/Meshes'):
        a=ue.load_asset(p); k=a.get_name() if a else ''
        if not isinstance(a,ue.StaticMesh) or k.startswith(('F_','M_')): continue
        full=0.0 if k in SOFT else 1.0; n=a.get_editor_property('nanite_settings'); done=lambda n:n.get_editor_property('enabled') and (not full or (n.get_editor_property('fallback_target')==ue.NaniteFallbackTarget.PERCENT_TRIANGLES and n.get_editor_property('fallback_percent_triangles')>.999))
        if not done(n):
            n.set_editor_property('enabled',True)
            if full: n.set_editor_property('fallback_target',ue.NaniteFallbackTarget.PERCENT_TRIANGLES); n.set_editor_property('fallback_percent_triangles',1.0); n.set_editor_property('fallback_relative_error',0.0)
            a.set_editor_property('nanite_settings',n); EL.save_loaded_asset(a,False); ue.log('SOLID '+k)
        if not done(a.get_editor_property('nanite_settings')): FAIL.append(k+' has no full collision')
def level():
    LE=ue.get_editor_subsystem(ue.LevelEditorSubsystem); p='/Game/Maps/L_Betweenlands'
    if EL.does_asset_exist(p): return
    LE.new_level(p); ue.get_editor_subsystem(ue.UnrealEditorSubsystem).get_editor_world().get_world_settings().set_editor_property('default_game_mode',ue.load_class(None,'/Script/Lantern.LanternGameMode'))
    ue.get_editor_subsystem(ue.EditorActorSubsystem).spawn_actor_from_class(ue.load_class(None,'/Script/Lantern.Betweenlands'),ue.Vector()); LE.save_current_level()
MPC=collection()
if ONLY!="meshes": textures(); sounds(); M=materials()
else: M={k:load("/Game/Materials/M_"+k) for k in ("Clay","Glaze","Rock","Felt","Glow","Water")}
meshes(M); solid(); EL.save_directory('/Game',only_if_is_dirty=True,recursive=True); level()
open(os.path.join(PRJ,'Tools','setup_result.txt'),'w',encoding='utf8').write('SETUP FINISHED, problems: %d\n'%len(FAIL)+'\n'.join(FAIL))
