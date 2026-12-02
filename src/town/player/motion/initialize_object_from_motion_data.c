#include "common.h"
#include "town/player/action_reset_data.h"
#include "shared/town_handler.h"
#include "town/player/motion.h"
#include "town/player/object.h"
#include "town/player/position.h"

typedef struct {
    unsigned char pad04[0];
} Unknown;


#include "shared/object_node.h"

/* Initializes an object from the supplied data and sets its handler and state. */
void initialize_object_from_motion_data(TownPlayerRecord *object, ObjectPosition *initializationData, void *ptr2) {
    unsigned short secondaryValue;

    dispatch_selected_entry_if_nonzero(motion_interpolation_direction_frames, object, ptr2);
    town_action_reset_byte[0] = 0;
    object->move_target_x =
        *(unsigned short *)((unsigned char *)initializationData + 2);
    secondaryValue = initializationData->y.w.i;
    object->timer = 8;
    object->sub_callback = interpolate_position_by_angle_offset;
    object->move_target_y = secondaryValue;
    clear_object_velocity(initializationData);
}
