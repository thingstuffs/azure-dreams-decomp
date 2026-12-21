#ifndef DUNGEON_OVL_E1B054_H
#define DUNGEON_OVL_E1B054_H
#include "common.h"
#include "engine/node.h"
#include "shared/object_node.h"
#include "shared/slus_callbacks.h"
#include "shared/dungeon_projectile_views.h"
#include "shared/position_views.h"
#include "shared/sprite_frame_state.h"
#include "dungeon/actor.h"
#include "dungeon/actor/status.h"
#include "dungeon/actor/animation.h"
struct ObjectNodeHeader;
struct S_80170A98_2;

   /* work in func_80158854 */

   /* obj in func_80158854 */

   /* part_a in func_80158854 */

   /* part_b in func_80158854 */

extern void func_80158A58(void *entity, struct S_80170A98_2 *motion, SpriteFrameState *monster);
void func_80158E5C(ActorRecord *body, ObjectPosition *position,
                   SpriteFrameState *sprite, ActorRecord *actor);
extern u8 volcano_slot_c_frame_set[];
extern u8 volcano_slot_c_sleep_direction_frames[];

extern ObjectNodeHeader *allocate_list_node(s32 flags, ObjectNodeHeader **list_head);
extern ObjectNodeHeader *func_8003FD64(s32 flags, ObjectNodeHeader **list_head);
extern s32 generate_random_value(void);

void * func_80158854(s16 value, s16 part_b_value_a, s16 part_b_value_b, s16 part_a_value);
#endif
