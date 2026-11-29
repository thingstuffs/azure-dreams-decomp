#include "shared/object_node.h"
#include "engine/scene.h"
#include "shared/sprite_frame_state.h"
#include "common.h"
#include "shared/object_flags.h"
#include "m2c_compat.h"
#include "shared/dungeon_moving_views.h"
#include "dungeon/effect/screen.h"
#include "dungeon/effect/object.h"
#include "dungeon/effect.h"



   /* arg1 in update_oriented_offset_effect_position */



/* Update the position from a base and offset, and mark completion or timeout. */
void update_oriented_offset_effect_position(PayloadObjectBody *state, ObjectPosition *position) {
    SVECTOR offset;
    u16 new_position[3];
    s16 old_x;
    s16 old_y;
    s32 old_z_shifted;
    u16 new_x;
    u16 new_y;
    u16 new_z;
    u16 ticks_left;
    ObjectPosition *base_position;
    SpriteFrameState *offset_source;

    offset_source = state->owner->sprite;
    if (resolve_record_orientation_or_fallback(offset_source->source, offset_source, &offset, 0) != 0) {
        base_position = state->owner->position;
        if (state->started != 0) {
            old_x = position->x.w.i;
            old_y = position->y.w.i;
            old_z_shifted = (u16)position->z.w.i << 0x10;
            new_x = base_position->x.w.i + (offset.vx);
            position->x.w.i = new_x;
            new_position[0] = new_x;
            new_y = base_position->y.w.i + (offset.vy);
            position->y.w.i = new_y;
            new_position[1] = new_y;
            new_z = base_position->z.w.i + (offset.vz);
            position->z.w.i = new_z;
            new_position[2] = new_z;
            create_attenuating_moving_effect(&state->owner->next, old_x, old_y, old_z_shifted >> 0x10, new_position,
                state->trail_source, 2, 0x800, 1);
        } else {
            position->x.w.i = (base_position->x.w.i + (offset.vx));
            position->y.w.i = (base_position->y.w.i + (offset.vy));
            position->z.w.i = (base_position->z.w.i + (offset.vz));
            state->started = 1;
        }
    } else if (state->started != 0) {
        (*(u16 *)((u8 *)state + -2)) = (u16) (NODE_HEADER(state)->flags | NODE_REMOVE);
        object_flag_block.flags |= OBJECT_REMOVE_PENDING;
        return;
    }
    if (ticks_left = state->frames_left.u - 1, state->frames_left.u = ticks_left,
        ((s16) ticks_left < 0)) {
        (*(u16 *)((u8 *)state + -2)) = (u16) (NODE_HEADER(state)->flags | NODE_REMOVE);
        object_flag_block.flags |= OBJECT_REMOVE_PENDING;
    }
}
