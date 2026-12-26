"""Hand-made clay shapes. Everything in the game is pressed together from these few pieces."""
import numpy as np, math, bpy, os, zlib
MATS=['Clay','Glaze','Rock','Felt','Glow','Water']
def rgb(h): h=h.lstrip('#'); return np.array([int(h[i:i+2],16)/255 for i in (0,2,4)])
def noise(p,f=1.0,seed=0):
    """Smooth, cheap noise in about -1..1 from a few turned waves."""
    r=np.random.RandomState(1000+seed); o=np.zeros(len(p)); 
    for i in range(6):
        d=r.normal(size=3); d/=np.linalg.norm(d); o+=np.sin(p@d*f*(1+.35*i)*2.2+r.rand()*6.28)*(1-.1*i)
    return o/3.2
def rot(rx=0,ry=0,rz=0):
    a,b,c=np.radians([rx,ry,rz]); X=np.array([[1,0,0],[0,math.cos(a),-math.sin(a)],[0,math.sin(a),math.cos(a)]]); Y=np.array([[math.cos(b),0,math.sin(b)],[0,1,0],[-math.sin(b),0,math.cos(b)]]); Z=np.array([[math.cos(c),-math.sin(c),0],[math.sin(c),math.cos(c),0],[0,0,1]])
    return Z@Y@X
_cube={}
def cubegrid(n):
    if n in _cube: return _cube[n]
    idx={}; V=[]; F=[]; t=np.tan(np.linspace(-1,1,n+1)*math.pi/4)
    for ax in range(3):
        for s in (-1,1):
            g=np.zeros((n+1,n+1),int)
            for i in range(n+1):
                for j in range(n+1):
                    v=[0,0,0]; v[ax]=s; v[(ax+1)%3]=t[i]; v[(ax+2)%3]=t[j]; k=tuple(round(x,5) for x in v)
                    if k not in idx: idx[k]=len(V); V.append(v)
                    g[i,j]=idx[k]
            for i in range(n):
                for j in range(n):
                    q=(g[i,j],g[i+1,j],g[i+1,j+1],g[i,j+1]); F.append(q if s>0 else q[::-1])
    _cube[n]=(np.array(V,float),F); return _cube[n]
