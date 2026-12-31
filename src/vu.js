// Vumètres stéréo de BeatKaos, mécanique reprise telle quelle ; rétroéclairage passé en vert fluo.
// Attend : $(id), clamp(x,a,b), scale (taille affichée / 392 px). VU.frame([[rmsG],[rmsD]]).
/* the pair of VU meters of Eric's reference photo. All coordinates were measured on the photo (1 unit = 1/10 of its pixel):
   the arc has its own centre, the needle turns on a pivot higher up. 0 VU = -18 dBFS, 300 ms ballistics. */
var VU=(function(){var W=392,H=127.4,K=127.4/1076,OX=-20,OY=-16,DX=1584,CX=852,CY=1335,R=943,PX=852,PY=1012,rad=Math.PI/180,last=performance.now(),face=null,glass=null,key='',c=$('vuL'),V=[-24,-24];
 var DB=[-60,-20,-10,-7,-5,-3,-2,-1,0,1,2,3,5],AN=[-39.5,-36.7,-27.8,-20.5,-11.6,-3.5,4.2,11.8,18.7,25.2,32,37.7,40];
 function ang(db){if(db<=-60)return AN[0];for(var i=1;i<DB.length;i++)if(db<=DB[i])return AN[i-1]+(AN[i]-AN[i-1])*(i===1?clamp((db+24)/4,0,1):(db-DB[i-1])/(DB[i]-DB[i-1]));return AN[AN.length-1];}
 function pt(a,r){return[CX+Math.sin(a*rad)*r,CY-Math.cos(a*rad)*r];}
 function rr(g,x,y,w,h,r){g.beginPath();g.moveTo(x+r,y);g.arcTo(x+w,y,x+w,y+h,r);g.arcTo(x+w,y+h,x,y+h,r);g.arcTo(x,y+h,x,y,r);g.arcTo(x,y,x+w,y,r);g.closePath();}
 function lin(g,x0,y0,x1,y1,st){var q=g.createLinearGradient(x0,y0,x1,y1);st.forEach(function(v){q.addColorStop(v[0],v[1]);});return q;}
 function radi(g,x,y,r0,r1,st){var q=g.createRadialGradient(x,y,r0,x,y,r1);st.forEach(function(v){q.addColorStop(v[0],v[1]);});return q;}
 function poly(g,p,f){g.fillStyle=f;g.beginPath();p.forEach(function(v,i){if(i)g.lineTo(v[0],v[1]);else g.moveTo(v[0],v[1]);});g.closePath();g.fill();}
 function sheet(d){var k=document.createElement('canvas');k.width=Math.round(W*d);k.height=Math.round(H*d);var g=k.getContext('2d');g.scale(d*K,d*K);g.translate(-OX,-OY);return{c:k,g:g};}
 function tick(g,a,r0,r1,w,col){var p=pt(a,r0),z=pt(a,r1);g.strokeStyle=col;g.lineWidth=w;g.beginPath();g.moveTo(p[0],p[1]);g.lineTo(z[0],z[1]);g.stroke();}
 function dial(g,lab){
  var X0=lab==='R'?83:45,X1=lab==='R'?1641:1605;
  /* recess: dark bronze walls between the frame and the dial */
  g.fillStyle='#0a0703';g.fillRect(X0,60,X1-X0,950);
  poly(g,[[X0,60],[X1,60],[1560,142],[125,142]],lin(g,0,60,0,142,[[0,'#0d0a05'],[.55,'#0b0602'],[.8,'#123f10'],[1,'#2a7d1c']]));
  poly(g,[[X0,60],[125,142],[125,960],[X0,1010]],lin(g,0,60,0,1010,[[0,'#0c0903'],[.42,'#1a1209'],[.53,'#1f5a18'],[.63,'#1c130a'],[1,'#17100a']]));
  poly(g,[[X1,60],[1560,142],[1560,960],[X1,1010]],lin(g,0,60,0,1010,[[0,'#0a0804'],[.42,'#17100a'],[.53,'#1f5a18'],[.64,'#1c130a'],[1,'#1c130a']]));
  poly(g,[[X0,1010],[125,958],[1560,958],[X1,1010]],lin(g,X0,0,X1,0,[[0,'#3f9a2c'],[.06,'#12330d'],[.2,'#0f0b07'],[.5,'#0a0a0c'],[.85,'#1c140b'],[.95,'#1f5a18'],[1,'#4bb035']]));
  g.lineWidth=5;g.strokeStyle=lin(g,0,60,0,1010,[[0,'#1d4a16'],[.3,'#10290c'],[.53,'#4fc436'],[.72,'#1f5a18'],[.97,'#48b532'],[1,'#8dff66']]);rr(g,X0+2,62,X1-X0-4,947,26);g.stroke();
  /* lit dial */
  g.save();rr(g,125,140,1435,820,70);g.clip();
  g.fillStyle='#2fae1c';g.fillRect(125,140,1435,820);
  g.save();g.translate(800,560);g.scale(1,.72);g.fillStyle=radi(g,0,0,20,850,[[0,'#d2ff8f'],[.3,'#9dff4d'],[.6,'#5ff52a'],[.82,'#35c41c'],[1,'#1c8412']]);g.fillRect(-900,-900,1900,1900);g.restore();
  g.fillStyle=lin(g,0,140,0,330,[[0,'rgba(10,80,8,.8)'],[.16,'rgba(40,170,24,.45)'],[.5,'rgba(120,255,70,.22)'],[1,'rgba(120,255,70,0)']]);g.fillRect(125,140,1435,190);
  g.fillStyle=lin(g,0,700,0,960,[[0,'rgba(6,50,6,0)'],[.7,'rgba(6,50,6,.3)'],[1,'rgba(4,36,4,.55)']]);g.fillRect(125,700,1435,260);
  g.fillStyle=lin(g,125,0,330,0,[[0,'rgba(4,44,4,.55)'],[.2,'rgba(10,80,8,.26)'],[1,'rgba(10,80,8,0)']]);g.fillRect(125,140,205,820);
  g.fillStyle=lin(g,1560,0,1230,0,[[0,'rgba(4,40,4,.6)'],[.14,'rgba(10,80,8,.34)'],[1,'rgba(10,80,8,0)']]);g.fillRect(1230,140,330,820);g.fillStyle=radi(g,1560,960,60,620,[[0,'rgba(4,44,4,.45)'],[1,'rgba(4,44,4,0)']]);g.fillRect(900,340,660,620);
  g.restore();g.lineWidth=5;g.strokeStyle='rgba(16,10,5,.8)';rr(g,125,140,1435,820,70);g.stroke();
  /* printed scale */
  var ink='#041a04',red='#c4000c',f='"Barlow Semi Condensed","Saira Semi Condensed","Arial Narrow",sans-serif',q=Math.PI/2;
  g.lineWidth=9;g.strokeStyle=ink;g.beginPath();g.arc(CX,CY,R,-37.7*rad-q,18.7*rad-q);g.stroke();
  g.lineWidth=36;g.strokeStyle=red;g.beginPath();g.arc(CX,CY,R-6,18.7*rad-q,37.9*rad-q);g.stroke();
  AN.slice(1,12).forEach(function(a,i){tick(g,a,i>7?R+6:R,R+72,i>7?6:9,i>7?'#a80010':ink);});
  [-32.9,-24.3,-7.6,.2,8.1,15.3].forEach(function(a){tick(g,a,R,R+30,7,ink);});[28.5,35.1].forEach(function(a){tick(g,a,R+6,R+34,6,'#a80010');});
  [-32,-19.7,-7.1,4.4,18.2].forEach(function(a){tick(g,a,R,R-38,7,ink);});[-13.6,-1.5,11.6].forEach(function(a){tick(g,a,R,R-26,6,ink);});
  g.textAlign='center';g.textBaseline='middle';
  g.font='600 86px '+f;[['-20',225,482],['-10',350,397],['-7',487,340],['-5',632,297],['-3',778,285],['-2',918,283],['-1',1058,299],['0',1186,324]].forEach(function(t){g.fillStyle=ink;g.fillText(t[0],t[1],t[2]);});
  g.fillStyle='#a80010';[['+1',1310,372],['+2',1413,429],['+3',1474,512]].forEach(function(t){g.fillText(t[0],t[1],t[2]);});
  g.fillStyle='#0b330a';g.font='600 62px '+f;[['20',375,604],['40',560,517],['60',742,472],['80',922,472],['100',1130,514]].forEach(function(t){g.fillText(t[0],t[1],t[2]);});
  g.fillStyle=ink;g.font='600 90px '+f;g.fillText('VU',828,650);g.font='600 56px '+f;g.fillStyle='#0b330a';g.fillText('OUTPUT LEVEL',828,732);g.font='600 76px '+f;g.fillStyle=ink;g.fillText(lab,832,812);
 }
 function shine(g){                             /* in front of the needle: hub cover, lamp reflections */
  g.fillStyle=lin(g,0,888,0,960,[[0,'#15100b'],[.35,'#2a2013'],[.7,'#4a3a20'],[1,'#1a140d']]);g.beginPath();g.arc(843,1108,220,-Math.PI/2-.82,-Math.PI/2+.82);g.closePath();g.fill();
  g.lineWidth=6;g.strokeStyle='#0e0a07';g.beginPath();g.arc(843,1108,218,-Math.PI/2-.8,-Math.PI/2+.8);g.stroke();
  g.fillStyle=lin(g,630,0,1056,0,[[0,'#07080a'],[.25,'#232a33'],[.5,'#58646f'],[.75,'#232a33'],[1,'#07080a']]);g.beginPath();g.moveTo(632,992);g.quadraticCurveTo(700,944,843,942);g.quadraticCurveTo(986,944,1054,992);g.closePath();g.fill();
  g.fillStyle='#eaffdc';[222,1438].forEach(function(x){g.save();g.shadowColor='rgba(120,255,70,.95)';g.shadowBlur=8;rr(g,x-29,110,58,14,5);g.fill();g.restore();});
  g.fillStyle=radi(g,242,253,4,34,[[0,'#f4ffec'],[.55,'rgba(225,255,205,.9)'],[1,'rgba(200,255,170,0)']]);g.fillRect(200,210,84,86);g.fillStyle=radi(g,1322,250,2,30,[[0,'rgba(200,255,175,.5)'],[.6,'rgba(190,255,160,.35)'],[1,'rgba(190,255,160,0)']]);g.fillRect(1285,212,76,76);
 }
 function draw(d){
  var s=sheet(d),g=s.g;rr(g,-18,-14,3308,1070,44);g.fillStyle=lin(g,0,-14,0,1056,[[0,'#1c211e'],[.03,'#050706'],[.94,'#030504'],[1,'#141816']]);g.fill();
  g.lineWidth=5;g.strokeStyle='rgba(150,170,150,.22)';rr(g,-12,-9,3296,1060,40);g.stroke();g.fillStyle=lin(g,1608,0,1664,0,[[0,'#04070d'],[.5,'#101a2b'],[1,'#04070d']]);g.fillRect(1608,30,56,1000);
  dial(g,'L');g.save();g.translate(DX,0);dial(g,'R');g.restore();face=s.c;
  s=sheet(d);shine(s.g);s.g.translate(DX,0);shine(s.g);glass=s.c;
 }
 return{val:V,reset:function(){key='';},frame:function(lv){var now=performance.now(),dt=Math.min(.1,(now-last)/1000),d=Math.max(1,Math.min(4,(window.devicePixelRatio||1)*scale));last=now;
  if(key!==d.toFixed(2)){key=d.toFixed(2);draw(d);c.width=face.width;c.height=face.height;}
  var g=c.getContext('2d');g.setTransform(1,0,0,1,0,0);g.drawImage(face,0,0);
  for(var i=0;i<2;i++){var vu=Math.max(-24,20*Math.log10(lv[i][0]+1e-6)+18);V[i]+=(Math.min(5,vu)-V[i])*(1-Math.exp(-dt/.3));
   var t=pt(ang(VU.hold===undefined?V[i]:VU.hold),R+65),dx=(t[0]-PX),dy=(t[1]-PY);g.setTransform(d*K,0,0,d*K,(i*DX-OX)*d*K,-OY*d*K);
   g.lineCap='round';g.strokeStyle='rgba(4,50,4,.32)';g.lineWidth=10;g.beginPath();g.moveTo(PX+22+dx*.08,PY+4+dy*.08);g.lineTo(PX+20+dx,PY+12+dy);g.stroke();
   g.strokeStyle='#071007';g.lineWidth=9.5;g.beginPath();g.moveTo(PX+dx*.08,PY+dy*.08);g.lineTo(PX+dx,PY+dy);g.stroke();}
  g.setTransform(1,0,0,1,0,0);g.drawImage(glass,0,0);}};})();
