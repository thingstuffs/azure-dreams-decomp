#ifndef TOWN_PLAYER_PENDING_RECORD_VALUES_G00577_H
#define TOWN_PLAYER_PENDING_RECORD_VALUES_G00577_H
/* Apply pending values to flagged player records. */

#include "common.h"
#include "shared/tile_object.h"
#include "engine/texture/sprite_part_list.h"
#include "shared/sprite_part_command.h"
#include "town/scene/resource_request_data.h"

extern SpritePartCommand *pending_record_value[3];

/* Functions defined in this file. */
AnimationFrameEntry *get_town_record_by_index(s32 index);
void set_flagged_record_values(AnimationFrameEntry *records, SpritePartCallback callback);
#include "town/player.h"

#endif
