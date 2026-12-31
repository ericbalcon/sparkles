// Page web + PDF : deux passes, la première pour connaître la page de chaque chapitre. node manual/pdf.js
const {chromium}=require("/opt/node-tools/node_modules/playwright");const {execFileSync:x}=require("child_process"),fs=require("fs"),OUT=process.cwd()+"/manual/out/";
const PDF="manual/out/diamondRain-manual.pdf";const plain=s=>s.replace(/\s+/g," ").trim();
(async()=>{const b=await chromium.launch();const pg=await b.newPage();let pages={};
for(let i=0;i<2;i++){x("node",["manual/build.js"],{env:Object.assign({},process.env,{PAGES:JSON.stringify(pages)})});await pg.goto("file://"+OUT+"index.html");await pg.evaluate(()=>document.fonts.ready);await pg.pdf({path:PDF,preferCSSPageSize:true,printBackground:true,outline:true,tagged:true});
 const T=x("pdftotext",["-layout",PDF,"-"]).toString().split("\f"),CH=await pg.evaluate(()=>[...document.querySelectorAll("main section")].map(s=>[s.id,s.querySelector("h2").textContent]));
 const now={};let from=2;for(const[id,t]of CH){for(let p=from;p<T.length;p++)if(T[p].split("\n").some(l=>plain(l)===plain(t))){now[id]=p+1;from=p;break;}if(!now[id])console.log("introuvable",t);}
 if(i)console.log("stable",JSON.stringify(now)===JSON.stringify(pages),T.length-1,"pages");pages=now;}
console.log(pages);
if(process.argv[2]!=="pdf")for(const w of[1200,390]){const q=await b.newPage({viewport:{width:w,height:900}});await q.goto("file://"+OUT+"index.html");await q.waitForTimeout(400);console.log(w,await q.evaluate(()=>[document.documentElement.scrollWidth,document.documentElement.scrollHeight,[...document.images].filter(i=>!i.naturalWidth).length]));await q.screenshot({path:"/tmp/w"+w+".jpg",type:"jpeg",fullPage:true});}
await b.close();})().catch(e=>{console.log(e);process.exit(1)});
