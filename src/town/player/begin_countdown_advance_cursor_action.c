#include "shared/town_handler.h"
#include "common.h"
#include "town/player/action_reset_data.h"
#include "shared/town_handler_entries.h"
#include "shared/town_object.h"
#include "town/player.h"
#include "town/player/position_handlers.h"
#include "town/player/object.h"

#include "town/player/object/entity_record_fields.h"
#include "shared/direction.h"

/* Initializes an object with default state and clears the shared flag. */
void begin_countdown_advance_cursor_action(TownPlayerRecord *player, ObjectPosition *position, SpriteFrameState *sprite) {
    clear_object_velocity((position));
    dispatch_selected_entry_if_nonzero(walk_direction_frames, player, sprite);
    town_action_reset_byte[0] = 0;
    player->sub_callback = &tick_countdown_or_advance_cursor;
    player->timer = 0x10;
    player->facing = ANGLE_QUARTER_TURN;
}
