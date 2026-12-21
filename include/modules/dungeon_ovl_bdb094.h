#ifndef DUNGEON_OVL_BDB094_H
#define DUNGEON_OVL_BDB094_H
#include "common.h"
#include "shared/object_node.h"
#include "shared/entity.h"
#include "shared/slus_callbacks.h"
#include "dungeon/actor.h"
#include "dungeon/actor/animation.h"
#include "dungeon/system/random.h"
#include "engine/node/allocation.h"
#include "dungeon/actor/status.h"
#include "engine/node/registration.h"

void nyuel_slot_a_action_callback(ActorRecord *body, ObjectPosition *position,
                                  SpriteFrameState *sprite, ActorRecord *actor);
extern u8 nyuel_frame_set_5[];
extern u8 nyuel_slot_a_sleep_direction_frames[];
void D_8014CA98(ActorRecord *, ObjectPosition *, SpriteFrameState *);

#endif
