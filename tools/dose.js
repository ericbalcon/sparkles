// Dose le Mix d'un preset sur SON exemple (table DEMO) : effet N dB sous le son sec. node tools/dose.js [écrire]
// Eric trouve vite qu'il y a « trop d'effet » : -11 dB pour les presets musicaux, -8 pour les textures. Les presets de la 1.0 gardent 3 dB d'effet de plus.
const fs=require("fs"),cp=require("child_process"),{run,sr,N}=require("./presets.js");
const {FACTORY,GROUPS,DEMO}=new Function(fs.readFileSync("src/presets.js","utf8")+";return{FACTORY,GROUPS,DEMO}")();
const OLD=["Cut glass","Dark hall","Vocal plate","Garage spring","Tight room","Water cave","Radio dust","Broken tape","Shattered","Clockwork","Climbing harp","Falling bells","Machine pulse","Choir bloom","Breath","Temple","Sub ritual","Organ fifths","Classic shimmer","Reverse memory","Frozen lake","Init"];
const T={Sparkle:-11,Arpeggios:-11,"Pure reverb":-10,Rhythm:-8.5,"Pads and drones":-8.5,Damaged:-8},C={};
const ex=id=>C[id]||(C[id]=(()=>{const b=cp.execFileSync("ffmpeg",["-loglevel","error","-stream_loop","3","-i","src/examples/"+id+".mp3","-ac","1","-ar",String(sr),"-f","f32le","-t","20","-"],{maxBuffer:1e9});const a=new Float32Array(N);a.set(new Float32Array(b.buffer,b.byteOffset,Math.min(N,b.length>>2)));return a;})());
let t=fs.readFileSync("src/presets.js","utf8");const e=(a,f)=>{let s=0;for(let i=sr*2;i<N-200;i++)s+=f(a,i)**2;return 10*Math.log10(s/(N-sr*2)+1e-12);};
for(const[g,L]of GROUPS)for(const k of L){const s=ex(DEMO[k]),o=FACTORY[k],dry=e(s,(a,i)=>a[i]);const rel=m=>e(run({...o,mix:m},s).out,(a,i)=>a[i]-s[i]*Math.min(1,2-2*m))-dry;let m=o.mix||.4,d=rel(m);
 if(k!=="Init"){const tg=T[g]+(OLD.includes(k)?3:0),pk=m=>{let p=0;for(const v of run({...o,mix:m},s).out)p=Math.max(p,Math.abs(v));return p;};m=Math.min(m,.45);d=rel(m);for(let q=0;q<3;q++){m=Math.max(.05,Math.min(.5,m*10**((tg-d)/20)));d=rel(m);}while(pk(m)>.93&&m>.08)m*=.93;m=Math.round(m*100)/100;d=rel(m);t=t.replace(new RegExp('("'+k+'":\\{[^}]*)mix:[^,}]*'),(_,a)=>a+"mix:"+m);}
 const out=run({...o,mix:m},s).out;let p=0;for(const v of out)p=Math.max(p,Math.abs(v));console.log((OLD.includes(k)?"  ":"* ")+k.padEnd(20),DEMO[k].padEnd(9),"mix",(m*100).toFixed(0).padStart(3)+" %","effet",d.toFixed(1),"dB / sec","crête",p.toFixed(2));}
if(process.argv[2])fs.writeFileSync("src/presets.js",t);
