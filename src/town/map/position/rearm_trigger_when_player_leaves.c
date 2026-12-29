#include "common.h"
#include "shared/entity_objects.h"

#include "town/map/trigger_callbacks.h"
#include "sdk/libc.h"
#include "slus.h"

/* Once the player is past either reset distance, sends the trigger's sound command with bit 0x1000 set and arms the
 * trigger again. */
void rearm_trigger_when_player_leaves(map_trigger_record *trigger)
{
    s32 x_offset;
    s32 y_offset;
    s16 x_distance;
    s16 y_distance;

    x_offset = trigger->x - view_reference_entity.x.w.i;
    x_distance = abs(x_offset);
    y_offset = trigger->y - view_reference_entity.y.w.i;
    y_distance = abs(y_offset);
    if (trigger->reset_limit_x >= x_distance && trigger->reset_limit_y >= y_distance) {
        return;
    }
    SD_Call(trigger->argument | AUDIO_OP_STOP);
    trigger->handler = play_trigger_sound_when_player_near;
}
