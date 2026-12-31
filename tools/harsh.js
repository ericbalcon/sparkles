// Défauts audibles de l'effet seul : énergie hors des notes jouées, rugosité (battements 25-160 Hz), secousses.
const {run,FACTORY,sr}=require("./presets.js");
const CH=[[45,60,64,71],[41,57,60,67],[48,55,64,71],[43,59,62,69]];
const pcs=[...new Set(CH.flat().flatMap(m=>[m,m+12,m+19.02]).map(m=>((m%12)+12)%12))];
function fft(re,im){const n=re.length;for(let i=1,j=0;i<n;i++){let b=n>>1;for(;j&b;b>>=1)j^=b;j^=b;if(i<j){[re[i],re[j]]=[re[j],re[i]];}}
 for(let s=2;s<=n;s<<=1)for(let k=0;k<s/2;k++){const a=-2*Math.PI*k/s,c=Math.cos(a),d=Math.sin(a);for(let i=k;i<n;i+=s){const q=i+s/2,x=re[q]*c-im[q]*d,y=re[q]*d+im[q]*c;re[q]=re[i]-x;im[q]=im[i]-y;re[i]+=x;im[i]+=y;}}}
function harsh(a){const n=16384;let inn=0,out=0,hi=0,all=0;
 for(let p=sr;p+n<16*sr;p+=n){const re=new Float64Array(n),im=new Float64Array(n);for(let i=0;i<n;i++)re[i]=a[p+i]*(.5-.5*Math.cos(2*Math.PI*i/n));fft(re,im);
  for(let k=70;k<n/2;k++){const f=k*sr/n,e=re[k]**2+im[k]**2;all+=e;if(f>5000)hi+=e;if(f<400)continue;const m=69+12*Math.log2(f/440),c=((m%12)+12)%12;let d=9;for(const q of pcs){const x=Math.abs(c-q);d=Math.min(d,x,12-x);}(d<.3?inn+=e:out+=e);}}
 // enveloppe redressée, spectre de modulation
 const D=48,env=[];let l=0;for(let i=0;i<a.length;i++){l+=(Math.abs(a[i])-l)*.05;if(i%D===0)env.push(l);}const N=8192,re=new Float64Array(N),im=new Float64Array(N);const mn=env.slice(2000,2000+N).reduce((x,y)=>x+y)/N;
 for(let i=0;i<N;i++)re[i]=(env[2000+i]/mn-1)*(.5-.5*Math.cos(2*Math.PI*i/N));fft(re,im);let r=0;for(let k=1;k<N/2;k++){const f=k*(sr/D)/N;if(f>25&&f<160)r+=re[k]**2+im[k]**2;}
 return{faux:100*out/(inn+out),aigu:100*hi/all,rugueux:Math.sqrt(r)/N*100*2};}
module.exports=harsh;
if(require.main===module){const X=process.argv[2]?JSON.parse(process.argv[2]):null;for(const k of X?["Shattered"]:Object.keys(FACTORY)){const h=harsh(run(Object.assign({},FACTORY[k],X||{},{mix:1,duck:0})).out);console.log(k.padEnd(16),"hors notes",h.faux.toFixed(1)+"%","aigu",h.aigu.toFixed(1)+"%","rugosité",h.rugueux.toFixed(1));}}