class Clay:
    def __init__(s,name): s.name=name; s.V=[]; s.F=[]; s.C=[]; s.A=[]; s.M=[]; s.n=0; s.seed=zlib.crc32(name.encode())%9999
    def add(s,v,f,col,mat='Clay',sway=0,marble=.055):
        """sway: number or array, how much the wind moves each point."""
        v=np.asarray(v,float); c=np.asarray(col,float) if not isinstance(col,str) else rgb(col); c=np.broadcast_to(c,(len(v),3)).copy(); s.seed+=1
        c*=(1+marble*noise(v+s.seed*.37,3.1,s.seed%50)+marble*.6*noise(v,9,s.seed%31))[:,None]; c[:,0]*=1+marble*.5*noise(v,2,7)
        s.V.append(v); s.F+=[tuple(int(i)+s.n for i in q) for q in f]; s.M+=[MATS.index(mat)]*len(f); s.C.append(np.clip(c,0,1)); s.A.append(np.broadcast_to(np.asarray(sway,float),(len(v),)).copy()); s.n+=len(v); return s
    def blob(s,c,r,col,p=2,n=9,rt=(0,0,0),mat='Clay',lump=.035,dents=2,fn=None,sway=0,marble=.055):
        """A pressed ball. p above 2 makes it boxier; fn(v) bends it while it is still at the origin."""
        d,F=cubegrid(n); q=np.abs(d); v=d/((q**p).sum(1)**(1/p))[:,None]; r=np.array([r]*3 if np.isscalar(r) else r,float); s.seed+=1; R=np.random.RandomState(s.seed)
        k=1+lump*noise(v,1.3,s.seed%97)
        for _ in range(dents): t=R.normal(size=3); t/=np.linalg.norm(t); k-=.05*np.exp(-((v-t)**2).sum(1)/.07)*(lump>0)
        v=v*k[:,None]*r
        if fn: v=fn(v)
        v=v@rot(*rt).T+np.array(c,float); return s.add(v,F,col,mat,sway(v) if callable(sway) else sway,marble)
    def tube(s,pts,rad,col,seg=9,steps=6,mat='Clay',lump=.05,cap=True,sway=0,flat=1):
        P=np.array(pts,float); n=len(P); rad=np.array([rad]*n if np.isscalar(rad) else rad,float); Q=np.vstack([2*P[0]-P[1],P,2*P[-1]-P[-2]]); out=[]; rr=[]
        for i in range(n-1):
            for t in np.linspace(0,1,steps,endpoint=False):
                a,b,c,d=Q[i:i+4]; out.append(.5*(2*b+(c-a)*t+(2*a-5*b+4*c-d)*t*t+(3*b-a-3*c+d)*t**3)); rr.append(rad[i]*(1-t)+rad[i+1]*t)
        out.append(P[-1]); rr.append(rad[-1]); out=np.array(out); rr=np.array(rr); T=np.gradient(out,axis=0); T/=np.linalg.norm(T,axis=1)[:,None]+1e-9
        if cap:   # round ends
            h=[(math.cos(a),math.sin(a)) for a in np.radians([80,50,22])]
            out=np.vstack([[out[0]-T[0]*rr[0]*z for _,z in h],out,[out[-1]+T[-1]*rr[-1]*z for _,z in h[::-1]]]); T=np.vstack([[T[0]]*3,T,[T[-1]]*3]); rr=np.concatenate([[rr[0]*x for x,_ in h],rr,[rr[-1]*x for x,_ in h[::-1]]])
        u=np.cross(T[0],[0,0,1] if abs(T[0][2])<.9 else [1,0,0]); u/=np.linalg.norm(u); V=[]; s.seed+=1
        for i in range(len(out)):
            u=u-T[i]*(u@T[i]); u/=np.linalg.norm(u); w=np.cross(T[i],u)
            for k in range(seg): a=2*math.pi*k/seg; V.append(out[i]+(u*math.cos(a)+w*math.sin(a)*flat)*rr[i])
        V=np.array(V); m=np.repeat(out,seg,0); V=m+(V-m)*(1+lump*noise(V/max(rr.max(),.01),.9,s.seed%97))[:,None]; L=len(out)
        F=[(i*seg+k,i*seg+(k+1)%seg,(i+1)*seg+(k+1)%seg,(i+1)*seg+k) for i in range(L-1) for k in range(seg)]+[tuple(range(seg))[::-1],tuple((L-1)*seg+k for k in range(seg))]
        return s.add(V,F,col,mat,sway(V) if callable(sway) else sway)
    def lathe(s,prof,col,c=(0,0,0),seg=30,arc=(0,360),mat='Clay',lump=.02,closed=False,rt=(0,0,0),wob=0,marble=.055,sway=0,smooth=4):
        """Turns a list of (radius,height) on a wheel. closed: the outline is a ring (thick walls)."""
        p=np.array(prof,float)
        o=p if closed else np.vstack([p,[0,p[-1,1]],[0,p[0,1]]])
        if (o[:,0]*np.roll(o[:,1],-1)-np.roll(o[:,0],-1)*o[:,1]).sum()<0: p=p[::-1]   # outside must face out
        if not closed and p[0,0]<.05 and p[-1,1]>=p[:,1].max()-1e-6 and p[-1,0]>.15*p[:,0].max():   # a bowl: give it an inside too
            w=.05*p[:,0].max(); q=p[::-1].copy(); q[:,0]=np.maximum(q[:,0]-w,.01); q[1:,1]=np.minimum(q[1:,1]+w,p[-1,1]-w*.3); p=np.vstack([p,q])
        if smooth>1:
            Q=np.vstack([p[-1:],p,p[:2]]) if closed else np.vstack([p[:1],p,p[-1:]]); o=[]; N=len(p) if closed else len(p)-1
            for i in range(N):
                a,b,c_,d=Q[i:i+4]
                for t in np.linspace(0,1,smooth,endpoint=False): o.append(.5*(2*b+(c_-a)*t+(2*a-5*b+4*c_-d)*t*t+(3*b-a-3*c_+d)*t**3))
            if not closed: o.append(p[-1])
            p=np.array(o); p[:,0]=np.maximum(p[:,0],0)
        full=abs(arc[1]-arc[0])>=360; A=np.radians(np.linspace(arc[0],arc[1],seg,endpoint=not full)); K=len(A); L=len(p); s.seed+=1
        V=np.array([[r*math.cos(a)*(1+wob*math.sin(3*a+1)),r*math.sin(a)*(1+wob*math.sin(2*a)),z] for a in A for r,z in p]); size=np.abs(p).max(); V*=(1+lump*noise(V/size,2.2,s.seed%97))[:,None]
        J=L if closed else L-1; F=[(i*L+j,((i+1)%K)*L+j,((i+1)%K)*L+(j+1)%L,i*L+(j+1)%L) for i in range(K if full else K-1) for j in range(J)]
        if not full and closed: F+=[tuple(range(L)),tuple((K-1)*L+j for j in range(L))[::-1]]
        V=V@rot(*rt).T+np.array(c,float); return s.add(V,F,col(V) if callable(col) else col,mat,sway,marble)
    def merge(s,o,pos=(0,0,0),rz=0,sc=1,rt=None):
        R=rot(*(rt or (0,0,rz))); s.V+=[(v*sc)@R.T+np.array(pos,float) for v in o.V]; s.F+=[tuple(i+s.n for i in q) for q in o.F]; s.C+=o.C; s.A+=o.A; s.M+=o.M; s.n+=o.n; return s
    def build(s,uv=1.0):
        V=np.vstack(s.V); C=np.vstack(s.C); A=np.concatenate(s.A); me=bpy.data.meshes.new(s.name); me.from_pydata(V.tolist(),[],s.F); used=sorted(set(s.M))
        for u in used:
            n=MATS[u]; me.materials.append(bpy.data.materials.get(n) or preview_mat(n))
        me.polygons.foreach_set('material_index',[used.index(m) for m in s.M]); me.polygons.foreach_set('use_smooth',[True]*len(s.F)); me.update()
        ca=me.color_attributes.new('Col','FLOAT_COLOR','POINT'); ca.data.foreach_set('color',np.hstack([C,A[:,None]]).ravel())
        n=len(me.loops); vi=np.empty(n,int); me.loops.foreach_get('vertex_index',vi); pn=np.empty(len(me.polygons)*3); me.polygons.foreach_get('normal',pn); pn=np.abs(pn.reshape(-1,3)); tot=np.empty(len(me.polygons),int); me.polygons.foreach_get('loop_total',tot)
        ax=np.repeat(pn.argmax(1),tot); P=V[vi]*uv; U=np.where(ax[:,None]==0,P[:,[1,2]],np.where(ax[:,None]==1,P[:,[0,2]],P[:,[0,1]])); l=me.uv_layers.new(name='UV'); l.data.foreach_set('uv',U.ravel())
        o=bpy.data.objects.new(s.name,me); bpy.context.collection.objects.link(o); return o
