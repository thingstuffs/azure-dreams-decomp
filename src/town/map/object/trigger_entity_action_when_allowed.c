#include "common.h"
#include "shared/entity_objects.h"

#include "town/map/trigger_callbacks.h"
#include "slus.h"
#include "engine/object.h"
#include "sdk/libc.h"

/* Triggers the entity action and updates its handler when its predicate and distance checks pass. */
void play_trigger_sound_when_player_near(map_trigger_record *entity)
{
    s16 x_distance;
    s16 y_distance;

    x_distance = abs(entity->x - view_reference_entity.x.w.i);
    y_distance = abs(entity->y - view_reference_entity.y.w.i);

    if (entity->require_clear_flag == 0) {
        if (test_resident_bitmap_bit(entity->flag_id) == 0) {
            return;
        }
    } else {
        if (test_resident_bitmap_bit(entity->flag_id) != 0) {
            return;
        }
    }

    if (x_distance > entity->limit_x) {
        return;
    }
    if (y_distance > entity->limit_y) {
        return;
    }

    SD_Call(entity->argument);
    entity->handler = rearm_trigger_when_player_leaves;
}
