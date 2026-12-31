// Assemble manual/out/index.html. PAGES=json (titre -> page) ajoute les numéros au sommaire imprimé.
const fs=require("fs"),C=require("./content.js"),src=fs.readFileSync("src/index.html","utf8");
const {FACTORY,GROUPS}=new Function(fs.readFileSync("src/presets.js","utf8")+";return{FACTORY,GROUPS}")();
const P=new Function(src.slice(src.indexOf("function lin(a,b)"),src.indexOf("var by={}"))+";return P")(),by={};P.forEach(p=>by[p.id]=p);
const EXL=JSON.parse(fs.readFileSync("src/examples/list.json")),pos=JSON.parse(fs.readFileSync("manual/img/pos.json")),ir=JSON.parse(fs.readFileSync("manual/img/ir.json")),PG=process.env.PAGES?JSON.parse(process.env.PAGES):{};
const nb=s=>s.replace(/ (?=%)/g,"\u00a0").replace(/(\d) (?=(?:s|ms|Hz|kHz|dB|oct)\b)/g,"$1\u00a0");
const V=(id,v)=>by[id].list?by[id].list[v]:by[id].f(v);
const range=p=>p.id==="gravity"?"Rise 100 to Fall 100":p.f(p.c.to(0))+" to "+p.f(p.c.to(1));
const knobs=(o,letters)=>`<div class=knobs>${Object.keys(o).map(id=>`<div class=k><h4>${by[id].name}</h4><p class=r>${range(by[id])}<span>default ${by[id].f(by[id].def)}</span></p><p>${o[id][0]}</p><p class=use>${o[id][1]}</p></div>`).join("")}</div>`;
const table=(h,rows)=>`<table class=stack><thead><tr>${h.map(x=>`<th>${x}</th>`).join("")}</tr></thead><tbody>${rows.map(r=>`<tr>${r.map((c,i)=>`<td data-l="${h[i]}">${i?c:`<b>${c}</b>`}</td>`).join("")}</tr>`).join("")}</tbody></table>`;
const fig=(f,alt,cap,cls="")=>`<figure class="${cls}"><img src="img/${f}.jpg" alt="${alt}">${cap?`<figcaption>${cap}</figcaption>`:""}</figure>`;
function curve(e){const W=240,H=92,n=115,x=i=>i/(n-1)*W,y=v=>H-2-Math.max(0,Math.min(1,(v+82)/54))*(H-10);let d=`M0 ${H}`;for(let i=0;i<n;i++)d+=`L${x(i).toFixed(1)} ${y(e[i]).toFixed(1)}`;return `<svg viewBox="0 0 ${W} ${H}" aria-hidden=true><path class=grid d="M52.6 0V${H}M105.2 0V${H}M157.9 0V${H}M210.5 0V${H}"/><path class=env d="${d}L${W} ${H}Z"/></svg>`;}
const spaces=`<div class=six>${C.spaces.map((s,i)=>`<div><h4>${s[0]}</h4>${curve(ir[i])}<p>${s[1]}</p><p class=use>${s[2]}</p></div>`).join("")}</div><p class=note>Curves measured on diamondRain: a short clap in each Space, Length at 2 s. One division is half a second.</p>`;
const patterns=`<div class=pats>${C.patterns.map(p=>`<div>${`<img src="img/p-${p[0]}.jpg" alt="diamondRain screen with the pattern ${p[1]}">`}<div><h4>${p[1]}</h4><p>${p[2]}</p></div></div>`).join("")}</div><p class=note>Screenshots with the same chords and the same settings. Only Pattern changes.</p>`;
const RAIN=["glint","pattern","rate","decay","density","height","gravity","facets","rain"];
function settings(o){const g=id=>id in o?o[id]:by[id].def,L=["space","length","tone","size","predelay","shimmer","shift","lowcut","drift","duck","rain","glint","pattern","rate","decay","density","height","gravity","facets","width","mix","level"],show=[];
 for(const id of L){if(g("rain")===0&&RAIN.includes(id)&&id!=="rain")continue;if(id==="shift"&&g("shimmer")===0)continue;
  if(["space","length","tone","mix","glint","pattern","rate","decay","height","shimmer","rain"].includes(id)||id==="shift"||Math.abs(g(id)-by[id].def)>1e-6)show.push(`<span>${by[id].name} <b>${V(id,g(id))}</b></span>`);}
 return show.join(" ");}
