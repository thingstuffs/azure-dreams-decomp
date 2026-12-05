#ifndef DUNGEON_OVL_7F223800_H
#define DUNGEON_OVL_7F223800_H
#include "common.h"
#include "shared/object_node.h"
#include "shared/slus_callbacks.h"
#include "shared/sprite_frame_state.h"
#include "dungeon/actor.h"
#include "dungeon/actor/animation.h"
#include "engine/node/allocation.h"
#include "engine/node.h"
#include "dungeon/actor/status.h"
struct ObjectNodeHeader;
struct ObjectNodeHeader;

typedef s32 M2C_UNK;

   /* result in func_8015E854 */

   /* data08 in func_8015E854 */

   /* data0C in func_8015E854 */

extern void func_8015EA8C(void *entity_state, void *entity_motion, SpriteFrameState *entity_part);
extern u8 stealth_slot_d_direction_frames[];
extern u8 stealth_slot_d_sleep_direction_frames[];
extern void func_8015EF74(ActorRecord *actor_in, ObjectPosition *actor_data_in, SpriteFrameState *sprite_in, ActorRecord *status_in);

extern s32 generate_random_value(void);

void * spawn_stealth(s16 mode, s16 value24, s16 value25, s16 value0A);
#endif
