#ifndef DUNGEON_OVL_7F51D800_H
#define DUNGEON_OVL_7F51D800_H
#include "common.h"
#include "shared/object_node.h"
#include "shared/slus_callbacks.h"
#include "dungeon/actor.h"
#include "dungeon/actor/animation.h"
#include "engine/node/allocation.h"
#include "engine/node.h"
#include "dungeon/actor/status.h"
#include "dungeon/system/random.h"
struct ObjectNodeHeader;

void clown_object_callback(void *body, struct ObjectPosition *position, struct SpriteFrameState *sprite);
struct ObjectPosition;
struct SpriteFrameState;
extern u8 clown_slot_a_direction_frames[];
extern u8 clown_slot_a_sleep_direction_frames[];



/* Allocates an object and initializes its state, placement, and callbacks. */

struct ActorRecord;
struct ActorRecord *allocate_object_state_and_callbacks(s16 init_flags, s16 tile_x, s16 tile_y, s16 spawn_height);
#endif
