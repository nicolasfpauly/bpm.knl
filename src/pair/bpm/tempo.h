/* GPL-3.0-or-later. Mono PCM, 44100 Hz. No allocation or floating point. */
#define BPM_LIMIT (12*44100)
typedef struct {
 int count,sum,prev,env,frame,last,n,peak;
 int at[152],power[152];
} BeatScan;
static void beat_reset(BeatScan *s){
 s->count=s->sum=s->prev=s->env=s->frame=s->n=s->peak=0;
 s->last=-8;
}
static void beat_energy(BeatScan *s,int e){
  int rise=e-s->env;
  if(rise>35 && rise>s->env/2){
   if(s->frame-s->last>=8){
    s->last=s->frame;s->at[s->n]=s->frame;s->power[s->n++]=rise;
   }else if(s->frame-s->last<=2&&rise>s->power[s->n-1]){
    s->power[s->n-1]=rise;s->at[s->n-1]=s->frame;
   }
   if(rise>s->peak)s->peak=rise;
  }
  s->env+=rise>0?(rise*3+3)/4:rise/8;
  s->frame++;
}
static void beat_feed(BeatScan *s,const int16_t *pcm,int len){
 for(int i=0;i<len&&s->frame<1200;i++){
  int v=pcm[i],d=v-s->prev;s->prev=v;
  s->sum+=(v<0?-v:v)+(d<0?-d:d);
  if(++s->count!=441)continue;
  int e=s->sum>>9;
  beat_energy(s,e);
  s->count=s->sum=0;
 }
}
/* Vote for intervals of one to six beats. Quantise only after scoring.
   Require repeated direct support so a lone transient cannot set tempo. */
typedef struct {int next,best,value,used;} BeatVote;
static void vote_start(BeatScan *s,BeatVote *v){
 int n=0;
 for(int i=0;i<s->n;i++)if(s->power[i]*10>=s->peak){
  s->at[n]=s->at[i];s->power[n++]=1+8*s->power[i]/s->peak;
 }
 s->n=n;v->next=n>=4&&s->at[n-1]-s->at[0]>=90?60:191;
 v->best=v->value=v->used=0;
}
static int vote_step(const BeatScan *s,BeatVote *v){
 for(int end=v->next+4;v->next<=190&&v->next<end;v->next++){
  int bpm=v->next,score=0,hits=0,aligned=0;
  for(int i=0;i<s->n;i++){
   int k=1;
   for(int j=i+1;j<s->n;j++){
    int delta=(s->at[j]-s->at[i])*bpm;
    while(delta>6000*k+3*bpm&&k<=6)k++;
    if(k>6)break;
    int err=delta-6000*k;if(err<0)err=-err;
    if(err>=3*bpm)continue;
    int w=s->power[i]<s->power[j]?s->power[i]:s->power[j];
    if(err<=bpm*2)aligned++;
    if(k==1){hits++;if(j>i+1)w=(w+1)/2;}
    score+=w*(k==1?10:7-k)*(300-err*100/bpm);
   }
  }
  score=score*(hits+1)/s->n; if((s->n<8?aligned>=4:aligned>=s->n*2)&&hits>=3&&hits*3>=s->n&&score>v->best){
   v->best=score;v->value=bpm;v->used=hits;
  }
 }
 return v->next>190;
}
