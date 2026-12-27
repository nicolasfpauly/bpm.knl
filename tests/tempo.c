#include <stdint.h>
#include <stdio.h>
#include <assert.h>
#include "../src/pair/bpm/tempo.h"
static int run(int bpm,int mode,int seconds){
 BeatScan s;BeatVote v;beat_reset(&s);
 unsigned rng=1;int start=5123,k=0;
 for(int i=0;i<seconds*44100;i++){
  rng=rng*1664525u+1013904223u;
  if(i>=start+1300&&bpm)start=5123+(++k*2646000+bpm/2)/bpm;
  int16_t x=i>=start&&i<start+1300?(i%80<40?15000:-15000):0;
  if(mode==1)x=0;
  if(mode==2)x=(int16_t)(rng>>16);
  if(mode==3)x=i%100<50?12000:-12000;
  if(mode==4)x+=((int)(rng>>20)-2048);
  beat_feed(&s,&x,1);
 }
 vote_start(&s,&v);while(!vote_step(&s,&v)){}
 printf("%d -> %d (%d onsets)\n",bpm,v.value,s.n);return v.value;
}
int main(void){
 int tempos[]={60,75,90,100,115,120,123,128,140,168,180,190};
 for(int i=0;i<12;i++){int b=tempos[i];assert(run(b,0,12)==b);assert(run(b,4,8)==b);}
 for(int i=0;i<4;i++)assert(!run(0,i,13));
 assert(!run(120,0,1));
}
