// Page de la façade pour le plugin : même source que le navigateur, sans WebAssembly, polices embarquées, pont natif.
const fs=require("fs"),r=f=>fs.readFileSync(f,"utf8"),b64=f=>fs.readFileSync(f).toString("base64");let p=r("src/index.html");
const put=(k,v)=>{if(!p.includes(k))throw new Error("absent : "+k);p=p.replace(k,()=>v);};
put("/*@@METAL@@*/",b64("src/assets/metal.jpg"));put("/*@@VU@@*/",r("src/vu.js"));put("/*@@PRESETS@@*/",r("src/presets.js"));put("/*@@WASM@@*/","");put("/*@@EXLIST@@*/",JSON.stringify(JSON.parse(r("src/examples/list.json"))));put("/*@@EXDATA@@*/","{}");put("/*@@WORKLET@@*/","");put("/*@@BRIDGE@@*/",r("src/bridge.js"));
const F=[["Michroma",400,"michroma-400"],["Barlow Semi Condensed",600,"barlowsemicondensed-600"],["Saira Semi Condensed",500,"sairasemicondensed-500"],["Saira Semi Condensed",600,"sairasemicondensed-600"],["Saira Semi Condensed",700,"sairasemicondensed-700"]];
p=p.replace(/<link rel="stylesheet" href="https:\/\/fonts[^>]*>/,()=>"<style>"+F.map(f=>`@font-face{font-family:"${f[0]}";font-weight:${f[1]};src:url(data:font/woff2;base64,${b64("src/assets/fonts/"+f[2]+".woff2")}) format("woff2")}`).join("\n")+"</style>");
p=p.replace(/<meta name="claude:search"[^>]*>\n?/,"").replace(/^@media\(max-width.*\n/gm,"");
put("</style>\n</head>",r("src/plugin.css")+"</style>\n<script>"+r("src/errors.js")+"</script>\n</head>");
// tout en ASCII : aucune WebView ne peut se tromper d'encodage
p=p.split(/(<script[\s\S]*?<\/script>|<style[\s\S]*?<\/style>)/).map(s=>s.startsWith("<script")?s.replace(/[^\x00-\x7f]/g,c=>"\\u"+c.charCodeAt(0).toString(16).padStart(4,"0")):s.startsWith("<style")?s.replace(/[^\x00-\x7f]/g,"?"):s.replace(/[^\x00-\x7f]/g,c=>"&#"+c.charCodeAt(0)+";")).join("");
const bad=[/color-mix\(/,/:has\(/,/@container/,/\.at\(/,/structuredClone/,/\?\?/,/\?\.[a-zA-Z(\[]/,/aspect-ratio/,/\binset:/,/\b(alert|confirm|prompt)\(/,/https?:\/\/(?!www\.w3\.org)/];
const code=p.replace(/base64,[A-Za-z0-9+\/=]+/g,"");for(const b of bad)if(b.test(code))throw new Error("interdit pour un vieux WebKit : "+b+" "+code.match(b).index+" "+code.substr(code.match(b).index-40,90));
for(const m of code.matchAll(/([^{}]+)\{([^{}]*)\}/g))if(/(^|;)gap:/.test(m[2])&&!/grid/.test(m[2]))throw new Error("gap flex : "+m[1]);
fs.mkdirSync("plugin/Resources",{recursive:true});fs.writeFileSync("plugin/Resources/ui.html",p);console.log("plugin/Resources/ui.html",p.length);
