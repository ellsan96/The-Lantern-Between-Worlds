"""Puppets: every character is a handful of separate clay parts, joined and moved by the game like a stop-motion puppet."""
from props import *
RIGS={}; PARTS={}
def part(n,c=None): c=c or Clay(n); c.name=n; PARTS[n]=c; return c
W='#ffffff'
# --- shared faces: one eye, swapped mouths, like the replacement faces of real stop-motion
def faces():
    e=part('F_Eye'); e.blob((0,0,0),(.022,.034,.046),'#2c1d26',n=6,mat='Glaze',lump=0,dents=0,marble=0); e.blob((.02,.011,.017),(.008,.011,.012),'#ffffff',n=4,mat='Glaze',lump=0,dents=0,marble=0)
    e=part('F_EyeSore'); e.blob((0,0,0),(.05,.1,.12),'#f2e3b0',n=6,mat='Glow',lump=.05); e.blob((.045,.01,0),(.02,.03,.045),'#1b1418',n=5)
    m='#6d2f3a'; T=lambda n,p,r=.0095: part('M_'+n).tube(p,r,m,seg=6,lump=0)
    T('smile',[(0,-.05,.012),(.008,-.025,-.01),(.01,0,-.017),(.008,.025,-.01),(0,.05,.012)]); T('flat',[(0,-.035,0),(.004,0,0),(0,.035,0)]); T('frown',[(0,-.042,-.014),(.006,0,.012),(0,.042,-.014)]); T('smirk',[(0,-.04,-.004),(.006,0,-.008),(.004,.03,.006),(0,.052,.024)])
    o=part('M_open'); o.blob((0,0,-.006),(.012,.042,.034),m,n=5,lump=0,dents=0,fn=lambda v:np.stack([v[:,0],v[:,1],np.where(v[:,2]>0,v[:,2]*.25,v[:,2])],1)); o.blob((.008,0,-.025),(.008,.022,.012),'#e88a8a',n=4,lump=0,dents=0)
    part('M_o').blob((0,0,0),(.012,.02,.026),m,n=5,lump=0,dents=0); b=part('F_Brow'); b.tube([(0,-.032,0),(.004,0,.008),(0,.032,0)],[.009,.012,.008],W,seg=6,lump=0)
def limb(n,L,r0,r1,col,tip,tipr,foot=False):
    c=part(n); c.tube([(0,0,0),(.01,0,-L*.5),(0,0,-L)],[r0,(r0+r1)/2,r1],col,seg=9,lump=.03)
    if foot: c.blob((.035,0,-L-.01),(tipr*1.45,tipr,tipr*.8),tip,n=6)
    else: c.blob((0,0,-L-.02),tipr,tip,n=6); c.blob((.03,.0,-L+.005),(.022,.02,.03),tip,n=4)
def head(n,r,skin,cheek='#f2a08f',nose=None,ears=True):
    c=part(n); c.blob((0,0,r*.92),(r*.94,r,r*.95),skin,n=14,lump=.018,dents=3)
    if cheek: [c.blob((r*.77,s*r*.56,r*.66),(.018,.045,.035),cheek,n=5,lump=0) for s in (-1,1)]
    if nose: c.blob((r*.97,0,r*.83),nose,skin if cheek is None else tuple(rgb(skin)*.94) if skin!=W else '#f2e6e2',n=5)
    if ears: [c.blob((0,s*r*.99,r*.85),(.035,.03,.05),skin,n=5) for s in (-1,1)]
    return c
