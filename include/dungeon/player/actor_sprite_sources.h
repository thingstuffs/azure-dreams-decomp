#ifndef DUNGEON_PLAYER_ACTOR_SPRITE_SOURCES_H
#define DUNGEON_PLAYER_ACTOR_SPRITE_SOURCES_H

#include "common.h"
#include "shared/sprite_source.h"

/* Direction-indexed source words filled by dungeon level setup. */
extern s32 unequipped_actor_sprite_sources[];
extern s32 equipped_actor_sprite_sources[];
extern s32 *actor_direction_sprites;

/* Eight camera-relative directions for movement and for the pending action. */
extern SpriteSourceEntry *actor_movement_frames[8];
extern SpriteSourceEntry *actor_action_frames[8];

/* Default frames have a second group of eight directions at byte offset 0x20. */
extern void *actor_default_frames[];
extern void *actor_alternate_frames[8];

#endif
