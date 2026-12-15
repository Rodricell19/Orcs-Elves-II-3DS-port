#include <3ds.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "platform.h"
#include "standalone_bridge.h"
#include "labels.h"
#include "use_es.h"
extern int Language_isSpanish(void);
static int panelLanguage[2] = {-1,-1};

extern int ctr_map_open(void);
extern int ctr_equipment_state(void);
extern void ctr_draw_equipment(uint16_t *, int);
extern void ctr_open_equipment(int);
static bool graphics;

static uint32_t previous;
static int touchKey;
static const struct {u32 button;int avk;} keys[]={
 {KEY_DUP,AVK_UP},{KEY_DDOWN,AVK_DOWN},{KEY_DLEFT,AVK_LEFT},{KEY_DRIGHT,AVK_RIGHT},
 {KEY_A,AVK_SELECT},{KEY_B,AVK_SOFT1},{KEY_L,AVK_1},{KEY_R,AVK_3},
 {KEY_X,AVK_7},{KEY_Y,AVK_9},{KEY_SELECT,AVK_POUND},{KEY_START,AVK_SOFT1}};
static void init_display(void){
 if(graphics)return;
 gfxInit(GSP_RGB565_OES,GSP_RGB565_OES,false);
 graphics=true;
}
int Plat_init(int w,int h,const char *title){
 (void)title; init_display(); osSetSpeedupEnable(true); 

 if(w!=400 || h!=240)return -1;
 return 0;
}
void Plat_shutdown(void){Audio_shutdown();if(graphics)gfxExit();graphics=false;}
uint32_t Plat_uptimeMs(void) {
    static uint64_t start;
    static bool initialized;
    uint64_t now = svcGetSystemTick();
    if (!initialized) {
        start = now;
        initialized = true;
    }
    /* Combat timers use zero as a sentinel and expect session-relative time. */
    return 1u + (uint32_t)(((now - start) * 1000ULL) / SYSCLOCK_ARM11);
}
void Plat_setVirtualClock(int e,uint32_t t){(void)e;(void)t;}
void Plat_delay(uint32_t ms){svcSleepThread((s64)ms*1000000);}
void Plat_vibrate(int ms){(void)ms;}
void Plat_setWindowTitle(const char*s){(void)s;}
int Plat_isMinimized(void){return 0;}
void Plat_showError(const char *title,const char *message){
 init_display();consoleInit(GFX_BOTTOM,NULL);printf("%s\n\n%s\n\nSTART: salir",title,message);
 while(aptMainLoop()){hidScanInput();if(hidKeysDown()&KEY_START)break;gspWaitForVBlank();}
}
static u16 *panelBuffer[2];
static bool mapOnBuffer[2];
static u16 lastScene[400*240];
static bool wasMap;
static const u16 *lastPresented;
static int equipOnBuffer[2];