def rig(name,h,parts,**k): RIGS[name]=dict(height=h,parts=[dict(n=a,m=b,par=c,p=list(map(float,d)),**(e[0] if e else {})) for a,b,c,d,*e in parts],**k)
def person(name,hr,hip,neck,shoulder,armw,legw,face=1.0,brow='#6b4a3c',extra=(),height=1.0,mouthz=.52,eyez=.86,eyey=.36):
    p=name+'_'; rx=hr*.93
    return rig(name,height,[('Body',p+'Body','',(0,0,hip)),('Head',p+'Head','Body',(0,0,neck)),('ArmL',p+'Arm','Body',(0,armw,shoulder)),('ArmR',p+'Arm','Body',(0,-armw,shoulder)),('LegL',p+'Leg','',(0,legw,hip+.03)),('LegR',p+'Leg','',(0,-legw,hip+.03)),
      ('EyeL','F_Eye','Head',(rx*.95,hr*eyey,hr*eyez)),('EyeR','F_Eye','Head',(rx*.95,-hr*eyey,hr*eyez)),('Mouth','M_smile','Head',(rx*1.0,0,hr*mouthz)),('BrowL','F_Brow','Head',(rx*.92,hr*eyey*1.05,hr*(eyez+.42)),{'tint':brow}),('BrowR','F_Brow','Head',(rx*.92,-hr*eyey*1.05,hr*(eyez+.42)),{'tint':brow}),*extra])

def wander():   # the player; white parts take the colours the player picks
    b=part('Wander_Body'); b.lathe([(.01,-.05),(.15,-.04),(.2,.04),(.17,.2),(.115,.33),(.01,.36)],W,seg=24,lump=.02); b.tube([at(a,.205,.0) for a in range(0,361,24)],.022,'#f3e2c8',seg=6,steps=2,cap=False,mat='Felt'); [b.blob((.185-.022*i,0,.1+.09*i),.018,'#f3cf6d',n=4,mat='Glaze') for i in range(3)]
    head('Wander_Head',.24,W,'#f5a79a',(.018,.024,.018),False); limb('Wander_Arm',.21,.05,.045,W,'#f6e4d2',.052); limb('Wander_Leg',.14,.06,.055,'#8a6a78','#7a4f45',.07,True)
    h=part('Hat_Sprout'); h.tube([(0,0,.42),(.02,0,.53),(-.02,.0,.6)],[.022,.018,.014],'#8fbf78'); petal(h,30,25,.1,.055,.014,'#a5d489',z=.59,cup=.3); petal(h,200,30,.12,.06,.014,'#93c983',z=.59,cup=.3); h.lathe([(.19,.38),(.12,.45),(.02,.475)],W,seg=18)
    h=part('Hat_Hood'); h.lathe([(.265,.1),(.272,.22),(.245,.36),(.15,.47),(.03,.53),(.02,.5),(.13,.44),(.225,.34),(.245,.22),(.24,.1)],W,arc=(62,298),closed=True,seg=30,mat='Felt'); h.tube([(-.05,0,.5),(-.18,0,.55),(-.27,0,.47)],[.08,.05,.02],W,mat='Felt'); h.tube([(.12,-.235,.1),(.13,-.23,.26),(.08,-.14,.44),(.07,0,.5),(.08,.14,.44),(.13,.23,.26),(.12,.235,.1)],.026,'#f3e2c8',mat='Felt')
    h=part('Hat_Curls'); R=np.random.RandomState(4); [h.blob((-.05+.19*math.cos(a)*math.cos(b),.215*math.sin(a)*math.cos(b),.24+.21*math.sin(b)),.075,W,n=6,dents=3) for b in (.35,.8,1.25) for a in np.radians(np.linspace(62,298,7))]; [h.blob((.13,y,.42),.062,W,n=6) for y in (-.12,0,.12)]
    h=part('Hat_Cap'); h.lathe([(.245,.3),(.235,.38),(.16,.47),(.01,.52)],W,seg=24,mat='Felt'); h.tube([at(a,.245,.3) for a in range(0,361,24)],.035,'#f3e2c8',seg=7,steps=2,cap=False,mat='Felt'); h.blob((0,0,.56),.06,'#f3e2c8',mat='Felt',dents=8,lump=.1)
    h=part('Hat_Horns'); [h.tube([(0,s*.12,.42),(-.02,s*.2,.52),(.03,s*.24,.62)],[.035,.025,.01],W) for s in (-1,1)]; [h.tube([(-.01,s*.18,.5),(.06,s*.17,.57)],[.02,.008],W,seg=6) for s in (-1,1)]
    # the collar stays on the coat; the cape swings from the back of it, so it never tips up into the head
    def cape(n,L):   # lies on the back only: narrower than the space between the arms, wider than the coat behind it
        c=part(n); NU,NV=18,14; Z=np.linspace(.03,L,NV+1); hw=np.interp(Z,[0,.05,.1,.16,.24,.42],[.085,.1,.125,.155,.18,.2]); r=np.interp(Z,[0,.05,.1,.16,.24,.32,.42],[.13,.165,.195,.215,.24,.272,.3]); V=[]
        for th in (0,.02):
            for j in range(NV+1):
                for i in range(NU+1):
                    u=i/NU*2-1; k=math.asin(min(.95,hw[j]/r[j]))*u; q=r[j]+th+.012*(Z[j]/L)*(1+math.cos(u*9)); V.append((.12-q*math.cos(k),q*math.sin(k),.03-Z[j]-(.018*math.cos(u*9) if j==NV else 0)))
        M=(NU+1)*(NV+1); I=lambda s,j,i:s*M+j*(NU+1)+i; F=[]
        for j in range(NV):
            for i in range(NU): F+=[(I(1,j,i),I(1,j,i+1),I(1,j+1,i+1),I(1,j+1,i)),(I(0,j,i),I(0,j+1,i),I(0,j+1,i+1),I(0,j,i+1))]
            F+=[(I(0,j,0),I(1,j,0),I(1,j+1,0),I(0,j+1,0)),(I(0,j,NU),I(0,j+1,NU),I(1,j+1,NU),I(1,j,NU))]
        for i in range(NU): F+=[(I(0,0,i),I(0,0,i+1),I(1,0,i+1),I(1,0,i)),(I(0,NV,i),I(1,NV,i),I(1,NV,i+1),I(0,NV,i+1))]
        return c.add(np.array(V),F,W,'Felt')
    cape('Cape_Short',.24); cape('Cape_Long',.42)
    part('Cape_Collar').tube([at(a,.128,0) for a in range(0,361,30)],.026,'#f3e2c8',seg=7,steps=2,cap=False,mat='Felt'); part('Cape_Ring').tube([at(a,.13,-.005) for a in range(0,361,30)],.032,W,seg=8,steps=2,cap=False,mat='Felt')
    c=part('Cape_Scarf'); c.tube([(-.02,.05,-.03),(-.095,.06,-.1),(-.13,.06,-.26)],[.036,.042,.038],W,mat='Felt',flat=.4)
    person('Wander',.24,.2,.31,.27,.165,.08,extra=[('Hat','Hat_Sprout','Head',(0,0,0)),('Cape','Cape_Short','Body',(-.12,0,.29)),('Collar','Cape_Collar','Body',(0,0,.3)),('Prop','Lantern','ArmR',(.04,0,-.24))],brow='#7a5a4c')
