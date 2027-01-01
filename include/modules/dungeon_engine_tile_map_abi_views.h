#ifndef TILE_MAP_ABI_VIEWS_H
#define TILE_MAP_ABI_VIEWS_H
#include "common.h"
/* The tile finder uses only the low halfwords of the coordinates and height, but the arguments are declared
 * as words, as the original passes them. This is another declaration of the same function. */
struct ActorRecord *tile_finder_words(struct ActorRecord *actor, s32 x, s32 y, s32 height) __asm__("func_8009B25C");
#endif
