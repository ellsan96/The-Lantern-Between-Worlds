"""Scenery and objects of the Betweenlands. Forward is +X, up is +Z, metres."""
from clay import *
ALL={}
def model(f): ALL[f.__name__]=f; return f
def up(v0,v1): return lambda v: np.clip((v[:,2]-v0)/(v1-v0),0,1)**1.6
def ring(n,off=0): return [off+360*i/n for i in range(n)]
def at(a,r,z=0): return (r*math.cos(math.radians(a)),r*math.sin(math.radians(a)),z)
def petal(c,a,tilt,L,W,T,col,sway=.0,cup=.35,r0=.0,mat='Clay',z=0):
    """A flat piece fixed at the origin, pointing outwards at angle a, raised by tilt."""
    def f(v): v=v.copy(); v[:,0]+=L; t=v[:,0]/(2*L); v[:,2]+=cup*L*(t**2)+cup*.6*np.abs(v[:,1])**2/max(W,.01); return v
    v=len(c.V); c.blob((0,0,0),(L,W,T),col,n=6,fn=f,lump=.05,dents=2,sway=sway,mat=mat); c.V[-1]=c.V[-1]@rot(0,-tilt,a).T+np.array(at(a,r0,z)); return c

# ------------------------------------------------ plants
def tuft(n,seed,cols,h,name):
    c=Clay(name); R=np.random.RandomState(seed)
    for i in range(n):
        a=R.rand()*360; l=h*(.6+.6*R.rand()); b=.35*l*R.rand()+.05; x=at(a,.13*R.rand()**.5); e=at(a,b)
        c.tube([x,(x[0]+e[0]*.35,x[1]+e[1]*.35,l*.55),(x[0]+e[0],x[1]+e[1],l)],[.035,.03,.006],cols[i%len(cols)],seg=5,steps=2,sway=up(0,l),lump=.02)
    return c
@model
def Grass0(): return tuft(9,1,['#9ccf7e','#b5d989','#86c08a'],.34,'Grass0')
@model
def Grass1(): return tuft(7,2,['#a9d68f','#cfe29a','#8ec7a0'],.5,'Grass1')
@model
def GrassWood(): return tuft(8,3,['#5d9f97','#74b3a0','#4f8a92'],.42,'GrassWood')
@model
def Reed():
    c=tuft(8,4,['#8dbb7c','#a6c987'],1.3,'Reed')
    for i in range(3): p=at(i*120+20,.12); c.tube([p,(p[0]*1.6,p[1]*1.6,1.25)],.018,'#93b06d',seg=5,sway=up(0,1.5)); c.blob((p[0]*1.7,p[1]*1.7,1.35),(.055,.055,.17),'#a8704d',sway=1,n=5)
    return c
def small_flower(name,pet,core,n,h):
    c=Clay(name)
    for k,(px,py,s) in enumerate(((0,0,1),(.16,.1,.75),(-.1,.17,.85))):
        H=h*s; c.tube([(px,py,0),(px+.03,py,H*.6),(px,py,H)],.014,'#7fb06f',seg=5,steps=2,sway=up(0,h))
        d=Clay('x'); [petal(d,a,22,.055*s,.042*s,.014,pet,cup=.5) for a in ring(n,k*20)]; d.blob((0,0,.015),.035*s,core,n=4); c.merge(d,(px,py,H)); c.A=[np.ones_like(x) if v[:,2].min()>H*.7 else x for x,v in zip(c.A,c.V)]
    return c
@model
def Flower0(): return small_flower('Flower0','#f7b8c4','#f6d873',5,.3)
@model
def Flower1(): return small_flower('Flower1','#fdf3df','#f0a860',7,.36)
@model
def Flower2(): return small_flower('Flower2','#b9a7e6','#fbe7a0',5,.27)
@model
def BigDaisy():
    c=Clay('BigDaisy'); c.tube([(0,0,-.2),(.15,0,1.1),(-.05,.1,2.3),(.1,0,3.1)],[.13,.1,.09,.08],'#86b878',sway=up(0,5)); d=Clay('x')
    for a in ring(11): petal(d,a,12+(a%40)/6,.52,.2,.055,'#fff4e2' if int(a)%2 else '#fde9dc',cup=.25,r0=.2)
    d.blob((0,0,.06),(.36,.36,.2),'#f5c262',n=10,lump=.06,dents=8); c.merge(d,(.1,0,3.1),rt=(0,24,0))
    for a,z in ((30,.7),(200,1.3)): petal(c,a,30,.5,.17,.04,'#9bc988',z=z,cup=-.3,sway=.3)
    return c
@model
def BigTulip():
    c=Clay('BigTulip'); c.tube([(0,0,-.2),(-.1,.1,1.2),(.05,0,2.4)],[.12,.1,.09],'#7fb387',sway=up(0,5)); d=Clay('x')
    for k,a in enumerate(ring(3)+ring(3,60)): petal(d,a,68 if k<3 else 74,.42,.33,.06,('#f2a0a8','#f7b9ae')[k<3],cup=.42,r0=.1)
    c.merge(d,(.05,0,2.35))
    for a in (80,250): petal(c,a,62,.75,.2,.045,'#97c78f',cup=-.25,sway=.2)
    return c
@model
def BigBell():   # a drooping bluebell, big enough to shelter under
    c=Clay('BigBell'); c.tube([(0,0,-.2),(-.2,0,1.6),(.2,0,2.9),(.95,0,2.95),(1.15,0,2.6)],[.13,.11,.08,.06,.05],'#79ad8b',sway=up(0,5))
    c.lathe([(.02,.95),(.2,.93),(.36,.7),(.4,.35),(.62,.02),(.56,.0),(.34,.36),(.3,.66),(.02,.86)],'#9fb4ee',(1.15,0,1.7),wob=.05,sway=.35); c.blob((1.15,0,1.95),.1,'#fff0b5',mat='Glow',n=5,sway=.35); c.tube([(1.15,0,2.5),(1.15,0,1.95)],.025,'#f5e6b8',seg=5,sway=.35)
    for a in (150,290): petal(c,a,50,.7,.17,.04,'#8fc295',cup=-.3,sway=.2)
    return c
def tree(name,leaf,seed,h=3.6,trunk='#b98a6a'):
    c=Clay(name); R=np.random.RandomState(seed); c.tube([(0,0,-.3),(.1,.05,h*.3),(-.08,0,h*.62),(0,.05,h*.8)],[.42,.24,.2,.16],trunk,seg=11,lump=.09)
    for a in ring(4,seed*30): c.tube([(0,0,.25),at(a,.42,.02),at(a+10,.85,-.18)],[.18,.14,.05],trunk,seg=7)
    for i,(x,y,z,r) in enumerate([(0,0,h,1.15),(.95,.3,h*.86,.85),(-.8,.55,h*.82,.9),(.1,-.95,h*.8,.88),(-.35,.1,h*1.24,.78),(.5,.75,h*1.1,.7)]):
        c.blob((x,y,z),(r,r,r*.82),leaf[i%len(leaf)],n=11,lump=.09,dents=9,sway=.12)
    for i in range(14): a=R.rand()*360; z=R.rand(); c.blob((1.35*math.cos(a)*(1-.3*z),1.35*math.sin(a)*(1-.3*z),h*(.78+.45*z)),.1,'#fff0d9' if i%2 else leaf[-1],n=4,sway=.12)
    return c
