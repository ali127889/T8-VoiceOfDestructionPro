#include "VoiceChat/VoiceFx.h"
#include <cstdio>
#include <random>
using namespace VoiceChat::fx;
static double rms(const std::vector<short>&v,size_t a,size_t b){double s=0;for(size_t i=a;i<b;i++)s+=double(v[i])*v[i];return std::sqrt(s/(b-a));}
// dominant frequency via zero crossing on a stretch
static double freq(const std::vector<short>&v,size_t a,size_t b){int z=0;for(size_t i=a+1;i<b;i++)if((v[i-1]<0)!=(v[i]<0))z++;return z/2.0/((b-a)/16000.0);}
static std::vector<short> run(const std::vector<short>&in,Params p){Chain c;std::vector<short>o(in.size());for(size_t i=0;i+320<=in.size();i+=320)c.Process(&in[i],&o[i],320,p);return o;}
int main(){
 const size_t N=16000*6; std::mt19937 g(1); std::normal_distribution<float> nd(0,1);
 // signal: 0-2s noise only, 2-4s tone(300Hz harmonics)+noise, 4-6 noise only
 std::vector<short> sig(N),noiseOnly(N),clean(N);
 for(size_t i=0;i<N;i++){float t=i/16000.f;float n=nd(g)*600; float s=0; if(t>=2&&t<4){for(int h=1;h<=4;h++)s+=std::sin(2*3.14159f*200*h*t)*3000/h;}
  noiseOnly[i]=short(n); sig[i]=short(std::clamp(s+n,-32768.f,32767.f)); clean[i]=short(s);}
 for(int lvl=0;lvl<5;lvl++){Params p;p.noise=lvl;auto o=run(sig,p);
  printf("noise lvl %d: noise-only 4.5-6s rms in %.0f out %.0f (%.1f dB) | speech 2.5-3.5 rms in %.0f out %.0f\n",lvl,rms(sig,72000,96000),rms(o,72000,96000),20*log10(rms(o,72000,96000)/rms(sig,72000,96000)),rms(sig,40000,56000),rms(o,40000,56000));}
 // pitch
 std::vector<short> tone(16000*2);for(size_t i=0;i<tone.size();i++)tone[i]=short(8000*std::sin(2*3.14159f*400*i/16000.f));
 for(int pv:{-100,-50,0,50,100}){Params p;p.pitch=pv;auto o=run(tone,p);printf("pitch %4d: expect %.0f Hz got %.0f Hz rms %.0f\n",pv,400*std::pow(2.0,pv/100.0),freq(o,8000,28000),rms(o,8000,28000));}
 // EQ: boost low +12: 100Hz tone vs 4kHz
 for(auto fz:{100.f,1000.f,5000.f}){std::vector<short>t(16000);for(size_t i=0;i<t.size();i++)t[i]=short(4000*std::sin(2*3.14159f*fz*i/16000.f));
  for(int which=0;which<3;which++){Params p;(which==0?p.eqLow:which==1?p.eqMid:p.eqHigh)=12;auto o=run(t,p);printf("eq %s +12dB @%.0fHz: gain %.1f dB\n",which==0?"low":which==1?"mid":"high",fz,20*log10(rms(o,4000,16000)/rms(t,4000,16000)));}}
 // all presets: finite, no clipping explosion
 for(int k=0;k<kPresetCount;k++){Params p;auto&r=kPresets[k];p.pitch=r.pitch;p.eqLow=r.low;p.eqMid=r.mid;p.eqHigh=r.high;p.effect=r.effect;p.mix=r.mix;p.noise=2;auto o=run(sig,p);int clip=0;for(short s:o)if(s==32767||s==-32768)clip++;printf("%-20s rms %.0f clip %d\n",r.name,rms(o,40000,56000),clip);}
 // neutral bypass exact
 {Params p;auto o=run(sig,p);printf("neutral identical: %d\n",o==sig);}
}
