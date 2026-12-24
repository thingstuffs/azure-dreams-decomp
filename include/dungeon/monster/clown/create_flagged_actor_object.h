#ifndef DUNGEON_OVL_7F559800_H
#define DUNGEON_OVL_7F559800_H
#include "common.h"
#include "shared/object_node.h"
#include "shared/slus_callbacks.h"
#include "shared/position_views.h"
#include "dungeon/actor.h"
#include "dungeon/actor/animation.h"
#include "engine/node/allocation.h"
#include "engine/node.h"
#include "dungeon/actor/status.h"
#include "dungeon/system/random.h"
struct ObjectNodeHeader;

void clown_object_callback_4(void *body, struct ObjectPosition *position, struct SpriteFrameState *sprite);
struct ObjectPosition;
struct SpriteFrameState;
extern u8 clown_slot_f_direction_frames[];
extern u8 clown_slot_f_sleep_direction_frames[];



/* Allocate and initialize an object with its placement, flags, and runtime state. */

struct ActorRecord;
struct ActorRecord *create_flagged_actor_object(s16 init_flags, s16 tile_x, s16 tile_y, s16 spawn_height);
#endif