def orla():
    b=part('Orla_Body'); b.lathe([(.01,-.3),(.34,-.3),(.36,-.24),(.24,.0),(.17,.25),(.13,.47),(.01,.5)],'#8c6fa8',seg=30); b.blob((.15,0,.05),(.12,.17,.3),'#f0dcc3',p=3,n=9,mat='Felt'); b.blob((.27,0,-.05),(.03,.1,.07),'#e6cdb1',p=4,n=6,mat='Felt'); b.tube([(.29,.03,-.02),(.31,.03,.1)],.014,'#a87152'); b.blob((.31,.03,.12),(.025,.045,.025),'#7d6a80'); b.tube([at(a,.15,.45) for a in range(0,361,30)],.035,'#e7b85c',seg=7,steps=2,cap=False,mat='Felt')
    h=head('Orla_Head',.2,'#c58a68','#d97a64',(.045,.03,.03)); [h.blob(p,r,'#e9e4ea',n=8,dents=5,lump=.05) for p,r in (((-.06,0,.26),(.17,.2,.17)),((-.1,0,.45),(.1,.1,.09)))]; [h.tube([(.19,s*.075+.05*math.cos(t),.17+.05*math.sin(t)) for t in np.linspace(0,6.28,10)],.008,'#e7b85c',seg=5,steps=2,mat='Glaze',cap=False) for s in (-1,1)]; h.tube([(.2,-.025,.175),(.21,0,.18),(.2,.025,.175)],.007,'#e7b85c',seg=5)
    limb('Orla_Arm',.33,.05,.04,'#a585bd','#c58a68',.048); limb('Orla_Leg',.24,.05,.05,'#5f4a6b','#4d3a42',.065,True); person('Orla',.2,.3,.47,.4,.17,.08,brow='#dcd6de',height=1.25)
