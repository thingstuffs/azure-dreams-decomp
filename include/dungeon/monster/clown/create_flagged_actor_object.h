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
struct ObjectNodeHeader;

void clown_object_callback_4(void *body, struct ObjectPosition *position, struct SpriteFrameState *sprite);
struct ActorRecord;
struct ObjectPosition;
struct SpriteFrameState;
void D_8016B014(struct ActorRecord *body, struct ObjectPosition *position,
                struct SpriteFrameState *sprite, struct ActorRecord *actor);
extern u8 clown_slot_f_direction_frames[];
extern u8 clown_slot_f_sleep_direction_frames[];

extern s32 generate_random_value(void);


/* Allocate and initialize an object with its placement, flags, and runtime state. */

void *create_flagged_actor_object(s16 init_flags, s16 tile_x, s16 tile_y, s16 object_id);
#endif
