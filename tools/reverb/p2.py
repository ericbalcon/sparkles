from an import *
L=lambda y:10*np.log10((y**2).mean()+1e-20)
print('-- shimmer, coupé à 5 s')
for src in('harp1.f32','piano2.f32'):
  for sp,T in((3,2.4),(4,4),(5,8)):
    R=[]
    for sh in(0,.3,.6,1):
      x=run('pure',src,14,{'STOP':'5'},space=sp,length=T,mix=1,shimmer=sh);m=x.mean(1)
      R.append((sh,round(L(m[:5*SR]),1),round(L(m[6*SR:7*SR]),1),round(L(m[12*SR:13*SR]),1),'att %.1f'%onsets(x[:5*SR])[1]))
    print(src,sp,R)
x=run('pure','harp1.f32',60,length=30,shimmer=1,mix=1,space=5);print('infini+shimmer 60s',[round(L(x[t*SR:(t+2)*SR]),1) for t in(5,15,30,45,57)],'crête',abs(x).max())
x=run('pure','harp1.f32',60,length=12,shimmer=1,mix=1,space=5);print('12 s+shimmer 60s',[round(L(x[t*SR:(t+2)*SR]),1) for t in(5,15,30,45,57)],'crête',abs(x).max())
