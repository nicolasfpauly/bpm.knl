/* Single analyser with eight cached results. No global firmware pointers. */
#include "tempo.h"
static int disk_busy;
typedef struct {
 int track,base,len;
 volatile unsigned token;
 volatile int value;
 char path[120];
} TempoSlot;
static TempoSlot slots[8];
static unsigned sequence;
static int active=-1;
typedef struct {
 BeatScan scan; BeatVote vote;
 int pos,phase;
 int16_t buf[1024];
} BeatWork;
static BeatWork *job;
#define bj (*job)
static void beat_free(void){
 if(job){op1_heap_free(job);job=0;}
}
static int beat_fd=-1;
static void beat_close(void){
 if(beat_fd>=0){op1_file_close(beat_fd);beat_fd=-1;}
}
static void beat_cancel(void){
 beat_close();
 if(active>=0)slots[active].token=0;
 active=-1;beat_free();
}
static int beat_result(unsigned token){
 if(!token)return -2;
 TempoSlot *s=&slots[token&7];
 int value=s->value;
 return s->token==token?value:-2;
}
static unsigned beat_request(const char *path,int track,int base,int len,int priority){
 if(disk_busy||len<1||track>3||track< -1||base<0||base>0xf28000||len>0xf28000||
    (track>=0&&len>0xf28000-base)||(track<0&&!path))return 0;
 int n=0;
 if(path)while(path[n]){if(n>=119)return 0;n++;}
 for(int i=0;i<8;i++){
  TempoSlot *s=&slots[i];
  if(!s->token||s->track!=track||s->base!=base)continue;
  if(path){
   int j=0;while(j<n&&path[j]==s->path[j])j++;
   if(j!=n||s->path[n])continue;
  }
  if(priority!=BPM_NEW&&len==s->len)return s->token;
  s->token=0;
 }
 if(active>=0&&priority==BPM_BACKGROUND)return 0;
 beat_cancel();
 if(!++sequence)sequence++;
 int i=sequence&7;
 TempoSlot *s=&slots[i];s->token=0;
 for(int j=0;j<n;j++)s->path[j]=path[j];
 s->path[n]=0;s->track=track;s->base=base;s->len=len;
 s->value=0;
 if(len>=44100){
  job=op1_heap_alloc(sizeof *job);if(!job)return 0;
  active=i;bj.pos=0;bj.phase=1;beat_reset(&bj.scan);s->value=-1;
 }
 TE_FENCE();s->token=sequence;
 return sequence;
}
/* Tape edit notifications may originate from KeyHandler. Only publish
   the range here. No filesystem work until the main-loop drain event. */
static volatile int beat_pending,beat_track,beat_start,beat_len,beat_dirty;
static void beat_event(int id,int32_t arg){
 if(id==OP1_EV_TAPE_EDIT){
  int prior=beat_pending;
  beat_pending=0;beat_dirty=1;
  if(OP1_TAPE_EDIT_OP(arg)==OP1_TAPE_REC&&!OP1_TAPE_EDIT_BEFORE(arg)){
   const op1_tape_edit_t *e=op1_tape_edit_now(arg);
   if(e&&e->track<4&&e->start>=0&&e->stop>e->start){
    /* Linked stereo emits two consecutive ranges. Prefer the first lane. */
    if(prior==1&&beat_start==e->start&&beat_len==e->stop-e->start&&beat_track!=e->track){
     beat_pending=1;return;
    }
    beat_track=e->track;beat_start=e->start;beat_len=e->stop-e->start;
    TE_FENCE();beat_pending=1;
   }
  }
 }else if(id==OP1_EV_TAPE_DRAINED&&beat_pending==1)beat_pending=2;
 else if(id==OP1_EV_DISK||id==OP1_EV_TAPE_SWITCH){
  if(id==OP1_EV_DISK)disk_busy=arg;
  beat_pending=beat_dirty=0;beat_cancel();
  for(int i=0;i<8;i++)slots[i].token=0;
 }
}
static void beat_tick(void){
 if(beat_dirty){beat_dirty=0;if(active>=0&&slots[active].track>=0)beat_cancel();
  for(int i=0;i<8;i++)if(slots[i].track>=0)slots[i].token=0;}
 if(!job&&beat_pending!=2)return;
 if(disk_busy||op1_tape_transport()!=OP1_TAPE_STOPPED||op1_tape_stefan())return;
 if(beat_pending==2){
  beat_pending=0;beat_request(0,beat_track,beat_start,beat_len,BPM_NEW);
 }
 if(active<0)return;
 TempoSlot *s=&slots[active];
 if(bj.phase==1){
  int n=(s->len>BPM_LIMIT?BPM_LIMIT:s->len)-bj.pos;
  if(n>1024)n=1024;
  int ok;
  if(s->track>=0)ok=op1_tape_read(s->track,s->base+bj.pos,n,bj.buf)==n;
  else{
   if(beat_fd<0)beat_fd=op1_file_open(s->path,OP1_FILE_READ);
   ok=beat_fd>=0&&op1_file_read(beat_fd,bj.buf,n*2)==n*2;
  }
  if(ok){
   beat_feed(&bj.scan,bj.buf,n);bj.pos+=n;
   if(bj.pos<s->len&&bj.pos<BPM_LIMIT)return;
   beat_close();vote_start(&bj.scan,&bj.vote);bj.phase=2;return;
  }
  beat_close();s->value=0;
 }else{
  if(!vote_step(&bj.scan,&bj.vote))return;
  s->value=bj.vote.value;
 }
 active=-1;beat_free();op1_screen_redraw();
}
