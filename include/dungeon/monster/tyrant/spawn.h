#ifndef DUNGEON_MONSTER_TYRANT_SPAWN_H
#define DUNGEON_MONSTER_TYRANT_SPAWN_H

#include "common.h"

struct ActorRecord;
struct ActorRecord *spawn_tyrant_slot_a(s16 spawn_flags, s16 tile_x, s16 tile_y, s16 spawn_height);
struct ActorRecord *spawn_tyrant_slot_d(s16 spawn_flags, s16 tile_x, s16 tile_y, s16 spawn_height);

struct ActorRecord *spawn_tyrant_slot_c(s16 spawn_flags, s16 tile_x, s16 tile_y, s16 spawn_height);

struct ActorRecord;
struct ObjectPosition;
struct SpriteFrameState;

/* The slot F spawner installs this placement of update_dungeon_actor_behavior. */
void tyrant_slot_f_action_callback(struct ActorRecord *body, struct ObjectPosition *position,
                                   struct SpriteFrameState *sprite, struct ActorRecord *actor);

#endif
