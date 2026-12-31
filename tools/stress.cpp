// Toutes les combinaisons reverb x timbre x motif, réglages extrêmes, changement de reverb en marche.
#include "../engine/DiamondEngine.h"
#include <cstdio>
#include <memory>
#include <vector>
#include <cmath>
#include <algorithm>
using namespace dr;
int main(){auto e=std::make_unique<Engine>();int bad=0,n=0;std::vector<float> x(128),l(128),r(128);
 for(int sr:{44100,48000,96000,192000})for(int sp=0;sp<kSpaces;sp++)for(int g=0;g<kGlints;g++){Params p;p.space=sp;p.glint=g;p.pattern=(g+sp)%kPatterns;p.shift=(g+sp)%5;p.length=30;p.shimmer=1;p.rate=200;p.decay=g%2?10:.05f;p.density=1;p.facets=1;p.gravity=g%2?-1:1;p.height=g%3?1:-.667f;p.size=2;p.drift=1;p.rain=1;p.mix=1;p.predelay=250;
  e->setParams(p);e->prepare(sr);double ph=0,s=0;int c=0;for(int b=0;b<sr*2/128;b++){for(auto&v:x){v=.3f*sin(ph)+(b%200==0?.4f:0);ph+=.03;}e->process(&x[0],&x[0],&l[0],&r[0],128);for(int i=0;i<128;i++){if(!std::isfinite(l[i])||std::fabs(l[i])>1.001)bad++;s+=l[i]*l[i];c++;}}n++;if(sr==48000&&s/c<1e-5)printf("presque muet : space %d glint %d\n",sp,g);}
 printf("%d combinaisons, %d échantillons fautifs\n",n,bad);
 // saut maximal d'un échantillon à l'autre quand on change de reverb en jouant un sinus grave
 Params p;p.rain=0;p.shimmer=0;p.mix=1;e->setParams(p);e->prepare(48000);double ph=0;float pr=0,base=0,sw=0;for(int b=0;b<48000*8/128;b++){if(b%375==374){p.space=(int)(p.space+1)%kSpaces;e->setParams(p);}for(auto&v:x){v=.3f*sin(ph);ph+=2*M_PI*150/48000;}e->process(&x[0],&x[0],&l[0],&r[0],128);for(float v:l){float d=std::fabs(v-pr);pr=v;if(b<370)base=std::max(base,d);else sw=std::max(sw,d);}}
 printf("saut max : normal %.4f, avec changements %.4f\n",base,sw);}
