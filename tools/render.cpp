// Rendu hors ligne et mesures : ./render <test>
#include "../engine/DiamondEngine.h"
#include <cstdio>
#include <vector>
#include <memory>
#include <chrono>
#include <cstring>
#include <string>
using namespace dr; typedef std::vector<float> V;
static void wav(const char* f,const V& L,const V& R,int sr){FILE*o=fopen(f,"wb");int n=L.size(),d=n*4,r=36+d,b=sr*4;short h[2];fwrite("RIFF",1,4,o);fwrite(&r,4,1,o);fwrite("WAVEfmt ",1,8,o);int s=16;fwrite(&s,4,1,o);h[0]=1;h[1]=2;fwrite(h,2,2,o);fwrite(&sr,4,1,o);fwrite(&b,4,1,o);h[0]=4;h[1]=16;fwrite(h,2,2,o);fwrite("data",1,4,o);fwrite(&d,4,1,o);for(int i=0;i<n;i++){h[0]=(short)(clampf(L[i],-1,1)*32767);h[1]=(short)(clampf(R[i],-1,1)*32767);fwrite(h,2,2,o);}fclose(o);}
static V plucks(int sr,float secs,float until){V x(sr*secs,0.f);float ch[4][4]={{220,261.63,329.63,493.88},{174.61,220,261.63,392},{130.81,196,329.63,493.88},{196,246.94,293.66,440}};int k=0;for(float t=0;t<until;t+=.25f,k++){float f=ch[(k/8)%4][k%4];int s=t*sr;for(int i=0;s+i<(int)x.size()&&i<sr;i++){float tt=(float)i/sr;x[s+i]+=.18f*exp(-5*tt)*(1-exp(-tt*900))*(sin(6.28318f*f*tt)+.5f*sin(12.566f*f*tt)*exp(-6*tt)+.25f*sin(18.85f*f*tt)*exp(-12*tt));}}return x;}
struct Res{V L,R;float rms,peak;double us;int act;bool bad;};
static Res go(const Params&p,const V&x,int sr,const Params*p2=nullptr,float at=0){static auto e=std::make_unique<Engine>();e->setParams(p);e->prepare(sr);Res r;r.L.resize(x.size());r.R.resize(x.size());r.act=0;auto t0=std::chrono::steady_clock::now();for(size_t i=0;i+128<=x.size();i+=128){if(p2&&i>=at*sr)e->setParams(*p2);e->process(&x[i],&x[i],&r.L[i],&r.R[i],128);if(e->activeDrops>r.act)r.act=e->activeDrops;}
 r.us=std::chrono::duration<double>(std::chrono::steady_clock::now()-t0).count()/(x.size()/(double)sr)*100;double s=0;r.peak=0;r.bad=false;for(size_t i=0;i<x.size();i++){if(!std::isfinite(r.L[i])||!std::isfinite(r.R[i]))r.bad=true;s+=r.L[i]*r.L[i]+r.R[i]*r.R[i];r.peak=std::max(r.peak,std::max(std::fabs(r.L[i]),std::fabs(r.R[i])));}r.rms=10*log10(s/(2*x.size())+1e-12);return r;}
