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
struct ObjectNodeHeader;

void clown_object_callback(void *body, struct ObjectPosition *position, struct SpriteFrameState *sprite);
struct ActorRecord;
struct ObjectPosition;
struct SpriteFrameState;
void D_8014D014(struct ActorRecord *body, struct ObjectPosition *position,
                struct SpriteFrameState *sprite, struct ActorRecord *actor);
extern u8 clown_slot_a_direction_frames[];
extern u8 clown_slot_a_sleep_direction_frames[];

extern s32 generate_random_value(void);


/* Allocates an object and initializes its state, placement, and callbacks. */

void *allocate_object_state_and_callbacks(s16 init_flags, s16 grid_x, s16 grid_y, s16 type_id);
#endif
