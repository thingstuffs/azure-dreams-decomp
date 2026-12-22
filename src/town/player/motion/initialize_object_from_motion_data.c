#include "common.h"
#include "town/player/action_reset_data.h"
#include "shared/town_handler.h"
#include "town/player/motion.h"
#include "town/player/object.h"
#include "town/player/position.h"


#include "shared/object_node.h"

/* Initializes an object from the supplied data and sets its handler and state. */
void initialize_object_from_motion_data(TownPlayerRecord *player, ObjectPosition *position, struct SpriteFrameState *sprite) {
    unsigned short secondaryValue;

    dispatch_selected_entry_if_nonzero(motion_interpolation_direction_frames, player, sprite);
    town_action_reset_byte[0] = 0;
    player->move_target_x =
        position->x.w.i;
    secondaryValue = position->y.w.i;
    player->timer = 8;
    player->sub_callback = interpolate_position_by_angle_offset;
    player->move_target_y = secondaryValue;
    clear_object_velocity(position);
}
