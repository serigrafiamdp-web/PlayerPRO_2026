/* Native instrument and sample inspector. The classic sample data model is retained;
   this is an initial Win32 interface, not the full DP7 Samples.c window. */
#ifndef PP2026_SAMPLE_EDITOR_H
#define PP2026_SAMPLE_EDITOR_H
#include <windows.h>
#include <stdio.h>
#include "SampleOps.h"

enum { SE_LIST=301,SE_WAVE,SE_NAME,SE_INSTR,SE_RATE,SE_VOLUME,SE_START,SE_END,SE_MODE,SE_APPLY,SE_INFO };
typedef struct PPSampleDialog { MADMusic *song;int slot,index,changed; } PPSampleDialog;

static HWND se_control(HWND w,const char *cls,const char *txt,DWORD style,int id,int x,int y,int cx,int cy) {
    HWND c=CreateWindowExA(!strcmp(cls,"EDIT")?WS_EX_CLIENTEDGE:0,cls,txt,WS_CHILD|WS_VISIBLE|style,x,y,cx,cy,w,(HMENU)(INT_PTR)id,GetModuleHandleA(NULL),NULL);
    if(c)SendMessageA(c,WM_SETFONT,(WPARAM)GetStockObject(DEFAULT_GUI_FONT),TRUE);return c;
}
static void se_field(HWND w,const char *label,int id,int x,int y,int width,int numeric) {
    se_control(w,"STATIC",label,0,0,x,y,110,20);
    HWND e=se_control(w,"EDIT","",WS_TABSTOP|ES_AUTOHSCROLL|(numeric?ES_NUMBER:0),id,x+112,y-2,width,24);
    if(e)SendMessageA(e,EM_SETLIMITTEXT,numeric?10:31,0);
}
static void se_reload(HWND w,PPSampleDialog *ctx) {
    sData *s=pp_get_sample(ctx->song,ctx->slot,ctx->index);char b[128];int n=pp_frame_count(s),bytes=pp_frame_bytes(s);
    if(!n){SetDlgItemTextA(w,SE_INFO,"No editable PCM sample.");EnableWindow(GetDlgItem(w,SE_APPLY),FALSE);InvalidateRect(GetDlgItem(w,SE_WAVE),NULL,TRUE);return;}
    EnableWindow(GetDlgItem(w,SE_APPLY),TRUE);
    snprintf(b,sizeof b,"%.31s",s->name);SetDlgItemTextA(w,SE_NAME,b);
    snprintf(b,sizeof b,"%.31s",ctx->song->fid[ctx->slot].name);SetDlgItemTextA(w,SE_INSTR,b);
    SetDlgItemInt(w,SE_RATE,s->c2spd,FALSE);SetDlgItemInt(w,SE_VOLUME,s->vol,FALSE);
    int start=s->loopBeg>=0?s->loopBeg/bytes:0,end=start;
    if(s->loopSize>0&&s->loopBeg>=0&&s->loopBeg<=s->size&&s->loopSize<=s->size-s->loopBeg)end=(s->loopBeg+s->loopSize)/bytes;
    if(end<=start){start=0;end=n;}
    SetDlgItemInt(w,SE_START,start,FALSE);SetDlgItemInt(w,SE_END,end,FALSE);
    SendDlgItemMessageA(w,SE_MODE,CB_SETCURSEL,s->loopSize>0?(s->loopType==MADLoopTypePingPong?2:1):0,0);
    snprintf(b,sizeof b,"%d frames | %u-bit %s | %u Hz",n,(unsigned)s->amp,s->stereo?"stereo":"mono",(unsigned)s->c2spd);
    SetDlgItemTextA(w,SE_INFO,b);InvalidateRect(GetDlgItem(w,SE_WAVE),NULL,TRUE);
}
static void se_draw(const DRAWITEMSTRUCT *d,const sData *s) {
    HDC dc=d->hDC;RECT r=d->rcItem;
    FillRect(dc,&r,GetSysColorBrush(COLOR_WINDOW));FrameRect(dc,&r,GetSysColorBrush(COLOR_3DSHADOW));
    int n=pp_frame_count(s),b=pp_frame_bytes(s);if(!n)return;
    InflateRect(&r,-3,-3);int w=r.right-r.left,h=r.bottom-r.top;if(w<=0||h<=0)return;
    if(s->loopBeg>=0&&s->loopSize>0&&s->loopBeg<=s->size&&s->loopSize<=s->size-s->loopBeg){
        RECT lr=r;lr.left=r.left+(int)((int64_t)w*s->loopBeg/s->size);lr.right=r.left+(int)((int64_t)w*(s->loopBeg+s->loopSize)/s->size);
        HBRUSH shade=CreateSolidBrush(RGB(218,231,247));if(shade){FillRect(dc,&lr,shade);DeleteObject(shade);}
    }
    int channels=s->stereo?2:1,lane=h/channels;
    HPEN axis=CreatePen(PS_SOLID,1,RGB(180,180,180)),wave=CreatePen(PS_SOLID,1,RGB(32,71,110));
    if(!axis||!wave){if(axis)DeleteObject(axis);if(wave)DeleteObject(wave);return;}
    HGDIOBJ old=SelectObject(dc,axis);
    for(int c=0;c<channels;c++){
        int mid=r.top+c*lane+lane/2,half=lane/2-2;if(half<1)half=1;
        SelectObject(dc,axis);MoveToEx(dc,r.left,mid,NULL);LineTo(dc,r.right,mid);
        SelectObject(dc,wave);
        for(int x=0;x<w;x++){
            int a=(int)((int64_t)x*n/w),z=(int)((int64_t)(x+1)*n/w);
            if(z<=a)z=a+1;if(z>n)z=n;
            int lo=32767,hi=-32768;
            /* Bound work for very long samples. */
            int stride=(z-a)/256;if(stride<1)stride=1;
            for(int i=a;i<z;i+=stride){int v=pp_pcm_value(s,i,c);if(v<lo)lo=v;if(v>hi)hi=v;}
            int y1=mid-hi*half/32768,y2=mid-lo*half/32768;
            MoveToEx(dc,r.left+x,y1,NULL);LineTo(dc,r.left+x,y2+1);
        }
    }
    SelectObject(dc,old);DeleteObject(axis);DeleteObject(wave);
}
static INT_PTR CALLBACK se_proc(HWND w,UINT msg,WPARAM wp,LPARAM lp){
    PPSampleDialog *ctx=(PPSampleDialog*)GetWindowLongPtrW(w,DWLP_USER);
    switch(msg){
    case WM_INITDIALOG:{
        ctx=(PPSampleDialog*)lp;SetWindowLongPtrW(w,DWLP_USER,(LONG_PTR)ctx);
        char title[80];snprintf(title,sizeof title,"Instrument %03d - Sample Editor",ctx->slot+1);SetWindowTextA(w,title);
        RECT r={0,0,624,400};AdjustWindowRectEx(&r,(DWORD)GetWindowLongPtrW(w,GWL_STYLE),FALSE,(DWORD)GetWindowLongPtrW(w,GWL_EXSTYLE));
        SetWindowPos(w,NULL,0,0,r.right-r.left,r.bottom-r.top,SWP_NOMOVE|SWP_NOZORDER);
        se_control(w,"STATIC","Sample",0,0,12,12,68,22);
        se_control(w,"COMBOBOX","",CBS_DROPDOWNLIST|WS_VSCROLL|WS_TABSTOP,SE_LIST,84,8,526,220);
        for(int i=0;i<ctx->song->fid[ctx->slot].numSamples&&i<MAXSAMPLE;i++){
            sData *s=pp_get_sample(ctx->song,ctx->slot,i);char b[80];snprintf(b,sizeof b,"%02d  %.31s",i+1,s?s->name:"(missing)");
            SendDlgItemMessageA(w,SE_LIST,CB_ADDSTRING,0,(LPARAM)b);
        }
        SendDlgItemMessageA(w,SE_LIST,CB_SETCURSEL,ctx->index,0);
        se_control(w,"STATIC","",SS_OWNERDRAW,SE_WAVE,12,40,598,156);
        se_control(w,"STATIC","",0,SE_INFO,12,202,598,20);
        se_field(w,"Instrument name",SE_INSTR,12,232,178,0);
        se_field(w,"Sample name",SE_NAME,316,232,182,0);
        se_field(w,"Sample rate (Hz)",SE_RATE,12,262,178,1);
        se_field(w,"Volume (0-64)",SE_VOLUME,316,262,182,1);
        se_field(w,"Loop start (frame)",SE_START,12,292,178,1);
        se_field(w,"Loop end (exclusive)",SE_END,316,292,182,1);
        se_control(w,"STATIC","Loop mode",0,0,12,322,110,22);
        se_control(w,"COMBOBOX","",CBS_DROPDOWNLIST|WS_TABSTOP,SE_MODE,124,318,178,100);
        SendDlgItemMessageA(w,SE_MODE,CB_ADDSTRING,0,(LPARAM)"Off");
        SendDlgItemMessageA(w,SE_MODE,CB_ADDSTRING,0,(LPARAM)"Forward");
        SendDlgItemMessageA(w,SE_MODE,CB_ADDSTRING,0,(LPARAM)"Ping-pong");
        se_control(w,"BUTTON","Apply",BS_DEFPUSHBUTTON|WS_TABSTOP,SE_APPLY,410,356,94,28);
        se_control(w,"BUTTON","Close",BS_PUSHBUTTON|WS_TABSTOP,IDCANCEL,516,356,94,28);
        se_reload(w,ctx);return TRUE;}
    case WM_DRAWITEM:
        if(ctx&&wp==SE_WAVE){se_draw((const DRAWITEMSTRUCT*)lp,pp_get_sample(ctx->song,ctx->slot,ctx->index));return TRUE;}break;
    case WM_COMMAND:
        if(!ctx)break;
        if(LOWORD(wp)==SE_LIST&&HIWORD(wp)==CBN_SELCHANGE){
            int i=(int)SendDlgItemMessageA(w,SE_LIST,CB_GETCURSEL,0,0);if(i>=0){ctx->index=i;se_reload(w,ctx);}return TRUE;
        }
        if(LOWORD(wp)==SE_APPLY){
            BOOL a,b,c,d;int rate=(int)GetDlgItemInt(w,SE_RATE,&a,FALSE),vol=(int)GetDlgItemInt(w,SE_VOLUME,&b,FALSE);
            int start=(int)GetDlgItemInt(w,SE_START,&c,FALSE),end=(int)GetDlgItemInt(w,SE_END,&d,FALSE);
            int mode=(int)SendDlgItemMessageA(w,SE_MODE,CB_GETCURSEL,0,0);char name[32],ins[32];
            GetDlgItemTextA(w,SE_NAME,name,sizeof name);GetDlgItemTextA(w,SE_INSTR,ins,sizeof ins);
            if(!a||!b||(mode&&(!c||!d))||!pp_sample_settings(ctx->song,ctx->slot,ctx->index,rate,vol,start,end,mode,name,ins))
                MessageBoxA(w,"Check rate, volume and loop bounds. An active loop needs at least two frames.","Sample Editor",MB_OK|MB_ICONWARNING);
            else {ctx->changed=1;se_reload(w,ctx);}return TRUE;
        }
        if(LOWORD(wp)==IDCANCEL){EndDialog(w,ctx->changed);return TRUE;}break;
    case WM_CLOSE:EndDialog(w,ctx?ctx->changed:0);return TRUE;
    }
    return FALSE;
}
static int pp_sample_dialog(HWND owner,MADMusic *song,int slot) {
    if(!song||!song->fid||slot<0||slot>=MAXINSTRU||song->fid[slot].numSamples<1){MessageBoxA(owner,"Choose an instrument with samples first.","Sample Editor",MB_OK|MB_ICONINFORMATION);return 0;}
    struct { DLGTEMPLATE d;WORD menu,cls,title; } t={0};
    t.d.style=WS_POPUP|WS_CAPTION|WS_SYSMENU|DS_MODALFRAME|DS_CENTER;t.d.cx=310;t.d.cy=220;t.d.cdit=0;
    PPSampleDialog ctx={song,slot,0,0};INT_PTR result=DialogBoxIndirectParamW(GetModuleHandleW(NULL),&t.d,owner,se_proc,(LPARAM)&ctx);
    if(result==-1)MessageBoxA(owner,"Unable to open Sample Editor.","PlayerPRO 2026",MB_OK|MB_ICONERROR);
    return ctx.changed;
}
#endif
