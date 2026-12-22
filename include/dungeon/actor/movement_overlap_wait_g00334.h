#ifndef DUNGEON_ACTOR_MOVEMENT_OVERLAP_WAIT_G00334_H
#define DUNGEON_ACTOR_MOVEMENT_OVERLAP_WAIT_G00334_H
struct ActorRecord;
#include "dungeon/level.h"

struct SpriteFrameState;
/* Movement overlap wait shared declarations. */

#include "common.h"
#include "shared/record_ptrs.h"
#include "shared/dungeon_status.h"

#include "dungeon/player/object/action_state.h"
void update_map_cell_flags_with_item_limit(s32 x, s32 y, u16 flags);
struct ObjectPosition;
extern void begin_actor_random_warp(struct ActorRecord *entity, struct ObjectPosition *unused_position, struct SpriteFrameState *sprite, struct ActorRecord *entity_state);

/* Functions defined in this file. */
void begin_actor_overlap_wait(struct ActorRecord *entity, ObjectPosition *unused_position, SpriteFrameState *unused_sprite, ActorRecord *unused_actor);

#endif
