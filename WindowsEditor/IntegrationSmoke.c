/* Deterministic integration fixture. No third-party music. */
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include "PlayerPROCore.h"
#include "CellText.h"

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
int main(void) {
    int result=0; MADLibrary *lib=NULL; MADMusic *song=NULL,*saved=NULL;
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
cleanup:
    if(saved)MADDisposeMusic(&saved,NULL);
    if(song)MADDisposeMusic(&song,NULL);
    if(lib)MADDisposeLibrary(lib);
    remove("fixture.mod");remove("roundtrip.madk");
    return result;
}
