"""All sound is made here from plain waves: a music-box theme, its variations and small handmade noises. Temporary score, not a finished soundtrack."""
import numpy as np, wave, os
SR=32000; rs=np.random.RandomState(3); mt=lambda n:440*2**((n-69)/12)
def env(n,a,d): t=np.arange(n)/SR; return np.minimum(t/a,1)*np.exp(-t/d)
def box(f,d=1.6,v=.5): n=int(SR*d*2.2); t=np.arange(n)/SR; return v*env(n,.003,d*.5)*(np.sin(2*np.pi*f*t+.9*np.exp(-t*9)*np.sin(2*np.pi*f*3.01*t))+.22*np.sin(2*np.pi*f*4*t)*np.exp(-t*7))
def pluck(f,d=.7,v=.4): n=int(SR*d*2); t=np.arange(n)/SR; return v*env(n,.004,d*.35)*(np.sin(2*np.pi*f*t)+.4*np.sin(4*np.pi*f*t)*np.exp(-t*8)+.15*np.sin(6*np.pi*f*t)*np.exp(-t*14))
def pad(f,d,v=.1,det=.004): n=int(SR*d); t=np.arange(n)/SR; e=np.sin(np.pi*np.clip(t/d,0,1))**.7; return v*e*sum(np.sin(2*np.pi*f*k*(1+q)*t+q*900)/k**1.6 for k in (1,2,3) for q in (-det,0,det))/2
def bell(f,d=3,v=.5): n=int(SR*d*1.5); t=np.arange(n)/SR; return v*np.minimum(t/.004,1)*sum(a*np.sin(2*np.pi*f*r*t)*np.exp(-t*q/d) for r,a,q in ((.5,.35,2),(1,.6,2.6),(1.19,.32,3.4),(1.5,.22,4),(2,.35,5),(2.74,.15,8),(4.1,.08,12)))
def lp(x,k): 
    X=np.fft.rfft(x); f=np.fft.rfftfreq(len(x),1/SR); return np.fft.irfft(X/(1+(f/k)**2),len(x))
