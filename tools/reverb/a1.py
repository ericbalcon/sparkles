from an import *
B=sys.argv[1]
for s,n in enumerate('Hall Plate Room Spring Bloom Tape'.split()):
    x=run(B,'-',1.5,space=s,mix=1,rain=0,shimmer=0,length=3,tone=1,predelay=0,drift=0)[:,0]
    d=ned(x);k=np.argmax(d>.9) if (d>.9).any() else -1;print('%-7s densité à 20/50/100/200/400 ms'%n,*(round(float(d[i]),2) for i in(2,5,10,20,40)),' >0,9 à',k*10,'ms')
for n in ['Cut glass','Harp garden','Climbing harp','Marimba river','Kalimba rain','Concert hall']:
    for src in('harp1','piano2'):
        p={**F[n],'mix':1};r=[onsets(run(B,src+'.f32',12,**{**p,**q})) for q in({},{'rain':0})]
        e=run(B,src+'.f32',12,**p);z=run(B,src+'.f32',12,**{**p,'rain':0});g=lambda a:10*np.log10((a**2).mean()+1e-12)
        print('%-15s %-7s attaques/s avec pluie %.1f (%.1f) sans %.1f (%.1f)  | pluie %.1f dB  queue %.1f dB'%(n,src,*r[0],*r[1],g(e-z),g(z)))
