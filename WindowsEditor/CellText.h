/* PlayerPRO 2026: portable digital editor cell representation.
   Adapted from PlayerPRO 5.10 DP7 Files/wds_editors/Editor.c:
   OctavesName, InitStringEditor, CreateNoteString.
   Original PlayerPRO by Antoine Rosset, maintained by C.W. Betts.
   Preserve instrument / note / effect / argument / volume field order. */
#ifndef PP2026_CELL_TEXT_H
#define PP2026_CELL_TEXT_H
#include <stdio.h>
#include <string.h>
#include <stdint.h>
#define PP_CELL_WIDTH 15
static inline void pp_cell_text(char out[PP_CELL_WIDTH+1], uint8_t ins, uint8_t note,
                                uint8_t fx, uint8_t arg, uint8_t vol) {
    static const char names[12][3]={"C ","C#","D ","D#","E ","F ","F#","G ","G#","A ","A#","B "};
    static const char effects[]="0123456789ABCDEF GLO";
    memset(out,' ',PP_CELL_WIDTH); out[PP_CELL_WIDTH]=0;
    if(ins) { out[0]='0'+ins/100; out[1]='0'+(ins/10)%10; out[2]='0'+ins%10; }
    if(note<96) { out[4]=names[note%12][0]; out[5]=names[note%12][1]; out[6]='0'+note/12; }
    else if(note==254) memcpy(out+4,"OFF",3);
    else if(note!=255) memcpy(out+4,"???",3);
    if(fx || arg) out[8]=fx<16?effects[fx]:fx==16?'G':fx==17?'L':fx==18?'O':'?';
    if(arg) { out[10]=effects[arg>>4]; out[11]=effects[arg&15]; }
    if(vol!=255) { out[13]=effects[vol>>4]; out[14]=effects[vol&15]; }
}
#endif
