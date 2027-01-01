#include "common.h"
#include "town/person/position.h"
#include "engine/resource.h"
#include "sdk/libc.h"
#include "town/player.h"
#include "town/player/position.h"
#include "shared/object_index_slots.h"
#include "slus.h"
#include "town/data.h"

#include "town/player/stand_player_and_schedule_mode_dispatch.h"
#include "shared/sprite_frame_state.h"
#include "town/player/record.h"
/* Set travel timing from distance and speed, or snap motion to the destination. */
void set_player_travel_timing(TownPlayerRecord *actor, ObjectPosition *position, SpriteFrameState *sprite) {
    s32 base_ticks;
    s32 scaled_ticks;
    s32 distance;
    s32 speed_modifier;
    s32 modifier_magnitude;
    ObjectIndexSlot *movement_state;
    object_index_slots[actor->slot].motion_id = 0;
    actor->sub_callback = &move_player_to_target_on_ground;
    distance = estimate_vector_length((actor->target_x_or_item_subtype << 16) - position->x.v,
                                      (actor->target_y_or_item_kind << 16) - position->y.v);
    if (distance < 0) {
        distance += 0x1FFFF;
    }
    movement_state = &object_index_slots[actor->slot];
    base_ticks = distance >> 17;
    actor->timer = base_ticks;
    speed_modifier = movement_state->motion_param;
    if (speed_modifier == (-0x80)) {
        position->x.v = actor->target_x_or_item_subtype << 16;
        position->y.v = actor->target_y_or_item_kind << 16;
        position->z.w.i -= 128;
        position->z.w.i = query_ground_height(position);
        stand_player_and_schedule_mode_dispatch(actor, (position), sprite);
        return;
    }
    if (speed_modifier > 0) {
        actor->timer = (base_ticks << 4) / (speed_modifier + 16);
        return;
    }
    if (speed_modifier < 0) {
        modifier_magnitude = abs(speed_modifier);
        scaled_ticks = base_ticks * (modifier_magnitude + 16);
        actor->timer = scaled_ticks / 16;
    }
}