def pip():
    b=part('Pip_Body'); b.lathe([(.01,-.06),(.13,-.05),(.16,.03),(.13,.15),(.09,.25),(.01,.27)],'#f1c15f',seg=22); [b.tube([(.12,s*.07,.18),(.15,s*.07,.05),(.13,s*.07,-.04)],.018,'#6f93b8',seg=6) for s in (-1,1)]; b.tube([at(a,.115,.24) for a in range(0,361,30)],.05,'#e98f86',seg=8,steps=2,cap=False,mat='Felt'); b.tube([(-.08,.07,.24),(-.17,.1,.1),(-.16,.1,-.06)],.04,'#e98f86',mat='Felt',flat=.5)
    h=head('Pip_Head',.2,'#f4cba9','#f49a8a',(.02,.02,.018)); h.lathe([(.01,.52),(.16,.48),(.29,.34),(.31,.27),(.25,.255),(.12,.3),(.01,.3)],'#d9776d',seg=28); [h.blob(at(a,r,z),(.045,.045,.02),'#fff0dc',n=5) for a,r,z in ((10,.2,.445),(90,.17,.46),(170,.22,.43),(250,.18,.455),(310,.26,.375),(50,.27,.37))]; [h.blob((.15,y,.27),(.05,.05,.03),'#8a5a42',n=5) for y in (-.09,0,.08)]
    limb('Pip_Arm',.16,.04,.036,'#f7d79a','#f4cba9',.042); limb('Pip_Leg',.1,.05,.045,'#6f93b8','#a85f4c',.058,True); person('Pip',.2,.15,.24,.2,.12,.06,height=.8)
def bastian():
    b=part('Bastian_Body'); b.blob((0,0,.2),(.3,.35,.33),'#e2a067',n=14,p=2.3); b.blob((.1,0,.16),(.24,.27,.27),'#fff4e4',p=2.6,n=11,mat='Felt'); b.tube([(-.05,-.35,.2),(.28,-.2,.23),(.34,0,.24),(.28,.2,.23),(-.05,.35,.2)],.022,'#ee9a86',mat='Felt'); b.blob((.33,.1,.05),(.03,.07,.05),'#ee9a86',mat='Felt',p=4,n=5)
    h=head('Bastian_Head',.23,'#eab48f','#ee8c76',(.05,.055,.045)); h.lathe([(.18,.36),(.185,.46),(.01,.47)],'#fff7ec',seg=22,mat='Felt'); [h.blob(at(a,.1,.54),.12,'#fff7ec',n=7,mat='Felt',dents=4) for a in ring(5)]; h.blob((0,0,.6),.13,'#fff7ec',n=7,mat='Felt'); [h.tube([(.225,0,.155),(.235,s*.06,.14),(.2,s*.13,.17)],[.03,.032,.012],'#7a4a34') for s in (-1,1)]
    limb('Bastian_Arm',.27,.075,.06,'#f7dfc0','#eab48f',.068); limb('Bastian_Leg',.12,.08,.075,'#7a6a8a','#5a4048',.085,True); person('Bastian',.23,.2,.48,.36,.3,.13,brow='#7a4a34',height=1.25,mouthz=.4,eyez=.95)
