#ifndef DUNGEON_OVL_E27054_H
#define DUNGEON_OVL_E27054_H
#include "engine/node/registration.h"
#include "common.h"
#include "dungeon/actor/status.h"
#include "shared/entity.h"
#include "shared/sprite_frame_state.h"
#include "shared/slus_callbacks.h"
#include "shared/object_node.h"
#include "engine/node/allocation.h"

typedef void (*Callback)(void);


extern s32 generate_random_value(void);
struct ObjectNodeHeader;
struct ObjectPosition;
struct SpriteFrameState;
extern void initialize_actor_sprite_and_animation(struct ObjectNodeHeader *object, struct ObjectPosition *attr_a, struct SpriteFrameState *sprite, s32 attr_c);


#endif
