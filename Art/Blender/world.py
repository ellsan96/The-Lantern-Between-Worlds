"""The Betweenlands: one height function, one terrain, and where everything stands. Writes layout.json for the game."""
from props import *
import json
G=lambda x,y,cx,cy,r:np.exp(-((x-cx)**2+(y-cy)**2)/r**2)
S=lambda t:np.clip(t,0,1)**2*(3-2*np.clip(t,0,1))
STREAM=[(62,104,4.15),(56,82,3.95),(47,52,3.7),(39,26,3.42),(38,8,3.2),(35,-14,2.6),(37,-36,1.9),(48,-56,1.2),(60,-72,1.0),(82,-88,.9),(99,-99,.6),(106,-106,-14),(108,-108,-45)]
PATHS=[[(0,-116),(3,-98),(-4,-80),(2,-62),(-2,-42),(0,-22),(0,-7)],[(-2,-42),(-24,-50),(-42,-58),(-56,-64)],[(0,-7),(-7,0),(-22,5),(-45,8),(-70,16),(-96,24)],[(0,-7),(7,1),(22,6),(33,8),(43,8),(56,24),(68,42),(79,58)],[(-7,0),(0,8),(-3,28),(-6,58),(0,88),(0,108),(0,122)],[(2,-62),(20,-74),(40,-90)],[(-14,-14),(-7,-10),(0,-7)],[(-15,9),(-7,0)],[(12,7),(7,1)],[(15,-8),(7,-6),(0,-7)],[(4,16),(0,8)]]
def segd(x,y,P,k=2):
    """distance to a line of points, plus the third value blended along it"""
    best=np.full(np.shape(x),1e9); val=np.zeros(np.shape(x))
    for a,b in zip(P,P[1:]):
        dx,dy=b[0]-a[0],b[1]-a[1]; t=np.clip(((x-a[0])*dx+(y-a[1])*dy)/(dx*dx+dy*dy),0,1); d=np.hypot(x-a[0]-t*dx,y-a[1]-t*dy)
        if k==3: val=np.where(d<best,a[2]+t*(b[2]-a[2]),val)
        best=np.minimum(best,d)
    return best,val
def smooth(P,n=6):
    P=np.array(P,float); Q=np.vstack([2*P[0]-P[1],P,2*P[-1]-P[-2]]); o=[]
    for i in range(len(P)-1):
        a,b,c,d=Q[i:i+4]
        for t in np.linspace(0,1,n,endpoint=False): o.append(.5*(2*b+(c-a)*t+(2*a-5*b+4*c-d)*t*t+(3*b-a-3*c+d)*t**3))
    return [tuple(p) for p in o]+[tuple(P[-1])]
ST=smooth(STREAM); ST=[(p[0],p[1],min(q[2] for q in ST[:i+1])) for i,p in enumerate(ST)];   # water never runs uphill
PT=[smooth(p) for p in PATHS]
def R(a): return 150+9*np.sin(3*a+.6)+6*np.sin(5*a+1)+3*np.sin(9*a)
def pathd(x,y): return np.minimum.reduce([segd(x,y,p)[0] for p in PT])
def H(x,y):
    x=np.asarray(x,float); y=np.asarray(y,float); h=3.4+2.0*np.sin(x/21+1)*np.cos(y/25)+1.5*np.sin((x+1.4*y)/18)+.8*np.sin((x-y)/9.5)
    for cx,cy,r,z in ((-62,-68,20,11),(0,-120,17,5),(-30,-100,16,4.5),(52,-108,15,4),(-120,-30,22,6),(-112,70,26,7),(-55,75,24,6),(100,10,24,6),(108,-40,20,5),(30,72,18,4),(110,100,20,5),(-60,115,22,6)): h=h+z*G(x,y,cx,cy,r)
    h=h+(3.4-h)*S((38-np.hypot(x,y))/14)               # the village stands on level ground
    d,w=segd(x,y,ST,3); h=h+((w-.55)-h)*np.exp(-(d/4.6)**4)*1.0; h=h+((w+.35)-h)*np.exp(-(d/9.5)**4)*(d>0)*.75*(1-np.exp(-(d/4.6)**4))
    h=h+np.maximum(w+.45-h,0)*S((d-2.5)/1.5)*S((19-d)/11)       # the banks are always higher than the water
    p=np.hypot(x-60,y+72); h=np.where(p<22,h+(1.0-.62-h)*S((18.5-p)/8),h); h=h+np.maximum(1.4-h,0)*S((p-12.3)/1.0)*S((25-p)/8)*S((d-2.9)/1.2)   # pond
    s=np.hypot(x-98,y-78); h=h+(1.5-4.5*S((22-s)/20)-h)*S((36-s)/12)          # the Sore
    n=np.hypot(x,y-132); h=h+(17-h)*S((30-n)/14); r=np.abs(x)/7; k=S((y-82)/30)*(y<122); h=np.where((r<1.6)&(y>78)&(y<124),h+((3.6+13.4*S((y-80)/30))-h)*S(1.6-r)*S((y-78)/6),h)
    m=np.hypot(x+62,y+68); h=h+(14.6-h)*S((11-m)/6)
    h=h-.22*np.exp(-(pathd(x,y)/1.6)**2); return h+.10*np.sin(x*1.9+np.sin(y*1.3)*1.2)*np.sin(y*1.7)
