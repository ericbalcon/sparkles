// Listes : space 0 Hall 1 Plate 2 Room 3 Spring 4 Bloom 5 Tape | glint 0 Glass 1 Bell 2 String 3 Air 4 Fragment 5 Water 6 Dust 7 Choir
//          pattern 0 Scatter 1 Pulse 2 Clusters 3 Climb 4 Fall | shift 0 -12 1 +5 2 +7 3 +12 4 +19. height 1 = +3 octaves.
var FACTORY={
 "Cut glass":{level:-0.5},
 "Dark hall":{length:8,tone:0.16,size:1.7,predelay:35,shimmer:0,rain:0,drift:.2,lowcut:45,mix:.45,level:1.5},
 "Vocal plate":{space:1,length:2.4,tone:0.95,predelay:70,shimmer:0,rain:0,duck:.65,lowcut:260,drift:.1,mix:.4,level:0.5},
 "Garage spring":{space:3,length:3.2,tone:0.4,shimmer:0,rain:0,lowcut:160,drift:.05,predelay:0,mix:.42,size:1.1,level:-3.5},
 "Tight room":{space:2,length:.55,tone:.6,size:.8,predelay:0,shimmer:0,rain:0,drift:0,lowcut:90,mix:.5,level:3},
 "Water cave":{space:0,length:5,tone:.25,size:1.7,predelay:20,shimmer:0,glint:5,pattern:2,rate:9,decay:1.4,density:.5,height:.15,facets:.6,rain:1,mix:.5,lowcut:110,level:0.5},
 "Radio dust":{space:5,length:1.8,tone:.35,shimmer:0,glint:6,rate:42,decay:1,density:.7,height:.7,facets:.5,rain:1,lowcut:520,drift:.55,mix:.55,level:4},
 "Broken tape":{space:5,length:3.5,tone:.4,size:1.2,shimmer:0,glint:4,rate:5,decay:1.4,density:.4,height:0,gravity:-0.4,rain:1,drift:.5,lowcut:380,mix:.55,level:5.5},
 "Shattered":{space:1,length:2.2,tone:.5,predelay:20,shimmer:0,glint:4,pattern:2,rate:4.5,decay:.75,density:.45,height:.17,rain:1,lowcut:160,mix:.5,level:-1},
 "Clockwork":{space:2,length:.7,tone:.7,shimmer:0,glint:2,pattern:1,rate:8,decay:.5,density:.35,height:0,facets:.8,rain:1,lowcut:120,mix:.5},
 "Climbing harp":{space:1,length:3,tone:.55,shimmer:0,glint:2,pattern:3,rate:9,decay:1.8,density:.45,height:.15,facets:.45,rain:1,mix:.45,level:-3.5},
 "Falling bells":{space:0,length:6,tone:.5,shimmer:0,glint:1,pattern:4,rate:3,decay:2.2,density:.4,height:.33,facets:.7,rain:.9,mix:.45,level:-2.5},
 "Machine pulse":{space:1,length:.6,tone:.9,shimmer:0,glint:0,pattern:1,rate:16,decay:.07,density:.2,height:.33,facets:0,gravity:1,rain:1,lowcut:200,width:.5,mix:.55,level:3},
 "Choir bloom":{space:4,length:9,tone:.45,size:1.3,shimmer:.15,glint:7,rate:4,decay:3.5,density:.3,height:0,facets:.7,rain:.9,mix:.6,lowcut:120,level:-3.5},
 "Breath":{space:4,length:4,tone:.5,shimmer:0,glint:3,rate:5,decay:2.6,density:.35,height:.33,facets:.6,rain:1,lowcut:250,drift:.3,mix:.6,level:-1.5},
 "Temple":{space:0,length:14,tone:0.5,size:1.9,predelay:50,shimmer:0,glint:1,rate:0.9,decay:7,density:.1,height:0.3,facets:1,rain:1,lowcut:320,mix:.5,level:0.5},
 "Sub ritual":{space:0,length:13,tone:0,size:1.8,shimmer:1,shift:0,rain:0,lowcut:20,drift:.35,mix:.6,level:-1.5},
 "Organ fifths":{space:0,length:12,tone:.55,size:1.4,shimmer:1,shift:2,rain:0,lowcut:90,drift:.1,mix:.6,level:-4.5},
 "Classic shimmer":{space:4,length:10,tone:.75,size:1.2,shimmer:1,shift:3,rain:0,lowcut:200,drift:.25,mix:.55},
 "Reverse memory":{space:4,length:1.6,tone:.6,size:2,shimmer:0,glint:4,rate:3.5,decay:1.6,density:.4,height:0.33,gravity:-1,rain:1,mix:.65,lowcut:90,level:3.5},
 "Frozen lake":{space:0,length:30,tone:.5,size:2,shimmer:.2,shift:4,glint:0,rate:2,decay:5,density:.15,height:0.85,facets:0.3,rain:.8,mix:.5,level:-6.5},
 "Init":{shimmer:0,rate:8,decay:1,density:.4,height:.33,facets:0,rain:0,mix:.35,tone:.5,length:3}
};
var GROUPS=[
 ["Sparkle",["Cut glass","Frozen lake"]],
 ["Pure reverb",["Dark hall","Vocal plate","Garage spring","Tight room"]],
 ["Rhythm",["Clockwork","Climbing harp","Falling bells","Machine pulse"]],
 ["Pads and drones",["Choir bloom","Breath","Temple","Sub ritual","Organ fifths","Classic shimmer"]],
 ["Damaged",["Radio dust","Broken tape","Shattered","Reverse memory","Water cave"]],
 ["Start",["Init"]]
];
