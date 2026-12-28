#ifndef DUNGEON_OVL_19C6800_H
#define DUNGEON_OVL_19C6800_H
struct SpriteFrameState;
struct ObjectPosition;
#include "modules/dungeon_native_abi.h"
#include "sdk/libgpu.h"
struct SpriteTrailBody;
s32 draw_chained_trail_quads(struct SpriteTrailBody *, struct ObjectPosition *unused_position, struct SpriteFrameState *unused_sprite);
/* Texture-page and palette identifiers are 16-bit values; both signed and
 * unsigned caller views preserve the same low halfword stored by retail. */
#endif
