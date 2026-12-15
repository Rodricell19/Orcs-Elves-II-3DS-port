/* Image-space camera interpolation. No second game update or visibility pass. */
#include "game.h"
#include <math.h>
enum { W=400,H=240 };
typedef struct {
    int valid,map,x,y,angle,left,top,w,h;
    uint16_t world[W*H];
    float distance[W];
} View;
static View views[2];
static unsigned slot;
static int captured;
static uint16_t middle[W*H];

void ctr_capture_view(Render *r, Canvas *c) {
    View *v=&views[slot^=1];
    captured=1;
    v->valid=c->state==3 && !c->snapView && !Game_isCinematicActive(g_app->game)
        && r->fbOffsetX>=0 && r->fbOffsetY>=0 && r->width>0 && r->height>0
        && r->fbOffsetX+r->width<=W && r->fbOffsetY+r->height<=H;
    if(!v->valid)return;
    v->map=c->mapId;v->x=r->viewX;v->y=r->viewY;v->angle=r->viewAngle;
    v->left=r->fbOffsetX;v->top=r->fbOffsetY;v->w=r->width;v->h=r->height;
    IBitmap *b=Brew_screen();
    for(int y=0;y<v->h;y++)
        memcpy(v->world+y*W,b->px+(v->top+y)*b->pitch+v->left,v->w*2);
    for(int x=0;x<v->w;x++){
        float z=r->columnDepth[x]*(175.5f/65536.f);
        v->distance[x]=fminf(1024.f,fmaxf(24.f,z));
    }
}

typedef struct {int x,step,first;} Column;
static Column project(const View *v,int x,float ca,float sa,float forward,float side){
    const float focal=87.75f, center=(v->w-1)*.5f;
    float ray=(x-center)/focal, invz=1.f/v->distance[x];
    float z=ca-sa*ray-forward*invz;
    if(z<.25f)return (Column){-1,0,0};
    float scale=1.f/z;
    int sx=(int)floorf(center+focal*(sa+ca*ray-side*invz)*scale+.5f);
    return (Column){sx,(int)(scale*65536.f),(int)((v->h-1)*.5f*(1.f-scale)*65536.f+32768.f)};
}
const uint16_t *ctr_midframe(const uint16_t *fb,int pitch){
    View *v=&views[slot],*p=&views[slot^1];
    if(!captured || !g_app || g_app->canvas->state!=3){v->valid=0;captured=0;return NULL;}
    captured=0;
    if(!v->valid||!p->valid||v->map!=p->map||v->w!=p->w||v->h!=p->h||pitch!=W)return NULL;
    int dx=v->x-p->x,dy=v->y-p->y,da=((v->angle-p->angle+512)&1023)-512;
    if((!dx&&!dy&&!da)||abs(dx)>32||abs(dy)>32||abs(da)>128)return NULL;
    memcpy(middle,fb,sizeof(middle));
    float a=v->angle*(6.2831853f/1024.f),b=p->angle*(6.2831853f/1024.f);
    float ca,sa;
    /* Use the shortest arc across north. */
    ca=cosf(da*(3.14159265f/1024.f));sa=sinf(da*(3.14159265f/1024.f));
    float f=(dx*cosf(a)-dy*sinf(a))*.5f,l=(dx*sinf(a)+dy*cosf(a))*.5f;
    float pf=-(dx*cosf(b)-dy*sinf(b))*.5f,pl=-(dx*sinf(b)+dy*cosf(b))*.5f;
    for(int x=0;x<v->w;x++){
        Column cur=project(v,x,ca,sa,f,l),prev=project(p,x,ca,-sa,pf,pl);
        for(int y=0;y<v->h;y++){
            int i=(y+v->top)*W+x+v->left;
            int cy=cur.first>>16,py=prev.first>>16;
            if(fb[i]==v->world[y*W+x]){
                if((unsigned)cur.x<(unsigned)v->w && (unsigned)cy<(unsigned)v->h)
                    middle[i]=v->world[cy*W+cur.x];
                else if((unsigned)prev.x<(unsigned)p->w && (unsigned)py<(unsigned)p->h)
                    middle[i]=p->world[py*W+prev.x];
            }
            cur.first+=cur.step;prev.first+=prev.step;
        }
    }
    return middle;
}