@model
def Tree0(): return tree('Tree0',['#a9d79a','#bfe0a0','#93cba0'],1)
@model
def Tree1(): return tree('Tree1',['#f6bccb','#f9d0cf','#eea9bd'],2,4.2,'#a87d6d')
@model
def Tree2(): return tree('Tree2',['#f7d48e','#f3bf83','#fae3a6'],3,3.1)
@model
def Bush():
    c=Clay('Bush')
    for i,a in enumerate(ring(5)): c.blob(at(a,.42,.3),(.42,.42,.38),['#95c98f','#aad69a'][i%2],lump=.08,dents=6,sway=.06)
    c.blob((0,0,.58),(.45,.45,.38),'#b9dfa2',lump=.08,dents=6,sway=.08); [c.blob(at(a,.62,.35+.25*(i%3)),.065,'#f08a86',n=4,mat='Glaze',sway=.06) for i,a in enumerate(ring(9,10))]; return c
def rock(name,s,col):
    c=Clay(name); c.blob((0,0,.32*s),(.75*s,.58*s,.5*s),col,p=3.2,lump=.13,dents=7,mat='Rock',n=12,marble=.09); c.blob((.55*s,.3*s,.15*s),(.33*s,.3*s,.26*s),col,p=3,lump=.12,dents=4,mat='Rock',marble=.09); c.blob((-.1*s,0,.74*s),(.5*s,.4*s,.12*s),'#a5cb92',lump=.12,n=8); return c
@model
def Rock0(): return rock('Rock0',1,'#c5b6b4')
@model
def Rock1(): return rock('Rock1',2.1,'#b9adb9')
@model
def Pebbles():
    c=Clay('Pebbles'); R=np.random.RandomState(5)
    for i in range(7): c.blob((R.normal()*.3,R.normal()*.3,.03),(.05+.08*R.rand(),.05+.07*R.rand(),.05),['#d9c8bd','#bdb2bd','#e6d9c4'][i%3],n=4,mat='Rock')
    return c
def shroom(name,h,r,cap,spot,glow=False):
    c=Clay(name); c.tube([(0,0,-.2),(.06*h,0,h*.45),(0,0,h*.93)],[.16*r+.12,.13*r+.05,.15*r],'#f3e5d3',seg=12,lump=.06)
    c.lathe([(.01,h+.52*r),(.45*r,h+.45*r),(.87*r,h+.16*r),(1.0*r,h-.08*r),(.9*r,h-.14*r),(.5*r,h-.02*r),(.12*r,h-.02*r)],cap,wob=.03,lump=.035,seg=32)
    for i in range(22): a=360*i/22; c.tube([at(a,.16*r,h-.06*r),at(a,.86*r,h-.13*r)],.022*r+.006,'#f9dfc6',seg=4,steps=1,cap=False)
    R=np.random.RandomState(int(h*10))
    for i in range(9): a=i*137; q=.25+.6*(i/9); c.blob(at(a,q*r,h+(.5-.42*q*q)*r),(.12*r+.03,.12*r+.03,.05*r+.02),spot,n=5,mat='Glow' if glow else 'Clay')
    return c
@model
def Shroom0(): return shroom('Shroom0',3.4,1.9,'#c98bb6','#f8e6d8')
@model
def Shroom1(): return shroom('Shroom1',1.5,.95,'#7fa8c9','#fff3cf',True)
@model
def Shroom2(): return shroom('Shroom2',.45,.3,'#e9a07f','#fff0dc')
@model
def ShroomStep():   # hidden until light falls on it
    c=Clay('ShroomStep'); c.lathe([(.01,.0),(.7,.02),(1.05,-.1),(1.08,-.24),(.7,-.3),(.2,-.38),(.01,-.6)],'#f4dba0',mat='Glow',wob=.04); [c.blob(at(a,.65,.0),(.12,.12,.05),'#fff6da',n=5,mat='Glow') for a in ring(6)]; return c
@model
def MothTree():
    c=Clay('MothTree'); t='#8a7a8f'; c.lathe([(1.35,-.4),(1.1,.5),(.88,1.6),(.8,3),(.95,4.6),(.6,5.2),(.45,5.1),(.6,4.4),(.55,3),(.62,1.6),(.8,.5),(.95,-.4)],t,seg=40,arc=(28,332),closed=True,lump=.05,wob=.08,smooth=3,mat='Rock')
    for a in (60,130,200,290): c.tube([at(a,.9,.5),at(a,1.7,.1),at(a+12,2.6,-.3)],[.35,.26,.1],t,seg=9)
    for i,a in enumerate(ring(7,20)): z=4.6+.35*(i%3); c.tube([at(a,.6,z),at(a+8,1.6,z+.8),at(a+20,2.5,z+.95)],[.3,.18,.08],t,seg=7); c.blob(at(a+20,2.5,z+1.1),(1.25,1.15,.62),['#5fa39c','#78b5a4','#6d95ad'][i%3],lump=.09,dents=7,n=10,sway=.1)
    c.blob((0,0,6.4),(1.7,1.6,.9),'#84bfae',lump=.09,dents=9,n=12,sway=.12)
    for i in range(5): a=i*72+30; c.tube([at(a,2.2,5.2),at(a,2.25,3.9+.3*(i%2))],.012,'#e7dcc6',seg=4); c.blob(at(a,2.25,3.8+.3*(i%2)),(.12,.12,.17),'#ffe09a',mat='Glow',n=5)
    return c
@model
def Cloud0():
    c=Clay('Cloud0'); [c.blob((x,y,z),(r*1.2,r,r*.72),k,lump=.07,dents=6,n=10) for x,y,z,r,k in ((0,0,0,2.6,'#fdf4ee'),(2.6,.4,-.3,1.9,'#fbe9e6'),(-2.5,.2,-.4,2,'#f6ecf3'),(1,1,1.2,1.7,'#fffaf3'),(-1,-.6,1,1.6,'#fdeee8'),(4.2,0,-.8,1.1,'#f3e7f0'),(-4.2,.3,-.8,1.2,'#fbe9e6'))]; return c
@model
def Isle():   # far away floating land
    c=Clay('Isle'); c.lathe([(.01,1.5),(5,1.6),(9,.8),(10.5,-.5),(8.5,-3),(5,-7),(2,-12),(.01,-16)],lambda v:np.where((v[:,2]>-.4)[:,None],rgb('#a8d39a'),rgb('#c2a79b')),wob=.12,lump=.08,seg=48); [c.blob(at(a,5,2.6),(1.6,1.6,1.9),k,lump=.08,dents=5) for a,k in ((20,'#f4b9c9'),(140,'#a9d79a'),(210,'#f6d18c'))]; c.lathe([(1.2,1.4),(1.35,2.8),(.9,4.2),(.01,5.4)],'#f6e3cf',(-1,1,0)); return c

