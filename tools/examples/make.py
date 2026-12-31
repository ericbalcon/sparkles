"""Exemples sonores intégrés à la page et au plugin. python3 tools/examples/make.py [id ...]
Échantillons à cloner dans $SND (défaut /root/snd) : vsco (sgossner/VSCO-2-CE), sal (sfzinstruments/SalamanderGrandPiano), guitar (freepats/spanish-classical-guitar).
Tout le reste est synthétisé ici. Chaque boucle est repliée sur elle-même : la fin des notes sonne sous le début.
Le mp3 contient PRE s de la fin de la boucle, la boucle, puis PRE s de son début : le retard du décodeur ne s'entend pas."""
import re,glob,os,sys,json,subprocess,numpy as np,soundfile as sf,pyloudnorm as pl
from scipy.signal import butter,sosfilt,resample_poly
sr=44100;PRE=.15;S=os.environ.get('SND','/root/snd')+'/';OUT=os.path.join(os.path.dirname(__file__),'../../src/examples/')
NT=dict(C=0,D=2,E=4,F=5,G=7,A=9,B=11);rng=np.random.default_rng(11);C={}
def midi(n):m=re.match(r'([A-G])(#?)(-?\d)',n);return 12*(int(m[3])+1)+NT[m[1]]+(m[2]=='#')
def get(f):
    if f not in C:
        x,r=sf.read(f,always_2d=True);x=x if x.shape[1]>1 else np.repeat(x,2,1)
        if r!=sr:g=np.gcd(sr,r);x=resample_poly(x,sr//g,r//g,axis=0)
        e=np.abs(x).max(1);C[f]=x[max(0,int(np.argmax(e>e.max()*.02))-int(.004*sr)):]
    return C[f]
def tune(x,m):
    y=x[int(.08*sr):int(1.1*sr)].mean(1);y=y*np.hanning(len(y));X=np.abs(np.fft.rfft(y,1<<19));df=sr/(1<<19);c=np.arange(-.6,.6,.01)
    v=[sum(np.log(1e-9+X[int(440*2**((m+d-69)/12)*k/df)]) for k in(1,2,3) if 440*2**((m+d-69)/12)*k<20000) for d in c];return c[int(np.argmax(v))]
def tab(g,rx,off=0,t=True):return sorted((midi(re.search(rx,f)[1])+off+(tune(get(f),midi(re.search(rx,f)[1])+off) if t else 0),f) for f in glob.glob(S+g))
def pit(x,r):
    n=int(len(x)/r);p=np.arange(n)*r;i=np.minimum(p.astype(int),len(x)-3);fr=(p-i)[:,None];a,b,c,d=x[np.maximum(i-1,0)],x[i],x[i+1],x[np.minimum(i+2,len(x)-1)]
    return b+.5*fr*(c-a+fr*(2*a-5*b+4*c-d+fr*(3*(b-c)+d-a)))
def rel(x,d,r):
    n=int(d*sr)
    if len(x)>n:k=min(int(r*sr),len(x)-n);x=x[:n+k].copy();x[n:]*=((np.cos(np.linspace(0,np.pi,k))*.5+.5)**1.5)[:,None]
    return x
near=lambda T,m:min(T,key=lambda q:abs(q[0]-m));LAZY={}
def T(k):
    if k not in LAZY:LAZY[k]={'harp':lambda:[q for q in tab('vsco/Strings/Harp/*.wav',r'Harp_(\S+?)_') if q[0]>42],'pv':lambda:tab('vsco/Strings/Violin Section/Pizz/*v1*r1.wav',r'_([A-G]#?\d)_',12),'pc':lambda:tab('vsco/Strings/Cello Section/pizzT/*v1*RR1.wav',r'_([A-G]#?\d)_',12),'mar':lambda:tab('vsco/Percussion/Marimba/*.wav',r'_([A-G]#?\d)_',12),'gt':lambda:tab('guitar/samples/*.flac',r'/([^/]+)\.flac'),**{'p%d'%v:(lambda v=v:tab('sal/Samples/*v%d.flac'%v,r'/([A-G]#?\d)v',0,False)) for v in(3,5,7)}}[k]()
    return LAZY[k]
def smp(t,m,v,d,r,l):b,f=near(T(t),m);x=get(f);k=np.sqrt((x[:int(.35*sr)]**2).mean());x=pit(x[:int((d+r+.2)*sr*1.5)],2**((m-b)/12))/k*l;return rel(sosfilt(butter(1,2500+9000*v,'low',fs=sr,output='sos'),x,axis=0),d,r)*(.3+.7*v)
def harp(m,v,d):return smp('harp',m,v,max(d,1.1),.9,.085*2**(-(m-64)/60))
def pizz(m,v,d):return smp('pc' if m<56 else 'pv',m,v,2,.4,.075)
def marimba(m,v,d):return smp('mar',m,v,2,.4,.08)
def guitar(m,v,d):b,f=near(T('gt'),m);x=rel(pit(get(f),2**((m-b)/12)),d,.35);return sosfilt(butter(1,1700+6500*v**1.5,'low',fs=sr,output='sos'),x,axis=0)*(.35+.65*v)
def piano(m,v,d):q=3 if v<.4 else 5 if v<.62 else 7;b,f=near(T('p%d'%q),m);return rel(pit(get(f)[:int((d+1.2)*sr*1.3)],2**((m-b)/12)),d,.45)*(.45+.75*v)*{3:3.2,5:2.3,7:1.65}[q]
hz=lambda m:440*2**((m-69)/12);env=lambda t,a:np.minimum(1,t/a)
def st2(o,p):return o[:,None]*np.array([1-p,1+p])
def pluck(m,v,d,br=1.,dec=1.):
    "pluck analogique : cinq dents de scie désaccordées, filtre qui se referme"
    t=np.arange(int(1.5*sr))/sr;f=hz(m);H=int(min(36,15000/f));o=np.zeros((len(t),2))
    for dt,pn in((-9,-.48),(-4,.3),(0,0),(4.5,-.24),(9.5,.48)):
        ff=f*2**(dt/1200);ph=rng.random(H);l=0
        for k in range(1,H+1):l=l+np.sin(2*np.pi*(ff*k*t+ph[k-1]*(k>1)*.22))/k*np.exp(-t*(2.4*dec+k*f/300*(1.9-v)/br))
        o+=st2(l,pn)
    o+=(.8*min(1,2**((60-m)/12))*np.sin(np.pi*f*t)*np.exp(-t*5))[:,None];return rel(o*env(t,.002)[:,None],1.2,.29)*.045*(.35+.65*v)
def glass(m,v,d):
    "pluck doux : sinus et tierce de métal, très court en haut"
    t=np.arange(2*sr)/sr;f=hz(m);o=0
    for dt,pn in((-3,-.6),(3,.6)):w=2*np.pi*f*2**(dt/1200)*t;o=o+st2(np.sin(w+(1.3*v*np.exp(-t*16))*np.sin(3*w)+.35*np.exp(-t*5)*np.sin(w))*np.exp(-t*3.2)+.18*np.sin(4*w)*np.exp(-t*12),pn)
    return rel(o*env(t,.0015)[:,None],1.6,.38)*.11*(.35+.65*v)
def modal(parts,atk=.0008,amp=.13,L=2.6,click=0):
    def f(m,v,d):
        t=np.arange(int(L*sr))/sr;f0=hz(m);o=0
        for i,(r,a,dc) in enumerate(parts):
            if f0*r<17000:o=o+st2(np.sin(2*np.pi*f0*r*t+i)*a*(v**(.35*i))*np.exp(-t*dc*(f0/523)**.45),((i%3)-1)*.35)
        if click:n=rng.normal(0,1,len(t))*np.exp(-t*160);o=o+st2(sosfilt(butter(1,[500,2500],'band',fs=sr,output='sos'),n)*click,0)
        return rel(o*env(t,atk)[:,None],L-.3,.29)*amp*(.3+.7*v)
    return f
musicbox=modal([(1,1,2.6),(1.002,.5,2.9),(2.01,.12,5),(5.42,.16,13),(8.9,.05,22)],amp=.11,L=2.4,click=.05)
kalimba=modal([(1,1,3.4),(2.0,.1,7),(5.9,.13,24),(9.2,.05,40)],atk=.0015,amp=.15,L=1.9,click=.14)
def ep(m,v,d):
    "piano électrique FM : lame, marteau, trémolo lent en stéréo"
    t=np.arange(int((d+.3)*sr))/sr;f=hz(m);w=2*np.pi*f*t;o=np.sin(w+(.9*v*np.exp(-t*3)+.12)*np.sin(w))*np.exp(-t*(1.1+f/900))+.17*v*np.sin(14*w*(1 if f*14<15000 else .5))*np.exp(-t*26);tr=.16*np.sin(2*np.pi*4.6*t)
    return rel(np.stack([o*(1+tr),o*(1-tr)],1)*env(t,.0015)[:,None],d,.25)*.16*(.4+.6*v)
def pad(m,v,d):
    t=np.arange(int((d+1.3)*sr))/sr;o=0
    for dt,p in((-7,-.6),(6,.6),(1,0)):f=hz(m)*2**(dt/1200);ph=rng.random(8)*6;o=o+st2(sum(np.sin(2*np.pi*f*h*t+ph[h-1])/h**1.8 for h in range(1,8) if f*h<9000),p)
    return rel(o*(np.sin(np.minimum(1,t/.9)*np.pi/2)**2)[:,None],d,1.2)*.04*v
def kick(m,v,d):t=np.arange(int(.45*sr))/sr;return st2(np.sin(2*np.pi*(47*t+4.2*(1-np.exp(-t*34))))*np.exp(-t*8)*env(t,.001),0)*.55*v*env(t[::-1],.02)[:,None]
def snare(m,v,d):t=np.arange(int(.32*sr))/sr;n=sosfilt(butter(1,[900,8500],'band',fs=sr,output='sos'),rng.normal(0,1,(len(t),2)),axis=0);return (n*.22*np.exp(-t*17)[:,None]+st2(np.sin(2*np.pi*(186*t+.6*(1-np.exp(-t*60))))*np.exp(-t*21),0)*.3)*v*env(t[::-1],.02)[:,None]
def hat(m,v,d):t=np.arange(int(.12*sr))/sr;return sosfilt(butter(2,7000,'high',fs=sr,output='sos'),rng.normal(0,1,(len(t),2)),axis=0)*np.exp(-t*(60 if m==0 else 22))[:,None]*.11*v
def rim(m,v,d):t=np.arange(int(.08*sr))/sr;return st2((np.sin(2*np.pi*1720*t)+.7*np.sin(2*np.pi*820*t))*np.exp(-t*85),.25)*.2*v
class A:
    def __init__(s):s.e=[]
    def arp(s,ins,ch,pat,st,g=1,v=.5,pan=.5,ring=0,sw=0,every=1):
        "ch : accords ; pat : degrés joués (None = silence), ou liste de motifs en alternance ; ring : la note tient jusqu'à l'accord suivant"
        pats=pat if isinstance(pat[0],(list,tuple)) else [pat];n=len(pats[0]);N=len(ch)*n
        for a,c in enumerate(ch):
            for i,q in enumerate(pats[a%len(pats)]):
                if q is None:continue
                k=a*n+i;m=c[q%len(c)]+12*(q//len(c));dyn=v*(1.28 if i==0 else 1.08 if i%4==0 else .86)*(1+.16*np.sin(np.pi*2*k/N-.6))+rng.normal(0,.025)
                s.e.append((k*st+(sw*st if i%2 else 0)+.006+abs(rng.normal(0,.0035)),ins,m,float(np.clip(dyn,.12,1)),(n-i)*st+.12 if ring else st*2.2,g,pan*np.clip((m-64)/22,-1,1)))
        return s
    def line(s,ins,L,g=1,v=.6,pan=0,b=1):
        for q in L:s.e.append((q[0]*b+.006+abs(rng.normal(0,.004)),ins,q[1],float(np.clip((q[3] if len(q)>3 else v)+rng.normal(0,.03),.1,1)),q[2]*b,g,pan))
        return s
def chords(txt):return [[int(x) for x in c.split()] for c in txt.split('/')]
R={};E=lambda id,name,grp:(lambda f:R.__setitem__(id,(name,grp,f)))
def reg(id,name,grp):return E(id,name,grp)
@E('harp1','Harp, rolling','Harp')
def _():st=.128;return A().arp(harp,chords('48 55 59 62 64 67/45 52 55 59 60 64/41 48 52 55 57 60/43 50 55 57 59 62/40 47 55 59 62 67/41 48 57 60 64 67/38 45 53 57 60 64/43 50 53 57 60 65'),[0,1,2,3,4,5,6,7,8,7,6,5],st,v=.55,ring=1),96*st
@E('harp2','Harp, slow waltz','Harp')
def _():st=.23;return A().arp(harp,chords('50 57 62 66 69 73/47 54 62 66 69 74/43 50 59 62 66 69/45 52 59 61 64 69/42 50 57 62 66 69/43 50 59 62 66 71/40 47 55 59 62 66/45 52 57 62 64 67'),[[0,2,4,5,7,5],[0,3,5,6,4,3]],st,v=.5,ring=1).line(harp,[(3,81,3),(9,78,3),(15,79,3),(21,76,3),(27,78,3),(33,74,3),(39,76,3),(45,73,3)],b=st,v=.6,pan=.3),48*st
@E('harp3','Harp, cascades','Harp')
def _():st=.095;return A().arp(harp,chords('52 59 64 66 71 74/48 55 62 64 67 71/50 57 62 64 69 74/47 54 59 64 66 69'),[[17,16,15,14,13,12,11,10,9,8,7,6,5,4,3,2,1,0]+[None]*6+[2,4,6,8]+[None]*4],st,v=.5,ring=1,pan=.7),128*st
@E('piano1','Piano, night','Piano')
def _():st=.158;return A().arp(piano,chords('40 47 52 55 59 66/36 43 52 55 59 64/43 50 55 59 62 69/38 45 54 57 62 64/40 47 52 55 59 66/45 52 55 60 64 67/36 43 52 55 59 62/47 54 57 62 64 69'),[0,1,2,3,4,5,4,3,2,3],st,v=.4,ring=1,pan=.4).line(piano,[(0,78,9),(10,79,9),(20,74,9),(30,76,7),(37,78,3),(40,83,9),(50,79,6),(56,78,4),(60,76,9),(70,73,9)],b=st,v=.56,pan=.2),80*st
@E('piano2','Piano, flowing','Piano')
def _():st=.132;c='65 69 72 76/64 67 71 74/62 65 69 72/60 64 67 71/58 62 65 69/57 60 64 67/55 58 62 65/60 64 65 70';B=(41,40,38,36,34,33,31,36);return A().arp(piano,chords(c),[0,1,2,3,4,3,2,1,0,2,3,5],st,v=.42,ring=1,pan=.5).line(piano,[(12*k+j,m+a,12-j) for k,m in enumerate(B) for j,a in((0,0),(1,12))],b=st,v=.42,pan=-.25),96*st
@E('piano3','Piano, minimal','Piano')
def _():
    st=60/138/3*1.0;x=A();r=[76,71,78,71,79,71,78,74]                  # huit notes contre douze temps
    for k in range(96):x.line(piano,[(k,r[k%8]-(5 if 48<=k<72 else 0),2.4,.5 if k%8==0 else .33 if k%3 else .42)],b=st,pan=.35 if k%2 else -.1)
    return x.line(piano,[(0,40,23),(0,52,23),(24,43,23),(24,55,23),(48,36,23),(48,48,23),(72,45,23),(72,57,23),(12,59,11),(36,62,11),(60,55,11),(84,61,11)],b=st,v=.42,pan=-.3),96*st
PC=chords('57 64 69 72 76/53 60 69 72 76/60 64 67 72 79/55 62 67 71 74/57 64 69 72 76/50 57 65 69 77/52 59 64 67 76/52 59 64 68 74')
@E('pluck1','Pluck, analog','Plucks')
def _():st=60/122/4;return A().arp(pluck,PC,[0,2,4,1,3,5,2,4,0,3,5,1,4,2,3,5],st,v=.55,pan=.4).line(pluck,[(16*k+j,m,2) for k,m in enumerate((33,41,36,43,33,38,40,40)) for j in(0,6,10)],b=st,v=.45,g=.9),128*st
@E('pluck2','Pluck, glass','Plucks')
def _():st=.142;return A().arp(glass,chords('54 61 64 66 69/52 59 64 68 71/50 57 61 66 69/52 59 62 68 71/54 61 64 69 73/57 61 64 68 71/50 57 61 64 69/49 56 61 64 68'),[0,2,1,3,2,4,3,5,4,6,5,3],st,v=.55,pan=.6),96*st
@E('pluck3','Pluck, night drive','Plucks')
def _():
    st=60/116/4;x=A();c=chords('62 65 69 74/58 62 65 70/65 69 72 77/60 64 67 72/62 65 69 74/55 62 65 70/57 60 64 69/57 61 64 69')
    x.arp(lambda m,v,d:pluck(m,v,d,.55,1.8),c,[0,1,2,3,0,1,2,3,4,2,3,1,4,3,2,1],st,v=.5,pan=.5);x.arp(lambda m,v,d:pluck(m,v,d,1.4,1.3),[[q+12 for q in y] for y in c],[None,None,None,2,None,None,3,None,None,1,None,None,2,None,None,None],st,v=.42,g=.7,pan=-.9)
    return x.line(lambda m,v,d:pluck(m,v,d,.4),[(16*k+j,m,2) for k,m in enumerate((38,34,41,36,38,31,33,33)) for j in(0,3,8,11,14)],b=st,v=.5,g=1.1),128*st
@E('pluck4','Pluck and harp','Plucks')
def _():st=60/104/4;c=chords('52 59 64 67 71/48 55 64 67 71/55 59 62 67 74/50 57 62 66 69/52 59 64 67 71/57 60 64 67 72/48 55 64 67 71/47 54 59 62 66');return A().arp(pluck,c,[0,3,1,4,2,3,5,4,0,3,1,4,2,5,6,4],st,v=.38,pan=.4,g=.8).arp(harp,[[q+12 for q in y] for y in c],[0,None,1,None,2,None,3,None,4,None,3,None,2,None,1,None],st,v=.6,pan=.5,ring=1,g=1.1),128*st
@E('box','Music box','Plucks')
def _():st=.21;x=A().arp(musicbox,chords('60 64 67 72/57 60 64 69/65 69 72 77/55 59 62 67/64 67 71 76/57 60 64 69/62 65 69 74/55 59 65 67'),[0,2,3,2,1,2],st,v=.42,pan=.5,g=.85);return x.line(musicbox,[(0,84,2),(3,83,1),(4,84,1),(5,88,1),(6,81,3),(10,79,1),(11,81,1),(12,84,3),(15,81,3),(18,79,5),(24,83,2),(27,79,1),(28,83,1),(29,86,1),(30,84,4),(34,81,2),(36,77,3),(39,81,3),(42,83,3),(45,79,3)],b=st,v=.65,pan=.15),48*st
@E('kalimba','Kalimba','Plucks')
def _():st=.165;return A().arp(kalimba,chords('57 64 69 71 76/53 60 69 72 76/60 67 71 74 76/55 62 67 71 74'),[[0,3,None,2,4,None,1,3,5,None,2,4],[0,2,4,None,3,5,1,None,4,3,None,2]],st,v=.6,pan=.6),48*st*1.0
@E('guitar','Nylon guitar','Strings and mallets')
def _():st=.19;return A().arp(guitar,chords('45 52 59 60 64 67/43 50 59 62 64 67/41 53 57 60 64 67/40 52 56 59 64 68/45 52 60 64 67 71/50 57 60 65 69 72/43 50 59 62 65 69/40 52 56 62 64 71'),[0,2,3,4,5,4,3,2],st,v=.55,ring=1,pan=.25),64*st
@E('pizz','Pizzicato strings','Strings and mallets')
def _():st=.158;return A().arp(pizz,chords('48 55 60 64 67/45 57 60 64 69/50 57 62 65 69/43 55 59 62 67/52 55 60 64 67/53 57 60 65 69/50 57 62 65 72/43 55 59 65 67'),[[0,2,3,4,1,3,4,5],[0,3,2,4,None,3,5,None]],st,v=.6,pan=.6),64*st
@E('marimba','Marimba','Strings and mallets')
def _():st=.142;return A().arp(marimba,chords('48 55 60 63 67/44 56 60 63 68/46 53 58 62 65/43 55 58 62 67/48 55 60 63 67/51 58 63 67 70/44 51 60 63 67/43 55 59 62 65'),[0,3,2,4,3,1,4,2,0,3,4,2],st,v=.55,pan=.45),96*st
@E('duo','Piano and harp','Strings and mallets')
def _():
    st=.165;c=chords('41 48 55 57 60 64/43 50 55 59 62 64/45 52 55 59 60 67/36 48 55 59 62 67/41 48 55 57 60 64/40 52 55 59 62 67/38 50 53 57 60 65/43 50 55 60 62 65')
    return A().arp(piano,c,[0,1,2,3,4,5,4,3,2,3,4,3],st,v=.4,ring=1,pan=.35).arp(harp,[[q+12 for q in y[2:]] for y in c],[None,None,None,None,0,1,2,3,4,5,6,7],st,v=.5,ring=1,pan=.6,g=.9),96*st
@E('ep','Electric piano','Chords and drums')
def _():st=.17;return A().arp(ep,chords('43 55 58 62 65 69/48 55 58 60 64 67/41 53 57 60 64 67/46 53 57 62 65 69/45 55 60 63 67 70/38 54 57 60 65 69/43 53 58 62 65 69/43 55 59 62 65 68'),[0,1,2,3,4,5,4,2],st,v=.5,ring=1,pan=.3,sw=.14),64*st
@E('pad','Soft pad','Chords and drums')
def _():
    x=A()
    for k,c in enumerate(chords('41 53 57 60 64/45 52 55 60 64/38 50 57 60 65/46 53 58 62 65')):x.line(pad,[(k*3.2,m,3.3) for m in c],v=.6)
    return x,12.8
@E('drums','Drum groove','Chords and drums')
def _():
    b=60/94/4;x=A()
    for k in range(4):
        o=16*k;x.line(kick,[(o+j,0,1,v) for j,v in((0,1),(7,.7),(10,.9))+(((15,.6),) if k==3 else ())],b=b);x.line(snare,[(o+j,0,1,v) for j,v in((4,.95),(12,1))+(((9,.25),) if k%2 else ())],b=b)
        x.line(hat,[(o+j,1 if j==14 else 0,1,.8 if j%4==2 else .45) for j in range(0,16,2)]+[(o+13,0,1,.3)],b=b,pan=.3);x.line(rim,[(o+j,0,1,.6) for j in((3,11) if k%2 else (6,))],b=b,pan=-.35)
    return x,64*b
@E('single','Single notes, long gaps','Chords and drums')
def _():return A().line(piano,[(0,64,1.2),(3.5,71,1.2),(7,60,1.2),(7,67,1.2),(10.5,74,.5)],v=.6),14.0
if __name__=='__main__':
    M=pl.Meter(sr);man=json.load(open(OUT+'list.json')) if os.path.exists(OUT+'list.json') else {}
    for id,(name,grp,f) in R.items():
        if len(sys.argv)>1 and id not in sys.argv[1:]:continue
        x,L=f();n=int(round(L*sr));a=np.zeros((n,2))
        for t,ins,m,v,d,g,p in x.e:
            y=ins(m,v,d);th=(p+1)*np.pi/4;y=y*g*np.array([np.cos(th),np.sin(th)])*1.414;i=int(t*sr)%n
            while len(y):k=min(len(y),n-i);a[i:i+k]+=y[:k];y=y[k:];i=0                     # replié sur la boucle
        a=sosfilt(butter(1,28,'high',fs=sr,output='sos'),np.concatenate([a,a]),axis=0)[n:]
        g=10**((-19-M.integrated_loudness(np.concatenate([a,a])))/20);a*=min(g,.8/np.abs(a).max())
        k=int(PRE*sr);w=np.concatenate([a[-k:],a,a[:k]]);sf.write('/tmp/ex.wav',w,sr,subtype='PCM_24')
        subprocess.run(['ffmpeg','-y','-loglevel','error','-i','/tmp/ex.wav','-c:a','libmp3lame','-q:a','4','-map_metadata','-1','-id3v2_version','0',OUT+id+'.mp3'],check=True)
        man[id]=dict(name=name,group=grp,len=n);nt=np.abs(np.diff(a,axis=0)).max();print(id.ljust(9),'%.1f s'%L,'%.1f LUFS'%M.integrated_loudness(np.concatenate([a,a])),'crête %.2f'%np.abs(a).max(),'raccord %.3f / saut max %.3f'%(np.abs(a[0]-a[-1]).max(),nt),'%d Ko'%(os.path.getsize(OUT+id+'.mp3')//1024))
    json.dump({k:man[k] for k in R if k in man},open(OUT+'list.json','w'),indent=1)
