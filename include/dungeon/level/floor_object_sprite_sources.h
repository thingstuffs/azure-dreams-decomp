#ifndef DUNGEON_LEVEL_FLOOR_OBJECT_SPRITE_SOURCES_H
#define DUNGEON_LEVEL_FLOOR_OBJECT_SPRITE_SOURCES_H

#include "common.h"

/* The picture of a trap. UNION: bit 31 of word decides (FLOOR_SPRITE_IS_LIST). Set: list, the entries of an animation, and
 * with FLOOR_SPRITE_FLAT as well one that lies flat on the floor. Clear: part, the commands of one still picture, and
 * restore_spawns_and_place_floor_traps adds the bit before it stores it; 0 for none. The marks lie in bits that do not change
 * which memory the address reaches. */
typedef union FloorObjectSpriteSource {
    s32 tagged_address;
    struct SpriteSourceEntry *list;
    struct SpritePartTexture *part;
} FloorObjectSpriteSource;

/* The picture of each trap by its type, 20 of them. */
extern FloorObjectSpriteSource floor_object_sprite_sources[];
#define FLOOR_SPRITE_IS_LIST(word) ((word) < 0)
#define FLOOR_SPRITE_FLAT 0x20000000

#endif
