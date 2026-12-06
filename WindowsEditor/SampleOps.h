/* Sample editing adapter, based on the DP7 Samples.c and InstruList.c
   data conventions: signed PCM, byte-based loops, classic and ping-pong.
   UI works in frames to prevent unaligned stereo/16-bit loop boundaries. */
#ifndef PP2026_SAMPLE_OPS_H
#define PP2026_SAMPLE_OPS_H
#include "PlayerPROCore.h"
#include <stdint.h>
#include <string.h>

static sData *pp_get_sample(MADMusic *m,int slot,int index) {
    if(!m||!m->fid||!m->sample||slot<0||slot>=MAXINSTRU||index<0||index>=MAXSAMPLE||index>=m->fid[slot].numSamples)return NULL;
    return m->sample[slot*MAXSAMPLE+index];
}
static int pp_frame_bytes(const sData *s) {
    return s&&(s->amp==8||s->amp==16)?(s->amp/8)*(s->stereo?2:1):0;
}
static int pp_frame_count(const sData *s) {
    int b=pp_frame_bytes(s);return b&&s->data&&s->size>0&&s->size%b==0?s->size/b:0;
}
static int pp_pcm_value(const sData *s,int frame,int channel) {
    int count=pp_frame_count(s),b=pp_frame_bytes(s);
    if(frame<0||frame>=count||channel<0||channel>=(s->stereo?2:1))return 0;
    const unsigned char *p=(const unsigned char*)s->data+(size_t)frame*b+channel*(s->amp/8);
    if(s->amp==8)return (p[0]<128?(int)p[0]:(int)p[0]-256)*256;
    unsigned int v=p[0]|((unsigned int)p[1]<<8);return v<32768?(int)v:(int)v-65536;
}
static int pp_sample_settings(MADMusic *m,int slot,int index,int rate,int vol,int start,int end,int mode,const char *name,const char *instrument_name) {
    sData *s=pp_get_sample(m,slot,index);int n=pp_frame_count(s),b=pp_frame_bytes(s);
    if(!n||rate<1000||rate>65535||vol<0||vol>64||mode<0||mode>2||!name||!instrument_name)return 0;
    if(mode&&(start<0||end>n||end<=start||end-start<2))return 0;
    /* Validate all values before touching the song. */
    s->c2spd=(unsigned short)rate;s->vol=(MADByte)vol;
    s->loopBeg=mode?start*b:0;s->loopSize=mode?(end-start)*b:0;
    s->loopType=mode==2?MADLoopTypePingPong:MADLoopTypeClassic;
    size_t len=strlen(name);if(len>=sizeof s->name)len=sizeof s->name-1;
    memset(s->name,0,sizeof s->name);memcpy(s->name,name,len);
    InstrData *ins=&m->fid[slot];len=strlen(instrument_name);if(len>=sizeof ins->name)len=sizeof ins->name-1;
    memset(ins->name,0,sizeof ins->name);memcpy(ins->name,instrument_name,len);
    m->hasChanged=true;return 1;
}
#endif
