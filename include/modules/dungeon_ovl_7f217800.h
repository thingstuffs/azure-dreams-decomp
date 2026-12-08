#ifndef DUNGEON_OVL_7F217800_H
#define DUNGEON_OVL_7F217800_H
#include "common.h"
#include "engine/node.h"
#include "shared/object_node.h"
#include "shared/slus_callbacks.h"
#include "shared/sprite_frame_state.h"
#include "dungeon/actor.h"
#include "dungeon/actor/animation.h"
struct ObjectNodeHeader;
struct ObjectNodeHeader;

   /* part0 in func_80158854 */

   /* part1 in func_80158854 */

extern void func_80158A8C(void *entity_state, void *entity_motion, SpriteFrameState *entity_part);
extern u8 stealth_slot_c_direction_frames[];
extern u8 stealth_slot_c_sleep_direction_frames[];
extern void func_80158F74(void *actor_in, void *actor_data_in, SpriteFrameState *sprite_in, void *status_in);

extern ObjectNodeHeader *allocate_list_node(s32 flags, ObjectNodeHeader **list_head);
extern ObjectNodeHeader *func_8003FD64(s32 flags, ObjectNodeHeader **list_head);
extern s32 generate_random_value(); /* Unprototyped: zero or one ignored argument; retail overwrites a0. */
extern s16 set_or_clear_actor_status_slot();
extern void unlink_node(struct ObjectNodeHeader *node);

void * func_80158854(s16 flags, s16 kind_id, s16 variant, s16 spawn_value);
#endif
