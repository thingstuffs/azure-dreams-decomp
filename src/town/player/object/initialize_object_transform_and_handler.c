#include "common.h"
#include "town/player/action_initializers.h"
#include "shared/town_handler_entries.h"
#include "shared/town_object.h"
#include "shared/entity.h"
#include "shared/town_handler.h"
#include "town/player/object.h"
#include "town/player.h"
#include "town/player/position_handlers.h"

#include "town/player/object/entity_record_fields.h"

/* Initialize the object and its transform with fixed placement and settings. */
void initialize_object_transform_and_handler(TownPlayerRecord *player, ObjectPosition *transform, struct SpriteFrameState *sprite) {
    dispatch_selected_entry_if_nonzero(target_countdown_direction_frames, player, sprite);
    player->sub_callback = &update_actor_and_select_ground_handler;
    clear_object_velocity(transform);
    transform->velocity_x.v = WORLD_UNITS(-2);
    transform->velocity_y.v = WORLD_UNITS(4);
    transform->velocity_z.v = WORLD_UNITS(-7);
    player->facing = 0xE00;
}
