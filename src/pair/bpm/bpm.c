/* GPL-3.0-or-later with OP-1 firmware permission */
#include "../../op1_synth.h"
#include "../../op1_feature_tape.h"
#define BPM_PROVIDER
#define TE_FENCE() __asm__ volatile ("" ::: "memory")
#include "tempo_api.h"
#include "tempo_job.h"
#include "listen.h"
#include "panel.h"
static const TempoAPI beat_api={sizeof(TempoAPI),1,beat_request,beat_result};
static void bpm_event(int id,int32_t arg){
 if(id==OP1_EV_REGISTER){op1_link_publish("bpm.analysis",1,&beat_api,sizeof beat_api);return;}
 if(id==OP1_EV_MODE||id==OP1_EV_DISK||id==OP1_EV_TAPE_SWITCH){held=0;state=IDLE;swallowed=0;}
 beat_event(id,arg);
 if(id==OP1_EV_SERVICE){
  if(state||work)listen_service();
  if(!work)beat_tick();
 }
}
static const char *const claims[]={"key:tempo:blue-push",0};
const op1_feature_t FEATURE_bpm={.api=OP1_FEATURE_API,.priority=602,.name="bpm",
 .event=bpm_event,.input=listen_input,.overlay=listen_draw,.claims=claims};
