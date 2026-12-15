#ifndef OE_MASTER_AUDIO_H
#define OE_MASTER_AUDIO_H
#include <stdlib.h>
#include <stdint.h>
#include <math.h>

/* Adapt gain and presence to the actual recording. Compare first-difference
 * energy to signal energy so hissy or percussive samples don't get brighter. */
static void master_pcm(int16_t *pcm, int count) {
    if (count < 1) return;
    int64_t total = 0;
    for (int i=0; i<count; ++i) total += pcm[i];
    int dc = (int)(total/count);
    double energy=0, edges=0;
    int previous=pcm[0], peak=0;
    for (int i=0; i<count; ++i) {
        int x=pcm[i]-dc, delta=pcm[i]-previous;
        energy += (double)x*x;
        edges += (double)delta*delta;
        if (abs(x)>peak) peak=abs(x);
        previous=pcm[i];
    }
    if (!peak) {
        for (int i=0; i<count; ++i) pcm[i]=0;
        return;
    }
    double rms=sqrt(energy/count);
    /* Preserve deliberately quiet ambience and allow room for overlapping FX. */
    double gain=fmin(1.30,fmax(.86,4100./fmax(1.,rms)));
    double presence=.13*fmax(0.,1.-edges/energy);
    gain=fmin(gain,28500./(peak*(1.+2.*presence)));
    int level=(int)(4096.*gain), clarity=(int)(4096.*presence);
    int low=pcm[0]-dc;
    for (int i=0; i<count; ++i) {
        int x=pcm[i]-dc;
        low+=(x-low)/3;
        int y=(x+(x-low)*clarity/4096)*level/4096;
        /* Two ms at either boundary prevents clicks on replay or loop wraps. */
        int edge=i<count-1-i ? i : count-1-i;
        if (edge<16) y=y*edge/16;
        pcm[i]=(int16_t)y;
    }
}
#endif
