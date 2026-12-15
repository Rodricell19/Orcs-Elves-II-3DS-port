#include "game.h"
#include "shield.inc"
int ctr_map_open(void) {
    return g_app && g_app->canvas && g_app->canvas->state == 5;
}

/* Use the inventory artwork shipped in the player's OE2 data files. */
int ctr_equipment_state(void) {
    if(!g_app || !g_app->player || !g_app->canvas || !g_app->entityDefs ||
       !g_app->canvas->imgIcons.bitmap || !g_app->game || !g_app->canvas->mapId) return -1;
    Player *p=g_app->player;
    int armor=p->ce.armor;
    if(armor<0)armor=0;
    if(armor>999)armor=999;
    return (p->weapons?(p->ce.weapon+1)&15:0) | ((p->ce.armorType&15)<<4) | (armor<<8) | ((p->equippedRing&15)<<20);
}
static void icon(uint16_t *dst,Image *img,int sx,int sy,int w,int h,int x,int y) {
    IBitmap *b=img->bitmap;
    if(!b || !b->px || sx<0 || sy<0 || sx+w>b->width || sy+h>b->height)return;
    for(int j=0;j<h;j++)for(int i=0;i<w;i++){
        uint16_t c=b->px[(sy+j)*b->pitch+sx+i];
        if(c!=b->transparent)dst[(x+i)*240+239-y-j]=c;
    }
}
void ctr_draw_equipment(uint16_t *dst,int state) {
    if(state<0)return;
    int w=(state&15)-1, ring=(state>>20)&15,points=(state>>8)&1023;
    if(w>=0 && w<11){
        EntityDef *def=EntityDefs_find(g_app->entityDefs,6,1,w);
        if(def)icon(dst,&g_app->canvas->imgIcons,(def->subId%16)*24,(def->subId/16)*24,24,24,8,8);
    }
    if(ring>0 && ring<=8)
        icon(dst,&g_app->canvas->imgIconsRings,0,(ring-1)*18,18,18,49,11);
    unsigned style=(state>>4)&15;
    if(style>3)style=0;
    for(int y=0;y<35;y++)for(int x=0;x<34;x++) {
        uint16_t pixel=shields[(style*35+y)*34+x];
        if(pixel!=0xf81f)dst[(282+x)*240+239-2-y]=pixel;
    }
    static const char *digits[]={"75557","26227","71747","71717","55711","74717","74757","71111","75757","75717"};
    int n=points>=100?3:points>=10?2:1, left=299-(n*8-2)/2;
    for(int k=n-1;k>=0;k--,points/=10)for(int y=0;y<5;y++)for(int x=0;x<3;x++)
        if((digits[points%10][y]-'0') & (4>>x))
            for(int j=0;j<2;j++)for(int i=0;i<2;i++)
                dst[(left+k*8+x*2+i)*240+239-12-y*2-j]=0xff78;
}
void ctr_open_equipment(int category) {
    if(g_app && g_app->canvas && g_app->canvas->state==3 && !g_app->player->isFamiliar && !g_app->player->statusEffects[9].turns)
        MenuSystem_setMenu(g_app->menuSystem,0x1f5+category);
}
