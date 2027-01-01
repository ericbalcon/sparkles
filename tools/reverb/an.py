import numpy as np,subprocess,sys,json,re
from scipy.signal import stft
SR=48000
SRC=open('/home/user/sparkles/src/presets.js').read()
import os
F=json.loads(subprocess.check_output(['node','-e','const fs=require("fs");const {FACTORY}=new Function(fs.readFileSync("/home/user/sparkles/src/presets.js","utf8")+";return{FACTORY}")();console.log(JSON.stringify(FACTORY))']))
def run(b,inp,secs,env={},**k):
    o='/tmp/rv_%d.f32'%os.getpid();subprocess.run(['./'+b,inp,str(secs),o]+['%s=%s'%q for q in k.items()],check=True,stderr=subprocess.DEVNULL,env={**os.environ,**env});return np.fromfile(o,'<f4').reshape(-1,2)
def ned(x):           # densité d'échos d'Abel et Huang : 1 = diffusion complète
    w=int(.02*SR);win=np.hanning(w);win/=win.sum();r=[]
    for t in range(0,int(.6*SR),int(.01*SR)):
        y=x[t:t+w];s=np.sqrt((win*y*y).sum());r.append((win*(abs(y)>s)).sum()/.3173 if s>1e-9 else 0)
    return np.array(r)
def onsets(x,th=6.):        # attaques distinctes : hausse brusque d'énergie dans une bande
    m=x.mean(1);f,t,S=stft(m,SR,nperseg=1024,noverlap=768);P=abs(S)**2;ed=np.geomspace(150,12000,25);B=np.array([P[(f>=a)&(f<b)].sum(0)+1e-13 for a,b in zip(ed,ed[1:])]);L=10*np.log10(B)
    ref=L.max();rise=L[:,6:]-L[:,:-6];ok=(rise>th)&(L[:,6:]>ref-38);n=0;last=-99
    fl=(np.where(ok,rise-th,0)).sum(0)
    for i in range(1,len(fl)-1):
        if fl[i]>4 and fl[i]>=fl[i-1] and fl[i]>fl[i+1] and i-last>9:n+=1;last=i
    return n/(len(m)/SR),fl.mean()
