#ifndef ENGINE_EFFECT_RESOURCE_TRANSITION_H
#define ENGINE_EFFECT_RESOURCE_TRANSITION_H
#include "common.h"
#include "shared/object_node.h"
/* All three transition callbacks share the owner, callback index and image and data readiness flags. */
typedef struct ResourceTransitionBody {
    ObjectNodeHeader *owner;
    s32 callback_index;
    u8 image_ready;
    u8 data_ready;
} ResourceTransitionBody;
extern ObjectNodeHeader *(*effect_state_callbacks[])(ObjectNodeHeader *owner);

#endif
