#include "common.h"
#include "shared/entity_objects.h"

#include "town/map/trigger_callbacks.h"
#include "slus.h"
#include "engine/object.h"
#include "sdk/libc.h"

/* Plays the trigger's sound when the player is inside its rectangle and its flag is set (mode 0) or clear (else),
 * then waits until the player has left. */
void play_trigger_sound_when_player_near(map_trigger_record *trigger)
{
    s16 x_distance;
    s16 y_distance;

    x_distance = abs(trigger->x - view_reference_entity.x.w.i);
    y_distance = abs(trigger->y - view_reference_entity.y.w.i);

    if (trigger->require_clear_flag == 0) {
        if (test_resident_bitmap_bit(trigger->flag_id) == 0) {
            return;
        }
    } else {
        if (test_resident_bitmap_bit(trigger->flag_id) != 0) {
            return;
        }
    }

    if (x_distance > trigger->limit_x) {
        return;
    }
    if (y_distance > trigger->limit_y) {
        return;
    }

    SD_Call(trigger->argument);
    trigger->handler = rearm_trigger_when_player_leaves;
}
