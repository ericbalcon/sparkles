// Niveau de chaque preset d'usine sur la même boucle, avec le vrai moteur WebAssembly.
const fs=require("fs");const FACTORY=new Function(fs.readFileSync(process.env.PRESETS||"src/presets.js","utf8")+";return FACTORY")();
const ids="length tone size predelay shimmer rate decay density height gravity facets rain width mix freeze level lowcut drift duck space glint pattern shift".split(" "),def=[5,.6,1,10,.25,14,1.2,.4,.5,0,.25,.6,1,.25,0,0,70,.15,0,0,0,0,3];
const mod=new WebAssembly.Module(fs.readFileSync(process.env.WASM||"out/diamond.wasm")),sr=48000,N=sr*20,src=new Float32Array(N),ch=[[45,60,64,71],[41,57,60,67],[48,55,64,71],[43,59,62,69]];
for(let k=0;k<48;k++){const f=440*2**((ch[(k/9|0)%4][k%4]+(k%9>3?12:0)-69)/12),s=k*sr/3|0;for(let i=0;i<sr*1.4&&s+i<N;i++){const t=i/sr,w=6.28318*f*t;src[s+i]+=.2*Math.exp(-5*t)*(1-Math.exp(-900*t))*(Math.sin(w)+.5*Math.exp(-6*t)*Math.sin(2*w)+.3*Math.exp(-14*t)*Math.sin(3*w));}}
const db=(a,i,j)=>{let s=0;const n=j-i;for(;i<j;i++)s+=a[i]*a[i];return 10*Math.log10(s/n+1e-12)};
function run(o,src0=src){const x=new WebAssembly.Instance(mod,{env:{js_sin:Math.sin,js_cos:Math.cos,js_pow:Math.pow}}).exports;x.__wasm_call_ctors();x.init(sr);ids.slice(0,+process.env.NP||99).forEach((n,i)=>x.setp(i,n in o?o[n]:def[i]));
 const b=[0,1,2,3].map(i=>new Float32Array(x.memory.buffer,x.bufptr(i),128)),out=new Float32Array(N);let act=0;const t=process.hrtime.bigint();for(let i=0;i+128<=N;i+=128){b[0].set(src0.subarray(i,i+128));b[1].set(src0.subarray(i,i+128));x.run(128);out.set(b[2],i);act=Math.max(act,x.active());}
 return{out,act,cpu:Number(process.hrtime.bigint()-t)/1e9/20*100,n:x.evcount()};}
module.exports={run,FACTORY,db,sr,N};

// ---- empreinte du son de l'effet seul : timbre (1/3 d'octave), rythme (spectre de modulation), queue
function print(a){const n=4096,B=24,sp=[...Array(B)].map(()=>[]);const w=new Float64Array(n).map((_,i)=>.5-.5*Math.cos(6.28318*i/n));
 for(let p=sr;p+n<15*sr;p+=2048){const re=new Float64Array(n),im=new Float64Array(n);for(let i=0;i<n;i++)re[i]=a[p+i]*w[i];fft(re,im);
  for(let b=0;b<B;b++){const lo=Math.max(1,Math.round(63*2**(b/3)/(sr/n))),hi=Math.max(lo+1,Math.round(63*2**((b+1)/3)/(sr/n)));let e=0;for(let i=lo;i<hi;i++)e+=re[i]**2+im[i]**2;sp[b].push(e+1e-9);}}
 const mean=sp.map(v=>v.reduce((x,y)=>x+y)/v.length),tot=mean.reduce((x,y)=>x+y);const tim=mean.map(v=>Math.max(-50,10*Math.log10(v/tot)));
 const flux=sp.map((v,b)=>{let s=0;for(let i=1;i<v.length;i++)s+=Math.abs(10*Math.log10(v[i]/v[i-1]));return s/v.length;});   // agitation par bande
 const tail=[16.5,17.5,19].map(t=>Math.max(-70,db(a,t*sr|0,(t+.4)*sr|0)-db(a,sr,15*sr)));return{tim,flux,tail};}
function fft(re,im){const n=re.length;for(let i=1,j=0;i<n;i++){let b=n>>1;for(;j&b;b>>=1)j^=b;j^=b;if(i<j){[re[i],re[j]]=[re[j],re[i]];}}
 for(let s=2;s<=n;s<<=1)for(let i=0;i<n;i+=s)for(let k=0;k<s/2;k++){const a=-6.28318530718*k/s,c=Math.cos(a),d=Math.sin(a),p=i+k,q=p+s/2,x=re[q]*c-im[q]*d,y=re[q]*d+im[q]*c;re[q]=re[p]-x;im[q]=im[p]-y;re[p]+=x;im[p]+=y;}}
const rm=(x,y)=>Math.sqrt(x.reduce((s,v,i)=>s+(v-y[i])**2,0)/x.length);
const dist=(x,y)=>Math.hypot(rm(x.tim,y.tim),rm(x.flux,y.flux)*3,rm(x.tail,y.tail)*.35);
if(process.argv[2]==="trim"){ // cale l'effet seul de chaque preset vers -20,5 dBFS (reverbs pures : -22)
 let t=fs.readFileSync("src/presets.js","utf8");for(const k in FACTORY){if(k==="Init")continue;const o=FACTORY[k];let m=db(run(Object.assign({},o,{mix:1,duck:0})).out,sr,16*sr);let l=Math.max(-14,Math.min(6,Math.round(((o.level||0)+(o.rain===0?-22:-20.5)-m)*2)/2));
  for(;l>-14;l--){let p=0;for(const v of run(Object.assign({},o,{level:l})).out)p=Math.max(p,Math.abs(v));if(p<.92)break;}
  t=t.replace(new RegExp('("'+k+'":\\{)([^}]*)\\}'),(_,a,b)=>a+(b.split(",").filter(x=>x&&!x.startsWith("level:")).concat(l?["level:"+l]:[])).join(",")+"}");}
 fs.writeFileSync("src/presets.js",t);}
else if(require.main===module){console.log("source",db(src,0,16*sr).toFixed(1));const pr={};
 for(const k in FACTORY){const r=run(FACTORY[k]),w=run(Object.assign({},FACTORY[k],{mix:1}));let p=0,bad=0;for(const v of r.out){p=Math.max(p,Math.abs(v));if(v!==v)bad=1;}pr[k]=print(w.out);
  const cen=pr[k].tim.reduce((a,v,b)=>[a[0]+10**(v/10)*b,a[1]+10**(v/10)],[0,0]);
  console.log(k.padEnd(16),"sortie",db(r.out,sr,16*sr).toFixed(1),"effet",db(w.out,sr,16*sr).toFixed(1),"crête",p.toFixed(2),"cpu",r.cpu.toFixed(1)+"%","centre",Math.round(63*2**(cen[0]/cen[1]/3))+" Hz","agitation",(pr[k].flux.reduce((a,b)=>a+b)/24).toFixed(1),"queue",pr[k].tail[1].toFixed(0),bad?"NaN!":"");}
 const K=Object.keys(pr);let all=[];for(let i=0;i<K.length;i++)for(let j=i+1;j<K.length;j++)all.push([dist(pr[K[i]],pr[K[j]]),K[i],K[j]]);all.sort((a,b)=>a[0]-b[0]);
 console.log("écart moyen",(all.reduce((s,v)=>s+v[0],0)/all.length).toFixed(1),"| plus proches :",all.slice(0,+process.env.PAIRS||8).map(v=>v[0].toFixed(1)+" "+v[1]+"/"+v[2]).join("; "));}
