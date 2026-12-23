#ifndef DUNGEON_OVL_BC9094_H
#define DUNGEON_OVL_BC9094_H
#include "engine/node/registration.h"

#include "shared/entity.h"
#include "shared/sprite_frame_state.h"
#include "common.h"
#include "shared/object_node.h"
#include "shared/slus_callbacks.h"
#include "dungeon/actor/animation.h"
#include "dungeon/actor/status.h"

void nyuel_slot_d_action_callback(ActorRecord *body, ObjectPosition *position,
                                  SpriteFrameState *sprite, ActorRecord *actor);
extern u8 nyuel_frame_set_7[9];
extern u8 nyuel_slot_d_sleep_direction_frames[9];

extern ObjectNodeHeader *allocate_list_node(s32 flags, ObjectNodeHeader **list_head);
extern s32 generate_random_value(void);

#include "dungeon/monster/nyuel.h"
#endif