def fenna():
    b=part('Fenna_Body'); b.lathe([(.01,-.06),(.13,-.05),(.15,.06),(.12,.25),(.13,.42),(.08,.5),(.01,.51)],'#5f9aa0',seg=22); b.tube([at(a,.15,.06) for a in range(0,361,30)],.022,'#7a4f45',seg=6,steps=2,cap=False); b.blob((-.14,.06,.1),(.07,.08,.09),'#a87152',p=3); b.tube([at(a,.1,.48) for a in range(0,361,30)],.05,'#f3b56d',seg=8,steps=2,cap=False,mat='Felt'); b.tube([(-.08,-.05,.5),(-.3,-.1,.5),(-.55,-.05,.42),(-.75,-.12,.45)],[.05,.055,.05,.03],'#f3b56d',mat='Felt',flat=.35)
    h=head('Fenna_Head',.185,'#8f5f4a','#b5624e',(.03,.022,.022)); [h.tube([(-.02+.03*math.cos(a),.09*math.sin(a),.3),at(math.degrees(a),.2,.4+.05*(i%2))],[.075,.012],'#34242e') for i,a in enumerate(np.radians(ring(9)))]; h.blob((-.04,0,.24),(.16,.185,.14),'#34242e',n=8); h.tube([at(a,.185,.29) for a in range(0,361,30)],.016,'#7a4f45',seg=5,steps=2,cap=False); [h.lathe([(.01,.0),(.042,.0),(.05,.025),(.038,.03),(.01,.02)],'#9fd0d8',(.17,s*.06,.29),rt=(0,80,0),mat='Glaze',seg=14) for s in (-1,1)]
    limb('Fenna_Arm',.33,.042,.036,'#79b0b0','#8f5f4a',.045); limb('Fenna_Leg',.35,.055,.048,'#4d4660','#7a4f45',.065,True); person('Fenna',.185,.42,.5,.42,.145,.07,brow='#34242e',height=1.35)
def villager(name,skin,coat,trim,hair,style,s=1.0):
    b=part(name+'_Body'); b.lathe([(.01,-.08),(.18*s,-.07),(.21*s,.03),(.17*s,.24),(.11*s,.4),(.01,.42)],coat,seg=24); b.tube([at(a,.205*s,.0) for a in range(0,361,30)],.022,trim,seg=6,steps=2,cap=False,mat='Felt'); b.tube([at(a,.12*s,.38) for a in range(0,361,30)],.04,trim,seg=7,steps=2,cap=False,mat='Felt')
    h=head(name+'_Head',.2,skin,'#ee8c76',(.03,.03,.028)); 
    if style==0: h.blob((-.05,0,.26),(.17,.205,.16),hair,n=8,dents=6); [h.tube([(-.05,s_*.18,.25),(-.05,s_*.24,.1),(-.02,s_*.23,-.05)],[.06,.05,.02],hair) for s_ in (-1,1)]
    elif style==1: h.lathe([(.36,.27),(.37,.3),(.2,.33),(.17,.42),(.01,.46)],hair,seg=26); 
    else: [h.blob((-.05+.13*math.cos(a),.17*math.sin(a),.32),.08,hair,n=6,dents=4) for a in np.radians(ring(8))]; h.blob((-.03,0,.38),.11,hair,n=6)
    limb(name+'_Arm',.25,.05,.04,coat,skin,.046); limb(name+'_Leg',.18,.055,.05,'#7a6a78','#5a4048',.065,True); person(name,.2,.24,.4,.33,.16*s,.08,brow='#5a4048' if style==1 else hair,height=1.1)