const SUB={"Sparkle":"bright rain","Arpeggios":"light touch, for harp, piano and plucks","Pure reverb":"no rain","Rhythm":"the reverb as a sequencer","Pads and drones":"slow and wide","Damaged":"broken and dirty","Start":"blank page"};
const presets=GROUPS.map(g=>`<div class=grp><h3>${g[0]} <small>${SUB[g[0]]}</small></h3><div class=ps>${g[1].map(n=>{const t=C.presets[n];if(!t)throw n;return `<article><h4>${n}</h4><p>${t[0]}</p><p class=use>${t[1]}</p><p class=set>${settings(FACTORY[n])}</p></article>`;}).join("")}</div></div>`).join("");
const marks=[["header",1],["scene",2],["vu",3],["reverb",4],["rain",5],["output",6],["bench",7]];
const mk=(k,n)=>{const p=pos[k];let x=p[0],y=p[1];if(k==="header")y+=p[3]/2;else if(k==="bench"){x+=p[2];y+=p[3]/2;}else{y+=k==="scene"||k==="vu"?1:-13.6;}return `<i style="left:${(x-(k==="header"||k==="bench"?1.2:-.6)).toFixed(1)}%;top:${y.toFixed(1)}%">${n}</i>`;};
const overview=`<figure class=num><div><img src="img/facade.jpg" alt="diamondRain panel with seven numbered areas">${marks.map(m=>mk(...m)).join("")}</div></figure>`;
const box=(x,y,w,t,s,c="")=>`<g class="${c}"><rect x="${x}" y="${y}" width="${w}" height="50" rx="4"/><text x="${x+w/2}" y="${y+(s?21:30)}">${t}</text>${s?`<text class=s x="${x+w/2}" y="${y+38}">${s}</text>`:""}</g>`;
const flow=`<div class=scroll><svg class=flow viewBox="0 0 980 268" role=img aria-label="Signal path: Low cut, Pre-delay, Space, then reverb and rain, Width, Duck, Wet level and Mix">
<defs><marker id=a viewBox="0 0 8 8" refX=7 refY=4 markerWidth=7 markerHeight=7 orient=auto><path d="M0 0L8 4L0 8z"/></marker></defs>
<path class=w d="M92 135H118M224 135H250M356 135H382M518 135H560M518 135H538V213H560M684 213H716M684 135H716M836 135H862M46 110V28H916V110"/>
<path class="w d" d="M622 110V84H450V108"/>
${box(0,110,92,"Your sound","","in")}${box(118,110,106,"Low cut","")}${box(250,110,106,"Pre-delay","")}${box(382,110,136,"Space","Length, Size, Drift","hot")}${box(560,110,124,"Shimmer","returns to Space")}${box(560,188,124,"Rain","6 knobs, 2 lists","hot")}
<g><rect x="716" y="110" width="120" height="128" rx="4"/><text x="776" y="152">Width</text><text x="776" y="178">Duck</text><text x="776" y="204">Wet level</text></g>
${box(862,110,108,"Mix","","hot")}<text class=l x="480" y="20">direct sound, unprocessed</text></svg></div>`;
const CH=[
["overview","At a glance",`<p class=lead>diamondRain is a reverb that listens to its own tail. It finds the strongest notes in it and lets them fall back as a rain of glints, tuned to what you play.</p>
<p>One unit does three jobs: a classic <b>reverb</b> with six very different spaces; a <b>shimmer</b>, where the tail is transposed and stacked; and a <b>rain</b>, whose glints can be glass, strings, water drops, a choir or pieces of the reverb itself.</p>
<h3>Signal path</h3>${flow}
<p>The thing to remember: the rain is born from the reverb tail. No reverb, no glints. And because it reads the notes present in the tail, it changes chords with you, slightly behind.</p>
<p class=box>diamondRain is a plug-in: AU and VST3 on macOS, VST3 on Windows. The same engine also runs in a browser page, described in its own chapter.</p>`],
["install","Installing the plug-in",`<h3>On a Mac</h3><p>macOS 10.13 or later, Intel or Apple Silicon.</p><ol class=steps>
<li>Unzip the download and open <code>diamondRain.pkg</code>. If macOS refuses to open it, right-click the file and choose Open. On macOS 15 or later, try once, then go to System Settings, Privacy &amp; Security, and click <b>Open Anyway</b>.</li>
<li>Follow the installer. It installs the Audio Unit and the VST3 for every user of the Mac.</li>
<li>Restart your music software. In Logic, diamondRain is under Audio Units, Eric Tripper. If it is missing, open the Plug-in Manager in Logic's settings, select diamondRain and click Reset &amp; Rescan Selection.</li></ol>
<h3>On Windows</h3><p>64-bit, Windows 10 or 11.</p><ol class=steps><li>Unzip the download.</li><li>Copy the <code>diamondRain.vst3</code> folder into <code>C:\\Program Files\\Common Files\\VST3</code>.</li><li>Rescan the plug-ins in your music software.</li></ol>
<h3>Updating</h3><p>Install the new version over the old one. Your projects and your presets stay as they are.</p>`],
["start","First sounds",`<ol class=steps>
<li><b>Put diamondRain on a track</b> that plays notes or chords: a guitar, an electric piano, a voice. Press play in your music software. It opens on the Cut glass preset, and glints appear on the screen.</li>
<li><b>Nothing to play yet? Click Play example.</b> Each preset comes with a loop that suits it: a harp, a piano, plucks. Change presets and the loop follows.</li>
<li><b>Change presets</b> with the ◀ ▶ arrows at the top. Listen to Vocal plate, Clockwork, Choir bloom and Broken tape in turn: they show how far the unit goes.</li>
<li><b>Turn Rain</b> in the Output module. At 0 % only the reverb is left; at 100 % the glints move to the front.</li>
<li><b>Change Glint</b> while it plays. The timbre of the glints changes, not the harmony they follow.</li>
<li><b>Drag on the screen.</b> Upwards, the glints climb; to the right, they multiply.</li>
<li><b>Click Freeze the tail</b> on a chord you like, then play over it. Click again to let it go.</li>
<li><b>Keep what you like</b> with Save.</li></ol>`],
["daw","In your music software",`<p class=lead>diamondRain is an audio effect. It takes a mono or stereo track and gives back stereo.</p>
<h3>On a track or on a send?</h3>${table(["Where","How to set it"],[["Insert, on the track itself","Set the balance with Mix. Best for pads, drones and drums you want to transform."],["Send, on an auxiliary track","Set Mix to 100 % and dose with the send. Best when several tracks share one space."]])}
<h3>Automation</h3><p>Every knob, every list, Freeze and Bypass can be automated. Move a control while the software is writing automation and it is recorded; on playback, the panel follows. Good candidates: Freeze on the last chord of a section, Height during a build, Mix on a single word.</p>
<h3>Saving the project</h3><p>The project keeps every setting, the preset name and the window size. It plays back without opening the panel. A preset of your own is stored in full in the project, so it still sounds right on a computer that does not have the preset.</p>
<h3>Exporting</h3><p>diamondRain adds no delay to the track. The rain restarts from the same point whenever the software resets the effect, which most do before an export. Leave room for the tail at the end of the project: up to 30 s for the longest settings.</p>
<h3>Window size</h3><p>The <b>Size</b> list at the bottom of the panel offers 70, 85, 100 and 125 %. The first time, diamondRain picks the largest size up to 100 % that fits your screen.</p>`],
["panel","The panel",`${overview}${table(["No.","Area","What you do there"],[["1","Top bar","Choose, save and delete presets, undo, redo, compare with Bypass."],["2","Screen","See the glints, set Height and Rate by dragging."],["3","VU meters","Read the output level, left and right."],["4","Reverb","The space, its length, its colour and the shimmer."],["5","Rain","The timbre, pattern and behaviour of the glints."],["6","Output","Freeze the tail, set rain, width, mix and level."],["7","Examples, presets, size","Play a sound example, import or export your presets, choose the size of the window."]])}
<h3 class=pb>The top bar buttons</h3>${fig("entete","diamondRain top bar")}
${table(["Button","Effect"],[["◀ ▶","Previous or next preset, in the order of the list. After the last one you are back at the first."],["List","All presets, grouped by family. Yours are at the end, under Yours. “(edited)” means you have changed the preset."],["Save","Stores every setting under a name."],["Delete","Deletes one of your presets. It stays inactive on a factory preset."],["Undo, Redo","Steps back or forward, up to one hundred steps. A preset change can be undone too."],["Bypass","Lets only the direct sound through, for comparison. The reverb keeps running behind it."]])}`],
["knobs","Turning the knobs",`${table(["Gesture","Result"],[["Drag up or down","Raises or lowers the value."],["Drag with Shift held","Fine control, about six times more precise."],["Double-click","Returns the knob to its default value."],["Mouse wheel","Small steps. With Shift, very fine steps."],["Click the value","Type a number, then Enter. Esc cancels. A decimal comma or point both work."],["Arrows, Page Up, Page Down","Small and large steps on the selected knob."]])}
<p>In the Length field, type <b>inf</b> for an infinite reverb. Gravity snaps lightly to its centre, Still. To type it, enter a number from −100 to 100: positive for Fall, negative for Rise. For Height, enter octaves, from −2 to 3.</p>
`],
["reverb","Reverb",`${fig("reverb","Reverb module: two lists and eight knobs","","side")}<p class=lead>The place where the sound lands. Choose a Space first, set Length, then the colour with Tone and Low cut.</p>
<h3 class=c>Space</h3>${spaces}<p>You can change Space while it plays. The current tail ends in a very short fade.</p>
<h3>Shimmer pitch</h3><p>You only hear this choice when Shimmer is above 0 %. It is given in semitones.</p>${table(["Position","Interval","Result"],C.shift)}
<h3>The eight knobs</h3>${knobs(C.reverb)}`],
["rain","Rain",`${fig("rain","Rain module: two lists and six knobs","","side")}<p class=lead>The glints. Glint chooses their timbre, Pattern the order in which they arrive, and the six knobs how they behave. Their volume is next door: the Rain knob in the Output module.</p>
<h3 class=c>Glint</h3>${table(["Glint","Character","Register","Length of a glint"],C.glints)}
<h3>Pattern</h3>${patterns}
<p>The pattern does not follow the tempo of your project: set Rate by ear or type the value. For sixteenth notes, divide the tempo by 15; for eighth notes, by 30. At 120 BPM that gives 8 and 4.</p>
<h3>The six knobs</h3>${knobs(C.rain)}`],
["output","Output",`${fig("output","Output module: Freeze button and four knobs","","side")}<p class=lead>The last stage: freeze the tail, set the rain and mix.</p>
<h3>Freeze the tail</h3><p>One click, and the tail present at that moment holds forever, neither rising nor falling. Your playing no longer feeds the reverb, so you can improvise on top and stay dry. Glints keep falling on the frozen notes. A second click gives the tail its normal length back.</p>
<p><b>Freeze, or Length at Infinite?</b> Freeze captures a moment and closes the door. Infinite leaves the door open: every note adds to the mass.</p>
<h3 class=c>The four knobs</h3>${knobs(C.output)}
<p class=box>To sample the effect alone, set Mix to 100 %. To keep the direct sound at full level, stay below 50 %.</p>`],
["screen","The screen and the VU meters",`${fig("ecran","diamondRain screen during playback")}<p>Each glint is a line drawn at its pitch: lows at the bottom, highs at the top, from 200 Hz to 12 kHz. It appears on the right and moves left over six seconds. The brighter it is, the louder. The grey area at the foot of the screen shows the level of the reverb tail.</p>
<p>The screen is also a control. Drag up or down for Height, left or right for Rate. The counter below it, on the right, shows how many glints are ringing, 128 at most.</p>
${fig("vu","The two needle VU meters, fluorescent green backlight")}<p>The needles show the average output level, direct sound and effect together, left and right channels. Zero corresponds to −18 dBFS. A needle that touches the red for a moment is no fault: there is headroom left. If it stays pinned there, lower Wet level or the source.</p>`],
["presets","Factory presets",`<p class=lead>Fifty-eight starting points in seven families, set to similar levels. Under each name: what it is for, one thing to try, then its settings.</p>${presets}`],
["yours","Your presets",`${fig("save","Name this preset window","","side")}<h3>Saving</h3><p>Click Save, type a name of up to 40 characters and press Enter. Every setting on the panel is kept, Freeze included.</p>
<p>Factory names are refused, so the originals stay intact. If the name already exists among yours, diamondRain asks before replacing it.</p>
<h3>Deleting</h3><p>Choose your preset, click Delete and confirm. The current sound does not change: you can still save it under another name.</p>
<h3>Where they are</h3><p>Each preset is a small file in your Documents folder, in <code>TripperMusic/diamondRain/Presets</code>. Every project sees them. To back them up, copy that folder.</p>
<h3>Exporting and importing</h3><ul><li><b>Export presets</b> puts all your presets in a single file, to share or to move to another computer.</li><li><b>Import presets</b> reads such a file, or a single preset file, and adds it to your list. An imported preset replaces one of yours with the same name.</li></ul>
<p class=box>The files are the same in the plug-in and in the browser page: a sound made in one opens in the other.</p>`],
["examples","The sound examples",`<p class=lead>Twenty loops are built in, mostly arpeggios, so you can judge a preset before you have written a note. They play at the input of the effect, exactly like a track.</p>
${table(["Family","Loops"],Object.entries(Object.values(EXL).reduce((o,e)=>((o[e.group]=o[e.group]||[]).push(e.name),o),{})).map(([g,n])=>[g,n.join(". ")+"."]))}
<ul><li><b>Matched</b>, the first line of the list, picks the loop that suits each preset. Choose another line to keep one loop and compare presets on it.</li><li><b>Bypass</b> lets you hear the loop without the effect.</li><li>In the plug-in, the example is added to the track. It stops when you close the window and is never written to an offline export.</li></ul>
<p>The piano is the Salamander Grand Piano by Alexander Holm (CC BY 3.0), shortened and mixed for these loops.</p>`],
["bench","The browser version",`<p class=lead>The browser page has the same panel, the same engine and the same factory presets. Since there is no track to feed it, it adds Load a sound and a keyboard at the bottom.</p>${fig("banc","diamondRain examples and keyboard")}
<p>Your file stays on your device: it is not sent anywhere. Load it again on each visit.</p>
<p>Click Play example to start; the browser waits for a click before it opens the audio. Your presets are kept in the browser, on this device: clearing the browser data erases them, so export the ones that matter. The Export button appears when you open the page on claude.ai.</p><h3>The keyboard</h3><p>Fifteen notes, from C up to the D just over an octave higher. The white keys are A S D F G H J K L, the black keys W E T Y U O. The letters follow a US keyboard; on a French AZERTY keyboard, go by the letter shown on each on-screen key, because A and W are in different places.</p>
${table(["Shortcut","Effect"],[["A to L","Play, several notes at once."],["Cmd Z or Ctrl Z","Undo."],["Shift Cmd Z or Shift Ctrl Z","Redo."]])}`],
["recipes","Eight recipes",`<div class=rec>${C.recipes.map(r=>`<article><h3>${r[0]}</h3><p class=set><span>Start from <b>${r[1]}</b></span></p><ol>${r[2].map(x=>`<li>${x}</li>`).join("")}</ol></article>`).join("")}</div>`],
["help","Troubleshooting",table(["What happens","What to do"],C.trouble)],
["specs","Specifications",`${table(["Item","Value"],[["Type","Stereo spectral reverb, stereo in and out"],["Reverb","Six spaces, eight-line delay network, 0.3 to 30 s, then infinite"],["Shimmer","−12, +5, +7, +12 or +19 semitones, fed back into the reverb"],["Rain","Eight timbres, five patterns, 0.5 to 200 glints per second, 128 glints at once"],["Analysis","Notes in the tail between 90 Hz and 8 kHz"],["Direct sound","Unprocessed, no delay added by the effect"],["Protection","Limiter on the rain, soft limiter on the effect, safety control on the reverb loop"],["Controls","18 knobs, 4 lists, Freeze"],["Presets","58 factory presets, no set limit on your own"],["Sound examples","20 loops, from 8 to 18 s"],["VU meters","0 VU = −18 dBFS, 300 ms integration"],["Formats","macOS 10.13 or later, Intel and Apple Silicon: AU and VST3. Windows 10 and 11, 64-bit: VST3"],["Automation","All 23 settings and Bypass"],["Browser page","A recent browser with AudioWorklet and WebAssembly. Tested in Chromium; not yet in Safari."]])}
<h3>What this version does not do</h3><p>It does not receive MIDI and does not follow the tempo of the project.</p>`]];
const logo='<svg class=logo viewBox="0 0 32 32" aria-hidden=true><rect width=32 height=32 rx=8 fill="#141517"/><g fill=none stroke="#EEEEEB" stroke-width=2.4 stroke-linecap=round><path d="M7 16h2.5M12 11v10M16 7v18M20 12v8M24.5 16H25"/></g></svg>';
const html=`<!DOCTYPE html><html lang=en><head><meta charset=utf-8><title>diamondRain manual</title>
<meta name="claude:search" content="English user manual of diamondRain, the spectral reverb by Eric Tripper: panel, controls, factory presets, recipes, troubleshooting and specifications. Dark page in the style of the black metal unit, with screenshots of the panel and the screen. Also a guide to a shimmer reverb with tuned glints.">
<meta name=viewport content="width=device-width,initial-scale=1">
<link rel=stylesheet href="https://fonts.googleapis.com/css2?family=Barlow:wght@400;600&family=Michroma&family=Saira+Semi+Condensed:wght@600&display=swap">
<style>${fs.readFileSync("manual/style.css","utf8")}</style></head><body>
<header class=cover><div class=w1><div class=brand>${logo}<h1>diamondRain</h1></div><p class=sub>User manual</p><img class=hero src="img/facade.jpg" alt="diamondRain panel during playback"><p class=by>Spectral reverb by Eric Tripper. Version 1.1, AU and VST3.</p></div></header>
<nav class=scroll aria-label=Chapters>${CH.map(c=>`<a href="#${c[0]}">${c[1]}</a>`).join("")}</nav>
<div class=toc><h2>Contents</h2>${CH.map(c=>`<p><a href="#${c[0]}">${c[1]}</a><i></i><span>${PG[c[0]]||""}</span></p>`).join("")}</div>
<main>${CH.map(c=>`<section id=${c[0]}><h2>${c[1]}</h2>${c[2]}</section>`).join("\n")}</main></body></html>`;
fs.mkdirSync("manual/out/img",{recursive:true});for(const f of fs.readdirSync("manual/img"))if(f.endsWith(".jpg"))fs.copyFileSync("manual/img/"+f,"manual/out/img/"+f);
// espaces insécables, hors balises, styles et URL
const out=html.replace(/<style>[\s\S]*?<\/style>|<[^>]+>|[^<]+/g,m=>m[0]==="<"?m:nb(m));
fs.writeFileSync("manual/out/index.html",out);module.exports=CH.map(c=>[c[0],c[1]]);console.log("ok",out.length);
