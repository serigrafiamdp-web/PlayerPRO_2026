/* Portable song operations using the original PlayerPRO data model.
   Windows targets use the same dynamic C runtime as PlayerPROCore. */
#ifndef PP2026_SONG_OPS_H
#define PP2026_SONG_OPS_H
#include "PlayerPROCore.h"
#include <stdlib.h>
#include <string.h>
#include <stdio.h>
#include <stdint.h>
static int pp_append_pattern(MADMusic *m) {
    if(!m||!m->header||m->header->numPat>=MAXPATTERN||m->header->numPointers>=255||!m->header->numChn)return -1;
    int id=m->header->numPat;
    if(m->partition[id])return -1;
    PatData *p=calloc(1,sizeof(PatHeader)+(size_t)m->header->numChn*64*sizeof(Cmd));
    if(!p)return -1;
    p->header.size=64;p->header.compMode=PatternCompressionNone;
    for(int c=0;c<m->header->numChn;c++)for(int r=0;r<64;r++)MADKillCmd(GetMADCommand((short)r,(short)c,p));
    m->partition[id]=p;m->header->numPat++;m->header->oPointers[m->header->numPointers++]=(MADByte)id;m->hasChanged=true;
    return id;
}
static uint16_t pp_le16(const unsigned char *p){return (uint16_t)(p[0]|((uint16_t)p[1]<<8));}
static uint32_t pp_le32(const unsigned char *p){return (uint32_t)p[0]|((uint32_t)p[1]<<8)|((uint32_t)p[2]<<16)|((uint32_t)p[3]<<24);}
/* Import first sample into an empty instrument. Reject unsupported or malformed input
   rather than silently interpreting compressed WAV or overwriting a multisample instrument. */
static int pp_import_wav(MADMusic *m,int slot,const char *path){
    if(!m||!m->header||!m->fid||!m->sample||slot<0||slot>=MAXINSTRU||m->fid[slot].numSamples||m->sample[slot*MAXSAMPLE])return 0;
    FILE *f=fopen(path,"rb");if(!f)return 0;
    unsigned char h[16];unsigned char *pcm=NULL;
    uint32_t dataSize=0,rate=0;uint16_t format=0,ch=0,bits=0,align=0;long end=0;
    int ok=0; sData *sample=NULL;
    if(fseek(f,0,SEEK_END)|| (end=ftell(f))<12 || fseek(f,0,SEEK_SET))goto done;
    if(fread(h,1,12,f)!=12||memcmp(h,"RIFF",4)||memcmp(h+8,"WAVE",4))goto done;
    if((uint64_t)pp_le32(h+4)+8>(uint64_t)end)goto done;
    end=(long)(pp_le32(h+4)+8);
    while(ftell(f)>=0 && ftell(f)<=end-8){
        if(fread(h,1,8,f)!=8)goto done;
        uint32_t n=pp_le32(h+4);long pos=ftell(f);uint64_t next=(uint64_t)pos+n+(n&1u);
        if(pos<0||next>(uint64_t)end)goto done;
        if(!memcmp(h,"fmt ",4)){
            if(n<16||fread(h,1,16,f)!=16)goto done;
            format=pp_le16(h);ch=pp_le16(h+2);rate=pp_le32(h+4);align=pp_le16(h+12);bits=pp_le16(h+14);
        }else if(!memcmp(h,"data",4)&&!pcm){
            if(!n||n>32u*1024u*1024u)goto done;
            pcm=malloc(n);if(!pcm||fread(pcm,1,n,f)!=n)goto done;dataSize=n;
        }
        if(fseek(f,(long)next,SEEK_SET))goto done;
    }
    if(format!=1||(ch!=1&&ch!=2)||(bits!=8&&bits!=16)||rate<1000||rate>65535||!pcm||align!=ch*(bits/8)||dataSize%align)goto done;
    if(bits==8)for(uint32_t i=0;i<dataSize;i++)pcm[i]^=128; /* unsigned WAV to signed MAD */
    sample=MADCreateSample(m,(short)slot,0);if(!sample)goto done;
    sample->data=(char*)pcm;pcm=NULL;sample->size=(int)dataSize;sample->amp=(MADByte)bits;sample->c2spd=(unsigned short)rate;sample->stereo=ch==2?MADTrue:MADFalse;
    InstrData *ins=&m->fid[slot];ins->firstSample=(short)(slot*MAXSAMPLE);ins->no=(MADByte)slot;ins->volFade=DEFAULT_VOLFADE;
    memset(ins->what,0,sizeof ins->what);
    const char *name=strrchr(path,'/'),*back=strrchr(path,'\\');
    if(back&&(!name||back>name))name=back;name=name?name+1:path;
    snprintf(ins->name,sizeof ins->name,"%s",name);snprintf(sample->name,sizeof sample->name,"%s",name);
    m->hasChanged=true;ok=1;
done:
    free(pcm);fclose(f);return ok;
}
#endif