def preview_mat(n):
    m=bpy.data.materials.new(n); m.use_nodes=True; t=m.node_tree; b=next(x for x in t.nodes if x.type=='BSDF_PRINCIPLED'); a=t.nodes.new('ShaderNodeAttribute'); a.attribute_name='Col'; g=t.nodes.new('ShaderNodeGamma'); g.inputs[1].default_value=2.2
    t.links.new(a.outputs['Color'],g.inputs[0]); t.links.new(g.outputs[0],b.inputs['Base Color']); b.inputs['Roughness'].default_value={'Glaze':.2,'Water':.1}.get(n,.75)
    if n=='Glow': t.links.new(g.outputs[0],b.inputs['Emission Color']); b.inputs['Emission Strength'].default_value=2.5
    return m
def export(c,folder,uv=1.0,keep=False):
    o=c.build(uv); bpy.ops.object.select_all(action='DESELECT'); o.select_set(True); bpy.context.view_layer.objects.active=o
    bpy.ops.export_scene.fbx(filepath=os.path.join(folder,c.name+'.fbx'),use_selection=True,object_types={'MESH'},mesh_smooth_type='FACE',colors_type='LINEAR',add_leaf_bones=False,bake_anim=False,use_tspace=False)
    if not keep: bpy.data.objects.remove(o,do_unlink=True)
    return o
