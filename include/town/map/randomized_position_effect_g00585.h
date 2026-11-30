#ifndef TOWN_MAP_RANDOMIZED_POSITION_EFFECT_G00585_H
#define TOWN_MAP_RANDOMIZED_POSITION_EFFECT_G00585_H
struct TimedPrimitiveBody;
/* Randomized position effect shared declarations. */
/* Original-file evidence: inferred (adjacency/recipe/locality), inferred-strong - CL:town/func_800AAD70. */

#include "common.h"
#include "shared/object_node.h"
#include "shared/sprite_frame_state.h"
#include "shared/slus_callbacks.h"
#include "records/Rec_D_80082E80.h"
#include "shared/dungeon_moving_views.h"
#include "engine/node.h"
#include "sdk/rand.h"

#ifndef NULL
#define NULL 0
#endif

struct Dst;

struct Elem;

void select_record_entry_and_value(void *state,void *entries, short index);

void fade_timed_primitive(struct TimedPrimitiveBody *body, struct ObjectPosition *unused_position, SpriteFrameState *primitive);
#include "town/data.h"

/* Functions defined in this translation unit. */
#include "town/map.h"

#endif
