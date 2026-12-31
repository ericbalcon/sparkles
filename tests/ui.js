// Façade du plugin avec un faux hôte : node tests/ui.js
const {chromium}=require("playwright"),path=require("path");
(async()=>{const b=await chromium.launch(),pg=await b.newPage({viewport:{width:1180,height:700}});let bad=0;const ok=(c,t)=>{console.log((c?"ok    ":"FAIL  ")+t);if(!c)bad++;};
const errs=[];pg.on("pageerror",e=>errs.push(e.message));pg.on("console",m=>m.type()==="error"&&errs.push(m.text()));
await pg.addInitScript(()=>{const L={};window.sent=[];window.__JUCE__={backend:{addEventListener:(n,f)=>{(L[n]=L[n]||[]).push(f);},emitEvent:(n,o)=>window.sent.push([n,JSON.parse(JSON.stringify(o))])}};window.host=(n,o)=>(L[n]||[]).forEach(f=>f(o));window.AudioContext=window.webkitAudioContext=function(){throw new Error("Web Audio interdit");};});
await pg.goto("file://"+path.resolve("plugin/Resources/ui.html"));await pg.waitForTimeout(500);
const sent=()=>pg.evaluate(()=>window.sent.splice(0));
let s=await sent();ok(s.length===1&&s[0][0]==="hello","la page ne dit que hello : "+s.map(x=>x[0]));
const file=JSON.stringify({format:"diamondRain",version:1,presets:{"Ma pluie":{length:9,mix:.8}}});
await pg.evaluate(f=>host("restore",{values:{length:.5,mix:.25,tone:.9,space:.4,bypass:0,freeze:0},preset:"Ma pluie",dirty:true,zoom:85,presets:[f,"pas du json"]}),file);await pg.waitForTimeout(200);
s=await sent();ok(s.length===0,"restore ne renvoie rien : "+JSON.stringify(s).slice(0,120));
const t=await pg.evaluate(()=>document.body.innerText);ok(/Ma pluie/i.test(t)||await pg.evaluate(()=>[].some.call(document.querySelectorAll("select option:checked"),o=>/Ma pluie/.test(o.textContent))),"preset utilisateur retrouve");
ok(/25 %/.test(t),"Mix affiche 25 %");ok(await pg.evaluate(()=>document.getElementById("zoom").value)==="85","taille retrouvee");
// un bouton tourné
const k=await pg.evaluate(()=>{const e=[].find.call(document.querySelectorAll("[role=slider]"),x=>/Tone/.test(x.getAttribute("aria-label")||x.id||"")||/Tone/.test(x.parentNode.textContent));const r=e.getBoundingClientRect();return[r.left+r.width/2,r.top+r.height/2];});
await pg.mouse.move(k[0],k[1]);await pg.mouse.down();await pg.mouse.move(k[0],k[1]+40,{steps:5});await pg.mouse.up();s=await sent();
const g=s.filter(x=>x[0]==="gesture");ok(g.length===2&&g[0][1].on&&!g[1][1].on&&g[0][1].id==="tone"&&s.some(x=>x[0]==="param"&&x[1].id==="tone"&&x[1].t<.9),"geste encadre : "+s.map(x=>x[0]+":"+(x[1].id||"")).join(" "));
// automation de l'hôte
await pg.evaluate(()=>host("state",{values:{mix:.75}}));await pg.waitForTimeout(100);s=await sent();ok(!s.some(x=>x[0]==="param"),"automation sans echo");ok(/75 %/.test(await pg.evaluate(()=>document.body.innerText)),"automation affichee");
// chargement d'un preset d'usine
await pg.evaluate(()=>[].find.call(document.querySelectorAll("button"),b=>/next/i.test((b.getAttribute("aria-label")||"")+b.title)).click());await pg.waitForTimeout(100);s=await sent();
const on=s.filter(x=>x[0]==="gesture"&&x[1].on).length,offn=s.filter(x=>x[0]==="gesture"&&!x[1].on).length;ok(s.filter(x=>x[0]==="param").length>=20&&on===offn&&on>=23&&s.some(x=>x[0]==="preset"),"preset suivant : "+s.filter(x=>x[0]==="param").length+" reglages, gestes "+on+"/"+offn);
await pg.click("#bypass");s=await sent();ok(s.some(x=>x[1].id==="bypass"&&x[1].t===1),"bypass");await pg.click("#bypass");
await pg.evaluate(()=>{for(let i=0;i<40;i++)setTimeout(()=>host("st",{l:.2,r:.15,tail:.1,n:12,ev:[880,.3,-.4,1.2,1500,.2,.5,.8]}),i*33);});await pg.waitForTimeout(1200);await pg.screenshot({path:"out/plugin-ui.png"});
await sent();await pg.selectOption("#zoom","70");s=await sent();ok(s.some(x=>x[0]==="zoom"&&x[1].z===70),"taille de fenetre");
for(const z of [.7,.85,1,1.25]){await pg.setViewportSize({width:Math.floor(1180*z),height:Math.floor(700*z)});await pg.waitForTimeout(120);const r=await pg.evaluate(()=>{const r=document.querySelector(".rack").getBoundingClientRect();return[Math.round(r.width),Math.round(r.height),innerWidth,innerHeight];});ok(Math.abs(r[0]-r[2])<=1&&Math.abs(r[1]-r[3])<=2,"taille "+z+" : "+r);}
// import, export, suppression
await pg.evaluate(()=>host("importData",{data:JSON.stringify({format:"diamondRain",presets:{Nuit:{mix:.3}}})}));s=await sent();ok(s.filter(x=>x[0]==="presetSave").length===1&&s.find(x=>x[0]==="presetSave")[1].name==="Nuit","import enregistre un seul fichier");
await pg.evaluate(()=>[].find.call(document.querySelectorAll("button"),b=>b.textContent==="Export presets"&&b.offsetParent).click());s=await sent();ok(s.some(x=>x[0]==="exportPresets"&&/Nuit/.test(x[1].data)&&/Ma pluie/.test(x[1].data)),"export");
ok(!errs.length,"aucune erreur "+errs.join(" | "));await b.close();console.log(bad?"ECHEC":"TOUT EST BON");process.exit(bad?1:0);})();