# ------------------------------------------------ village
def stick(c,d,a,z):
    """Presses a flat piece d onto the round wall of c (its first shape) at angle a and height z, bending it to the wall."""
    W=c.V[0]; wa=np.arctan2(W[:,1],W[:,0]); wr=np.hypot(W[:,0],W[:,1]); a=math.radians(a); R0=wr[np.abs(W[:,2]-z)<.6].max()
    def wall(an,zz):
        da=(wa[None]-an[:,None]+math.pi)%(2*math.pi)-math.pi; k=np.exp(-((da*R0)**2+(W[None,:,2]-zz[:,None])**2)/(2*.13**2))+1e-12; return (k*wr[None]).sum(1)/k.sum(1)
    for i,v in enumerate(d.V): an=a+v[:,1]/R0; zz=v[:,2]+z; r=wall(an,zz)+v[:,0]+.015; d.V[i]=np.stack([r*np.cos(an),r*np.sin(an),zz],1)
    return c.merge(d)
def window(c,p,yaw,r=.27,rim='#8a5a4a'):
    d=Clay('x'); d.blob((0,0,0),(.05,r,r),'#ffdc8c',n=6,mat='Glow',lump=.02); d.tube([(.03,r*1.06*math.cos(t),r*1.06*math.sin(t)) for t in np.linspace(0,2*math.pi,11)],.045,rim,seg=6,steps=2); d.tube([(.06,-r,0),(.06,r,0)],.025,rim,seg=5); d.tube([(.06,0,-r),(.06,0,r)],.025,rim,seg=5); d.blob((.1,0,-r-.1),(.12,r*1.1,.06),'#c98d6b',n=5,p=4); [d.blob((.14,y,-r-.0),.06,k,n=4) for y,k in ((-.15,'#f6a7b0'),(0,'#fbe08f'),(.15,'#f6a7b0'))]; stick(c,d,yaw,p[2])
def door(c,p,yaw,col='#c97b63',h=1.35,w=.42):
    d=Clay('x'); d.blob((0,0,h*.5),(.07,w,h*.52),col,p=3.4,n=9,lump=.02,dents=3); [d.tube([(.075,y,.1),(.075,y,h*.93-abs(y)*.6)],.012,'#7d4b3d',seg=4) for y in (-.2,0,.2)]; d.tube([(.02,-w-.05,0),(.02,-w-.04,h*.7),(.02,-w*.55,h*1.03),(.02,0,h*1.1),(.02,w*.55,h*1.03),(.02,w+.04,h*.7),(.02,w+.05,0)],.075,'#e9cfae',seg=7,steps=3); d.blob((.12,w*.6,h*.48),.05,'#f3cf6d',n=5,mat='Glaze'); d.blob((.28,0,-.14),(.42,.6,.22),'#d6c3b4',p=3,n=6,mat='Rock'); stick(c,d,yaw,p[2])
def pod(name,wall,roof,leafs,h=2.6,r=1.75,dcol='#c97b63'):
    c=Clay(name); c.lathe([(r*.9,-.6),(r*1.0,.0),(r*1.1,.9),(r*1.02,h*.72),(r*.8,h),(.01,h+.3)],wall,wob=.03,lump=.025,seg=40)
    for k,a in enumerate(ring(8,10)): petal(c,a,-17 if k%2 else -12,r*.72,r*.52,.09,roof[k%len(roof)],cup=-.26,z=h+.85-.06*(k%2),r0=.02)
    c.lathe([(r*.8,h-.05),(r*.45,h+.55),(.01,h+.8)],roof[0]); c.blob((0,0,h+.85),(.5,.5,.28),roof[0],dents=4); c.tube([(0,0,h+.8),(.08,0,h+1.25),(.32,0,h+1.55)],[.14,.09,.05],'#8fae74',seg=8); [petal(c,a,35,.3,.13,.03,leafs,z=h+1.15,cup=.2) for a in (100,220)]
    door(c,(r*1.03,0,0),0,dcol); [window(c,at(a,r*1.09,1.45),a) for a in (62,-62,150,205)]; h>2.55 and window(c,at(0,r*.98,2.2),0,.18)
    c.tube([at(125,r*.72,h*.8),at(125,r*.95,h+.8),at(125,r*.95,h+1.35)],[.17,.17,.2],'#c79b86',seg=9,mat='Rock'); [c.blob(at(a,r*1.14,.02),(.28,.24,.26),['#c9b9b4','#b9adb5'][i%2],n=5,mat='Rock') for i,a in enumerate(ring(16,40)) if 22<a<338 or a>382]; return c
@model
def House0(): return pod('House0','#f7e3cd',['#ef9f8e','#f4b39b'],'#9cc987')
@model
def House1(): return pod('House1','#e9e3f2',['#8fb7cf','#a9c9d6'],'#b5d28a',3.0,1.6,'#7f9ec2')
@model
def House2(): return pod('House2','#fbeec8',['#a8c985','#c0d794'],'#f0b0b8',2.3,1.95,'#b98bb0')
@model
def BellHouse():   # Orla's workshop with an open belfry
    c=pod('BellHouse','#f1d9c8',['#b58ac0','#c8a2cc'],'#9cc987',3.2,2.2,'#8c6fa8')
    for a in ring(4,45): c.tube([at(a,.75,3.7),at(a,.8,5.6)],.11,'#a9765a',seg=8)
    for k,a in enumerate(ring(7)): petal(c,a,-35,.65,.42,.07,['#b58ac0','#c8a2cc'][k%2],cup=-.3,z=6.2)
    c.blob((0,0,6.2),(.3,.3,.35),'#f3cf6d',mat='Glaze'); return c
@model
def Bell():
    c=Clay('Bell'); c.lathe([(.01,0),(.16,-.02),(.28,-.16),(.33,-.5),(.4,-.75),(.56,-.95),(.5,-.98),(.34,-.76),(.27,-.5),(.22,-.2),(.01,-.1)],'#e7b85c',mat='Glaze',seg=36); c.tube([(0,-.1,.0),(0,-.08,.16),(0,.08,.16),(0,.1,0)],.04,'#a9765a',seg=6); [c.tube([(r*math.cos(t),r*math.sin(t),z) for t in np.linspace(0,2*math.pi,13)],.018,'#c98f45',seg=5,steps=2,cap=False) for r,z in ((.35,-.55),(.45,-.82))]; return c
@model
def Bakery():
    c=pod('Bakery','#fbe2b8',['#d9895f','#e6a06e'],'#c7d98c',2.5,2.3,'#a86a48')
    c.blob((0,0,4.35),(.75,.5,.4),'#d99a58',lump=.05,p=2.4); [c.tube([(x,-.32,4.6),(x+.12,.0,4.78),(x+.05,.32,4.6)],.05,'#f3c98a',seg=6) for x in (-.4,-.05,.3)]; return c
