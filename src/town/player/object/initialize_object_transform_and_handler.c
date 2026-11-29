#include "common.h"
#include "town/player/action_initializers.h"
#include "shared/town_handler_entries.h"
#include "m2c_compat.h"
#include "shared/town_object.h"
#include "shared/entity.h"
#include "shared/town_handler.h"
#include "town/player/object.h"
#include "town/player.h"
#include "town/player/position_handlers.h"

#include "town/player/object/entity_record_fields.h"                      /* extern */

/* Initialize the object and its transform with fixed placement and settings. */
void initialize_object_transform_and_handler(TownObjectRecord *object, ObjectPosition *transform, void *ptr2) {
    dispatch_selected_entry_if_nonzero(target_countdown_direction_frames, object, ptr2);
    object->unk_04 = &update_actor_and_select_ground_handler;
    clear_object_velocity(transform);
    transform->velocity_x.v = 0xFFFE0000;
    transform->velocity_y.v = 0x40000;
    transform->velocity_z.v = 0xFFF90000;
    object->player_facing = 0xE00;
}
