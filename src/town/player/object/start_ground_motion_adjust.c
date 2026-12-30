#include "common.h"
#include "shared/entity.h"
#include "town/player/object.h"

#include "town/player/object/entity_record_fields.h"

/* Stops the player, sends them upward at 4 units per update and installs update_player_bounce_to_stop. */
void start_ground_motion_adjust(TownPlayerRecord *player, ObjectPosition *position,
                                struct SpriteFrameState *unused_sprite) {
    player->sub_callback = &update_player_bounce_to_stop;
    clear_object_velocity(position);
    position->velocity_z.v = WORLD_UNITS(-4);
}
