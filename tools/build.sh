#!/bin/bash
# Compile le moteur en WebAssembly et assemble out/index.html
set -e; cd "$(dirname "$0")/.."; mkdir -p out
clang++ --target=wasm32 -O3 -ffast-math -fno-builtin-memset -fno-builtin-memcpy -fno-exceptions -fno-rtti -fno-threadsafe-statics -std=c++17 -nostdlib -ffreestanding \
  -Wl,--no-entry -Wl,--export-dynamic -Wl,--export=__wasm_call_ctors -Wl,--allow-undefined -Wl,--strip-all -o out/diamond.wasm engine/wasm.cpp
node -e '
const fs=require("fs"),r=f=>fs.readFileSync(f,"utf8");let p=r("src/index.html");
const put=(k,v)=>{if(!p.includes(k))throw new Error(k);p=p.replace(k,()=>v);};
put("/*@@METAL@@*/",fs.readFileSync("src/assets/metal.jpg").toString("base64"));put("/*@@VU@@*/",r("src/vu.js"));put("/*@@PRESETS@@*/",r("src/presets.js"));const plug=p;const L=JSON.parse(r("src/examples/list.json"));put("/*@@EXLIST@@*/",JSON.stringify(L));put("/*@@EXDATA@@*/",JSON.stringify(Object.fromEntries(Object.keys(L).map(k=>[k,fs.readFileSync("src/examples/"+k+".mp3").toString("base64")]))));put("/*@@WORKLET@@*/",r("engine/worklet.js"));put("/*@@WASM@@*/",fs.readFileSync("out/diamond.wasm").toString("base64"));put("/*@@BRIDGE@@*/","");fs.writeFileSync("out/index.html",p);console.log("out/index.html",p.length);
const m=new WebAssembly.Module(fs.readFileSync("out/diamond.wasm"));console.log(WebAssembly.Module.imports(m).map(x=>x.name).join(),"|",WebAssembly.Module.exports(m).map(x=>x.name).join());'

node tools/build-plugin-ui.js
