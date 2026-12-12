#include "common.h"
#include "town/player/record.h"
#include "town/event/motion_step_data.h"
#include "town/event/saved_motion_data.h"
#include "town/event/mesh_motion.h"
#include "shared/town_handler_entries.h"
#include "shared/town_handler.h"
#include "shared/vector.h"
#include "town/event.h"
#include "town/event/motion.h"
#include "town/event/target_record_angles_g00590.h"




/* Initializes object state and sets its starting position. */
void initialize_object_state_and_position(TownPlayerRecord *object, IntVector3 *start_position, struct SpriteFrameState *sprite) {
        s32 *position;

    dispatch_selected_entry_if_nonzero(position_interaction_direction_frames, object, sprite);
    object->action_callback = update_input_motion_and_action;
    town_orbit_radius = 0;
    town_motion_x_step = 8;
    town_motion_y_step = 8;
    town_motion_x_phase = 0;
    town_motion_y_phase = 0;
    town_mesh_scale = 0;
    town_event_motion_pair.angle = 0;
    town_event_motion_pair.angle_fraction = 0;
    town_motion_start_position.x = start_position->x;
    position = &town_motion_start_position.x;
    position[1] = start_position->y;
    town_saved_motion_pointer = &town_motion_orbit_position;
    position[2] = start_position->z;
}
