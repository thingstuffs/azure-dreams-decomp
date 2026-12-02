#ifndef TOWN_PLAYER_EFFECT_HANDLERS_G00576_H
#define TOWN_PLAYER_EFFECT_HANDLERS_G00576_H

struct SpriteFrameState;

#include "town/player/record.h"
#include "town/player/overlay_height_data.h"
/* Initialize player effect handlers from prior state. */
/* Original-file evidence: inferred (adjacency/recipe/locality), inferred-strong - CL:town/func_800A7DDC. */

#include "common.h"
#include "m2c_compat.h"
#include "shared/town_handler.h"
#include "shared/entity.h"


#include "engine/node.h"
/* extern */
extern u8 D_800A5638[];
void update_town_movement_and_actions(TownPlayerRecord *state, ObjectPosition *table, struct SpriteFrameState *sprite);
extern M2C_UNK bicycle_ride_direction_frames;

/* Functions defined in this translation unit. */
void initialize_effect_record_handlers(struct TownPlayerRecord *record_data, struct ObjectPosition *unused, struct SpriteFrameState *destination);
void update_target_from_previous_state(void);

#endif
