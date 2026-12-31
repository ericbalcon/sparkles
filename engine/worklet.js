// AudioWorklet : fait tourner le moteur C++ compilé en WebAssembly.
class DiamondRain extends AudioWorkletProcessor {
  constructor(o) {
    super();
    const m = Math;
    const inst = new WebAssembly.Instance(new WebAssembly.Module(o.processorOptions.wasm),
      { env: { js_sin: m.sin, js_cos: m.cos, js_pow: m.pow } });
    const x = this.x = inst.exports;
    if (x.__wasm_call_ctors) x.__wasm_call_ctors();
    x.init(sampleRate);
    o.processorOptions.values.forEach((v, i) => x.setp(i, v));
    this.b = [0, 1, 2, 3].map(i => new Float32Array(x.memory.buffer, x.bufptr(i), 128));
    this.seen = 0; this.t = 0;
    this.port.onmessage = e => { const d = e.data; for (const k in d) x.setp(+k, d[k]); };
  }
  process(inp, out) {
    const x = this.x, b = this.b, i = inp[0], o = out[0], n = o[0].length;
    if (i.length) { b[0].set(i[0]); b[1].set(i[1] || i[0]); } else { b[0].fill(0); b[1].fill(0); }
    x.run(n);
    o[0].set(b[2].subarray(0, n)); if (o[1]) o[1].set(b[3].subarray(0, n));
    if (++this.t % 6 === 0) {
      const c = x.evcount(), ev = [];
      for (let k = Math.max(this.seen, c - 32); k < c; k++) ev.push(Array.from(new Float32Array(x.memory.buffer, x.evptr(k), 4)));
      this.seen = c;
      this.port.postMessage({ ev, tail: x.tail(), n: x.active() });
    }
    return true;
  }
}
registerProcessor("diamond-rain", DiamondRain);
