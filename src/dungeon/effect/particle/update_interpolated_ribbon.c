#include "shared/object_node.h"
#include "dungeon/effect/sprite/create_coordinate_sprite_effect.h"
#include "dungeon/effect/particle.h"
#include "shared/entity.h"
#include "shared/sprite_frame_state.h"
#include "common.h"
#include "shared/object_flags.h"
#include "slus.h"
#include "engine/node.h"



typedef struct InterpolatedRibbonBody {
    u8 pad_00[0x12];
    s16 started;
    u8 pad_14[4];
    s16 ticks_left;
    u8 pad_1A[2];
    s16 ribbon_index;
} InterpolatedRibbonBody;


/* Spawn seven colored segments from interpolated vertices and advance the effect lifetime. */
void update_interpolated_ribbon(InterpolatedRibbonBody *state, ObjectPosition *position, SpriteFrameState *source_sprite)
{
    s32 step;
    s32 vertex_index;
    s32 axis;
    s32 segment_index;
    ObjectNodeHeader *object;
    RibbonSegmentBody *payload;
    SpriteFrameState *sprite;
    ObjectPosition *object_position;
    SpriteColor *vertex_color;

    if ((state->started == 0) &&
        (state->ticks_left < 12)) {
        state->started++;
    }

    for (step = 1; step < 7; step++) {
        for (vertex_index = 0; vertex_index < 2; vertex_index++) {
            axis = 0;
            do {
                ribbon_vertices[state->ribbon_index][step][vertex_index][axis] =
                    ribbon_vertices[state->ribbon_index][0][vertex_index][axis] +
                    (ribbon_vertices[state->ribbon_index][7][vertex_index][axis] -
                     ribbon_vertices[state->ribbon_index][0][vertex_index][axis]) *
                    step / 7;
                axis++;
            } while (axis < 3);
        }
    }

    for (segment_index = 0; segment_index < 7; segment_index++) {
        object = allocate_flagged_object_node(NODE_WITH_SPRITE | NODE_EVICTABLE);
        if (object != 0) {
            payload = NODE_BODY(object);
            payload->ticks_left = 1;
            payload->unk_1A = 1;
            object->update_callback = expire_ribbon_segment;
            register_node(object, D_80166914);

            sprite = object->sprite;
            sprite->tpage_abr = BLEND_ADD;
            sprite->flags |= SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS;

            object_position = object->position;
            object_position->x.v = position->x.v;
            object_position->y.v = position->y.v;
            vertex_color = payload->colors;
            object_position->z.v = position->z.v;

            sprite = object->sprite;
            sprite->scale_x = sprite->scale_y = ONE;
            sprite->color.c.r = sprite->color.c.g = sprite->color.c.b = COLOR_NEUTRAL_LEVEL;

            for (step = 0; step < 4; step++) {
                vertex_color[step].c.r = source_sprite->color.c.r;
                vertex_color[step].c.g = source_sprite->color.c.g;
                vertex_color[step].c.b = source_sprite->color.c.b;
            }

            if (segment_index == 0) {
                payload->colors[0].c.r = payload->colors[0].c.g = payload->colors[0].c.b =
                    payload->colors[1].c.r = payload->colors[1].c.g = payload->colors[1].c.b = 0;
            }
            if (segment_index == 6) {
                payload->colors[2].c.r = payload->colors[2].c.g = payload->colors[2].c.b =
                    payload->colors[3].c.r = payload->colors[3].c.g = payload->colors[3].c.b = 0;
            }

            sprite->depth_bias = 0;
            select_record_entry_and_value(sprite, ribbon_sprite_entries, 0);

            for (vertex_index = 0; vertex_index < 2; vertex_index++) {
                axis = 0;
                do {
                    payload->vertices[vertex_index][axis] =
                        ribbon_vertices[state->ribbon_index][segment_index][vertex_index][axis];
                    payload->vertices[vertex_index + 2][axis] =
                        ribbon_vertices[state->ribbon_index][segment_index + 1][vertex_index][axis];
                    axis++;
                } while (axis < 3);
            }
        }
    }

    state->ticks_left--;
    if (state->ticks_left <= 0) {
        NODE_MARK_REMOVE(state);
    }
}
