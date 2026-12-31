// ---------------------------------------------------------------- pont vers le plugin (absent de la version navigateur)
// Le son vient du moteur natif. UI -> natif : hello, param{id,t}, gesture{id,on}, preset{name,dirty}, presetSave{name,values}, presetDelete{name}, exportPresets{data}, importPresets, zoom{z}, example{id} (vide = stop), uiError{m}
// natif -> UI : restore{values,preset,dirty,presets[texte des fichiers],zoom}, state{values}, st{l,r,tail,n,ev}, importData{data}
(function(){
  var B=window.__JUCE__.backend,ready=false,quiet=false,inG=false,open={},saved={},emit=function(n,o){B.emitEvent(n,o||{});};
  var begin0=begin,end0=end,ui0=ui;
  boot=function(){return Promise.resolve();};on=function(){};off=function(){};idle="Send some sound through diamondRain, or press Play example";
  // exemples : joués par le moteur natif, à l'entrée de l'effet
  startSrc=function(){playing=example();emit("example",{id:playing});};stopSrc=function(){emit("example",{id:""});};$("source").removeChild($("source").querySelector("[value=file]"));
  sendP=function(id,v){
    if(quiet||!ready)return;
    if(inG&&!open[id]){open[id]=1;emit("gesture",{id:id,on:true});}
    if(!inG)emit("gesture",{id:id,on:true});   // preset, undo : un geste complet par réglage
    emit("param",{id:id,t:by[id].c.from(v)});
    if(!inG)emit("gesture",{id:id,on:false});
  };
  begin=function(){if(before===null)inG=true;begin0();};
  end=function(){if(inG){inG=false;for(var k in open)emit("gesture",{id:k,on:false});open={};}end0();};
  ui=function(){ui0();if(ready&&!quiet)emit("preset",{name:cur,dirty:dirty});};
  applyByp=function(){if(ready&&!quiet)emit("param",{id:"bypass",t:byp?1:0});};
  // bibliothèque : un fichier par preset sur le disque, seules les différences partent
  store=function(){var k,j;for(k in user){j=JSON.stringify(user[k]);if(saved[k]!==j){saved[k]=j;emit("presetSave",{name:k,values:j});}}for(k in saved)if(!Object.prototype.hasOwnProperty.call(user,k)){delete saved[k];emit("presetDelete",{name:k});}};
  function values(o){quiet=true;for(var k in o){if(k==="bypass"){byp=o[k]>.5;$("bypass").setAttribute("aria-pressed",String(byp));}else if(by[k]&&!open[k])set(k,by[k].c.to(o[k]));}quiet=false;}
  B.addEventListener("restore",function(m){
    var k;quiet=true;user={};saved={};m.presets.forEach(function(t){try{var o=JSON.parse(t).presets,n;for(n in o){user[n]={};P.forEach(function(q){var x=o[n][q.id];user[n][q.id]=typeof x==="number"&&isFinite(x)?x:q.def;});saved[n]=JSON.stringify(user[n]);}}catch(e){}});
    cur=m.preset;dirty=!!m.dirty;if(!FACTORY[cur]&&!Object.prototype.hasOwnProperty.call(user,cur)){cur="Cut glass";dirty=true;}
    before=null;undo=[];redo=[];values(m.values);quiet=true;ui0();quiet=false;$("zoom").value=String(m.zoom);ready=true;
  });
  B.addEventListener("state",function(m){values(m.values);});
  B.addEventListener("st",function(m){lvIn=[[m.l],[m.r]];meter={tail:m.tail,n:m.n};for(var i=0;i+3<m.ev.length;i+=4)drop([m.ev[i],m.ev[i+1],m.ev[i+2],m.ev[i+3]]);
    if(!running&&(drops.length||m.tail>1e-4||m.l>1e-4||m.r>1e-4)){running=true;requestAnimationFrame(frame);}});
  // import et export par les fenêtres du système
  function button(t,fn){var b=document.createElement("button");b.textContent=t;b.onclick=fn;$("play").parentNode.appendChild(b);return b;}
  button("Import presets",function(){emit("importPresets");});
  button("Export presets",function(){if(!Object.keys(user).length){say("Save a preset first, then export.");return;}emit("exportPresets",{data:JSON.stringify({format:"diamondRain",version:1,presets:user},null,1)});});
  B.addEventListener("importData",function(m){try{importText(m.data);}catch(e){say("That file is not a diamondRain preset file.");}});
  B.addEventListener("note",function(m){say(m.text);});
  var z=document.createElement("select");z.id="zoom";z.setAttribute("aria-label","Window size");["70","85","100","125"].forEach(function(v){var o=document.createElement("option");o.value=v;o.textContent="Size "+v+" %";z.appendChild(o);});z.value="100";z.onchange=function(){emit("zoom",{z:+z.value});};$("play").parentNode.appendChild(z);
  // la fenêtre peut naître à la taille zéro : on recale à chaque image
  var rack=document.querySelector(".rack"),lw=0;(function fit(){var w=window.innerWidth;if(w>50&&w!==lw){lw=w;rack.style.transform=rack.style.webkitTransform="scale("+w/1180+")";size();}requestAnimationFrame(fit);})();
  start=function(){emit("hello");};
})();