def bp(x,a,b): X=np.fft.rfft(x); f=np.fft.rfftfreq(len(x),1/SR); return np.fft.irfft(X*np.exp(-((np.log(np.maximum(f,1))-np.log((a*b)**.5))/np.log(b/a)*1.8)**2),len(x))
def verb(x,d=2,w=.35,loop=True): n=int(SR*d); ir=rs.normal(size=n)*np.exp(-np.arange(n)/SR*5/d); ir=lp(ir,3500); ir/=np.sqrt((ir**2).sum()); m=len(x) if loop else len(x)+n; X=np.fft.rfft(x,m)*np.fft.rfft(np.resize(np.append(ir,np.zeros(max(0,m-n))),m)); return (np.append(x,np.zeros(m-len(x)))+w*np.fft.irfft(X,m))
def save(name,x,d,peak=.8): x=x/max(np.abs(x).max(),1e-6)*peak; w=wave.open(os.path.join(d,'S_'+name+'.wav'),'wb'); w.setnchannels(1); w.setsampwidth(2); w.setframerate(SR); w.writeframes((x*32767).astype('<i2').tobytes()); w.close()
def put(tr,x,t): i=int(t*SR)%len(tr); idx=(i+np.arange(len(x)))%len(tr); np.add.at(tr,idx,x)
# the lantern theme: (beat, midi, length), eight bars of three
THEME=[(0,74,1),(1,78,1),(2,81,1.5),(3.5,79,.5),(4,78,2),(6,76,1),(7,74,1),(8,71,1),(9,69,3),(12,74,1),(13,78,1),(14,83,1.5),(15.5,81,.5),(16,78,2),(18,76,1),(19,78,.5),(19.5,76,.5),(20,74,1),(21,74,3)]
CH=[(50,57,62,66),(47,54,59,62),(43,50,59,62),(45,52,61,64),(50,57,62,66),(47,54,59,66),(43,50,59,62),(50,57,62,66)]
def song(kind,bpm):
    b=60/bpm; bars=16; L=int(bars*3*b*SR); tr=np.zeros(L)
    for r in range(2):
        o=r*24*b
        for k,(t,n,l) in enumerate(THEME):
            if kind=='hollow':
                if k%3==1 or (r and k%4==2): continue
                put(tr,box(mt(n-12)*(1+.012*np.sin(k*2.3)),2.4,.3),o+t*b+.05*rs.rand()); continue
            if kind=='woods' and (r==0) and k%2: continue
            if kind=='night' and r==0: continue
            if kind=='fall' and k>9-5*r: continue
            f=mt(n+(0 if kind!='night' else -12)); put(tr,box(f,1.9,.42),o+t*b)
            if kind in('village','home') : put(tr,pluck(mt(n-12),.8,.22),o+t*b)
            if kind=='home': put(tr,box(mt(n+12),1.4,.14),o+t*b+.02); put(tr,pad(mt(n),l*b*1.3,.09),o+t*b)
        for i,c in enumerate(CH):
            t=o+i*3*b
            if kind=='hollow': put(tr,pad(mt(c[0]-12),3.4*b,.2,.013),t); (i%3==0) and put(tr,pad(mt(c[1]+1-12),3*b,.1,.02),t); continue
            for n in c[1:]: put(tr,pad(mt(n+(0 if kind!='woods' else -0)),3.5*b,.1 if kind!='village' else .06),t)
            if kind in('meadow','village','home'):
                for q in range(3): put(tr,pluck(mt(c[(0,2,3)[q]]),.7,.2 if q else .3),t+q*b)
            if kind=='village' and i%2: put(tr,pluck(mt(c[3]+12),.4,.12),t+2.5*b)
            if kind in('woods','night','fall'): put(tr,pluck(mt(c[0]),1.4,.25),t); put(tr,box(mt(c[3]+12),2,.08),t+1.5*b)
    return verb(tr,3 if kind in('woods','hollow','night','fall') else 2,.55 if kind in('woods','hollow','fall') else .3)
