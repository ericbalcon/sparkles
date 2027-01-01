from an import *
from concurrent.futures import ThreadPoolExecutor
import itertools,threading
# note de piano seule, puis silence : la queue doit descendre sans rebond
def R(b,i,n,tag,env={},**k):
    o='/tmp/r2_%s.f32'%tag;subprocess.run(['./'+b,i,str(n),o]+['%s=%s'%q for q in k.items()],check=True,stderr=subprocess.DEVNULL,env={**os.environ,**env});return np.fromfile(o,'<f4').reshape(-1,2)
def job(n):
    t=n.replace(' ','_');out=[n]
    for b in('mold','mnew'):
        p={**F[n],'mix':1};e=R(b,'piano2.f32',12,t+b,**p);z=R(b,'piano2.f32',12,t+b,**{**p,'rain':0});g=lambda a:10*np.log10((a**2).mean()+1e-12)
        y=R(b,'piano1.f32',9,t+b,{'STOP':'3'},**p)[int(3.4*SR):int(7*SR)];on=onsets(y)
        y=(y**2).sum(1);h=480;E=10*np.log10(np.convolve(y[:len(y)//h*h].reshape(-1,h).mean(1),np.ones(3)/3,'valid')+1e-10);up=max(E[i+12]-E[i] for i in range(len(E)-12))
        out.append('pluie/queue %+5.1f dB, attaques %4.1f, rebond %4.1f dB'%(g(e-z)-g(z),on[1],up))
    return out
N=sys.argv[1:] or list(F)
with ThreadPoolExecutor(6) as x:
    for o in x.map(job,N):print('%-20s'%o[0],o[1],' -> ',o[2])