def beasts():
    b=part('Lop_Body'); b.blob((0,0,0),(.42,.32,.3),'#fbeee0',n=12,lump=.05,dents=4); R=np.random.RandomState(2); [b.blob(p,.13,'#fff7ee',n=5,dents=3) for p in [( .3*math.cos(a)*math.cos(e)-.05,.25*math.sin(a)*math.cos(e),.1+.22*math.sin(e)) for e in (.2,.9) for a in np.radians(ring(7,e*30))]]; b.blob((-.42,0,.08),.11,'#fff7ee',n=6)
    h=part('Lop_Head'); h.blob((.1,0,.05),(.2,.17,.16),'#f0c9b4',n=9); h.blob((.28,0,.02),(.05,.07,.045),'#e39c92',n=5); [h.blob((.2,s*.13,.02),(.02,.035,.025),'#f2a08f',n=4) for s in (-1,1)]; h.blob((.02,0,.18),(.12,.12,.08),'#fff7ee',n=6,dents=4)
    e=part('Lop_Ear'); e.tube([(0,0,0),(-.05,.1,-.08),(-.1,.16,-.36)],[.045,.07,.05],'#f0c9b4',flat=.45); l=part('Lop_Leg'); l.tube([(0,0,0),(0,0,-.17)],[.07,.06],'#e8bfa8',seg=8)
    rig('Lop',.8,[('Body','Lop_Body','',(0,0,.42)),('Head','Lop_Head','Body',(.36,0,.12)),('EarL','Lop_Ear','Head',(.02,.12,.15)),('EarR','Lop_Ear','Head',(.02,-.12,.15),{'flip':1}),('EyeL','F_Eye','Head',(.25,.1,.1)),('EyeR','F_Eye','Head',(.25,-.1,.1)),*[(f'Leg{i}','Lop_Leg','',(x,y,.22)) for i,(x,y) in enumerate(((.22,.15),(-.24,-.15),(.22,-.15),(-.24,.15)))]])
    b=part('Seed_Body'); b.blob((0,0,0),.17,'#d9a066',n=10,dents=5); [petal(b,a,60,.07,.045,.012,'#9ccf7e',z=.15,cup=.3) for a in ring(3)]; [b.blob((.14,s*.09,-.02),(.015,.03,.02),'#ee8c76',n=4) for s in (-1,1)]
    rig('Seed',.35,[('Body','Seed_Body','',(0,0,.17)),('EyeL','F_Eye','Body',(.155,.05,.03)),('EyeR','F_Eye','Body',(.155,-.05,.03)),('Mouth','M_smile','Body',(.165,0,-.02))])
    b=part('Moth_Body'); b.blob((0,0,0),(.13,.055,.055),'#f7ead2',n=7,dents=3); b.blob((-.11,0,-.01),(.08,.06,.06),'#ffe3a0',n=6,mat='Glow'); [b.tube([(.1,s*.02,.04),(.18,s*.06,.1)],.008,'#a87152',seg=5) for s in (-1,1)]; w=part('Moth_Wing'); w.blob((.02,.15,0),(.12,.15,.012),'#f5d3c4',n=7,mat='Felt'); w.blob((-.1,.1,0),(.08,.11,.01),'#f0b9b4',n=6,mat='Felt'); w.blob((.03,.17,.012),(.035,.035,.008),'#8c6fa8',n=4)
    rig('Moth',.2,[('Body','Moth_Body','',(0,0,0)),('WingL','Moth_Wing','Body',(0,.03,.03)),('WingR','Moth_Wing','Body',(0,-.03,.03),{'flip':1}),('EyeL','F_Eye','Body',(.115,.03,.02),{'s':.5}),('EyeR','F_Eye','Body',(.115,-.03,.02),{'s':.5})])
    b=part('Crab_Body'); b.blob((0,0,0),(.2,.24,.14),'#b9adb5',p=2.5,mat='Rock',lump=.08,dents=5); b.blob((-.02,0,.11),(.16,.19,.06),'#8fc98a',n=8,dents=5); b.merge(small_flower('x','#f7b8c4','#f6d873',5,.14),(0,.03,.13)); b.merge(PARTS_S(),(-.06,-.1,.12),0,.3); l=part('Crab_Leg'); l.tube([(0,0,0),(0,.08,.03),(0,.13,-.09)],[.03,.028,.014],'#e39c82',seg=6)
    rig('Crab',.4,[('Body','Crab_Body','',(0,0,.15)),('EyeL','F_Eye','Body',(.19,.07,.05)),('EyeR','F_Eye','Body',(.19,-.07,.05)),*[(f'Leg{i}','Crab_Leg','',(x,s*.18,.12),{'flip':int(s<0)}) for i,(x,s) in enumerate(((.12,1),(0,-1),(-.12,1),(.12,-1),(0,1),(-.12,-1)))]])
    b=part('Puff_Body'); [b.blob(p,r,'#fbf4fb',n=8,dents=4,lump=.05) for p,r in (((0,0,0),(.24,.24,.2)),((.02,.19,-.05),.13),((.02,-.19,-.05),.13),((-.16,0,-.02),.14),((0,.06,.16),.13))]; [b.blob((.21,s*.1,-.04),(.02,.035,.022),'#f7b8c4',n=4) for s in (-1,1)]
    rig('Puff',.5,[('Body','Puff_Body','',(0,0,.35)),('EyeL','F_Eye','Body',(.225,.06,.02)),('EyeR','F_Eye','Body',(.225,-.06,.02)),('Mouth','M_o','Body',(.235,0,-.05),{'s':.7})])
    b=part('Ringlet_Body'); b.lathe([(.01,.1),(.05,.09),(.08,.0),(.12,-.09),(.1,-.09),(.01,-.04)],'#a9d3dc',mat='Glaze',seg=18,rt=(0,80,0)); petal(b,180,0,.09,.09,.012,'#f7cfd0',r0=.05,mat='Glaze',cup=0); rig('Ringlet',.2,[('Body','Ringlet_Body','',(0,0,0)),('EyeL','F_Eye','Body',(.03,.075,.03),{'s':.6}),('EyeR','F_Eye','Body',(.03,-.075,.03),{'s':.6})])
    # The Listener: something that was once somebody's toy
    k='#5d4f57'; b=part('Gnarl_Body'); b.tube([(-.5,0,-.35),(-.55,.1,.2),(-.15,0,.75),(.35,-.05,.8)],[.3,.42,.38,.2],k,seg=16,lump=.13); [b.blob(p,r,'#7a6a4a',lump=.16,dents=6) for p,r in (((-.75,.2,.5),.22),((-.3,-.35,.4),.2),((-.5,.33,-.05),.17))]; [b.tube([(-.35+x,-.3,.85-abs(x)*.4),(-.33+x,0,1.13-abs(x)*.4),(-.35+x,.3,.85-abs(x)*.4)],.02,'#c9b28a',seg=5) for x in (-.15,.0,.15)]
    h=part('Gnarl_Head'); h.blob((.25,0,0),(.4,.3,.26),'#6b5a5d',n=12,lump=.12,dents=9,fn=lambda v:v+np.stack([0*v[:,0],.18*v[:,0],-.12*v[:,1]],1)); h.tube([(.6,-.2,-.06),(.68,-.03,-.16),(.63,.14,-.08),(.55,.24,.02)],.035,'#231a20',lump=.2); h.blob((.3,.03,.24),(.2,.2,.06),'#77693c',lump=.1); e=part('Gnarl_Ear'); e.tube([(0,0,0),(-.1,.25,.2),(-.3,.4,-.1),(-.32,.45,-.75)],[.08,.12,.1,.05],k,flat=.4,lump=.15)
    a=part('Gnarl_Arm'); a.tube([(0,0,0),(.25,.08,-.45),(.05,.1,-.85),(.35,.05,-1.25)],[.13,.09,.1,.07],k,lump=.18); [a.tube([(.35,.05,-1.25),(.5,.05+y,-1.3),(.6,.05+y*1.8,-1.38)],[.05,.035,.015],k,seg=6,lump=.15) for y in (-.12,0,.12)]; l=part('Gnarl_Leg'); l.tube([(0,0,0),(.2,0,-.3),(-.12,0,-.6),(.05,0,-.72)],[.15,.12,.09,.12],k,lump=.18)
    rig('Gnarl',2.2,[('Body','Gnarl_Body','',(0,0,1.05)),('Head','Gnarl_Head','Body',(.4,0,.8)),('EyeL','F_EyeSore','Head',(.52,.13,.1)),('EyeR','F_EyeSore','Head',(.55,-.12,.05),{'s':.6}),('EarL','Gnarl_Ear','Head',(.1,.2,.1)),('EarR','Gnarl_Ear','Head',(.05,-.2,.1),{'flip':1}),('ArmL','Gnarl_Arm','Body',(.3,.32,.55)),('ArmR','Gnarl_Arm','Body',(.3,-.32,.55),{'flip':1}),('Leg0','Gnarl_Leg','',(-.4,.22,.75)),('Leg1','Gnarl_Leg','',(-.4,-.22,.75))])
def PARTS_S(): return shroom('x',.45,.3,'#e9a07f','#fff0dc')
def all_people():
    faces(); wander(); orla(); pip(); bastian(); fenna(); villager('Moss','#d9a27c','#8fae74','#f0dcc3','#c9b28a',1); villager('Tilly','#f0c4a4','#e9a3a8','#fff1df','#b5583f',0); villager('Dov','#a36f55','#7f9ec2','#f3cf6d','#3d2c36',2,1.12); villager('Linnet','#f0c8a8','#d98e5f','#fdf0df','#8a4b33',0,.94); beasts(); return PARTS,RIGS
