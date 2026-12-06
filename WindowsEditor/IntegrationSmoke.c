/* Deterministic integration fixture. No third-party music. */
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include "PlayerPROCore.h"
#include "CellText.h"
#include "SongOps.h"
#include "SampleOps.h"

#define REQUIRE(expr) do { if(!(expr)) { fprintf(stderr,"FAIL line %d: %s\n",__LINE__,#expr); result=1; goto cleanup; } } while(0)
static int create_fixture(void) {
    unsigned char mod[1084+1024+4096]={0};
    memcpy(mod,"PP2026 CI FIXTURE",17);
    memcpy(mod+20,"Test sample",11);
    mod[42]=8; mod[43]=0; /* 2048 words = 4096 bytes */
    mod[45]=64; mod[49]=1;
    mod[950]=1; mod[951]=127;
    memcpy(mod+1080,"M.K.",4);
    /* period 428, sample 1, no effect */
    mod[1084]=1; mod[1085]=172; mod[1086]=16;
    for(size_t i=2108;i<sizeof mod;++i)mod[i]=(i%32<16)?48:208;
    FILE *f=fopen("fixture.mod","wb");if(!f)return 0;
    size_t n=fwrite(mod,1,sizeof mod,f);int status=fclose(f);
    return n==sizeof mod&&status==0;
}
static int create_wav(void){
    unsigned char w[48]={
        'R','I','F','F',40,0,0,0,'W','A','V','E',
        'f','m','t',' ',16,0,0,0,1,0,1,0,0xAB,0x20,0,0,0xAB,0x20,0,0,1,0,8,0,
        'd','a','t','a',4,0,0,0,0,128,255,128
    };
    FILE *f=fopen("fixture.wav","wb");if(!f)return 0;size_t n=fwrite(w,1,sizeof w,f);int status=fclose(f);return n==sizeof w&&!status;
}
int main(void) {
    int result=0; MADLibrary *lib=NULL; MADMusic *song=NULL,*saved=NULL,*fresh=NULL,*created=NULL;
    char type[5]={0},text[PP_CELL_WIDTH+1]; Cmd expected={0};
    REQUIRE(create_fixture());
    REQUIRE(MADInitLibrary("Plugins",&lib)==MADNoErr && lib);
    REQUIRE(MADPlugAvailable(lib,"MOD "));
    REQUIRE(MADPlugAvailable(lib,"XM  "));
    REQUIRE(MADPlugAvailable(lib,"IT  "));
    REQUIRE(MADMusicIdentifyCString(lib,type,"fixture.mod")==MADNoErr);
    REQUIRE(strcmp(type,"MOD ")==0 || strcmp(type,"MOD")==0);
    REQUIRE(MADLoadMusicFileCString(lib,&song,type,"fixture.mod")==MADNoErr);
    REQUIRE(song && song->header && song->header->numPat>=1 && song->header->numChn==4);
    REQUIRE(song->partition[0] && song->partition[0]->header.size==64);
    Cmd *cell=GetMADCommand(0,0,song->partition[0]);
    REQUIRE(cell && cell->ins==1 && cell->note<96);
    pp_cell_text(text,cell->ins,cell->note,cell->cmd,cell->arg,cell->vol);
    printf("Original cell: %s\n",text);
    cell->note=(cell->note+1)%96;
    expected=*cell;
    REQUIRE(MADMusicSaveCString(song,"roundtrip.madk",false)==MADNoErr);
    REQUIRE(MADMusicIdentifyCString(lib,type,"roundtrip.madk")==MADNoErr && strcmp(type,"MADK")==0);
    REQUIRE(MADLoadMusicFileCString(lib,&saved,type,"roundtrip.madk")==MADNoErr);
    REQUIRE(saved && saved->header && saved->partition[0] && saved->header->numChn==4);
    cell=GetMADCommand(0,0,saved->partition[0]);
    REQUIRE(cell && memcmp(cell,&expected,sizeof expected)==0);
    printf("PASS: plugin discovery, MOD import, edit and MADK round trip.\n");
    REQUIRE(create_wav());
    fresh=CreateFreeMADK();
    REQUIRE(fresh&&fresh->header&&fresh->header->numPat==1&&fresh->sets);
    REQUIRE(pp_append_pattern(fresh)==1);
    REQUIRE(fresh->header->numPointers==2&&fresh->header->oPointers[1]==1);
    REQUIRE(pp_import_wav(fresh,1,"fixture.wav"));
    REQUIRE(!pp_import_wav(fresh,1,"fixture.wav"));
    REQUIRE(fresh->fid[1].firstSample==MAXSAMPLE&&fresh->fid[1].numSamples==1);
    REQUIRE(fresh->sample[MAXSAMPLE]->size==4&&fresh->sample[MAXSAMPLE]->c2spd==8363);
    REQUIRE((unsigned char)fresh->sample[MAXSAMPLE]->data[0]==128&&(unsigned char)fresh->sample[MAXSAMPLE]->data[1]==0);
    sData *sample=pp_get_sample(fresh,1,0);
    REQUIRE(sample&&pp_frame_count(sample)==4&&pp_pcm_value(sample,0,0)==-32768);
    REQUIRE(pp_pcm_value(sample,2,0)==32512);
    REQUIRE(!pp_sample_settings(fresh,1,0,9000,40,3,2,1,"Bad","Bad"));
    REQUIRE(sample->c2spd==8363&&sample->loopSize==0);
    REQUIRE(pp_sample_settings(fresh,1,0,11025,48,1,4,2,"Loop sample","Loop instrument"));
    REQUIRE(sample->loopBeg==1&&sample->loopSize==3&&sample->loopType==MADLoopTypePingPong);
    { unsigned char stereo16[]={0,128,255,127,0,0,0,64};sData v={0};v.amp=16;v.stereo=MADTrue;v.size=8;v.data=(char*)stereo16;
      REQUIRE(pp_frame_count(&v)==2&&pp_pcm_value(&v,0,0)==-32768&&pp_pcm_value(&v,0,1)==32767&&pp_pcm_value(&v,1,1)==16384); }
    cell=GetMADCommand(7,2,fresh->partition[1]);REQUIRE(cell&&cell->note==255);
    cell->ins=2;cell->note=48;
    REQUIRE(MADMusicSaveCString(fresh,"new-song.madk",false)==MADNoErr);
    REQUIRE(MADLoadMusicFileCString(lib,&created,"MADK","new-song.madk")==MADNoErr);
    REQUIRE(created&&created->header->numPat==2&&created->header->numPointers==2&&created->header->oPointers[1]==1);
    REQUIRE(created->fid[1].numSamples==1&&created->sample[MAXSAMPLE]&&created->sample[MAXSAMPLE]->size==4);
    sample=pp_get_sample(created,1,0);
    REQUIRE(sample&&sample->c2spd==11025&&sample->vol==48&&sample->loopBeg==1&&sample->loopSize==3&&sample->loopType==MADLoopTypePingPong);
    REQUIRE(!strcmp(sample->name,"Loop sample")&&!strcmp(created->fid[1].name,"Loop instrument"));
    printf("PASS: sample waveform decoding, loop settings and instrument metadata round trip.\n");
    cell=GetMADCommand(7,2,created->partition[1]);REQUIRE(cell&&cell->note==48&&cell->ins==2);
    printf("PASS: create song, append pattern, import PCM WAV and preserve new composition.\n");
cleanup:
    if(created)MADDisposeMusic(&created,NULL);
    if(fresh)MADDisposeMusic(&fresh,NULL);
    if(saved)MADDisposeMusic(&saved,NULL);
    if(song)MADDisposeMusic(&song,NULL);
    if(lib)MADDisposeLibrary(lib);
    remove("fixture.mod");remove("roundtrip.madk");remove("fixture.wav");remove("new-song.madk");
    return result;
}
