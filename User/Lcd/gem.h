#ifndef __GEM_H
#define __GEM_H

#include <stdint.h>

/* Avoid depending on game.h here; use fixed 12x12 mask. */
#define GEM_W 12
#define GEM_H 12

/* 12x12 diamond-shaped mask (1 = opaque, 0 = transparent)
   Generated to approximate the uploaded gem silhouette.
*/
static const uint8_t GEM_MASK[GEM_W * GEM_H] = {
    /* row 0 */ 0,0,0,0,1,1,1,1,1,0,0,0,
    /* row 1 */ 0,0,0,1,1,1,1,1,1,1,0,0,
    /* row 2 */ 0,0,1,1,1,1,1,1,1,1,1,0,
    /* row 3 */ 0,1,1,1,1,1,1,1,1,1,1,1,
    /* row 4 */ 1,1,1,1,1,1,1,1,1,1,1,1,
    /* row 5 */ 1,1,1,1,1,1,1,1,1,1,1,1,
    /* row 6 */ 1,1,1,1,1,1,1,1,1,1,1,1,
    /* row 7 */ 0,1,1,1,1,1,1,1,1,1,1,1,
    /* row 8 */ 0,0,1,1,1,1,1,1,1,1,1,0,
    /* row 9 */ 0,0,0,1,1,1,1,1,1,1,0,0,
    /* row10 */ 0,0,0,0,1,1,1,1,1,0,0,0,
    /* row11 */ 0,0,0,0,0,1,1,0,0,0,0,0
};

#endif /* __GEM_H */
