#ifndef DUNGEON_PLAYER_ACTOR_SPRITE_SOURCES_H
#define DUNGEON_PLAYER_ACTOR_SPRITE_SOURCES_H

#include "common.h"
#include "shared/sprite_source.h"

struct SpriteAttachmentEntry;

/* Direction-indexed attachment sources filled by dungeon level setup. */
extern struct SpriteAttachmentEntry *unequipped_actor_sprite_sources[];
extern struct SpriteAttachmentEntry *equipped_actor_sprite_sources[];
extern struct SpriteAttachmentEntry *attack_followup_actor_sprite_sources[];
extern struct SpriteAttachmentEntry **actor_direction_sprites;

/* Eight camera-relative directions for movement and for the pending action. */
extern SpriteSourceEntry *actor_movement_frames[8];
extern SpriteSourceEntry *actor_action_frames[8];

/* Default frames have a second group of eight directions at byte offset 0x20. */
extern void *actor_default_frames[];
extern void *actor_alternate_frames[8];

#endif
