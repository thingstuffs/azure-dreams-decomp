#include "town/person/motion.h"
#include "common.h"
#include "town/person.h"
#include "shared/town_object.h"
#include "engine/window.h"
#include "shared/direction.h"

/* Chooses a random movement direction and advances the entity state. */
void choose_random_movement_direction(TownObjectRecord *entity, ObjectPosition *motion, SpriteFrameState *sprite) {
    s32 attempt;
    s32 direction;
    void **entries;

    motion->velocity_x.v = 0;
    motion->velocity_y.v = 0;

    for (attempt = 0; attempt < 16; attempt++) {
        direction = scale_random_by_limit(4) & 0xFFFF;

        if (direction == 0) {
            if (motion->x.w.i <
                entity->origin_x + entity->roam_range_x) {
                entity->heading = ANGLE_QUARTER_TURN;
                break;
            }
        } else if (direction == 1) {
            if (motion->y.w.i <
                entity->origin_y + entity->roam_range_y) {
                entity->heading = 0;
                break;
            }
        } else if (direction == 2) {
            if (entity->origin_x - entity->roam_range_x <
                motion->x.w.i) {
                entity->heading = 3 * ANGLE_QUARTER_TURN;
                break;
            }
        } else {
            if (entity->origin_y - entity->roam_range_y <
                motion->y.w.i) {
                entity->heading = ANGLE_HALF_TURN;
                break;
            }
        }
    }

    entries = entity->animation_tables.lists[1];
    initialize_object_entries(entity, sprite, entries);
    entity->state_callback = advance_bounded_motion;
}
