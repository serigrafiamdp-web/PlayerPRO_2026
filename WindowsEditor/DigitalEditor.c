/* Native Windows adapter for the DP7 digital editor.
   Original PlayerPRO by Antoine Rosset, maintained by C.W. Betts.
   This is a first editor surface, not the complete classic application. */
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <commdlg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "PlayerPROCore.h"
#include "CellText.h"
#include "SongOps.h"
#include "SampleEditor.h"

enum { ID_OPEN=101, ID_SAVE, ID_PLAY, ID_STOP, ID_PREV, ID_NEXT, ID_APPLY, ID_EDIT, ID_NEW, ID_ADD_PATTERN, ID_WAV, ID_SAMPLE };
static MADLibrary *lib;
static MADMusic *song;
static MADDriverRecPtr driver;
static HWND edit;
static int pat, row, chan, topRow, leftChan;
static const int cellW=132, rowH=19, gutter=44, top=103;
static int dirty;
static int instrument=1, octave=4;

static void message(HWND w,const char *s) { MessageBoxA(w,s,"PlayerPRO 2026",MB_OK|MB_ICONINFORMATION); }
static void error(HWND w,const char *s,MADErr e) {
    char b[256]; snprintf(b,sizeof b,"%s (PlayerPRO error %d)",s,(int)e); message(w,b);
}
static PatData *pattern(void) {
    if(!song||!song->header||pat<0||pat>=song->header->numPat||pat>=MAXPATTERN) return NULL;
    return song->partition[pat];
}
static int rows(void) { PatData *p=pattern(); return p && p->header.size>0 && p->header.size<=32767 ? p->header.size:0; }
static int channels(void) { return song&&song->header?song->header->numChn:0; }
static Cmd *selected(void) { return row>=0&&row<rows()&&chan>=0&&chan<channels()?GetMADCommand((short)row,(short)chan,pattern()):NULL; }
static void stop(void) {
    if(driver) { MADStopMusic(driver); MADStopDriver(driver); MADDisposeDriver(driver); driver=NULL; }
}
static void release_song(void) { stop(); if(song) MADDisposeMusic(&song,NULL); song=NULL; dirty=0; }
static int confirm_discard(HWND w) { return !dirty || MessageBoxA(w,"Discard unsaved changes?","PlayerPRO 2026",MB_YESNO|MB_ICONWARNING)==IDYES; }
static void refresh(HWND w) {
    RECT r; char b[128]; Cmd *c;
    GetClientRect(w,&r);
    int n=(r.bottom-top)/rowH, m=(r.right-gutter)/cellW;
    if(n<1)n=1; if(m<1)m=1;
    if(row>=rows())row=rows()?rows()-1:0;
    if(chan>=channels())chan=channels()?channels()-1:0;
    if(row<0)row=0; if(chan<0)chan=0;
    if(row<topRow)topRow=row; if(row>=topRow+n)topRow=row-n+1;
    if(chan<leftChan)leftChan=chan; if(chan>=leftChan+m)leftChan=chan-m+1;
    c=selected();
    if(c) { snprintf(b,sizeof b,"%u %u %X %02X %02X",(unsigned)c->ins,(unsigned)c->note,(unsigned)c->cmd,(unsigned)c->arg,(unsigned)c->vol); SetWindowTextA(edit,b); }
    else SetWindowTextA(edit,"");
    InvalidateRect(w,NULL,TRUE);
}
static int file_dialog(HWND w,char path[MAX_PATH],int save) {
    OPENFILENAMEA f={0}; f.lStructSize=sizeof f; f.hwndOwner=w; f.lpstrFile=path; f.nMaxFile=MAX_PATH;
    f.lpstrFilter=save?"PlayerPRO MADK (*.madk)\0*.madk\0All files\0*.*\0":"Tracker modules\0*.mad;*.madk;*.xm;*.mod;*.it;*.s3m\0All files\0*.*\0";
    f.Flags=OFN_NOCHANGEDIR|OFN_PATHMUSTEXIST|(save?OFN_OVERWRITEPROMPT:OFN_FILEMUSTEXIST); f.lpstrDefExt="madk";
    return save?GetSaveFileNameA(&f):GetOpenFileNameA(&f);
}
static void open_song(HWND w) {
    char path[MAX_PATH]={0},type[5]={0}; MADMusic *next=NULL; MADErr e;
    if(!confirm_discard(w)||!file_dialog(w,path,0))return;
    if(!lib){message(w,"Audio library not initialized.");return;}
    e=MADMusicIdentifyCString(lib,type,path);
    if(e){error(w,"Unrecognized module",e);return;}
    e=MADLoadMusicFileCString(lib,&next,type,path);
    if(e||!next){if(next)MADDisposeMusic(&next,NULL);error(w,"Cannot load module",e);return;}
    release_song(); song=next; pat=row=chan=topRow=leftChan=0; instrument=1;refresh(w);SetFocus(w);
}
static void new_song(HWND w) {
    if(!confirm_discard(w))return;
    MADMusic *next=CreateFreeMADK();
    if(!next){message(w,"Cannot allocate a new song.");return;}
    release_song();song=next;pat=row=chan=topRow=leftChan=0;instrument=1;dirty=1;refresh(w);SetFocus(w);
}
static void append_pattern(HWND w) {
    if(!song)return;stop();int id=pp_append_pattern(song);
    if(id<0){message(w,"Cannot append pattern (pattern or order limit reached).");return;}
    pat=id;row=topRow=0;dirty=1;refresh(w);SetFocus(w);
}
static void import_wav(HWND w) {
    if(!song){message(w,"Create or open a song first.");return;}
    int slot=-1;for(int i=0;i<MAXINSTRU;i++){if(!song->fid[i].numSamples&&!song->fid[i].name[0]){slot=i;break;}}
    if(slot<0){message(w,"No empty instrument slots.");return;}
    char path[MAX_PATH]={0};OPENFILENAMEA f={0};f.lStructSize=sizeof f;f.hwndOwner=w;f.lpstrFile=path;f.nMaxFile=MAX_PATH;
    f.lpstrFilter="PCM WAV (*.wav)\0*.wav\0";f.Flags=OFN_FILEMUSTEXIST|OFN_PATHMUSTEXIST|OFN_NOCHANGEDIR;
    if(!GetOpenFileNameA(&f))return;stop();
    if(!pp_import_wav(song,slot,path)){message(w,"Unsupported WAV. Use PCM 8 or 16 bit, mono/stereo, up to 65535 Hz.");return;}
    instrument=slot+1;dirty=1;refresh(w);SetFocus(w);
}
static void save_song(HWND w) {
    char path[MAX_PATH]={0}; MADErr e;
    if(!song||!file_dialog(w,path,1))return;
    stop(); e=MADMusicSaveCString(song,path,false);
    if(e)error(w,"Cannot save MADK",e);else {dirty=0;refresh(w);}
}
static void play(HWND w) {
    MADDriverSettings settings; MADErr e;
    if(!song||!lib)return;stop();MADGetBestDriver(&settings);
    e=MADCreateDriver(&settings,lib,&driver);
    if(!e)e=MADAttachDriverToMusic(driver,song,NULL);
    if(!e)e=MADStartDriver(driver);
    if(!e)e=MADPlayMusic(driver);
    if(e){stop();error(w,"Cannot play",e);}
}
static void apply(HWND w) {
    char b[128],extra; unsigned ins,n,fx,arg,vol; Cmd *c=selected();
    if(!c)return; GetWindowTextA(edit,b,sizeof b);
    if(sscanf(b,"%u %u %x %x %x %c",&ins,&n,&fx,&arg,&vol,&extra)!=5||ins>255||
       (n>=96&&n!=254&&n!=255)||fx>18||arg>255||vol>255){
        message(w,"Use instrument and note in decimal, then effect, argument and volume in hex. Note 254=OFF, 255=empty; volume FF=empty.");return;}
    stop();c=selected();if(!c)return;
    c->ins=(MADByte)ins;c->note=(MADByte)n;c->cmd=(MADEffectID)fx;c->arg=(MADByte)arg;c->vol=(MADByte)vol;
    song->hasChanged=true;dirty=1;refresh(w);SetFocus(w);
}
static int note_key(WPARAM key) {
    const char *keys="ZSXDCVGBHNJM";for(int i=0;i<12;i++)if(key==(WPARAM)keys[i])return i;
    keys="Q2W3ER5T6Y7U";for(int i=0;i<12;i++)if(key==(WPARAM)keys[i])return i+12;
    return -1;
}
static void enter_note(HWND w,int offset) {
    Cmd *c=selected();if(!c||octave*12+offset>=NUMBER_NOTES)return;stop();
    c->ins=(MADByte)instrument;c->note=(MADByte)(octave*12+offset);song->hasChanged=true;dirty=1;
    if(row+1<rows())row++;refresh(w);
}
static void change_pattern(HWND w,int d) {
    if(!song||!song->header)return;
    if(pat+d>=0&&pat+d<song->header->numPat){pat+=d;row=topRow=0;refresh(w);}
}
static void button(HWND w,const char *label,int id,int x,int width) {
    CreateWindowA("BUTTON",label,WS_CHILD|WS_VISIBLE|BS_PUSHBUTTON,x,8,width,25,w,(HMENU)(INT_PTR)id,GetModuleHandleA(NULL),NULL);
}
static void paint(HWND w) {
    PAINTSTRUCT ps; RECT r,cell; HDC dc=BeginPaint(w,&ps); char b[128],t[PP_CELL_WIDTH+1];
    GetClientRect(w,&r);SelectObject(dc,GetStockObject(ANSI_FIXED_FONT));SetBkMode(dc,TRANSPARENT);
    SetTextColor(dc,RGB(30,30,30));
    snprintf(b,sizeof b,"Pattern %03d   Row %03d   Track %03d   Instrument %03d   Octave %d   %s",pat,row,chan,instrument,octave,dirty?"Modified":"");
    TextOutA(dc,8,61,b,(int)strlen(b));
    if(!pattern()){TextOutA(dc,8,top,"Open an original PlayerPRO or tracker module.",(int)strlen("Open an original PlayerPRO or tracker module."));EndPaint(w,&ps);return;}
    for(int c=leftChan,x=gutter;x<r.right&&c<channels();++c,x+=cellW){
        snprintf(b,sizeof b,"Track %03d",c);TextOutA(dc,x,top-17,b,(int)strlen(b));
    }
    for(int i=topRow,y=top;y<r.bottom&&i<rows();++i,y+=rowH){
        cell.left=0;cell.top=y;cell.right=r.right;cell.bottom=y+rowH;
        if(i%4==0)FillRect(dc,&cell,GetSysColorBrush(COLOR_BTNFACE));
        snprintf(b,sizeof b,"%03d",i);TextOutA(dc,6,y+2,b,(int)strlen(b));
        for(int c=leftChan,x=gutter;x<r.right&&c<channels();++c,x+=cellW){
            Cmd *cmd=GetMADCommand((short)i,(short)c,pattern());
            if(!cmd)continue;
            if(i==row&&c==chan){cell.left=x;cell.right=x+cellW;FillRect(dc,&cell,GetSysColorBrush(COLOR_HIGHLIGHT));SetTextColor(dc,GetSysColor(COLOR_HIGHLIGHTTEXT));}
            pp_cell_text(t,cmd->ins,cmd->note,cmd->cmd,cmd->arg,cmd->vol);
            TextOutA(dc,x+3,y+2,t,PP_CELL_WIDTH);
            SetTextColor(dc,RGB(30,30,30));
        }
    }
    EndPaint(w,&ps);
}
static LRESULT CALLBACK window_proc(HWND w,UINT msg,WPARAM wp,LPARAM lp) {
    switch(msg){
    case WM_CREATE:
        button(w,"Open",ID_OPEN,8,66);button(w,"Save MADK",ID_SAVE,80,96);
        button(w,"Play",ID_PLAY,182,64);button(w,"Stop",ID_STOP,252,64);
        button(w,"< Pattern",ID_PREV,322,84);button(w,"Pattern >",ID_NEXT,412,84);
        button(w,"New",ID_NEW,502,65);button(w,"+ Pattern",ID_ADD_PATTERN,573,86);button(w,"Import WAV",ID_WAV,665,104);button(w,"Samples",ID_SAMPLE,775,94);
        CreateWindowA("STATIC","Ins Note FX Arg Vol",WS_CHILD|WS_VISIBLE,8,39,145,20,w,NULL,NULL,NULL);
        edit=CreateWindowExA(WS_EX_CLIENTEDGE,"EDIT","",WS_CHILD|WS_VISIBLE|ES_AUTOHSCROLL,158,36,225,23,w,(HMENU)(INT_PTR)ID_EDIT,NULL,NULL);
        button(w,"Apply cell",ID_APPLY,389,105);MoveWindow(GetDlgItem(w,ID_APPLY),389,36,105,23,TRUE);return 0;
    case WM_COMMAND:
        switch(LOWORD(wp)){case ID_SAMPLE:if(song){stop();if(pp_sample_dialog(w,song,instrument-1))dirty=1;refresh(w);}SetFocus(w);break;case ID_NEW:new_song(w);break;case ID_ADD_PATTERN:append_pattern(w);break;case ID_WAV:import_wav(w);break;case ID_OPEN:open_song(w);break;case ID_SAVE:save_song(w);break;case ID_PLAY:play(w);break;case ID_STOP:stop();break;case ID_PREV:change_pattern(w,-1);break;case ID_NEXT:change_pattern(w,1);break;case ID_APPLY:apply(w);break;}return 0;
    case WM_LBUTTONDOWN: {
        int x=(short)LOWORD(lp),y=(short)HIWORD(lp);
        if(x>=gutter&&y>=top&&pattern()){chan=leftChan+(x-gutter)/cellW;row=topRow+(y-top)/rowH;refresh(w);SetFocus(w);}return 0;}
    case WM_MOUSEWHEEL:row-=GET_WHEEL_DELTA_WPARAM(wp)/WHEEL_DELTA*3;refresh(w);return 0;
    case WM_KEYDOWN:
        if(GetKeyState(VK_CONTROL)&0x8000){if(wp=='N'){new_song(w);return 0;}if(wp=='O'){open_song(w);return 0;}if(wp=='S'){save_song(w);return 0;}}
        if(wp>=VK_F1&&wp<=VK_F8){octave=(int)(wp-VK_F1);refresh(w);return 0;}
        if(wp==VK_ADD||wp==VK_SUBTRACT){instrument+=wp==VK_ADD?1:-1;if(instrument<1)instrument=1;if(instrument>255)instrument=255;refresh(w);return 0;}
        if(wp==VK_DELETE&&selected()){stop();MADKillCmd(selected());song->hasChanged=true;dirty=1;refresh(w);return 0;}
        if(wp==VK_SPACE){if(driver)stop();else play(w);return 0;}
        if(!(GetKeyState(VK_CONTROL)&0x8000)&&note_key(wp)>=0){enter_note(w,note_key(wp));return 0;}
        switch(wp){case VK_UP:--row;break;case VK_DOWN:++row;break;case VK_LEFT:--chan;break;case VK_RIGHT:++chan;break;case VK_PRIOR:change_pattern(w,-1);return 0;case VK_NEXT:change_pattern(w,1);return 0;default:return DefWindowProcA(w,msg,wp,lp);}refresh(w);return 0;
    case WM_SIZE:if(edit)refresh(w);return 0;
    case WM_PAINT:paint(w);return 0;
    case WM_CLOSE:if(confirm_discard(w))DestroyWindow(w);return 0;
    case WM_DESTROY:release_song();if(lib)MADDisposeLibrary(lib);lib=NULL;PostQuitMessage(0);return 0;
    default:return DefWindowProcA(w,msg,wp,lp);}
}
int WINAPI WinMain(HINSTANCE inst,HINSTANCE previous,LPSTR cmd,int show) {
    char plugins[MAX_PATH];DWORD n=GetModuleFileNameA(NULL,plugins,MAX_PATH);
    if(!n||n>=MAX_PATH)return 1;
    char *slash=strrchr(plugins,'\\');if(!slash)return 1;
    if((size_t)(slash-plugins)+9>=MAX_PATH)return 1;strcpy(slash+1,"Plugins");
    MADErr e=MADInitLibrary(plugins,&lib);
    if(e){error(NULL,"Cannot initialize PlayerPRO library",e);return 1;}
    WNDCLASSA wc={0};wc.lpfnWndProc=window_proc;wc.hInstance=inst;wc.hCursor=LoadCursor(NULL,IDC_ARROW);wc.hbrBackground=(HBRUSH)(COLOR_WINDOW+1);wc.lpszClassName="PlayerPRO2026Native";
    if(!RegisterClassA(&wc)){MADDisposeLibrary(lib);return 1;}
    HWND w=CreateWindowA(wc.lpszClassName,"PlayerPRO 2026 — Digital editor (development)",WS_OVERLAPPEDWINDOW,CW_USEDEFAULT,CW_USEDEFAULT,1000,640,NULL,NULL,inst,NULL);
    if(!w){MADDisposeLibrary(lib);return 1;}ShowWindow(w,show);UpdateWindow(w);
    MSG m;while(GetMessageA(&m,NULL,0,0)>0){TranslateMessage(&m);DispatchMessageA(&m);}return 0;
}
