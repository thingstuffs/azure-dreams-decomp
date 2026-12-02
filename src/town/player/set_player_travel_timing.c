#include "common.h"
#include "town/person/position.h"
#include "engine/resource.h"
#include "sdk/libc.h"
#include "town/player.h"
#include "town/player/position.h"
#include "shared/object_index_slots.h"
#include "slus.h"
#include "town/data.h"

#include "town/player/initialize_record_with_handler_table_api.h"
#include "shared/sprite_frame_state.h"
#include "town/player/record.h"
/* Set travel timing from distance and speed, or snap motion to the destination. */
void set_player_travel_timing(TownPlayerRecord *actor, ObjectPosition *motion, SpriteFrameState *sprite)
{
    s32 base_ticks;
    s32 scaled_ticks;
    s32 distance;
    s32 speed_modifier;
    s32 modifier_magnitude;
    ObjectIndexSlot *movement_state;
    object_index_slots[actor->slot].motion_id = 0;
    actor->sub_callback = &advance_player_position_and_angle;
    distance = estimate_vector_length((actor->target_x << 0x10) - motion->x.v,
        (actor->target_y << 0x10) - motion->y.v);
    if (distance < 0) {
        distance += 0x1FFFF;
    }
    movement_state = &object_index_slots[actor->slot];
    base_ticks = distance >> 0x11;
    actor->timer = (s16) base_ticks;
    speed_modifier = (s8)movement_state->motion_param;
    if (speed_modifier == (-0x80)) {
        motion->x.v = (s32) (actor->target_x << 0x10);
        motion->y.v = (s32) (actor->target_y << 0x10);
        motion->z.w.i = (u16) (motion->z.w.i - 0x80);
        motion->z.w.i = query_lowered_transform_position(motion);
        initialize_record_with_handler_table(actor, (motion), sprite);
        return;
    }
    if (speed_modifier > 0) {
        actor->timer = (s16) ((base_ticks << 4) / (speed_modifier + 0x10));
        return;
    }
    if (speed_modifier < 0) {
        modifier_magnitude = abs(speed_modifier);
        scaled_ticks = base_ticks * (modifier_magnitude + 0x10);
        actor->timer = (s16) (scaled_ticks / 16);
    }
}