static void display_frame(const uint16_t *pixels,int pitch){
 if(OE_shouldSkipPresent())return;
 /* Leave the last swap asynchronous: the next game tick can simulate while
  * the LCD latches it. Reuse a back buffer only after both swaps finish. */
 while(gspIsPresentPending(GFX_TOP) || gspIsPresentPending(GFX_BOTTOM))
   gspWaitForVBlank();
 bool map=ctr_map_open();
 u16 *top=(u16*)gfxGetFramebuffer(GFX_TOP,GFX_LEFT,NULL,NULL);
 u16 *bottom=(u16*)gfxGetFramebuffer(GFX_BOTTOM,GFX_LEFT,NULL,NULL);
 int i=bottom==panelBuffer[0] || !panelBuffer[0] ? 0 : 1;
 int equipment=ctr_equipment_state();
 int lang=Language_isSpanish();
 bool redraw=panelLanguage[i]!=lang || panelBuffer[i]!=bottom || mapOnBuffer[i]!=map || equipOnBuffer[i]!=equipment;
 equipOnBuffer[i]=equipment;
 panelLanguage[i]=lang;
 panelBuffer[i]=bottom;
 mapOnBuffer[i]=map;
 if(!map) {
   /* Read short adjacent rows of the source while transposing for the LCD. */
   for(int y=0;y<240;y+=8)for(int x=0;x<400;x++){
     const u16 *src=pixels+y*pitch+x;
     u16 *dst=top+x*240+239-y;
     for(int k=0;k<8;k++)dst[-k]=src[k*pitch];
   }
   lastPresented=top;
 }else{
   if(!wasMap && lastPresented){
     for(unsigned k=0;k<400*240;k++){
       unsigned c=lastPresented[k];
       lastScene[k]=((((c&0xf81f)*5)>>3)&0xf81f)|((((c&0x07e0)*5)>>3)&0x07e0);
     }
   }
   memcpy(top,lastScene,sizeof(lastScene));
 }
 wasMap=map;
 if(redraw){memcpy(bottom,panel_base,sizeof(panel_base));if(lang) for(int x=0;x<46;x++) for(int y=0;y<46;y++)
    bottom[(137+x)*240+239-63-y]=use_es[x*46+y];
  ctr_draw_equipment(bottom,equipment);}
 if(map){
   /* Copy the game's rendered automap: includes its doors, walls and cursor. */
   for(int x=0;x<176;x++)for(int y=0;y<200;y++)
     bottom[(72+x)*240+234-y]=pixels[(20+y)*pitch+112+x];
 }
 GSPGPU_FlushDataCache(top,400*240*2);
 if(redraw || map)GSPGPU_FlushDataCache(bottom,320*240*2);
 gfxSwapBuffers();
}
extern const uint16_t *ctr_midframe(const uint16_t *, int);
void Plat_present(const uint16_t *pixels,int pitch){
 const u16 *middle=ctr_midframe(pixels,pitch);
 if(middle)display_frame(middle,400);
 display_frame(pixels,pitch);
}
int Plat_pollEvents(PlatKeyEvent *ev,int max,int *count){
 *count=0;if(!aptMainLoop())return 0;hidScanInput();
 /* ZL switches only the world render target. */
 extern void ctr_toggle_scene_aa(void);
 if(hidKeysDown() & KEY_ZL) ctr_toggle_scene_aa();
 u32 held=hidKeysHeld();if((held&(KEY_START|KEY_SELECT))==(KEY_START|KEY_SELECT))return 0;
 for(unsigned i=0;i<sizeof(keys)/sizeof(*keys)&&*count<max;i++){
   u32 b=keys[i].button;if((held^previous)&b)ev[(*count)++]=(PlatKeyEvent){keys[i].avk,!!(held&b),0};
 }
 if((held^previous)&held&KEY_TOUCH){
   touchPosition p;hidTouchRead(&p);touchKey=0;
   int dx=(int)p.px-160, dy=(int)p.py-86;
   int radius=dx*dx+dy*dy;
   if(ctr_map_open())touchKey=AVK_POUND;
   else if(p.py<=37 && p.px<=38)ctr_open_equipment(0);
   else if(p.py<=37 && p.px>=40 && p.px<=76)ctr_open_equipment(1);
   else if(p.px >= 275 && p.py >= 195)ctr_open_equipment(2);
   else if(radius<=26*26)touchKey=AVK_SELECT;
   else if(radius<=64*64) {
     if(abs(dx)>abs(dy))touchKey=dx<0?AVK_LEFT:AVK_RIGHT;
     else touchKey=dy<0?AVK_UP:AVK_DOWN;
   } else if(p.py>=202 && p.py<=237){
     if(abs((int)p.px-23)<=17)touchKey=AVK_POUND;
     else if(abs((int)p.px-159)<=17)touchKey=AVK_9;

   }
   if(touchKey&&*count<max)ev[(*count)++]=(PlatKeyEvent){touchKey,1,0};
 }else if(!(held&KEY_TOUCH)&&touchKey&&*count<max){ev[(*count)++]=(PlatKeyEvent){touchKey,0,0};touchKey=0;}
 previous=held;return 1;
}
static bool dsp;
static ndspWaveBuf waves[CTR_AUDIO_CHANNELS];
int Audio_init(void){dsp=R_SUCCEEDED(ndspInit());return dsp?0:-1;}
void Audio_stop(int ch){
 if(!dsp||(unsigned)ch>=CTR_AUDIO_CHANNELS)return;
 ndspChnWaveBufClear(ch);if(waves[ch].data_vaddr)linearFree((void*)waves[ch].data_vaddr);
 memset(&waves[ch],0,sizeof(waves[ch]));
}
void Audio_shutdown(void){if(dsp){for(int i=0;i<CTR_AUDIO_CHANNELS;i++)Audio_stop(i);ndspExit();dsp=false;}}
void Audio_play(int ch,const int16_t *pcm,int n,int rate,int loops){
 if(!dsp||(unsigned)ch>=CTR_AUDIO_CHANNELS||!pcm||n<=0)return;
 Audio_stop(ch);void *p=linearAlloc((size_t)n*2);if(!p)return;
 memcpy(p,pcm,n*2);DSP_FlushDataCache(p,n*2);
 ndspChnSetInterp(ch,NDSP_INTERP_POLYPHASE);ndspChnSetFormat(ch,NDSP_FORMAT_MONO_PCM16);ndspChnSetRate(ch,rate);
 waves[ch].data_vaddr=p;waves[ch].nsamples=n;waves[ch].looping=loops<0;
 ndspChnWaveBufAdd(ch,&waves[ch]);
}
int Audio_isPlaying(int ch){return dsp&&(unsigned)ch<CTR_AUDIO_CHANNELS&&(waves[ch].status==NDSP_WBUF_QUEUED||waves[ch].status==NDSP_WBUF_PLAYING);}
void Audio_setVolume(int ch,int v){if(dsp&&(unsigned)ch<CTR_AUDIO_CHANNELS){float mix[12]={v*.01f,v*.01f};ndspChnSetMix(ch,mix);}}
void Audio_pauseAll(int p){if(dsp)for(int ch=0;ch<CTR_AUDIO_CHANNELS;ch++)ndspChnSetPaused(ch,p!=0);}
