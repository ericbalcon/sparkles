#include H
#include <cstdio>
#include <vector>
#include <memory>
#include <map>
#include <string>
#include <chrono>
using namespace dr; using V=std::vector<float>;
int main(int c,char**v){ // m in|- secs out key=val...
 const int sr=48000; float secs=atof(v[2]); int n=secs*sr; V x(2*n,0.f);
 std::string in=v[1]; if(in=="-"){x[0]=x[1]=1;} else if(in=="burst"){unsigned q=7;for(int i=0;i<480;i++){q=q*1664525u+1013904223u;x[2*i]=x[2*i+1]=((q>>8)/8388608.f-1)*.5f;}} else {FILE*f=fopen(v[1],"rb");size_t r=fread(x.data(),4,2*n,f);if(r<(size_t)(2*n)&&r>0&&!getenv("ONCE"))for(size_t i=r;i<(size_t)(2*n);i++)x[i]=x[i%r];fclose(f);}
 if(getenv("STOP")){int a=atof(getenv("STOP"))*sr;for(int i=a;i<n;i++){float g=i<a+2400?1-(i-a)/2400.f:0;x[2*i]*=g;x[2*i+1]*=g;}}
 Params p;std::map<std::string,float*>K={{"length",&p.length},{"tone",&p.tone},{"size",&p.size},{"predelay",&p.predelay},{"shimmer",&p.shimmer},{"rate",&p.rate},{"decay",&p.decay},{"density",&p.density},{"height",&p.height},{"gravity",&p.gravity},{"facets",&p.facets},{"rain",&p.rain},{"width",&p.width},{"mix",&p.mix},{"freeze",&p.freeze},{"level",&p.level},{"lowcut",&p.lowcut},{"drift",&p.drift},{"duck",&p.duck},{"space",&p.space},{"glint",&p.glint},{"pattern",&p.pattern},{"shift",&p.shift}};
 for(int i=4;i<c;i++){std::string s=v[i];auto e=s.find('=');*K.at(s.substr(0,e))=atof(s.c_str()+e+1);}
 auto e=std::make_unique<Engine>();e->setParams(p);e->prepare(sr);V l(128),r(128),a(128),b(128),o(2*n);auto t0=std::chrono::steady_clock::now();
 for(int i=0;i+128<=n;i+=128){for(int k=0;k<128;k++){l[k]=x[2*(i+k)];r[k]=x[2*(i+k)+1];}e->process(&l[0],&r[0],&a[0],&b[0],128);for(int k=0;k<128;k++){o[2*(i+k)]=a[k];o[2*(i+k)+1]=b[k];}}
 fprintf(stderr,"cpu %.1f%%\n",std::chrono::duration<double>(std::chrono::steady_clock::now()-t0).count()/secs*100);
 FILE*f=fopen(v[3],"wb");fwrite(o.data(),4,2*n,f);fclose(f);}