def terrain():
    c=Clay('Terrain'); NR,NA=170,660; A=np.linspace(0,2*np.pi,NA,endpoint=False); T=(np.arange(NR)/(NR-1))**.86; a,t=np.meshgrid(A,T); r=t*R(a); x=(r*np.cos(a)).ravel(); y=(r*np.sin(a)).ravel(); z=H(x,y); edge=S((t.ravel()-.955)/.045); z=z-edge*2.6
    n=noise(np.stack([x,y,0*x],1),.05,3)[:,None]; n2=noise(np.stack([x,y,0*x],1),.5,5)[:,None]; mix=lambda a,b,k:a+(b-a)*np.clip(k,0,1)
    g=mix(rgb('#a5d191'),rgb('#c5dd96'),.5+n*.7); g=mix(g,rgb('#92c8a0'),.35*n2-.05); wood=S((np.hypot(x+100,y-22)-46)/-18)[:,None]; g=mix(g,mix(rgb('#6fae9c'),rgb('#7d9fae'),.5+n),wood)
    north=S((26-np.hypot(x,y-132))/8)[:,None]; g=mix(g,rgb('#efe0c6'),north); d,_=segd(x,y,ST,3); q=np.hypot(x-60,y+72); d=np.minimum(d,np.where(q<12,1,2.7+np.maximum(q-12.4,0))); g=mix(g,rgb('#ecd8b2'),S((6.4-d+n2[:,0])/2.4)[:,None]); g=mix(g,rgb('#9cc4bd'),S((2.6-d)/1.4)[:,None])
    pd=pathd(x,y); g=mix(g,rgb('#ecc9a8'),S((1.75-pd+.35*n2[:,0])/.7)[:,None]); plaza=np.hypot(x,y-0); g=mix(g,rgb('#eccfb0'),S((8.6-plaza+n2[:,0])/1.2)[:,None]); g=mix(g,rgb('#d9b69c'),edge[:,None]*.9)
    V=[np.stack([x,y,z],1)]; C=[g]; F=[(i*NA+j,i*NA+(j+1)%NA,(i+1)*NA+(j+1)%NA,(i+1)*NA+j)[::-1] for i in range(1,NR-1) for j in range(NA)]; F=[f[::-1] for f in F]; F=[(0,NA+j,NA+(j+1)%NA) for j in range(NA)]+[(i*NA+j,(i+1)*NA+j,(i+1)*NA+(j+1)%NA,i*NA+(j+1)%NA) for i in range(1,NR-1) for j in range(NA)]
    c.add(V[0],F,g,marble=.03); q=np.linspace(0,1,16)[:,None]; rr=R(A)*(1-q)**.75*(1+.05*np.sin(7*A+q*9)*q)+.0; zz=(H(R(A)*np.cos(A),R(A)*np.sin(A))-2.6)*(1-q)-62*q**1.15+3*np.sin(11*A+q*13)*q
    v=np.stack([rr*np.cos(A),rr*np.sin(A),zz],-1).reshape(-1,3); K=len(q); f=[(i*NA+j,(i+1)*NA+j,(i+1)*NA+(j+1)%NA,i*NA+(j+1)%NA)[::-1] for i in range(K-1) for j in range(NA)]; c.add(v,[t_[::-1] for t_ in f],'#c3a598',mat='Rock'); return c