@model
def Nook():   # the player's own burrow, open at the front
    c=Clay('Nook'); r=2.9; c.lathe([(r,-.4),(r*1.02,.8),(r*.9,2),(r*.55,2.9),(.05,3.25),(.05,3.45),(r*.62,3.15),(r*1.05,2.15),(r*1.2,.8),(r*1.2,-.4)],lambda v:np.where((np.hypot(v[:,0],v[:,1])>r*1.1)[:,None]|(v[:,2]>2.75)[:,None],rgb('#a4d192'),rgb('#f3ddc6')),seg=44,arc=(24,336),closed=True,lump=.02,smooth=3)
    c.lathe([(r*.76,2.38),(r*.55,2.9),(.05,3.25),(.05,3.45),(r*.62,3.15),(r*1.0,2.3)],lambda v:np.where((v[:,2]>2.6)[:,None]|(np.hypot(v[:,0],v[:,1])>r*.9)[:,None],rgb('#a4d192'),rgb('#f3ddc6')),seg=12,arc=(-26,26),closed=True,lump=.015,smooth=3); c.tube([(r*1.12*math.cos(math.radians(24)),-1.2,-.1),(3.05,-1.1,1.4),(2.9,-.5,2.2),(2.85,0,2.35),(2.9,.5,2.2),(3.05,1.1,1.4),(r*1.12*math.cos(math.radians(24)),1.2,-.1)],.2,'#c99a78',seg=9)
    c.lathe([(.01,.02),(2,.03),(2.95,.0),(3,-.3)],'#e2bd9b',lump=.01); c.lathe([(.01,.07),(1.2,.075),(1.35,.02)],'#e99c92',mat='Felt',lump=.02); c.lathe([(.01,.09),(.7,.095),(.8,.05)],'#fbe5cb',mat='Felt'); 
    for i in range(16): a=70+i*220/16*1.0; c.blob(at(a,3.1-.4*(i%3)*.5,2.3+.3*(i%3)),.1,['#f7b8c4','#fdf3df','#b9a7e6'][i%3],n=4)
    c.tube([(-1.5,-1.2,2.7),(-1.7,-1.4,3.7),(-1.65,-1.35,4.1)],[.2,.18,.22],'#c79b86',mat='Rock'); return c
