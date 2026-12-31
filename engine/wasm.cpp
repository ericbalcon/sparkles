// Enveloppe WebAssembly du moteur (navigateur seulement).
#include "DiamondEngine.h"
static dr::Engine E; static float buf[4][128]; static dr::Params P;
#define X extern "C" __attribute__((visibility("default")))
X void init(float sr){ E.prepare(sr); }
X float* bufptr(int i){ return buf[i]; }
X void setp(int i, float v){ (&P.length)[i] = v; E.setParams(P); }
X void run(int n){ E.process(buf[0], buf[1], buf[2], buf[3], n); }
X int evcount(){ return E.eventCount; }
X float* evptr(int i){ return &E.events[i & (dr::Engine::kEvents - 1)].freq; }
X float tail(){ return E.tailLevel; }
X int active(){ return E.activeDrops; }
X void* memset(void* d, int c, unsigned long n){ char* p = (char*)d; for (volatile unsigned long i = 0; i < n; i = i + 1) p[i] = (char)c; return d; }
X void* memcpy(void* d, const void* s, unsigned long n){ char* p = (char*)d; const char* q = (const char*)s; for (volatile unsigned long i = 0; i < n; i = i + 1) p[i] = q[i]; return d; }
