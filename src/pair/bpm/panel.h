/* GPL-3.0-or-later with OP-1 firmware permission */
#ifndef OP1_HOST
#define SF_SHARED
#endif
#include "../../screens/stroke_font.h"
static const uint8_t ice[]={215,215,255,255},blue[]={77,158,255,255},
 mint[]={0,237,145,255},orange[]={255,158,65,255},black[]={0,0,0,255},dim[]={84,86,108,255};
static void barline(void *r,int x,int y,int len,int weight,const uint8_t*ink){
 while(len>0){
  int n=len>32?32:len;
  sf_line(r,OP1_Q10(x),OP1_Q10(y),OP1_Q10(x+n),OP1_Q10(y),OP1_Q10(weight),ink);
  len-=n;x+=n;
 }
}
static void label(void *r,int x,int y,const char *s,const uint8_t *ink){
 sf_text(r,OP1_Q10(x),OP1_Q10(y),1390,s,1130,ink);
}
static void listen_draw(void *r,int32_t screen){
 int st=state,src=source,f=factor,v=candidate(f);
 if(!st||screen!=TEMPO_SCREEN)return;
#ifndef OP1_HOST
 if(*(volatile uint8_t*)0x01DD7F78)return;
#endif
 static const char *const names[]={"MIC","LINE","RADIO","USB"};
 for(int y=5;y<160;y+=10)barline(r,0,y,320,12,black);
 label(r,14,13,"TEMPO LISTEN",blue);
 label(r,260,13,(unsigned)src<4?names[src]:"INPUT",ice);
 int ready=st==READY||st==EXTERNAL||st==FAILED;
 if(v&&(ready||st==LISTEN||st==FINISH)){
  char t[7],*p=t;
  if(v>=1000)*p++='0'+v/1000;
  *p++='0'+v/100%10;*p++='0'+v/10%10;
  if(v%10){*p++='.';*p++='0'+v%10;}
  *p=0;
  sf_text(r,OP1_Q10(15),OP1_Q10(44),7000,t,3400,ice);
  label(r,210,53,"BPM",ice);
  for(int i=0;i<3;i++)barline(r,211+i*30,78,22,4,i<trust?mint:dim);
 }else{
  const char *msg=st==EMPTY?"NO STEADY BEAT":st==BUSY?"INPUT BUSY":st==NORAM?"LOW MEMORY":"LISTENING";
  sf_text(r,OP1_Q10(14),OP1_Q10(53),2800,msg,1700,ice);
 }
 barline(r,14,104,292,2,dim);barline(r,14,104,elapsed*292/120,2,blue);
 if(st==EXTERNAL)label(r,14,114,"EXTERNAL CLOCK",orange);
 if(st==FAILED)label(r,14,114,"TEMPO UNAVAILABLE",orange);
 label(r,14,139,held?"HOLD":"RETRY",blue);
 if(ready){label(r,92,139,"APPLY",mint);label(r,172,139,f<0?"X0.5":f?"X2":"X1",ice);}
 label(r,250,139,"CANCEL",orange);
}
