#include "common.h"
#include "shared/entity.h"
#include "town/player/object.h"

#include "town/player/object/entity_record_fields.h"

/* Stops the player, sends them upward at 4 units per update and installs adjust_object_motion_at_threshold. */
void start_ground_motion_adjust(TownPlayerRecord *player, ObjectPosition *motion, struct SpriteFrameState *unused_sprite) {
    player->sub_callback = &adjust_object_motion_at_threshold;
    clear_object_velocity(motion);
    motion->velocity_z.v = WORLD_UNITS(-4);
}
