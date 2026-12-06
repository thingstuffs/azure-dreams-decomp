#ifndef TOWN_PLAYER_STATE_CALLBACK_G00544_H
#define TOWN_PLAYER_STATE_CALLBACK_G00544_H
struct TownPlayerRecord;
/* Dispatch state callbacks by mode. */
/* Original-file evidence: inferred (adjacency/recipe/locality), inferred-strong - CL:town/func_8009A688. */

#include "common.h"
#include "shared/object_index_slots.h"
#include "m2c_compat.h"

struct ObjectPosition;
struct SpriteFrameState;
typedef void (*TownPlayerStateCallback)(void *, struct ObjectPosition *, struct SpriteFrameState *);

extern TownPlayerStateCallback slot_status_callbacks[];


#endif
