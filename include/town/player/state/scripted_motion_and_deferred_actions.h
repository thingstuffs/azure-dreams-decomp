#ifndef TOWN_PLAYER_STATE_SCRIPTED_MOTION_AND_DEFERRED_ACTIONS_H
#define TOWN_PLAYER_STATE_SCRIPTED_MOTION_AND_DEFERRED_ACTIONS_H
struct TownPlayerRecord;
/* Dispatch state callbacks by mode. */

#include "common.h"
#include "shared/object_index_slots.h"

struct ObjectPosition;
struct SpriteFrameState;
typedef void (*TownPlayerStateCallback)(struct TownPlayerRecord *, struct ObjectPosition *, struct SpriteFrameState *);

extern TownPlayerStateCallback slot_status_callbacks[];


#endif
