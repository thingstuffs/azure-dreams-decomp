/* Coordinate interpolation and creation of seven colored ribbon segments. */
#include "shared/object_node.h"
#include "shared/entity.h"
#include "common.h"
#include "sdk/memory.h"
#include "shared/object_flags.h"
#include "engine/node.h"
#include "dungeon/effect/particle.h"

#include "dungeon/effect/sprite/ribbon_entries.h"

#define RIBBON_FRAME_MASK 3

/* Returns the signed 16-bit value at step/7 along the supplied delta from the start value. */
static __inline__ s16 interpolate_value(s32 delta, s32 step, u16 start) {
    s16 value = start + delta * step / RIBBON_SEGMENT_COUNT;
    return value;
}

/* Builds seven colored effect segments from interpolated coordinates and decrements their source effect lifetime. */
void update_animated_textured_ribbon(EightPartTexturedRibbonBody *effect, ObjectPosition *origin,
                                     SpriteFrameState *sprite) {
    ObjectNodeHeader *node;
    RibbonSegmentBody *segment;
    ObjectPosition *position;
    SpriteFrameState *render_data;
    SpritePartTexture *texture;
    s32 row;
    s32 vertex_index;
    s32 axis;
    s32 i;

    switch ((s16)effect->phase) {
    case RIBBON_KEEP_COLOR:
        if (effect->ticks_remaining < 6) {
            effect->phase++;
        }
        break;
    case RIBBON_FADE_RED_GREEN:
        sprite->color.c.r = effect->base_red * effect->ticks_remaining / 4;
        sprite->color.c.g = effect->base_green * effect->ticks_remaining / 4;
        break;
    }
    for (i = 1; i < RIBBON_LAST_SAMPLE; i++) {
        for (vertex_index = 0; vertex_index < RIBBON_EDGE_VERTICES; vertex_index++) {
            for (axis = 0; axis < 3; axis++) {
                ribbon_vertices[effect->segment_index][i][vertex_index][axis] =
                    ribbon_vertices[effect->segment_index][0][vertex_index][axis] +
                    (ribbon_vertices[effect->segment_index][RIBBON_LAST_SAMPLE][vertex_index][axis] -
                     ribbon_vertices[effect->segment_index][0][vertex_index][axis]) *
                        i / RIBBON_SEGMENT_COUNT;
            }
        }
    }
    effect->frame_counter--;
    for (row = 0; row < RIBBON_SEGMENT_COUNT; row++) {
        node = alloc_flagged_object_node(NODE_WITH_SPRITE);
        if (node != NULL) {
            segment = NODE_BODY(node);
            segment->ticks_left = 1;
            segment->unk_1A = 1;
            node->update_callback = expire_ribbon_segment;
            register_node(node, D_80166914);
            render_data = node->sprite;
            render_data->tpage_abr = BLEND_ADD;
            render_data->flags |= SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS;
            position = node->position;
            position->x.v = origin->x.v;
            position->y.v = origin->y.v;
            position->z.v = origin->z.v;
            render_data = node->sprite;
            render_data->scale_x = render_data->scale_y = ONE;
            render_data->color.c.r = render_data->color.c.g = render_data->color.c.b = COLOR_NEUTRAL_LEVEL;
            for (i = 0; i < 4; i++) {
                segment->colors[i].c.r = sprite->color.c.r;
                segment->colors[i].c.g = sprite->color.c.g;
                segment->colors[i].c.b = sprite->color.c.b;
            }
            if (row == RIBBON_FIRST_SEGMENT) {
                segment->colors[1].c.r = segment->colors[1].c.g = segment->colors[1].c.b = 0;
                segment->colors[0].c.r = segment->colors[0].c.g = segment->colors[0].c.b = 0;
            }
            if (row == RIBBON_LAST_SEGMENT) {
                segment->colors[3].c.r = segment->colors[3].c.g = segment->colors[3].c.b = 0;
                segment->colors[2].c.r = segment->colors[2].c.g = segment->colors[2].c.b = 0;
            }
            render_data->depth_bias = 0;
            memcpy(&segment->texture, ribbon_texture_command, sizeof(segment->texture));
            texture = &segment->texture;
            render_data->source = texture;
            texture->rect.u0 += effect->segment_index * 4;
            texture = render_data->source;
            texture->rect.v0 += (effect->frame_counter & RIBBON_FRAME_MASK) * 8;
            for (vertex_index = 0; vertex_index < RIBBON_EDGE_VERTICES; vertex_index++) {
                for (axis = 0; axis < 3; axis++) {
                    segment->vertices[vertex_index][axis] =
                        ribbon_vertices[effect->segment_index][row][1 - vertex_index][axis];
                    segment->vertices[vertex_index + RIBBON_EDGE_VERTICES][axis] =
                        ribbon_vertices[effect->segment_index][row + 1][1 - vertex_index][axis];
                }
            }
        }
    }
    effect->ticks_remaining--;
    if (effect->ticks_remaining <= 0) {
        NODE_MARK_REMOVE(effect);
    }
}
