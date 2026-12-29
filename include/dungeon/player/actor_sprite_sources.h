#ifndef DUNGEON_PLAYER_ACTOR_SPRITE_SOURCES_H
#define DUNGEON_PLAYER_ACTOR_SPRITE_SOURCES_H

#include "common.h"
#include "shared/sprite_source.h"

struct SpritePartCommand;

/* Direction-indexed attachment sources filled by dungeon level setup. */
extern struct SpritePartCommand *unequipped_actor_sprite_sources[];
extern struct SpritePartCommand *equipped_actor_sprite_sources[];
extern struct SpritePartCommand *attack_followup_actor_sprite_sources[];
extern struct SpritePartCommand **actor_direction_sprites;

/* Eight camera-relative directions for movement and for the pending action. */
extern SpriteSourceEntry *actor_movement_frames[8];
extern SpriteSourceEntry *actor_action_frames[8];

/* Frames of the player as a frog: two groups of eight directions, the second from entry 8 on. */
extern SpriteSourceEntry *player_frog_direction_frames[];
extern SpriteSourceEntry *player_frog_jump_direction_frames[8];

#endif
