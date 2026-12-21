#ifndef DUNGEON_OVL_9FB054_H
#define DUNGEON_OVL_9FB054_H
#include "common.h"
#include "shared/object_node.h"
#include "shared/slus_callbacks.h"
#include "dungeon/actor.h"
#include "dungeon/actor/animation.h"
#include "engine/node/allocation.h"
#include "dungeon/actor/status.h"
#include "engine/node.h"
struct ObjectNodeHeader;


   /* work in func_8015E854 */

   /* part_a in func_8015E854 */

   /* part_b in func_8015E854 */

extern s32 generate_random_value(void);
struct ActorRecord;
struct ObjectPosition;
struct SpriteFrameState;
void D_8015EA28(struct ActorRecord *body, struct ObjectPosition *position, struct SpriteFrameState *sprite);
void dragon_slot_d_action_callback(ActorRecord *body, ObjectPosition *position,
                                   struct SpriteFrameState *sprite, ActorRecord *actor);
extern u8 dragon_slot_d_direction_frames[];
extern u8 dragon_slot_d_sleep_direction_frames[];

/* Creates an actor, configures its parts and flags, and returns its work data. */

void *spawn_dragon(s16 flags, s16 x, s16 y, s16 part_id);
#endif
