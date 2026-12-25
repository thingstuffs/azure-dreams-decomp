#include "shared/town_handler.h"
#include "common.h"
#include "shared/town_handler_entries.h"
#include "shared/town_object.h"

#include "town/player/object/entity_record_fields.h"
#include "town/player/object.h"
#include "town.h"
#include "town/player.h"
#include "town/player/action_initializers.h"
#include "shared/direction.h"


/*
 * Clears velocity, selects walk_direction_frames, installs step_x_toward_fixed_target and
 * sets facing to 0x400.
 */
s32 init_record_target_approach(TownPlayerRecord *player, ObjectPosition *position, SpriteFrameState *sprite) {
    s32 result;

    clear_object_velocity((position));
    dispatch_selected_entry_if_nonzero(walk_direction_frames, player, sprite);
    player->sub_callback = step_x_toward_fixed_target;
    result = ANGLE_QUARTER_TURN;
    player->facing = result;
    return result;
}