@model
def Bed():
    c=Clay('Bed'); c.blob((0,0,.2),(.95,.55,.2),'#b98262',p=4,n=8); c.blob((0,0,.42),(.88,.5,.14),'#fdf1e3',p=3.4,n=8,mat='Felt'); c.blob((.22,0,.5),(.68,.54,.13),'#9bbfd6',p=3.2,n=10,mat='Felt',dents=6); [c.blob((.22+.3*(i%3-1),.25*(i//3*2-1),.62),(.11,.11,.03),k,n=4,mat='Felt') for i,k in enumerate(['#f7c6a5','#f6e0a0','#eaa7b4','#c3dba0','#f7c6a5','#b9a7e6'])]; c.blob((-.66,0,.6),(.2,.36,.11),'#fff7ec',n=7,mat='Felt'); c.blob((-.98,0,.55),(.08,.6,.5),'#a87152',p=3,n=8); return c
@model
def Shelf():
    c=Clay('Shelf'); [c.blob((0,0,z),(.17,.62,.035),'#b98262',p=5,n=6) for z in (.25,.7,1.15)]; [c.blob((0,y,.62),(.17,.04,.62),'#a87152',p=5,n=6) for y in (-.6,.6)]; [c.blob((0,y,z+h/2+.03),(.1,.045,h/2),k,p=5,n=4) for y,z,h,k in ((-.4,.7,.28,'#e98f86'),(-.29,.7,.24,'#8fb7cf'),(-.18,.7,.3,'#f1cf7c'),(.3,.25,.25,'#a8c985'),(.4,.25,.29,'#b58ac0'))]; c.lathe([(.01,0),(.09,.01),(.12,.12),(.07,.2),(.09,.24)],'#8fc0c0',(0,.25,.73),mat='Glaze',seg=16); c.lathe([(.01,0),(.1,.01),(.13,.1),(.14,.16)],'#f0b0a0',(0,-.3,.28),mat='Glaze',seg=16); return c
@model
def Windmill():
    c=Clay('Windmill'); c.lathe([(2.2,-.8),(2.0,0),(1.7,2.2),(1.35,4.6),(1.25,5.6)],'#fdf0df',wob=.02,seg=40); 
    for k,a in enumerate(ring(9)): petal(c,a,-38,1.0,.6,.1,['#e98f86','#f2ab98'][k%2],cup=-.25,z=7.0)
    c.blob((0,0,7.0),(.5,.5,.4),'#e98f86'); door(c,(1.95,0,0),0,'#7f9ec2',1.5,.48); [window(c,at(a,1.95-.17*z,z),a,.24) for a,z in ((70,1.8),(-70,1.8),(0,3.1),(120,3.4),(180,2),(240,3.5))]; c.tube([(.9,0,5.75),(1.95,0,5.75)],.17,'#a87152'); [c.blob(at(a,2.15,.05),(.35,.3,.25),'#c5b6b4',n=5,mat='Rock') for a in ring(14,38)[:12]]; return c
@model
def Blades():   # turns around X
    c=Clay('Blades'); c.blob((0,0,0),(.24,.3,.3),'#f3cf6d',mat='Glaze')
    for i in range(4):
        d=Clay('x'); d.tube([(0,0,0),(.03,0,1.5),(0,0,3.3)],[.08,.06,.04],'#a87152',seg=7); [d.tube([(0,0,z),(0,.72,z)],.03,'#a87152',seg=5) for z in (.8,1.45,2.1,2.75,3.2)]; d.blob((.03,.4,2.0),(.035,.34,1.22),['#fff3e2','#f9c9b7'][i%2],p=5,n=8,mat='Felt',dents=5); c.merge(d,rt=(i*90+20,0,0))
    return c
@model
def Bridge():   # spans 9 m along X, arched
    c=Clay('Bridge'); f=lambda x:.95*(1-(x/4.6)**2)
    for i,x in enumerate(np.linspace(-4.5,4.5,24)): c.blob((x,0,f(x)),(.185,1.15,.075),['#c08d6a','#cf9f7c','#b67f60'][i%3],p=4,n=5,rt=(0,math.degrees(math.atan(.95*2*x/21.2)),0),lump=.05)
    for y in (-1.1,1.1):
        [c.tube([(x,y,f(x)-.1),(x,y*1.03,f(x)+.72)],.07,'#a87152',seg=7) for x in (-4.3,-2.2,0,2.2,4.3)]; c.tube([(x,y*1.03,f(x)+.7) for x in np.linspace(-4.4,4.4,9)],.055,'#e9cfae',seg=7); [c.blob((x,y*1.03,f(x)+.82),.1,'#f0b0a0',n=5) for x in (-4.3,0,4.3)]
        c.tube([(x,y*.8,f(x)-.18) for x in np.linspace(-4.5,4.5,9)],.12,'#a87152',seg=7)
    return c
@model
def Fence():   # 2 m along X
    c=Clay('Fence'); [c.tube([(x,0,-.2),(x+.03,0,.62+.05*(i%2))],[.075,.06],['#f0dcc3','#e6cdb1'][i%2],seg=7) for i,x in enumerate((-.9,-.45,0,.45,.9))]; [c.tube([(-1,.05,z),(0,.07,z+.03),(1,.05,z)],.04,'#d8b999',seg=6) for z in (.2,.45)]; return c
@model
def LampPost():
    c=Clay('LampPost'); c.tube([(0,0,-.2),(.05,0,1.3),(0,0,2.2),(.35,0,2.6),(.62,0,2.42)],[.1,.075,.065,.05,.04],'#7d6a80',seg=9); c.blob((0,0,.05),(.22,.22,.14),'#8d7a90'); c.lathe([(.01,.42),(.12,.4),(.26,.26),(.29,.2),(.02,.22)],'#8d7a90',(.62,0,1.95),seg=18); c.blob((.62,0,2.0),(.18,.18,.2),'#ffe3a0',mat='Glow',n=8,lump=.03); [petal(c,a,-28,.13,.07,.025,'#97c78f',z=.13,r0=.1) for a in (30,160,280)]; return c
@model
def Bench():
    c=Clay('Bench'); c.blob((0,0,.42),(.24,.85,.055),'#cf9f7c',p=4,n=8); c.blob((-.24,0,.78),(.05,.82,.17),'#c08d6a',p=4,n=8); [c.tube([(x,y,0),(x,y,.42)],.06,'#a87152',seg=7) for x in (-.15,.15) for y in (-.65,.65)]; [c.tube([(-.2,y,.42),(-.26,y,.8)],.05,'#a87152',seg=6) for y in (-.65,.65)]; return c
@model
def Table():
    c=Clay('Table'); c.lathe([(.01,.7),(.75,.71),(.82,.66),(.75,.6),(.01,.6)],'#cf9f7c',wob=.03); c.tube([(0,0,0),(.03,0,.6)],[.16,.1],'#a87152'); c.lathe([(.01,.0),(.3,.02),(.36,.0)],'#a87152'); c.lathe([(.01,.0),(.18,.01),(.22,.05)],'#fdf1e3',(.25,.2,.72),mat='Glaze',seg=16); c.blob((.25,.2,.8),(.15,.11,.08),'#d99a58'); c.lathe([(.01,0),(.08,.01),(.1,.09),(.09,.15)],'#8fb7cf',(-.3,-.15,.72),mat='Glaze',seg=14); return c
@model
def Stool(): c=Clay('Stool'); c.blob((0,0,.36),(.24,.24,.09),'#e99c92',mat='Felt'); [c.tube([at(a,.13,.32),at(a,.19,0)],.04,'#a87152',seg=6) for a in ring(3)]; return c
@model
def Barrel(): c=Clay('Barrel'); c.lathe([(.01,0),(.27,.0),(.36,.35),(.28,.72),(.25,.72),(.01,.66)],'#c08d6a',seg=24); [c.tube([at(a,r,z) for a in range(0,361,30)],.03,'#7d6a80',seg=5,steps=2,cap=False) for r,z in ((.325,.17),(.335,.53))]; return c
@model
def Crate():
    c=Clay('Crate'); c.blob((0,0,.27),(.36,.3,.27),'#c99a78',p=7,n=8); [c.blob((x,y,.55),.12,k,n=5,mat='Glaze') for x,y,k in ((-.18,-.1,'#ee8f7e'),(.05,.05,'#f3b56d'),(.2,-.12,'#ee8f7e'),(-.08,.14,'#c4d77e'),(.17,.13,'#ee8f7e'))]; return c
@model
def Well():
    c=Clay('Well'); [c.blob(at(a+(12 if j%2 else 0),.85,.12+.22*j),(.13,.24,.12),['#c9b9b4','#b9adb5','#d6c8bd'][(i+j)%3],p=3,n=5,rt=(0,0,a+(12 if j%2 else 0)),mat='Rock') for j in range(3) for i,a in enumerate(ring(14))]; c.lathe([(.01,.42),(.8,.42)],'#79b7c9',mat='Water',smooth=1); [c.tube([(0,y,.5),(0,y,2.0)],.08,'#a87152') for y in (-.85,.85)]; c.tube([(0,-.9,1.75),(0,.9,1.75)],.06,'#a87152'); [petal(c,a,-32,.75,.5,.07,['#ef9f8e','#f4b39b'][k%2],cup=-.25,z=2.6) for k,a in enumerate(ring(6))]; c.tube([(0,0,1.7),(0,0,1.2)],.02,'#e9cfae',seg=5); c.lathe([(.01,0),(.13,0),(.17,.24)],'#c08d6a',(0,0,.95),seg=14); return c
@model
def BuntPole():   # holds the strings of little flags round the well
    c=Clay('BuntPole'); c.tube([(0,0,-.4),(.03,0,1.4),(-.02,.02,2.8),(0,0,4.2)],[.1,.085,.07,.06],'#a87152',seg=9); c.blob((0,0,4.24),(.13,.13,.14),'#ef9f8e',n=7); c.blob((0,0,4.0),(.095,.095,.05),'#f6d98d',n=5); c.blob((0,0,.02),(.24,.24,.13),'#c9b9b4',mat='Rock',n=6); return c
@model
def Bunting():   # 6 m along X
    c=Clay('Bunting'); f=lambda x:-.55*(1-(x/3)**2); c.tube([(x,0,f(x)) for x in np.linspace(-3,3,9)],.018,'#e9dcc8',seg=5)
    for i,x in enumerate(np.linspace(-2.7,2.7,10)): c.blob((x,0,f(x)-.17),(.15,.018,.19),['#ef9f8e','#f6d98d','#9fc6d8','#c3dba0','#c8a2cc'][i%5],p=2.6,n=5,mat='Felt',sway=.35,fn=lambda v:np.stack([v[:,0]*(1+v[:,2]*3.6).clip(.1),v[:,1],v[:,2]],1))
    return c
@model
def Sign(): c=Clay('Sign'); c.tube([(0,0,-.2),(.02,0,1.1)],.07,'#a87152'); [c.blob((.08,y,z),(.05,.5,.13),k,p=4,n=7,rt=(r,0,0)) for y,z,k,r in ((.18,1.0,'#e9cfae',4),(-.15,.68,'#d8b999',-5))]; [c.blob((.14,y,z),(.02,.1,.03),'#7d4b3d',n=4) for y,z in ((.05,1.0),(.3,1.02),(-.3,.69),(-.05,.67))]; return c
@model
def Stall():
    c=Clay('Stall'); c.blob((0,0,.45),(.45,1.2,.42),'#c99a78',p=6,n=10); c.blob((0,0,.9),(.55,1.3,.06),'#e9cfae',p=5,n=8); [c.tube([(x,y,.0),(x,y,2.1)],.06,'#a87152') for x in (-.45,.45) for y in (-1.15,1.15)]; [c.blob((0,y,2.2),(.8,.16,.07),['#fff1df','#9fc6d8'][i%2],p=3,n=6,mat='Felt',rt=(0,10,0)) for i,y in enumerate(np.linspace(-1.2,1.2,9))]
    [c.blob((.1*(i%2)-.05,y,1.05),(.1,.1,.1),k,n=5,mat='Glaze') for i,(y,k) in enumerate(zip(np.linspace(-1,1,9),['#ee8f7e','#f3b56d','#c4d77e']*3))]; return c
@model
def Hearth(): c=Clay('Hearth'); [c.blob(at(a,.62,.08),(.2,.17,.16),['#c9b9b4','#b9adb5'][i%2],n=5,mat='Rock') for i,a in enumerate(ring(10))]; [c.tube([at(a,.42,.1),at(a+180,.1,.38)],.08,'#8d6048',seg=7) for a in ring(5)]; [c.blob(at(a,.12*q,.32+.2*q),(.13,.13,.3-.06*q),k,n=6,mat='Glow',fn=lambda v:v*np.array([1,1,1])*np.stack([1-v[:,2]*1.6]*2+[np.ones(len(v))],1).clip(.1,2)) for q,(a,k) in enumerate(((0,'#ffd27a'),(100,'#ffb35e'),(220,'#ff9c5a')))]; return c
@model
def FlowerPot(): c=Clay('FlowerPot'); c.lathe([(.01,0),(.17,0),(.24,.3),(.28,.32),(.27,.38),(.2,.36),(.01,.33)],'#d98c6d',seg=20); [c.merge(small_flower('x',k,'#f6d873',5,.3),at(a,.08,.33),a) for a,k in ((0,'#f7b8c4'),(130,'#fdf3df'),(240,'#f08a86'))]; return c
@model
def MossWall():   # climbable, 3 m wide, 4 m high, face +X
    c=Clay('MossWall'); c.blob((-.55,0,1.8),(.7,1.7,2.4),'#b9a9ad',p=4,n=14,mat='Rock',lump=.06,dents=9); R=np.random.RandomState(8); [c.blob((.12,R.uniform(-1.3,1.3),R.uniform(.1,3.9)),(.1,.2+.2*R.rand(),.16+.12*R.rand()),['#8fc98a','#a9d68f','#7dbb93'][i%3],n=5,dents=3) for i in range(46)]; [c.tube([(.2,y,4.1),(.26,y+.1,2),(.24,y,.1)],.05,'#7a9f62',seg=6) for y in (-.8,.1,.95)]; return c

# ------------------------------------------------ things to use
@model
def GlowBud():   # closed flower that wakes when light is given
    c=Clay('GlowBud'); c.tube([(0,0,-.1),(.05,0,.4),(0,0,.75)],[.09,.06,.05],'#6f9d8a'); [petal(c,a,78,.2,.13,.035,'#a99ac9',z=.72,r0=.05,cup=.5) for a in ring(5)]; [petal(c,a,15,.24,.1,.025,'#7fb094',z=.08) for a in ring(3,30)]; return c
@model
def GlowBloom():
    c=Clay('GlowBloom'); c.tube([(0,0,-.1),(.05,0,.4),(0,0,.75)],[.09,.06,.05],'#6f9d8a'); [petal(c,a,18+(i%2)*14,.25,.14,.035,['#ffd9a0','#ffe9c4'][i%2],z=.72,r0=.04,cup=.45) for i,a in enumerate(ring(8))]; c.blob((0,0,.84),.13,'#fff2b8',mat='Glow',n=7); [petal(c,a,15,.24,.1,.025,'#7fb094',z=.08) for a in ring(3,30)]; return c
def stone(name,mark):
    c=Clay(name); c.blob((0,0,.65),(.34,.44,.75),'#a99fb5',p=3,n=11,mat='Rock',lump=.07,dents=5); d=Clay('x'); mark(d); c.merge(d,(.35,0,.85)); c.blob((0,0,0),(.55,.6,.14),'#8fc295',n=7); return c
circ=lambda r,n,o=0:[(0,r*math.cos(t+o),r*math.sin(t+o)) for t in np.linspace(0,2*math.pi,n+1)]
@model
def Stone0(): return stone('Stone0',lambda d:d.tube(circ(.17,10),.035,'#ffe3a0',mat='Glow',steps=2))
@model
def Stone1(): return stone('Stone1',lambda d:[d.tube([a,b],.035,'#ffe3a0',mat='Glow') for q in [circ(.2,3,math.pi/2)] for a,b in zip(q,q[1:])])
@model
def Stone2(): return stone('Stone2',lambda d:[d.tube([(0,-.18,z),(0,-.06,z+.07),(0,.06,z-.02),(0,.18,z+.05)],.032,'#ffe3a0',mat='Glow') for z in (-.13,0,.13)])
@model
def Stone3(): return stone('Stone3',lambda d:[d.tube([(0,0,0),(0,.21*math.cos(a),.21*math.sin(a))],.032,'#ffe3a0',mat='Glow') for a in np.radians(ring(5,90))])
@model
def Vane():   # turns around Z; the fish points where the wind goes
    c=Clay('Vane'); c.tube([(0,0,0),(0,0,.5)],.05,'#7d6a80'); c.blob((.1,0,.75),(.55,.1,.24),'#f2a58e',n=9,mat='Glaze'); [petal(c,180,t,.22,.05,.12,'#f6c3a2',z=.75,r0=.38,cup=0) for t in (25,-25)]; c.blob((.45,.08,.82),.045,'#4a3340',n=5,mat='Glaze'); c.blob((.45,-.08,.82),.045,'#4a3340',n=5,mat='Glaze'); [c.blob((.75+.0,0,.75),(.1,.05,.09),'#fff0d9',n=5)]; return c
@model
def VanePost(): c=Clay('VanePost'); c.tube([(0,0,-.2),(.04,0,.7),(0,0,1.4)],[.22,.13,.1],'#b9adb5',mat='Rock',seg=10); [c.blob(at(a,.5,.04),(.16,.12,.1),'#c9b9b4',n=5,mat='Rock') for a in ring(4)]; return c
@model
def Memory(): c=Clay('Memory'); [c.blob((0,0,0),(.1,.1,.26),'#fff3c4',p=1.3,n=7,mat='Glow'),c.tube([(.3*math.cos(t),.3*math.sin(t),.1*math.sin(2*t)) for t in np.linspace(0,2*math.pi,13)],.022,'#f7c9d6',mat='Glow',steps=2,seg=6,cap=False)]; return c
@model
def Shell(): c=Clay('Shell'); [c.tube([(0,0,.02),at(a,.12,.12),at(a,.22,.05)],[.02,.04,.045],['#f7cfd0','#fbe6da'][i%2],mat='Glaze',seg=7) for i,a in enumerate(np.linspace(-65,65,8))]; c.blob((0,0,.03),.05,'#f0b0a0',mat='Glaze',n=5); return c
@model
def Clapper(): c=Clay('Clapper'); c.tube([(0,0,0),(0,0,.42)],.035,'#c98f45',mat='Glaze'); c.blob((0,0,.0),(.1,.1,.12),'#e7b85c',mat='Glaze'); c.tube([(0,-.05,.42),(0,0,.5),(0,.05,.42)],.018,'#a9765a'); return c
@model
def Berry(): c=Clay('Berry'); [c.blob(p,.075,'#8d7bd0',mat='Glaze',n=5) for p in ((0,0,.08),(.11,.03,.08),(.04,.11,.09),(.05,.05,.18))]; petal(c,20,30,.12,.06,.015,'#97c78f',z=.2); return c
@model
def Felt_(): c=Clay('Felt_'); c.blob((0,0,.07),(.18,.13,.07),'#ee9a86',mat='Felt',n=6,p=3); c.tube([(-.1,.0,.14),(.0,.05,.17),(.1,-.02,.14)],.02,'#fff1df',seg=5); return c
@model
def Wax(): c=Clay('Wax'); c.blob((0,0,.09),(.12,.1,.1),'#ffe6b0',mat='Glaze',n=6,lump=.1); c.blob((.1,.05,.05),(.06,.06,.05),'#ffe6b0',mat='Glaze',n=5); return c
@model
def Basket(): c=Clay('Basket'); [c.tube([at(a,.24+.02*j,.06*j+.05) for a in range(0,361,30)],.035,['#d8b07c','#c99a5f'][j%2],seg=6,steps=2,cap=False) for j in range(4)]; c.blob((0,0,.04),(.24,.24,.03),'#c99a5f',n=5); c.tube([(0,-.29,.22),(0,-.2,.48),(0,.2,.48),(0,.29,.22)],.025,'#c99a5f',seg=6); c.blob((.03,.05,.27),(.14,.1,.09),'#d99a58'); c.blob((-.08,-.09,.26),(.1,.1,.08),'#e6b06e'); return c
@model
def Chime(): c=Clay('Chime'); c.blob((0,0,0),(.2,.2,.04),'#cf9f7c'); [(c.tube([at(a,.14,0),at(a,.14,-.22-.05*i)],.008,'#e9dcc8',seg=4),c.blob(at(a,.14,-.3-.05*i),(.05,.05,.07),['#f7cfd0','#9fc6d8','#f6d98d','#c3dba0'][i],mat='Glaze',n=5)) for i,a in enumerate(ring(4))]; c.tube([(0,0,0),(0,0,.25)],.012,'#e9dcc8',seg=4); return c
@model
def Lantern(): c=Clay('Lantern'); c.tube([(0,-.05,-.03),(0,0,.03),(0,.05,-.03)],.012,'#7d6a80',seg=5); c.lathe([(.01,-.03),(.06,-.045),(.1,-.09),(.02,-.09)],'#8d7a90',seg=14); c.blob((0,0,-.16),(.075,.075,.085),'#fff0c0',mat='Glow',n=7,lump=.03); [c.tube([at(a,.08,-.09),at(a,.092,-.16),at(a,.07,-.24)],.01,'#8d7a90',seg=5) for a in ring(4,45)]; c.blob((0,0,-.25),(.085,.085,.022),'#8d7a90',n=5); return c
@model
def HeartLamp():   # the old lamp in the middle of the Sore
    c=Clay('HeartLamp'); [c.tube([at(a,1.3,-.2),at(a+15,.9,1.1),at(a+35,.5,2.0),at(a+50,.85,2.9)],[.22,.17,.14,.07],'#c9a3a6',seg=9) for a in ring(5)]; c.lathe([(.01,1.55),(.35,1.6),(.55,1.85),(.6,2.05),(.5,2.02),(.01,1.75)],'#e8c9b0',mat='Glaze',seg=26); c.blob((0,0,.0),(1.7,1.7,.22),'#b9adb5',mat='Rock',n=10); return c
@model
def Ember(): c=Clay('Ember'); c.blob((0,0,0),.2,'#fff0b0',mat='Glow',n=8,lump=.06); [c.blob(at(a,.17,.05),(.07,.07,.16),'#ffc878',mat='Glow',n=5) for a in ring(5)]; return c
@model
def Mural():
    c=Clay('Mural'); c.blob((0,0,1.3),(.25,2.2,1.4),'#cbbdb9',p=4,n=14,mat='Rock',lump=.04,dents=5); g='#ffe3a0'
    for y in (-1.3,-.8,.8,1.3): c.blob((.27,y,.75),(.03,.12,.2),'#8c6fa8',n=5); c.blob((.27,y,1.05),(.03,.1,.1),'#8c6fa8',n=5); c.tube([(.28,y,.85),(.28,y*.6,1.25)],.03,'#8c6fa8',seg=5)
    c.blob((.27,0,1.65),(.04,.25,.25),g,mat='Glow',n=7); [c.tube([(.28,.33*math.cos(a),1.65+.33*math.sin(a)),(.28,.55*math.cos(a),1.65+.55*math.sin(a))],.03,g,mat='Glow',seg=5) for a in np.radians(ring(12))]; return c

# ------------------------------------------------ the sanctuary
@model
def Sanctuary():
    c=Clay('Sanctuary'); w='#f8ead6'; c.lathe([(.01,.25),(9,.28),(9.6,.15),(9.8,-.1),(11,-.15),(11.3,-.5),(12.6,-.6),(12.9,-2.5)],w,seg=64,mat='Rock',lump=.008,smooth=2)
    for i,a in enumerate(ring(12)):
        if i in (9,): continue   # the way in, from the south
        c.tube([at(a,8.4,0),at(a,8.9,3),at(a,8.2,6.4),at(a,5.6,9.2)],[.7,.48,.42,.3],['#f3dcc8','#f8ead6'][i%2],seg=12,mat='Rock'); c.blob(at(a,8.5,.4),(.95,.95,.45),'#e5cbb8',p=3,mat='Rock'); c.blob(at(a,8.75,3.4),(.2,.2,.26),'#ffe3a0',mat='Glow',n=6)
    for k,a in enumerate(ring(10,18)): petal(c,a,58,4.2,1.9,.22,['#fbe3d2','#f5c9c4','#fdf0df'][k%3],cup=.28,z=7.6,r0=4.4)
    c.tube([at(a,5.6,9.2) for a in range(0,361,24)],.38,'#e7b85c',mat='Glaze',steps=2,cap=False); [c.tube([at(a,r,.3) for a in range(0,361,20)],.09,'#e7b85c',mat='Glaze',seg=6,steps=2,cap=False) for r in (3,5.5)]
    [c.tube([at(a,3,.3),at(a,5.5,.3)],.07,'#e7b85c',mat='Glaze',seg=6) for a in ring(8)]; c.lathe([(1.6,.2),(1.3,.7),(.7,1.1),(.75,1.45),(1.2,1.8),(1.15,1.9),(.6,1.6),(.01,1.55)],'#fdf0df',mat='Glaze',seg=36); return c

# ------------------------------------------------ the Hollow
@model
def HollowTree():
    c=Clay('HollowTree'); k='#5b4d55'; c.tube([(0,0,-.4),(.5,.1,1.2),(-.3,.4,2.6),(.7,.2,3.9),(.3,-.4,4.9)],[.5,.36,.3,.2,.07],k,seg=11,lump=.16)
    for a,z,l in ((20,2.4,1.9),(140,3,2.2),(230,3.6,1.6),(310,1.8,1.5)): x=at(a,l,z+.7); c.tube([(0,.2,z),at(a+25,l*.55,z+.55),x,at(a-20,l*1.25,z-.4)],[.2,.14,.09,.03],k,lump=.15); c.blob(at(a-20,l*1.25,z-.75),(.2,.2,.34),'#8a7b45',lump=.18,dents=6); c.blob((at(a-20,l*1.25+.13,z-.75)),(.1,.09,.17),'#231a20',n=5)
    [c.tube([(0,0,.2),at(a,.8,.12),at(a+30,1.7,-.2)],[.28,.18,.05],k,lump=.15) for a in ring(5)]; return c
@model
def HollowRoot(): c=Clay('HollowRoot'); c.tube([(-3,0,-.6),(-1.9,.3,1.3),(-.4,-.2,2.1),(1,.3,1.2),(2.1,-.1,1.6),(3,0,-.6)],[.34,.4,.3,.36,.24,.3],'#40353f',seg=11,lump=.2); [c.tube([(x,0,z),(x+.2,.5*s,z+.4),(x+.1,.8*s,z+.1)],[.12,.07,.02],'#40353f',seg=6,lump=.2) for x,z,s in ((-1.6,1.5,1),(-.3,2.1,-1),(1.2,1.2,1),(2,1.6,-1))]; return c
@model
def HollowHouse():
    c=Clay('HollowHouse'); sk=lambda v:v+np.stack([.14*np.maximum(v[:,2],0)**1.25,.12*np.sin(v[:,2]*2),-.25*np.maximum(v[:,0],0)],1); d=Clay('x'); d.lathe([(1.9,-.8),(1.75,.3),(1.95,1.1),(1.45,1.9),(1.3,2.6),(.01,2.9)],'#8d7f78',wob=.1,lump=.08,seg=36,mat='Rock'); [petal(d,a,-48+(i*37%30),1.4,.8,.11,['#6b4c58','#7a5a5c'][i%2],cup=-.45,z=3.1) for i,a in enumerate(ring(7))]
    [(d.blob(at(a,1.85,1.4),(.1,.32,.4),'#1b1418',n=6,rt=(0,0,a)),d.tube([at(a-9,1.95,1.1),at(a,2.0,1.35),at(a+9,1.95,1.75)],.05,'#574850',lump=.2)) for a in (50,-40,170)]; d.blob((1.75,0,.55),(.2,.5,.8),'#1b1418',n=7); d.V=[sk(v) for v in d.V]; return c.merge(d)
@model
def HollowToy(): c=Clay('HollowToy'); c.blob((0,0,.35),(.35,.24,.3),'#8a7b45',lump=.14,dents=8); c.blob((.32,.12,.75),(.23,.2,.22),'#9a8a55',lump=.14,dents=6); [c.blob((.5,.12+y,.8),(.05,.055,.07),'#1b1418',n=5) for y in (-.08,.1)]; [c.tube([(x,y,.2),(x*1.3,y*1.4,.05),(x*1.2,y*2.2,.02)],[.08,.06,.05],'#77693c',lump=.2) for x,y in ((.2,.15),(-.25,.15),(-.2,-.17))]; c.tube([(.0,-.2,.6),(.1,-.3,.9),(.35,-.3,.8)],.025,'#40353f'); return c

# ------------------------------------------------ small bits for weather and sparkles
@model
def Dot(): c=Clay('Dot'); c.blob((0,0,0),.05,'#fff3cf',mat='Glow',n=3,dents=0); return c
@model
def Drop(): c=Clay('Drop'); c.blob((0,0,0),(.012,.012,.07),'#b9dbe8',mat='Glaze',n=3,dents=0); return c
@model
def PetalBit(): c=Clay('PetalBit'); c.blob((0,0,0),(.06,.045,.008),'#f9c9d2',n=3,dents=0); return c
@model
def Ash(): c=Clay('Ash'); c.blob((0,0,0),(.05,.03,.02),'#4a3b43',n=3,lump=.2); return c
@model
def Halo(): c=Clay('Halo'); c.tube([(math.cos(a),math.sin(a),0) for a in np.linspace(0,2*math.pi,25)],.02,'#ffeeb8',mat='Glow',seg=6,steps=2,cap=False); return c

# ------------------------------------------------ the last chapters
@model
def Bowl():   # holds one of the five flames of the vigil
    c=Clay('Bowl'); c.lathe([(.34,0),(.3,.08),(.12,.2),(.11,.62),(.2,.72)],'#e5cbb8',mat='Rock',seg=22); c.lathe([(.01,.68),(.24,.7),(.44,.86),(.47,.98)],'#e7b85c',mat='Glaze',seg=28); c.blob((0,0,.9),(.33,.33,.06),'#b98262',n=8); [c.blob((.09*math.cos(a),.09*math.sin(a),1.06+.05*k),(.1,.1,.2),k2,mat='Glow',n=6) for k,(a,k2) in enumerate(((.3,'#ffc878'),(2.4,'#ffe3a0'),(4.4,'#ffb45c')))]; return c
@model
def Thread():   # a loop of Linnet's red thread on a twig
    c=Clay('Thread'); c.tube([(0,-.22,-.05),(.03,0,.02),(0,.24,.0)],[.035,.03,.02],'#8a5a4a',seg=7); [c.tube([(.02+.05*math.sin(t*2+k),-.1+.05*k,-.16*math.cos(t)-.12+.16) if False else (.05*math.sin(t+k),-.09+.045*k+.012*t,-.14-.15*math.cos(t)) for t in np.linspace(0,6.28,12)],.016,'#d9473f',seg=5,mat='Felt') for k in range(4)]; c.tube([(0,.05,-.28),(.05,.1,-.5),(-.02,.06,-.72)],.014,'#d9473f',seg=5,mat='Felt'); return c
@model
def Winch():   # lifts one side of the bridge
    c=Clay('Winch'); c.blob((0,0,.1),(.55,.55,.16),'#b9adb5',mat='Rock',n=9,dents=4); [c.tube([(0,s*.36,.1),(0,s*.34,1.15)],[.1,.08],'#a87152') for s in (-1,1)]; c.tube([(0,-.46,.98),(0,.46,.98)],.15,'#c98d6b',seg=12); [c.tube([(.17*math.cos(t),y+.02*t/6.28,.98+.17*math.sin(t)) for t in np.linspace(0,6.28,10)],.03,'#e3cfa8',seg=5,mat='Felt') for y in (-.22,-.12,-.02,.08,.18)]
    [c.tube([(0,.5,.98),(.42*math.cos(a),.52,.98+.42*math.sin(a))],.045,'#a87152',seg=7) for a in np.radians(ring(4,20))]; return c
@model
def Cairn():   # everybody brought a stone
    c=Clay('Cairn'); R=np.random.RandomState(5); z=0
    for i,(r,k) in enumerate(((.62,'#cbbdb9'),(.5,'#b9adb5'),(.42,'#d8c4b4'),(.33,'#a9a2b4'),(.25,'#e5cbb8'),(.16,'#c9a3a6'))): h=r*.36; c.blob((R.normal()*.05,R.normal()*.05,z+h),(r,r*.86,h),k,mat='Rock',n=10,dents=3); z+=h*1.8
    [c.blob(at(a,.95,.12),(.2,.17,.13),['#cbbdb9','#b9adb5','#d8c4b4'][i%3],mat='Rock',n=6) for i,a in enumerate(ring(7,20))]; c.blob((0,0,z+.1),(.09,.09,.12),'#ffe3a0',mat='Glow',n=6); return c
