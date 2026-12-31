// Captures d'écran du manuel, prises sur la vraie page. Usage : node manual/capture.js (depuis la racine)
const {chromium}=require("/opt/node-tools/node_modules/playwright");const http=require("http"),fs=require("fs");
(async()=>{const srv=http.createServer((q,r)=>{r.setHeader("content-type","text/html");r.end(fs.readFileSync("out/index.html"))}).listen(8123);
const b=await chromium.launch({args:["--autoplay-policy=no-user-gesture-required"]});console.log(b.version());
const pg=await b.newPage({viewport:{width:1212,height:900},deviceScaleFactor:2});pg.setDefaultTimeout(5000);pg.on("pageerror",e=>console.log("ERR",e.message));
await pg.goto("http://localhost:8123/");await pg.waitForTimeout(900);
const shot=(n,c)=>pg.screenshot({path:"manual/img/"+n+".jpg",type:"jpeg",quality:86,clip:c});
const box=async s=>{const r=await pg.locator(s).first().boundingBox();return r};
const pad=(r,p)=>({x:r.x-p,y:r.y-p,width:r.width+2*p,height:r.height+2*p});
const type=async(i,v)=>{await pg.evaluate(([i,v])=>{const k=document.getElementById("k-"+i);const el=k.parentNode.querySelector("button.val");el.click();const n=k.parentNode.querySelector("input.val");n.value=v;n.blur();},[i,String(v)]);};
// ordre des flèches = ordre du menu
const seq=[];for(let i=0;i<58;i++){seq.push(await pg.evaluate(()=>document.getElementById("preset").value.slice(2)));await pg.click("#next");}
const menu=await pg.evaluate(()=>[...document.querySelectorAll("#preset option")].map(o=>o.value.slice(2)));console.log("flèches = menu",JSON.stringify(seq)===JSON.stringify(menu),"retour",await pg.evaluate(()=>document.getElementById("preset").value));
await pg.reload();await pg.waitForTimeout(700);
await pg.click("#play");await pg.waitForTimeout(6600);
await shot("banc",pad(await box(".bench"),4));
// la façade du plugin : mêmes règles que src/plugin.css et mêmes boutons que src/bridge.js
await pg.addStyleTag({content:fs.readFileSync("src/plugin.css","utf8")+"body{padding:0}.rack{left:16px;top:16px}"});
await pg.evaluate(()=>{const B=document.getElementById("play").parentNode;for(const t of["Import presets","Export presets"]){const b=document.createElement("button");b.textContent=t;B.appendChild(b);}const z=document.createElement("select");z.id="zoom";z.innerHTML="<option>Size 100 %</option>";B.appendChild(z);});
await pg.waitForTimeout(400);await shot("facade",await box(".rack"));await shot("bas",pad(await box(".bench .bar"),4));
const R=await box(".rack"),pos={};for(const[k,s]of Object.entries({header:"header .bar",scene:".top .well",vu:"#vub",reverb:"#g0",rain:"#g1",output:"#g2",bench:".bench .bar"})){const r=await box(s);pos[k]=[(r.x-R.x)/R.width*100,(r.y-R.y)/R.height*100,r.width/R.width*100,r.height/R.height*100].map(v=>+v.toFixed(2));}
fs.writeFileSync("manual/img/pos.json",JSON.stringify(pos));
// chaque bouton, à sa valeur par défaut (Cut glass = réglages par défaut)
for(const id of await pg.evaluate(()=>[...document.querySelectorAll(".knob canvas")].map(c=>c.id.slice(2)))){const r=await pg.locator("#k-"+id).boundingBox();await shot("k-"+id,pad(r,1));}
await shot("vu",pad(await box("#vub"),6));
await shot("reverb",await box("section:nth-of-type(1)"));await shot("rain",await box("section:nth-of-type(2)"));await shot("output",await box("section:nth-of-type(3)"));
await shot("entete",pad(await box("header"),4));await shot("ecran",await box(".top .well"));
await pg.click("#save");await pg.fill("#pname","My rain");await pg.waitForTimeout(200);await shot("save",pad(await box("#box"),8));await pg.click("#no");
// les cinq motifs, même son, mêmes réglages
await pg.evaluate(()=>{const s=document.getElementById("source");s.value="piano2";s.dispatchEvent(new Event("change"));});await pg.selectOption("#k-glint","2");await type("rate",7);await type("density",45);await type("decay",.6);await type("height",.5);
for(const[i,n]of["scatter","pulse","clusters","climb","fall"].entries()){await pg.selectOption("#k-pattern",String(i));await pg.waitForTimeout(6800);await shot("p-"+n,await box(".top .well"));}
await b.close();srv.close();})().catch(e=>{console.log(e);process.exit(1)});
