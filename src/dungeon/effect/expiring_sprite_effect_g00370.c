/* Creates an offset sprite effect and advances it until it expires. */
#include "dungeon/effect/expiring_sprite_effect_g00370.h"
#include "shared/entity.h"
#include "shared/object_node.h"
#include "dungeon/effect.h"
#include "dungeon/effect/mesh.h"
#include "dungeon/effect/shade_callbacks_api.h"

/* Creates an object at an offset from its parent and initializes its motion and state. */
void create_offset_sprite_effect(ObjectNodeHeader *parent, s32 state_value, s16 x_offset, s16 y_offset, s32 z_offset,
                   s32 motion_scale) {
    s32 *z_argument = &z_offset;
    s32 *motion_argument = &motion_scale;
    s32 saved_z_offset = *z_argument;
    s32 saved_motion_scale = *motion_argument;
    s32 scaled_motion;
    S_800D6AD4_5 *object_state;
    ObjectNodeHeader *object;
    ObjectPosition *motion;
    ObjectPosition *x_position;
    ObjectPosition *y_position;
    ObjectPosition *z_position;

    object = allocate_list_node(0x211, &parent->next);
    if (object != 0) {
        object->update_callback = advance_decaying_effect_state;
        (object->position)->x.w.i =
            (u16)parent->position->x.w.i;
        (object->position)->y.w.i =
            (u16)parent->position->y.w.i;
        (object->position)->z.w.i =
            (u16)parent->position->z.w.i;
        x_position = object->position;
        x_position->x.w.i =
            (u16)((u16)x_position->x.w.i + x_offset);
        y_position = object->position;
        y_position->y.w.i =
            (u16)((u16)y_position->y.w.i + y_offset);
        z_position = object->position;
        scaled_motion = saved_motion_scale << 0x12;
        z_position->z.w.i =
            (u16)((u16)z_position->z.w.i + saved_z_offset);
        motion = object->position;
        object_state = NODE_BODY(object);
        motion->velocity_y.v = 0;
        motion->velocity_x.v = 0;
        (object->position)->velocity_z.v =
            (0xFFFA0000 - scaled_motion);
        object_state->unk_32 = 0x14;
        object_state->unk_34 = 0x14;
        register_node(object, queue_projected_mesh_points_and_texture_packets);
        object_state->unk_00 = state_value;
        object_state->unk_08 = state_value;
    }
}

/* Updates effect size and offsets, emits a sequence, and flags expiration. */
void update_expiring_sprite_effect(RadialEffectSegmentBody *effect, S_800D6C18_2 *size_state) {
    s16 display_size;
    s16 ticks_left;
    s32 index;
    s32 emit_offset;
    u32 size_step;
    S_800D6C18_1 *size_source;
    s32 *global_base;

    size_source = effect->origin_position;
    if (effect->ticks_remaining >= 0xF) {
        size_step = size_source->unk_14;
        size_state->unk_14.v = (s32) (size_state->unk_14.v + ((s32) (size_step + (size_step >> 0x1F)) >> 1));
    }
    display_size = size_state->unk_14.w.i + 0x10;
    effect->unk_56 = display_size;
    effect->unk_54 = display_size;
    if ((effect->ticks_remaining < 0x13) && !((u16) effect->ticks_remaining & 1)) {
        index = 0;
        do {
            if (effect->x[index] < 0) {
                effect->x[index] = (s16) ((u16) effect->x[index] + 1);
            }
            if (effect->x[index] > 0) {
                effect->x[index] = (s16) ((u16) effect->x[index] - 1);
            }
            if (effect->y[index] < 0) {
                effect->y[index] = (s16) ((u16) effect->y[index] + 1);
            }
            if (effect->y[index] > 0) {
                effect->y[index] = (s16) ((u16) effect->y[index] - 1);
            }
            index += 1;
        } while (index < 4);
    }
    if ((effect->ticks_remaining == 0xF) && (effect->segment_index == 0)) {
        index = 0;
        emit_offset = 0;
        do {
            s32 delta;

            delta = 0xE0E0E0;
                        /*A*/
            create_offset_sprite_effect((void *)((s8 *)effect - 0x20), delta, 0, 0, emit_offset >> 0x10, (s16) index);
            delta = -0x40000;
            emit_offset += delta;
            index += 1;
        } while (index < 0x51);
    }
    ticks_left = (u16) effect->ticks_remaining - 1;
    effect->ticks_remaining = ticks_left;
    /* BYTES: Naming the object flag block here needs a symbol import that the module's recorded import list does not hold; the literal stays until that import is recorded. */
    global_base = (s32 *) 0x80080000;
    if ((ticks_left << 0x10) <= 0) {
        NODE_HEADER(effect)->flags |= NODE_REMOVE;
        global_base[0x14A0 / 4] |= 0x8000;
    }
}
