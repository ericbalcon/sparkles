// Page navigateur : exemples sonores, presets, clavier. node tests/page.js (après tools/build.sh)
const {chromium}=require("playwright"),http=require("http"),fs=require("fs");
(async()=>{const srv=http.createServer((q,r)=>{r.setHeader("content-type","text/html");r.end(fs.readFileSync("out/index.html"))}).listen(8123);
const b=await chromium.launch({args:["--autoplay-policy=no-user-gesture-required"]}),pg=await b.newPage({viewport:{width:1212,height:830}});let bad=0;const ok=(c,t)=>{console.log((c?"ok    ":"FAIL  ")+t);if(!c)bad++;},errs=[];pg.on("pageerror",e=>errs.push(e.message));
await pg.goto("http://localhost:8123/");await pg.waitForTimeout(500);
const rms=()=>pg.evaluate(async()=>{const d=window.__dr,a=d.ctx.createAnalyser();a.fftSize=32768;d.out.connect(a);await new Promise(r=>setTimeout(r,800));const f=new Float32Array(32768);a.getFloatTimeDomainData(f);let s=0;for(const v of f)s+=v*v;return 10*Math.log10(s/f.length+1e-12)});
const label=()=>pg.evaluate(()=>document.querySelector("#source option").textContent);
ok(await label()==="Matched: Harp, rolling","exemple du preset : "+await label());
await pg.click("#play");await pg.waitForTimeout(2500);let v=await rms();ok(v>-35&&v<-10,"Play example "+v.toFixed(1)+" dB");await pg.waitForTimeout(3000);await pg.screenshot({path:"out/page.png"});
await pg.selectOption("#preset","f:Piano by the window");ok(await label()==="Matched: Piano, flowing","l'exemple suit le preset : "+await label());await pg.waitForTimeout(500);v=await rms();ok(v>-35,"il joue "+v.toFixed(1)+" dB");
const all=await pg.evaluate(()=>[...document.querySelectorAll("#source optgroup option")].map(o=>o.value));ok(all.length>=20,all.length+" exemples");
let low=[];for(const s of all){await pg.selectOption("#source",s);await pg.waitForTimeout(250);const x=await rms();if(!(x>-45))low.push(s+" "+x.toFixed(0));}ok(!low.length,"tous s'entendent "+low);
await pg.selectOption("#preset","f:Studio B");await pg.click("#play");await pg.waitForTimeout(2500);v=await rms();ok(v<-60,"Stop "+v.toFixed(0)+" dB");ok(await pg.textContent("#msg")==="","message vide");
const n=await pg.evaluate(()=>document.querySelectorAll("#preset option").length);ok(n===58,n+" presets");
await pg.evaluate(()=>{const e=t=>dispatchEvent(new KeyboardEvent(t,{key:"d",code:"KeyD",bubbles:true}));document.activeElement.blur();document.body.dispatchEvent(new KeyboardEvent("keydown",{key:"d",code:"KeyD",bubbles:true}));});await pg.waitForTimeout(200);v=await rms();ok(v>-45,"clavier "+v.toFixed(0)+" dB");
for(const w of[1212,900,720,390]){await pg.setViewportSize({width:w,height:900});await pg.waitForTimeout(150);const s=await pg.evaluate(()=>document.documentElement.scrollWidth);ok(s<=w,"largeur "+w+" : "+s);}
await pg.screenshot({path:"out/page390.png",fullPage:true});ok(!errs.length,"aucune erreur "+errs);await b.close();srv.close();console.log(bad?"ECHEC":"TOUT EST BON");process.exit(bad?1:0);})();
