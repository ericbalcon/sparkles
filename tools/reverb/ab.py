from an import *
OUT='/root/rv/out';os.makedirs(OUT,exist_ok=True)
def scene(src,pre,name,play,tail,new={}):
    n=play+tail;env={'STOP':str(play)};d=np.fromfile(src+'.f32','<f4').reshape(-1,2);d=np.resize(d,(int(n*SR),2)).copy();a=int(play*SR);d[a:a+2400]*=np.linspace(1,0,2400)[:,None];d[a+2400:]=0
    ref=10*np.log10((d[:a]**2).mean());P=[d]
    for b in('mold','mnew'):
        e=run(b,src+'.f32',n,env,**{**F[pre],**(new if b=='mnew' else {}),'mix':1});z=10*np.log10((e[:a]**2).mean());g=10**((ref-10.5-z)/20);P.append(d+e[:len(d)]*g)
        L=(e*g)[:a];k=run(b,src+'.f32',n,env,**{**F[pre],'mix':1,'rain':0});print(name,pre,b,'gain effet %.1f dB'%(20*np.log10(g)),'attaques effet %.1f (queue seule %.1f)'%(onsets(e[:a])[1],onsets(k[:a])[1]))
    f=int(.5*SR);gap=np.zeros((int(.9*SR),2));Q=[]
    for i,x in enumerate(P):
        x=x.copy()
        if i==0:x=x[:a+int(.4*SR)]
        else:x[-f:]*=np.linspace(1,0,f)[:,None]
        Q+=[x,gap]
    t=0
    for i,x in enumerate(Q):
        if i%2==0:print('   ',['brut','avant','après'][i//2],'%.1f s'%t)
        t+=len(x)/SR
    y=np.concatenate(Q[:-1]);y*=.8/abs(y).max();y.astype('<f4').tofile('/tmp/y.f32');print('  durée %.1f'%t)
    subprocess.run(['ffmpeg','-loglevel','error','-y','-f','f32le','-ar','48000','-ac','2','-i','/tmp/y.f32','-b:a','256k',OUT+'/'+name+'.mp3'],check=True)
scene('harp1','Harp garden','diamondRain-harpe-avant-apres',8.2,4)
scene('piano2','Cut glass','diamondRain-piano-avant-apres',8.45,4,{'rain':.9})
