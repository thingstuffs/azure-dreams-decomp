#include "town/person/motion.h"
#include "common.h"
#include "town/person.h"
#include "shared/town_object.h"
#include "engine/window.h"
#include "shared/direction.h"

/* Try up to 16 random directions with room to move. Keep the old heading if none succeeds, then start bounded
 * movement. */
void choose_random_movement_direction(TownObjectRecord *entity, ObjectPosition *position, SpriteFrameState *sprite) {
    s32 attempt;
    s32 direction;
    TownAnimationSource *entries;

    position->velocity_x.v = 0;
    position->velocity_y.v = 0;

    for (attempt = 0; attempt < 16; attempt++) {
        direction = scale_random_by_limit(ROAM_DIRECTION_COUNT) & 0xFFFF;

        if (direction == ROAM_POSITIVE_X) {
            if (position->x.w.i <
                entity->origin_x + entity->roam_range_x) {
                entity->heading = ANGLE_QUARTER_TURN;
                break;
            }
        } else if (direction == ROAM_POSITIVE_Y) {
            if (position->y.w.i <
                entity->origin_y + entity->roam_range_y) {
                entity->heading = 0;
                break;
            }
        } else if (direction == ROAM_NEGATIVE_X) {
            if (entity->origin_x - entity->roam_range_x <
                position->x.w.i) {
                entity->heading = 3 * ANGLE_QUARTER_TURN;
                break;
            }
        } else {
            if (entity->origin_y - entity->roam_range_y <
                position->y.w.i) {
                entity->heading = ANGLE_HALF_TURN;
                break;
            }
        }
    }

    entries = entity->animation_tables.lists[1];
    set_direction_animations(entity, sprite, entries);
    entity->state_callback = update_bounded_motion;
}
