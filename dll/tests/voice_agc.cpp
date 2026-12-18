#include "VoiceChat/VoiceFx.h"
#include <cstdio>
using namespace VoiceChat::fx;
int main(){
 for(int lvl=0;lvl<kAutoGainLevels;lvl++){
  Chain c; Params p; p.agc=lvl; std::vector<short> in(16000*6),out(in.size());
  for(size_t i=0;i<in.size();i++){float t=i/16000.f;float env=(t>1&&t<5)?1:0; in[i]=short(300*env*(std::sin(2*3.14159f*200*t)+0.5f*std::sin(2*3.14159f*600*t))+ ((i*7919)%61-30));}
  for(size_t i=0;i+320<=in.size();i+=320)c.Process(&in[i],&out[i],320,p);
  auto rms=[&](std::vector<short>&v,size_t a,size_t b){double s=0;for(size_t i=a;i<b;i++)s+=double(v[i])*v[i];return sqrt(s/(b-a));};
  int mx=0;for(short s:out)mx=std::max(mx,std::abs(int(s)));
  printf("agc %d: speech rms in %.0f out %.0f (%.1f dB) silence in %.1f out %.1f peak %d\n",lvl,rms(in,40000,60000),rms(out,40000,60000),20*log10(rms(out,40000,60000)/rms(in,40000,60000)),rms(in,0,8000),rms(out,0,8000),mx);}
}
