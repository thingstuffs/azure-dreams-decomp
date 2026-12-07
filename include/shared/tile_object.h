#ifndef SHARED_TILE_OBJECT_H
#define SHARED_TILE_OBJECT_H

#include "common.h"
#include "shared/sprite_frame_state.h"

/* The static reference sprite: the sprite record the dungeon and town scene setups clear (twelve words) and
 * attach to the player view's scene node; actor movement and room checks read its tile pair and room index.
 * The three words after it are the menu item selection record (dungeon/menu/state.h), declared separately. */
extern SpriteFrameState reference_tile_object;
/* The tile pair of the reference sprite read as one halfword. */
extern u16 reference_tile_position_alias;

#endif