static float db(const V&v,int a,int b){double s=0;for(int i=a;i<b;i++)s+=v[i]*v[i];return 10*log10(s/(b-a)+1e-14);}
int main(int c,char**v){int sr=48000;
 printf("-- RT60 mesuré (pluie et shimmer à 0)\n");for(float rt:{.5f,2.f,5.f,12.f}){Params p;p.length=rt;p.tone=1;p.rain=0;p.shimmer=0;p.mix=1;p.predelay=0;V x((int)(sr*(rt+1)),0.f);unsigned q=7;for(int i=0;i<2400;i++){q=q*1664525u+1013904223u;x[i]=((q>>8)/8388608.f-1)*.3f*(i<2400);}auto r=go(p,x,sr);int a=sr*.3f*1,b=a+sr*rt*.5f;float w=sr*.05f;float d=db(r.L,a,a+w)-db(r.L,b,b+w);printf("Length %.1f -> %.2f s\n",rt,60/d*(rt*.5f));}
 V x=plucks(sr,14,8);printf("source rms %.1f\n",db(x,0,8*sr));
 auto show=[&](const char*n,const Res&r){printf("%-26s rms %.1f crête %.2f cpu %.1f%% gouttes %d queue(12-14s) %.1f%s\n",n,r.rms,r.peak,r.us,r.act,db(r.L,12*sr,14*sr),r.bad?"  NaN!!":"");};
 Params p;show("défaut",go(p,x,sr));p.mix=1;auto r=go(p,x,sr);show("défaut wet",r);wav("out/wet.wav",r.L,r.R,sr);
 {Params q=p;auto a=go(p,x,sr);q.rain=0;auto b=go(q,x,sr);double m=0;V D(x.size());for(size_t i=0;i<x.size();i++)D[i]=a.L[i]-b.L[i];printf("  pluie seule rms %.1f vs queue %.1f (0-8 s)\n",db(D,0,8*sr),db(b.L,0,8*sr));}
 {Params q=p;q.rain=0;show("  reverb seule",go(q,x,sr));q.shimmer=1;show("  shimmer 100",go(q,x,sr));q.length=30;show("  shimmer 100 infini",go(q,x,sr));}
 {Params q=p;q.rain=1;q.rate=200;q.decay=10;q.density=1;q.facets=1;q.shimmer=1;q.length=30;show("tout à fond",go(q,x,sr));V y=plucks(sr,60,59);show("tout à fond 60 s",go(q,y,sr));show("tout à fond 96k",go(q,plucks(96000,14,8),96000));}
 for(float d:{0.f,.25f,.5f,1.f}){Params q=p;q.density=d;q.shimmer=0;char b[40];sprintf(b,"density %.2f",d);show(b,go(q,x,sr));}
 for(float d:{1.f,10.f,60.f,200.f}){Params q=p;q.rate=d;char b[40];sprintf(b,"rate %.0f",d);show(b,go(q,x,sr));}
 for(float d:{.05f,.5f,3.f,10.f}){Params q=p;q.decay=d;char b[40];sprintf(b,"decay %.2f",d);show(b,go(q,x,sr));}
 {Params q=p,z=p;q.rain=0;z=q;z.freeze=1;V y=plucks(sr,60,60);auto r=go(q,y,sr,&z,6);printf("freeze: 8s %.1f  30s %.1f  58s %.1f dB\n",db(r.L,8*sr,9*sr),db(r.L,30*sr,31*sr),db(r.L,58*sr,59*sr));}
 {Params q=p;V s(sr*20,0.f);for(int i=0;i<sr/10;i++)s[i]=x[i];q.length=1;q.decay=.5;auto r=go(q,s,sr);printf("silence après queue: %.1f dB\n",db(r.L,18*sr,20*sr));}
 {// justesse : sinus 440, hauteur des gouttes
 static auto e=std::make_unique<Engine>();Params q=p;q.shimmer=0;q.density=0;q.height=.33;e->setParams(q);e->prepare(sr);V s(128),l(128),rr(128);double ph=0;float worst=0,sq=0;int cnt=0;int seen=0;for(int b=0;b<sr*4/128;b++){for(auto&a:s){a=.2f*sin(ph);ph+=2*M_PI*440/sr;}e->process(&s[0],&s[0],&l[0],&rr[0],128);for(;seen<e->eventCount;seen++){float f=e->events[seen&63].freq;float c2=1200*log2(f/440);c2-=1200*round(c2/1200);if(b>400){sq+=c2*c2;cnt++;}if(b>400)worst=std::max(worst,std::fabs(c2));}}printf("justesse 440 Hz : %d gouttes, écart max %.2f, efficace %.2f cents\n",seen,worst,sqrt(sq/cnt));}
}
