from an import *
from scipy.signal import butter,sosfiltfilt
NM='Studio Chamber Plate Hall Church Cathedral'.split();LEN=[.5,1.1,2.2,2.4,4,8]
for s,n in enumerate(NM):
    T=LEN[s];P=dict(space=s,mix=1,length=T);x=run('pure','-',T*1.3+.5,**P);d=ned(x[:,0]);k=np.argmax(d>.9)*10
    def rt(lo,hi):
        y=sosfiltfilt(butter(3,[lo,hi],'band',fs=SR,output='sos'),x[:,0]);E=np.cumsum(y[::-1]**2)[::-1];E=10*np.log10(E/E[0]+1e-12);a,b=np.argmax(E<-5),np.argmax(E<-25);return (b-a)/SR*3
    c=np.corrcoef(x[int(.1*SR):,0],x[int(.1*SR):,1])[0,1]
    # régularité : modes saillants dans la queue (spectre fin / spectre lissé)
    a=int((.25*T+.1)*SR);S=abs(np.fft.rfft(x[a:a+int(.5*SR),0]*np.hanning(int(.5*SR))))**2;f=np.arange(len(S))*2;m=(f>300)&(f<6000);L=np.convolve(S,np.ones(61)/61,'same');cr=10*np.log10((S[m]/L[m]).max())
    print('%-9s >0,9 à %3d ms  densité %s  RT 125/500/2k/6k %s  corr %.2f  E %.1f dB  mode max %.1f dB'%(n,k,np.round(d[[2,5,10,20]],2),[round(rt(a,b),2) for a,b in((90,180),(350,700),(1400,2800),(4500,8000))],c,10*np.log10((x**2).sum()/2),cr))
