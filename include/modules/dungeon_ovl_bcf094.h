#ifndef DUNGEON_OVL_BCF094_H
#define DUNGEON_OVL_BCF094_H
#include "common.h"
#include "shared/object_node.h"
#include "shared/slus_callbacks.h"
#include "dungeon/actor/status.h"

   /* (void *)part_ptr in func_80158894 */

extern ObjectNodeHeader *allocate_list_node(s32, void *);
#include "engine/node/registration.h"
extern s32 generate_random_value(void);
struct ObjectNodeHeader;
struct ObjectPosition;
struct SpriteFrameState;
extern void initialize_actor_sprite_and_animation(struct ObjectNodeHeader *, struct ObjectPosition *, struct SpriteFrameState *, s32);

void nyuel_slot_c_action_callback(ActorRecord *body, ObjectPosition *position,
                                  struct SpriteFrameState *sprite, ActorRecord *actor);
extern u8 nyuel_frame_set_6[];
extern u8 nyuel_slot_c_sleep_direction_frames[];
extern void func_80158A98(void);


#endif