def water():
    c=Clay('Stream'); P=np.array(ST); T=np.gradient(P[:,:2],axis=0); T/=np.linalg.norm(T,axis=1)[:,None]; N=np.stack([-T[:,1],T[:,0]],1); W_=7; V=[]; 
    for i in range(len(P)):
        for k in range(W_): u=(k/(W_-1)-.5)*7.4; x,y=P[i,0]+N[i,0]*u,P[i,1]+N[i,1]*u; V.append((x,y,P[i,2]-2.6*float(S((np.hypot(x,y)/R(np.arctan2(y,x))-.955)/.045))))
    F=[(i*W_+k,(i+1)*W_+k,(i+1)*W_+k+1,i*W_+k+1)[::-1] for i in range(len(P)-1) for k in range(W_-1)]; c.add(V,[f[::-1] for f in F],'#86c5d2',mat='Water'); c.lathe([(.01,1.0),(7,1.0),(13.5,1.0)],'#86c5d2',(60,-72,0),mat='Water',seg=40,smooth=1,lump=0); c.lathe([(.01,0),(2,0),(3.7,0)],'#86c5d2',(ST[0][0],ST[0][1],ST[0][2]-.01),mat='Water',seg=30,smooth=1,lump=0); return c   # the spring where it begins
@model
def Mesa():
    c=Clay('Mesa'); c.blob((0,0,1.7),(3.6,3.2,2.9),'#bdb0b8',p=4.2,n=18,mat='Rock',lump=.05,dents=10); c.blob((0,0,4.5),(3.3,2.9,.3),'#a9d68f',p=3.6,n=12); return c
