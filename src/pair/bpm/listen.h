/* GPL-3.0-or-later with OP-1 firmware permission.
 * Audio produces one envelope value per 10 ms. Only service owns heap data.
 * No PCM is retained and the selected input is never muted or rewritten. */
#include "../../op1_input.h"
#define TEMPO_SCREEN 34
#ifndef OP1_HOST
#define LISTEN_SCREEN (*(volatile int32_t*)0x018B65C8)
#define LISTEN_SYNC (*(volatile int32_t*)0x018C1870)
#else
static int LISTEN_SCREEN=34,LISTEN_SYNC;
#endif
typedef struct {BeatScan scan,copy;BeatVote vote;int next,scoring;} ListenWork;
static ListenWork *work;
enum {IDLE,START,LISTEN,FINISH,READY,EMPTY,BUSY,NORAM,EXTERNAL,FAILED};
static volatile int state,source=-1,held,estimate,trust,factor,elapsed;
static int turn;
static struct {
 int sum,count,prev;
 volatile unsigned read,write;
 volatile int fault;
 uint16_t queue[64];
} audio_in;
static int observe(const int16_t *in,int src,int jack,uint32_t hz){
 (void)jack;
 if(state!=LISTEN)return 0;
 if(hz!=44100&&hz!=22050){audio_in.fault=1;return 0;}
 if(source<0)source=src;
 if(source!=src){audio_in.fault=1;return 0;}
 int scale=hz==22050?2:1;
 for(int i=0;i<64;i++){
  int v=in?in[i]:0,d=v-audio_in.prev;audio_in.prev=v;
  audio_in.sum+=scale*(v<0?-v:v)+(d<0?-d:d);
  audio_in.count+=scale;
  if(audio_in.count>=441){
   unsigned w=audio_in.write;
   if(w-audio_in.read>=64){audio_in.fault=1;return 0;}
   audio_in.queue[w&63]=audio_in.sum>>9;
   TE_FENCE();audio_in.write=w+1;audio_in.count-=441;audio_in.sum=0;
  }
 }
 return 0;
}
static int observing;
static void detach(void){
 if(observing){op1_input_unobserve(observe);observing=0;}
}
static void release_work(void){
 detach();
 if(work){op1_heap_free(work);work=0;}
}
static void listen_state(int s){state=s;op1_screen_redraw();}
static void listen_service(void){
 if(state!=IDLE&&LISTEN_SCREEN!=TEMPO_SCREEN){state=IDLE;held=0;}
 if(state==START){
  release_work();
  work=op1_heap_alloc(sizeof *work);
  if(!work){listen_state(NORAM);return;}
  beat_reset(&work->scan);work->next=200;work->scoring=0;
  audio_in.sum=audio_in.count=audio_in.prev=audio_in.fault=0;
  audio_in.read=audio_in.write=0;source=-1;
  if(op1_input_observe_at(observe,OP1_INPUT_READ)){release_work();listen_state(BUSY);return;}
  observing=1;
  if(state==START)listen_state(held?LISTEN:EMPTY);
 }
 if(state!=LISTEN&&state!=FINISH){release_work();return;}
 if(!work||audio_in.fault){release_work();listen_state(EMPTY);return;}
 if(state==FINISH)detach();
 BeatScan *s=&work->scan;
 while(audio_in.read!=audio_in.write&&s->frame<1200){
  unsigned rd=audio_in.read;TE_FENCE();
  beat_energy(s,audio_in.queue[rd&63]);TE_FENCE();audio_in.read=rd+1;
 }
 if(elapsed!=s->frame/10){elapsed=s->frame/10;op1_screen_redraw();}
 if(s->frame==1200&&state==LISTEN){detach();state=FINISH;}
 if(!work->scoring&&(s->frame>=work->next||state==FINISH)){
  BeatScan *copy=&work->copy;
  copy->n=s->n;copy->peak=s->peak;
  for(int i=0;i<s->n;i++){copy->at[i]=s->at[i];copy->power[i]=s->power[i];}
  vote_start(copy,&work->vote);work->scoring=state==FINISH?2:1;work->next=s->frame+50;
 }
 if(work->scoring&&vote_step(&work->copy,&work->vote)){
  int final=work->scoring==2;
  work->scoring=0;
  if(state!=LISTEN&&state!=FINISH)return;
  estimate=work->vote.value*10;
  int n=work->copy.n,h=work->vote.used;
  trust=!estimate?0:h>=7&&h*4>=n*3?3:h>=4&&h*2>=n?2:1;
  if(final){release_work();listen_state(estimate?READY:EMPTY);}
  else op1_screen_redraw();
 }
}
static int candidate(int f){return f<0?estimate/2:f>0?estimate*2:estimate;}
static unsigned swallowed;
static int listen_input(const op1_input *in){
 int c=in->code;
 if(in->type==OP1_IN_KEY&&c>=0x3b&&c<=0x3e&&!in->pressed){
  unsigned mask=1u<<(c-0x3b);
  if(swallowed&mask){
   swallowed&=~mask;
   if(c==0x3b){held=0;if(state==LISTEN)listen_state(FINISH);else if(state==START)listen_state(IDLE);}
   return 1;
  }
 }
 if(in->screen!=TEMPO_SCREEN||in->shift)return 0;
 if(in->type==OP1_IN_KNOB){
  if(state==IDLE)return 0;
  if(c==2&&(state==READY||state==FAILED||state==EXTERNAL)){
   turn+=in->delta;
   while(turn>=1024||turn<=-1024){
    int dir=turn>0?1:-1;turn-=dir*1024;
    int f=factor+dir;
    if(f>=-1&&f<=1&&candidate(f)>=400&&candidate(f)<=2200)factor=f;
   }
   listen_state(READY);
  }
  return 1;
 }
 if(in->type!=OP1_IN_KEY||c<0x3b||c>0x3e||!in->pressed)return 0;
 if(c!=0x3b&&state==IDLE)return 0;
 unsigned mask=1u<<(c-0x3b);
 if(swallowed&mask)return 1;
 swallowed|=mask;
 if(c==0x3b){
  held=1;turn=factor=elapsed=trust=estimate=0;source=-1;listen_state(START);
 }else if(c==0x3e){held=0;listen_state(IDLE);}
 else if(c==0x3c&&(state==READY||state==FAILED||state==EXTERNAL)){
  int sync=LISTEN_SYNC;
  if(sync==2||sync==4)listen_state(EXTERNAL);
  else listen_state(op1_tape_bpm10_set(candidate(factor))?FAILED:IDLE);
 }
 return 1;
}
