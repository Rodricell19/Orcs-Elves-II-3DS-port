#ifndef OE_SCENE_AA_H
#define OE_SCENE_AA_H
static int detail_enabled = 1;
void ctr_toggle_scene_aa(void) { detail_enabled = !detail_enabled; }

/* Coverage for one pixel at the junction between a wall and a flat.
 * RGB565 red and blue can be blended together in disjoint packed lanes. */
static inline unsigned edge_coverage(unsigned wall,unsigned flat,unsigned alpha) {
    unsigned rb=((wall&0xf81f)*alpha+(flat&0xf81f)*(32-alpha)+0x8010)>>5;
    unsigned g=((wall&0x07e0)*alpha+(flat&0x07e0)*(32-alpha)+0x200)>>5;
    return (rb&0xf81f)|(g&0x07e0);
}

/* Narrow the interpolation band on magnified sprites. */
static inline unsigned crisp_weight(unsigned weight) {
    int w=(int)weight*2-16;
    return w<0?0:w>32?32:(unsigned)w;
}
#endif
