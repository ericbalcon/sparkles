from an import *
OUT='/mnt/project-files/diamondRain/reverb-pure';os.makedirs(OUT,exist_ok=True)
def scene(src,name,play,L):
    d0=np.fromfile(src+'.f32','<f4').reshape(-1,2).copy();d0[:384]*=(.5-.5*np.cos(np.linspace(0,np.pi,384)))[:,None];src='/tmp/'+src;d0.astype('<f4').tofile(src+'.f32');a=int(play*SR);P=[];t=0
    for lab,tail,P0 in [('brut',.5,None)]+L:
        n=play+tail;d=np.resize(d0,(int(n*SR),2)).copy();d[a:a+2400]*=np.linspace(1,0,2400)[:,None];d[a+2400:]=0;y=d
        if P0:
            e=run('pure',src+'.f32',n,{'STOP':str(play)},mix=1,**P0);g=10**((10*np.log10((d[:a]**2).mean())-9-10*np.log10((e[:a]**2).mean()))/20)
            j=abs(np.diff(e[:,0],3));m=np.convolve(j,np.ones(480)/480,'same')+1e-7;jd=abs(np.diff(d[:,0],3));md=np.convolve(jd,np.ones(480)/480,'same')+1e-7
            y=d[:len(e)]+e*g;f=int(1.2*SR);y[-f:]*=(np.linspace(1,0,f)**2)[:,None]
            print('  attaques effet %.1f, brut %.1f ; pics isolés %.0f (brut %.0f) ; gain %.1f'%(onsets(e[:a])[1],onsets(d[:a])[1],(j/m).max(),(jd/md).max(),20*np.log10(g)))
        print('%d:%04.1f'%(t//60,t%60),lab);P+=[y,np.zeros((int(.6*SR),2))];t+=len(y)/SR+.6
    y=np.concatenate(P);y*=.8/abs(y).max();y.astype('<f4').tofile('/tmp/y.f32')
    subprocess.run(['ffmpeg','-loglevel','error','-y','-f','f32le','-ar','48000','-ac','2','-i','/tmp/y.f32','-b:a','256k',OUT+'/'+name+'.mp3'],check=True)
scene('harp1','diamondRain-harpe-espaces',8.2,[
 ('Chamber',1.8,dict(space=1,length=1.3)),('Hall',3,dict(space=3,length=2.8)),
 ('Hall + shimmer',4,dict(space=3,length=3.6,shimmer=.6)),('Cathedral + shimmer',6.5,dict(space=5,length=8,shimmer=.75,distance=.7))])
scene('piano2','diamondRain-piano-espaces',8.45,[
 ('Studio',1.3,dict(space=0,length=.6)),('Plate',2.8,dict(space=2,length=2.4,tone=.7)),
 ('Church',4,dict(space=4,length=4)),('Plate + shimmer',4,dict(space=2,length=4,shimmer=.65))])
