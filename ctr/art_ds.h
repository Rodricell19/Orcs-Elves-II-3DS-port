#ifndef OE_ART_DS_H
#define OE_ART_DS_H
#include <stdint.h>
/* Select a converted DS frame, preserving OE2's active light palette. */
int ctr_sprite_art(int index,const int16_t **shape,uint8_t **pixels);
#endif