@model
def Islet(): c=Clay('Islet'); c.lathe([(.01,.0),(2.5,.02),(4,-.2),(4.3,-.7),(3.3,-2),(1.7,-3.6),(.01,-5)],lambda v:np.where((v[:,2]>-.45)[:,None],rgb('#a8d39a'),rgb('#c2a79b')),wob=.1,lump=.06,seg=36); return c
def layout():
    L={}; SP={}; RS=np.random.RandomState(7); taken=[]
    def put(m,x,y,yaw=0,s=1,z=None,r=0): L.setdefault(m,[]).append([round(float(v),3) for v in (x,y,(H(x,y) if z is None else z),yaw,s)]); taken.append((x,y,r)) if r else None
    def spot(n,x,y,yaw=0,z=None): SP[n]=[round(float(v),3) for v in (x,y,H(x,y) if z is None else z,yaw)]
    face=lambda x,y,tx=0,ty=-2:math.degrees(math.atan2(ty-y,tx-x)); k=1.35
    for m,n,x,y in (('BellHouse','bell',-16,11),('Bakery','bakery',16,9),('House0','h0',-20,-6),('House1','h1',4,20),('House2','h2',18,-10),('Nook','nook',-14,-19)):
        a=face(x,y); s=1.0 if m=='Nook' else k; put(m,x,y,a,s,r=5.6); d=4.6 if m!='Nook' else 4.4; spot(n,x+d*math.cos(math.radians(a)),y+d*math.sin(math.radians(a)),a+180); spot('in_'+n,x,y,a)
        if m=='BellHouse': put('Bell',x,y,a,1.1,H(x,y)+6.05*k); spot('belfry',x,y,a,H(x,y)+5.2*k)
        if m=='Nook':
            u=lambda f,l:(x+f*math.cos(math.radians(a))-l*math.sin(math.radians(a)),y+f*math.sin(math.radians(a))+l*math.cos(math.radians(a))); z=H(x,y)
            q=u(-1.7,.5); put('Bed',*q,a+90,1,z); spot('bed',*u(-.6,.4),a+180,z); q=u(-.6,-2.35); spot('shelf',*u(-.5,-1.5),a,z); put('Shelf',*q,a+90,1,z); [spot(f'decor{i}',*u(f,l),a,z+h) for i,(f,l,h) in enumerate(((.7,2.0,0),(.6,-2.1,0),(-1.6,-1.3,0),(0,0,2.75)))]
    put('Well',0,0,0,1.15,r=2.2); put('Hearth',6.5,-6.5,0,1.1,r=2); spot('hearth',6.5,-6.5); [put('Bench',6.5+2.5*math.cos(a),-6.5+2.5*math.sin(a),math.degrees(a)+180,r=.8) for a in (.4,2.2,4.3)]
    put('Stall',8.6,7.2,-130,r=1.8); put('Table',10.5,2.6,20,r=1.3); [put('Stool',10.5+1.25*math.cos(a),2.6+1.25*math.sin(a)) for a in (.3,2.4,4.5)]; put('Barrel',18.5,3.6,r=.6); put('Barrel',19.3,4.1,40,.9); put('Crate',17.4,3.2,30,r=.6); put('Crate',7,9.3,10); put('Bench',-6.8,5.2,-40,r=1); put('Mural',-9.5,17.5,-70,1,r=2.4); spot('mural',-8.5,14.9,110)
    for i,(x,y) in enumerate(((-3.5,-10),(4,-15),(-9,5),(9.5,-1.5),(1.8,10.5),(-3.6,-27),(2.6,-46),(29,9.8),(46,6.5),(-32,9),(-56,14),(-3.5,34))): put('LampPost',x,y,face(x,y)+20*(i%3),r=.6); spot(f'lamp{i}',x,y)
    PO=[(6.2*math.cos(math.radians(5+60*i)),6.2*math.sin(math.radians(5+60*i))) for i in range(6)]
    for i,(x,y) in enumerate(PO):   # six poles, a string of flags from each one to the next
        put('BuntPole',x,y,60*i,1,r=.6); u,v=PO[(i+1)%6]; put('Bunting',(x+u)/2,(y+v)/2,math.degrees(math.atan2(v-y,u-x)),math.hypot(u-x,v-y)/6,(H(x,y)+H(u,v))/2+4.03)
    for x,y,n in ((-12,14,3),(12,12,3),(-16,-3,2),(14,-7,2),(1,16.5,3),(-9,-16.5,2)): [put('FlowerPot',x+RS.normal()*.9,y+RS.normal()*.9,RS.rand()*360) for _ in range(n)]
    for cx,cy,r,a0,a1 in ((-20,-6,6.4,100,260),(18,-10,6.4,-80,80),(4,20,6.6,20,170)):
        for a in np.arange(a0,a1,360*2/(2*math.pi*r)): t=math.radians(a); put('Fence',cx+r*math.cos(t),cy+r*math.sin(t),a+90,r=.6)
    put('Sign',2.2,-24.5,-80); put('Sign',.6,-39,-70); put('Sign',-30,3.4,200)
    put('Bridge',38,8,0,1.12,3.35,r=1); spot('bridge',38,8,0,4.6); SP['bridge_w']=[32.0,8.0,float(H(32,8)),0]; SP['bridge_e']=[44.0,8.0,float(H(44,8)),0]
    put('Windmill',-62,-68,40,1.4,r=4.6); a=math.radians(40); z=H(-62,-68); put('Blades',-62+2.0*1.4*math.cos(a),-68+2.0*1.4*math.sin(a),40,1.25,z+5.75*1.4); spot('mill',-62+5*math.cos(a),-68+5*math.sin(a),220)
    # wind puzzle: three vanes on the hill, then the air lifts you to the islet
    for i,(x,y) in enumerate(((-55,-73),(-66,-76.5),(-70,-64))): put('VanePost',x,y,r=.8); spot(f'vane{i}',x,y,0,H(x,y)+1.4)
    spot('updraft',-70,-74); put('Islet',-86,-96,20,1.15,25); put('Tree1',-87.5,-97,0,.8,24.9); put('Flower2',-85,-94.5,0,1.4,24.95); spot('mem_islet',-85.5,-95.5,0,25.9)
    # moss wall and mesa
    put('Mesa',-92,-22,20,1.25,H(-92,-22)-.6,r=6); a=math.radians(20); put('MossWall',-92+4.75*math.cos(a),-22+4.75*math.sin(a),20,1.28,H(-92,-22)-.7); spot('mosswall',-92+7*math.cos(a),-22+7*math.sin(a),200); spot('mem_mesa',-92,-22,0,H(-92,-22)+6.1)
    # moth woods
    for x,y,s in ((-100,24,1.2),(-118,8,1),(-112,44,1.05),(-84,40,.95),(-86,2,.9),(-128,28,1)): put('MothTree',x,y,RS.rand()*360,s,r=4)
    L['MothTree'][0][3]=-10.; spot('mothhome',-94.5,23,180); z=float(H(-100,24)); SP['mem_canopy']=[-100,24,z+9.9,0]
    for i in range(9): a=math.radians(200+i*47); r=4.6-.12*i; SP[f'step{i}']=[-100+r*math.cos(a),24+r*math.sin(a),z+1.0+i*.98,0]
    for _ in range(900):
        x,y=RS.normal(-100,24),RS.normal(24,24)
        if np.hypot(x,y)>136 or pathd(x,y)<2.6 or any(np.hypot(x-a,y-b)<r+1.7 for a,b,r in taken): continue
        j=len(L.get('Shroom0',[]))+len(L.get('Shroom1',[])); 
        if j>52: break
        m=('Shroom0','Shroom1','Shroom1')[j%3]; put(m,x,y,RS.rand()*360,.75+.6*RS.rand(),r=1.6)
    # stones that sing
    for i in range(4): a=math.radians(35+i*70+90); x,y=42+4*math.cos(a),-94+4*math.sin(a); spot(f'stone{i}',x,y,math.degrees(a)+180); taken.append((x,y,1))
    spot('stones',42,-94); put('Rock1',49,-99,20,r=3)
    # the Sore
    for i in range(26):
        a=RS.rand()*6.28; r=6+RS.rand()*17; x,y=98+r*math.cos(a),78+r*math.sin(a)
        if segd(x,y,[(79,58),(98,78)])[0]<3 or any(np.hypot(x-q,y-b)<w+1.8 for q,b,w in taken): continue
        put(('HollowTree','HollowRoot','HollowToy','HollowTree')[i%4],x,y,RS.rand()*360,.8+.6*RS.rand(),r=1.6)
    put('HollowHouse',108,70,200,1.35,r=4); put('HollowHouse',90,90,-40,1.2,r=4); spot('heart',98,78); spot('gnarl',93,71); spot('sore_edge',78,57,45); spot('sore_a',88,84); spot('sore_b',106,82); spot('sore_c',101,66)
    # sanctuary and the way up
    put('Sanctuary',0,132,0,1.0,17.35,r=14); spot('sanctuary',0,132,0,17.6); spot('sanct_gate',0,104,90); [put('LampPost',s*4.2,y,0 if s<0 else 180,1.15,r=.6) for y in (92,100,108) for s in (-1,1)]
    # beginnings
    spot('start',0,-117,90); put('BigBell',-1.9,-117.6,20,1.25,r=1); spot('spark',2.6,-104,0); spot('seedling',9,-86); spot('nest',5.5,-33); put('BigDaisy',5.5,-33,0,1,r=1); put('BigDaisy',6.7,-32,120,.75,r=1); spot('mem_bell',-9,-104); put('BigBell',-10.2,-104.5,30,1.1,r=1)
    spot('pond',46,-64,-40); spot('riverbank',31,-30); spot('clapper',30.6,-33); spot('orchard',-24,-32); spot('overlook',-3,70,90); spot('pasture',24,-52); spot('hollowlog',64,28)
    # nodes people walk between
    N={'c':(0,-7),'w':(-7,0),'n':(0,8),'e':(7,1),'s':(0,-22),'m1':(-2,-42),'m2':(-24,-50),'m3':(-42,-58),'m4':(-56.5,-65),'w1':(-22,5),'w2':(-45,8),'w3':(-70,16),'w4':(-93,23),'e1':(22,6),'e2':(32,8),'e3':(44,8),'e4':(56,24),'e5':(68,42),'e6':(77,56),'n1':(-3,28),'n2':(-6,58),'n3':(0,88),'n4':(0,108),'m5':(2,-62),'m6':(-4,-80),'m7':(3,-98),'p1':(20,-74),'p2':(38,-90),'r1':(14,-26),'r2':(29,-28),'q1':(14,-44),'q2':(24,-52)}
    N={k_:list(map(float,v)) for k_,v in N.items()}; E=[x.split('-') for x in 'c-w w-n n-e e-c c-s s-m1 m1-m2 m2-m3 m3-m4 w-w1 w1-w2 w2-w3 w3-w4 e-e1 e1-e2 e2-e3 e3-e4 e4-e5 e5-e6 n-n1 n1-n2 n2-n3 n3-n4 m1-m5 m5-m6 m6-m7 m5-p1 p1-p2 s-r1 r1-r2 r1-q1 q1-q2 m1-q1'.split()]
    # greenery
    free=lambda x,y,m:np.hypot(x,y)<R(math.atan2(y,x))-7 and pathd(x,y)>1.5+m and segd(x,y,ST,3)[0]>4.6+m and np.hypot(x-60,y+72)>14+m and not any(np.hypot(x-a,y-b)<r+m for a,b,r in taken)
    def grow(m,n,cond,s0,s1,mar,r,tries=30):
        k_=0
        for _ in range(n*tries):
            if k_>=n: break
            a=RS.rand()*6.28; q=148*RS.rand()**.5; x,y=q*math.cos(a),q*math.sin(a)
            if cond(x,y) and free(x,y,mar): put(m,x,y,RS.rand()*360,s0+(s1-s0)*RS.rand(),r=r); k_+=1
    vil=lambda x,y:np.hypot(x,y)<27; sore=lambda x,y:np.hypot(x-98,y-78)<33; wood=lambda x,y:np.hypot(x+100,y-22)<42; sanc=lambda x,y:np.hypot(x,y-132)<27 or (abs(x)<8 and y>78); mill=lambda x,y:np.hypot(x+64,y+70)<14; op=lambda x,y:not(vil(x,y) or sore(x,y) or wood(x,y) or sanc(x,y) or mill(x,y))
    for m,n in (('Tree0',34),('Tree1',22),('Tree2',18)): grow(m,n,op,.85,1.5,1.6,2)
    grow('BigDaisy',20,lambda x,y:op(x,y) and y<-20,.7,1.35,.8,1); grow('BigTulip',22,lambda x,y:op(x,y) and y<0,.7,1.4,.8,1); grow('BigBell',12,op,.7,1.2,.8,1); grow('Bush',46,op,.7,1.5,.5,1.1); grow('Rock1',12,op,.6,1.2,1,2.2); grow('Rock0',30,lambda x,y:not vil(x,y) and not sanc(x,y),.5,1.2,.3,1)
    grow('Bush',10,lambda x,y:vil(x,y) and np.hypot(x,y)>12,.6,1,.6,1); grow('Shroom2',90,wood,.7,1.6,-.3,0); grow('Pebbles',120,lambda x,y:not sanc(x,y),.8,1.6,-1.6,0); grow('GrassWood',1500,wood,.8,1.7,-.4,0)
    allg=lambda x,y:not(sore(x,y) or wood(x,y) or sanc(x,y)) and np.hypot(x,y)>10; grow('Grass0',5200,allg,.8,1.7,-.5,0,3); grow('Grass1',2600,allg,.8,1.6,-.4,0,3)
    for i in range(3): f=lambda x,y,i=i:allg(x,y) and noise(np.array([[x,y,i*9.]]),.075,20+i)[0]>.34; grow(f'Flower{i}',620,f,.9,1.8,-.3,0,14)
    for (x,y,w) in ST[4:-3]: [put('Reed',x+s*(4.4+RS.rand()),y+RS.normal()*1.5,RS.rand()*360,.7+.5*RS.rand()) for s in (-1,1) if RS.rand()<.7]
    for a in ring(13): x,y=60+14.4*math.cos(math.radians(a)),-72+14.4*math.sin(math.radians(a)); put('Reed',x,y,a,.7+.5*RS.rand())
    for i in range(46): a=i*137.5; r=185+330*RS.rand(); put('Cloud0',r*math.cos(math.radians(a)),r*math.sin(math.radians(a)),RS.rand()*360,3.5+6*RS.rand(),-26-20*RS.rand())
    for i in range(15): a=i*24+8*RS.rand(); r=230+120*RS.rand(); put('Cloud0',r*math.cos(math.radians(a)),r*math.sin(math.radians(a)),RS.rand()*360,3+3*RS.rand(),75+45*RS.rand())
    for a,r,z,s in ((30,240,8,2),(75,330,34,2.6),(140,260,-4,1.7),(200,300,22,2.2),(262,280,12,1.6),(318,250,28,1.5)): put('Isle',r*math.cos(math.radians(a)),r*math.sin(math.radians(a)),a*2,s,z)
    # things to collect
    items=[('Shell',46.5,-58),('Shell',50,-85.5),('Shell',73.5,-66),('Shell',34,-24),('Berry',-24,-32),('Berry',-28,-36),('Berry',-20,-30),('Berry',-66,30),('Berry',26,28),('Wax',-78,30),('Wax',-104,38),('Wax',-108,14),('Wax',-90,12),('Felt_',26,-54),('Felt_',19,-49),('Felt_',-38,-48),('Felt_',52,12)]
    buds=[(3.5,-95),(-3,-84),(6,-70),(-72,20),(-78,10),(-92,34),(-106,20),(84,63),(91,66),(88,76),(103,72),(104,87),(-2,96),(2,113)]
    return dict(props=L,spots=SP,nodes=N,edges=E,items=[[m,x,y,float(H(x,y))] for m,x,y in items],buds=[[x,y,float(H(x,y))] for x,y in buds],water=float(1.0))
