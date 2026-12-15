#include "art_ds.h"
#include "art_ds.inc"
int ctr_sprite_art(int index,const int16_t **shape,uint8_t **pixels) {
    if((unsigned)index >= sizeof(frames)/sizeof(frames[0]) || !frames[index].shape) return 0;
    *shape=spans+(frames[index].shape-1);
    *pixels=(uint8_t *)(texels+frames[index].tex);
    return 1;
}