def all_sounds(d):
    for k,b in (('meadow',84),('village',96),('woods',66),('night',60),('hollow',54),('fall',50),('home',80)): save('Music_'+k,song(k,b),d,.7)
    N=lambda s:rs.normal(size=int(SR*s)); T=lambda s:np.arange(int(SR*s))/SR
    for i in range(3): x=bp(N(.13),500+i*150,1500+i*200)*env(int(SR*.13),.006,.03); y=np.sin(2*np.pi*(90+12*i)*T(.13))*env(int(SR*.13),.004,.025); save(f'Step{i}',x/np.abs(x).max()*.6+y,d,.35)
    save('Jump',np.sin(2*np.pi*np.cumsum(260+420*T(.22)/.22)/SR)*env(int(SR*.22),.01,.08),d,.3); save('Land',lp(N(.2),500)*env(int(SR*.2),.004,.05),d,.4)
    def loop(x,f=.5): n=int(SR*f); y=x[:-n].copy(); y[:n]=y[:n]*np.linspace(0,1,n)+x[-n:]*np.linspace(1,0,n); return y
    w=lp(N(9),500)*(1+.6*np.sin(2*np.pi*T(9)/4.5)); save('Wind',loop(w),d,.35); save('Glide',loop(bp(N(4),300,1300)),d,.4); save('Water',loop(bp(N(6),500,2600)*(1+.3*lp(N(6),6)/.02*.02)),d,.3)
    c=np.zeros(SR*8); [put(c,np.sin(2*np.pi*(3900+300*(k%3))*T(.05))*env(int(SR*.05),.004,.02)*.3,.9*k+.07*j) for k in range(8) for j in range(4)]; save('Crickets',c,d,.16)
    c=np.zeros(SR*13); [put(c,np.sin(2*np.pi*np.cumsum(2200+q*300+700*np.sin(2*np.pi*(6+q)*T(.16)))/SR)*env(int(SR*.16),.02,.06)*.4,k*2.1+j*.2) for k,q in enumerate((0,2,1,3,0,2)) for j in range(2+q%2)]; save('Birds',verb(c,1.5,.5),d,.22)
    h=lp(N(12),160)*1.2; [put(h,bp(N(1.1),250,900)*np.sin(np.pi*T(1.1)/1.1)*.5,t) for t in (1.5,6.2,9.4)]; put(h,bp(N(1.6),1800,3600)*np.sin(np.pi*T(1.6)/1.6)*(1+np.sin(2*np.pi*7*T(1.6)))*.12,4); save('HollowAir',verb(h,2.5,.6),d,.45)
    save('Pulse',verb(np.sin(2*np.pi*mt(74)*T(.9))*env(int(SR*.9),.05,.3)+.6*np.sin(2*np.pi*mt(81)*T(.9))*env(int(SR*.9),.12,.3),1.5,.5,False),d,.5); save('Spark',verb(sum(np.append(np.zeros(int(SR*.07*i)),box(mt(n),.8,.3))[:SR*2] if True else 0 for i,n in enumerate((81,86,90)))if False else np.sum([np.pad(box(mt(n),.6,.3),(int(SR*.07*i),SR))[:SR*2] for i,n in enumerate((81,86,90))],0),1.5,.4,False),d,.5)
    j=lambda ns,g,fn=box,dd=1.2:verb(np.sum([np.pad(fn(mt(n),dd,.35),(int(SR*g*i),SR*6))[:int(SR*4)] for i,n in enumerate(ns)],0),2,.4,False); save('Pick',j((79,83),.06),d,.4); save('Quest',j((74,78,81,86),.16),d,.5); save('Done',j((74,78,81,79,78,86),.17),d,.55); save('Memory',j((69,74,76,81,78),.34,box,2),d,.55); save('Wrong',j((62,61),.14,pluck),d,.4)
    for i,n in enumerate((74,78,81,85)): save(f'Bell{i}',verb(bell(mt(n),2.4),1.5,.25,False),d,.6)
    save('BigBell',verb(bell(mt(50),6),3,.4,False),d,.75); x=bp(N(.25),1500,5000)*env(int(SR*.25),.05,.05); save('Page',x,d,.25); save('Click',pluck(mt(79),.12),d,.25)
    for i,(f,g) in enumerate(((190,.9),(420,1.2),(135,.8),(260,1.05))):   # wordless voices
        for k in range(3): t=T(.11); p=f*g**(k-1)*(1+.1*np.sin(2*np.pi*9*t)); s=sum(np.sin(2*np.pi*np.cumsum(p*h)/SR)*np.exp(-((f*h-(650+250*k))/700)**2) for h in range(1,9)); save(f'Voice{i}{k}',s*np.sin(np.pi*t/.11)**.7,d,.3)
    t=T(.7); save('Lop',np.sin(2*np.pi*np.cumsum(330+60*np.sin(2*np.pi*5.5*t)-80*t)/SR)*np.sin(np.pi*t/.7)*(1+.4*np.sin(2*np.pi*26*t)),d,.25); save('Seed',np.sin(2*np.pi*np.cumsum(700+900*np.abs(np.sin(2*np.pi*3*t)))/SR)*env(len(t),.01,.25),d,.25)
    x=bp(N(1.6),120,420)*(np.sin(2*np.pi*3.3*T(1.6))**8+.15); save('Scrape',verb(x,1.5,.5,False),d,.45); t=T(2.2); g=np.sin(2*np.pi*np.cumsum(74+18*np.sin(2*np.pi*.6*t)+9*lp(rs.normal(size=len(t)),30)*8)/SR); save('Moan',verb((g+.5*np.sign(g)*.3)*np.sin(np.pi*t/2.2),2,.6,False),d,.45); t=T(3); save('Fold',verb(np.sin(2*np.pi*np.cumsum(180*np.exp(-t*.9)+30)/SR)*np.sin(np.pi*t/3),3,.7,False),d,.6)
if __name__=='__main__': import sys; all_sounds(sys.argv[-1])
