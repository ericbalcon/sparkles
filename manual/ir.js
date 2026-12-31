// Réponse mesurée des six Space à un claquement : niveau (dB) par tranches de 20 ms. Écrit manual/img/ir.json
const {run}=require("../tools/presets.js");const fs=require("fs");
const ids="length tone size predelay shimmer rate decay density height gravity facets rain width mix freeze level lowcut drift duck space glint pattern shift".split(" "),def=[2,.6,1,0,0,14,1.2,.4,.5,0,.25,0,1,1,0,0,20,0,0,0,0,0,3];
const mod=new WebAssembly.Module(fs.readFileSync("out/diamond.wasm")),sr=48000,out=[];
for(let s=0;s<6;s++){const x=new WebAssembly.Instance(mod,{env:{js_sin:Math.sin,js_cos:Math.cos,js_pow:Math.pow}}).exports;x.__wasm_call_ctors();x.init(sr);ids.forEach((n,i)=>x.setp(i,n==="space"?s:def[i]));
 const b=[0,1,2].map(i=>new Float32Array(x.memory.buffer,x.bufptr(i),128)),e=[];let a=0,c=0;let seed=1;
 for(let i=-sr/2;i<sr*2.4;i+=128){for(let k=0;k<128;k++){const t=i+k;seed=(seed*1103515245+12345)%2147483648;b[0][k]=b[1][k]=t>=0&&t<240?(seed/1073741824-1)*.8:0;}x.run(128);if(i<0)continue;for(const v of b[2]){a+=v*v;if(++c===960){e.push(+(10*Math.log10(a/c+1e-9)).toFixed(1));a=c=0;}}}
 out.push(e);}
fs.writeFileSync("manual/img/ir.json",JSON.stringify(out));console.log(out.map(e=>e.filter((_,i)=>i%8==0).join(" ")).join("\n"));
