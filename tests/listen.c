#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "pair/bpm/bpm.c"
static int allocs,no_mem,busy,writes,applied;
static op1_input_observer_fn reader;
void *op1_heap_alloc(uint32_t bytes){if(no_mem)return 0;allocs++;return malloc(bytes);}
void op1_heap_free(void*p){assert(allocs>0);allocs--;free(p);}
int op1_input_observe_at(op1_input_observer_fn f,int p){
 assert(p==OP1_INPUT_READ&&!reader);if(busy)return -1;reader=f;return 0;
}
int op1_input_unobserve(op1_input_observer_fn f){assert(reader==f);reader=0;return 0;}
int op1_tape_bpm10_set(int32_t b){assert(b>=400&&b<=2200);applied=b;writes++;return 0;}
int op1_tape_stefan(void){return 0;}
int op1_tape_transport(void){return OP1_TAPE_STOPPED;}
int op1_tape_read(int t,int32_t a,int32_t n,int16_t*d){return -1;}
const op1_tape_edit_t *op1_tape_edit_now(int32_t arg){return NULL;}
int op1_file_open(const char *p,int flags){return -1;}
int op1_file_read(int f,void *p,int n){return -1;}
int op1_file_close(int f){return 0;}
int op1_link_publish(const char*n,uint16_t v,const void*p,uint32_t b){return 0;}
static void service(void){bpm_event(OP1_EV_SERVICE,0);}
static void key(int c,int down){
 op1_input i={.type=OP1_IN_KEY,.screen=34,.code=c,.pressed=down};
 assert(listen_input(&i));service();
}
static void tap(int c){key(c,1);key(c,0);}
static void knob(int d){
 op1_input i={.type=OP1_IN_KNOB,.screen=34,.code=2,.delta=d};assert(listen_input(&i));
}
static void listen(int rate,int bpm,int seconds){
 int w=writes;key(0x3b,1);assert(reader&&allocs==1);
 for(int n=0;n<rate*seconds&&reader;n+=64){
  int16_t x[64],original[64];
  for(int j=0;j<64;j++)x[j]=bpm&&((n+j)*bpm)%(rate*60)<rate*3?16000:0;
  memcpy(original,x,sizeof x);
  assert(!reader(x,1,1,rate)&&!memcmp(original,x,sizeof x));service();
 }
 key(0x3b,0);
 for(int i=0;i<80;i++)service();
 assert(!reader&&!allocs&&writes==w);
 printf("input %d Hz, %d BPM -> %d/10, confidence %d\n",rate,bpm,estimate,trust);
 assert(bpm?(state==READY&&estimate==bpm*10&&trust>0):state==EMPTY);
}
int main(void){
 assert(!listen_input(&(op1_input){.type=OP1_IN_KEY,.screen=34,.code=0x3b,.pressed=1,.shift=1}));
 assert(!listen_input(&(op1_input){.type=OP1_IN_KEY,.screen=10,.code=0x3b,.pressed=1}));
 listen(44100,120,6);knob(-1024);assert(candidate(factor)==600);tap(0x3e);assert(!writes);
 listen(22050,97,8);knob(1024);assert(candidate(factor)==1940);
 LISTEN_SYNC=2;tap(0x3c);assert(state==EXTERNAL&&!writes);
 LISTEN_SYNC=1;tap(0x3c);assert(applied==1940&&writes==1);
 listen(44100,123,13);knob(-1024);tap(0x3c);assert(applied==615&&writes==2);
 listen(22050,0,5);tap(0x3c);assert(writes==2);tap(0x3e);
 no_mem=1;tap(0x3b);assert(state==NORAM&&!allocs);no_mem=0;
 busy=1;tap(0x3b);assert(state==BUSY&&!allocs);busy=0;
 key(0x3b,1);LISTEN_SCREEN=12;service();assert(!reader&&!allocs);key(0x3b,0);LISTEN_SCREEN=34;
 unsigned token=beat_request("test",-1,0,88200,BPM_OPEN);assert(token&&job);service();
 assert(!job&&!allocs&&!beat_result(token));
 printf("PASS listen, silence, release, cancel, clock, apply, allocation and legacy API. Workspace %zu bytes.\n",sizeof(ListenWork));
}
