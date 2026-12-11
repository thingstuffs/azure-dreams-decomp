#ifndef TOWN_EVENT_STATE_SPAWN_AND_FLAG_OBJECT_PARTS_G01128_H
#define TOWN_EVENT_STATE_SPAWN_AND_FLAG_OBJECT_PARTS_G01128_H
/* Spawn and flag object parts. Shared declarations. */
/* Original-file evidence: inferred (adjacency/recipe/locality), inferred-weak - CL:town/func_8009ED0C, CL:town/func_8009EEE8. */

#include "common.h"
#include "engine/node/registration.h"
#include "shared/object_node.h"
#include "shared/sprite_frame_state.h"
#include "shared/vector.h"
#include "m2c_compat.h"
#include "shared/slus_callbacks.h"
#include "shared/object_flags.h"
#include "shared/entity.h"
#include "shared/object_links.h"
#include "shared/dungeon_effect_views.h"
#include "town/person/position.h"
#include "shared/town_object.h"
#include "sdk/rand.h"
#include "slus.h"
#include "town/menu/window.h"

#ifndef NULL
#define NULL 0
#endif

struct S_800814A0 {
    s32 v;
    s32 pad[2];
};

/* the 0x2 bytes before arg0 in update_timed_object_to_height_limit, addressed as arg0[-1] */

/* One part's pair in randomized_effect_part_callbacks: the node update callback and the body's secondary
 * callback, both passed to create_town_effect_object. */
typedef struct EffectPartCallbacks {
    void *update_callback;
    void *state_callback;
} EffectPartCallbacks;

extern u8 D_8009C4E8[];
extern u8 D_8009C5D8[];
extern u8 randomized_effect_part_source_indices[8];
extern EffectPartCallbacks randomized_effect_part_callbacks[6];

/* Shared import declarations; data casts preserve each measured view. */
extern void unlink_node_if_registered(void *block_data);
extern u8 D_800814A0[];

void initialize_timed_fade_object(TownObjectRecord *object, ObjectPosition *unused, SpriteFrameState *sprite);

#endif
