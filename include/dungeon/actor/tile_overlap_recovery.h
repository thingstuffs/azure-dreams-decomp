#ifndef DUNGEON_ACTOR_TILE_OVERLAP_RECOVERY_H
#define DUNGEON_ACTOR_TILE_OVERLAP_RECOVERY_H
#include "dungeon/level/update_map_cell_flags_with_item_limit_api.h"
struct ActorRecord;
#include "dungeon/level.h"

struct SpriteFrameState;
/* Movement overlap wait shared declarations. */

#include "common.h"
#include "shared/record_ptrs.h"
#include "shared/dungeon_status.h"

#include "dungeon/player/object/action_state.h"
struct ObjectPosition;
extern void begin_actor_random_warp(struct ActorRecord *body, struct ObjectPosition *unused_position,
                                    struct SpriteFrameState *sprite, struct ActorRecord *actor);

void begin_actor_settle(struct ActorRecord *body, ObjectPosition *unused_position, SpriteFrameState *unused_sprite,
                        ActorRecord *unused_actor);

#endif
