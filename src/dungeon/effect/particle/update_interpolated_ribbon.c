#include "shared/object_node.h"
#include "dungeon/effect/sprite/ribbon_entries.h"
#include "dungeon/effect/particle.h"
#include "shared/entity.h"
#include "shared/sprite_frame_state.h"
#include "common.h"
#include "shared/object_flags.h"
#include "slus.h"
#include "engine/node.h"

/* Spawn seven colored segments from interpolated vertices and advance the effect lifetime. */
void update_interpolated_ribbon(TargetedRibbonBody *ribbon, ObjectPosition *position, SpriteFrameState *source_sprite) {
    s32 step;
    s32 vertex_index;
    s32 axis;
    s32 segment_index;
    ObjectNodeHeader *object;
    RibbonSegmentBody *segment;
    SpriteFrameState *sprite;
    ObjectPosition *object_position;
    SpriteColor *vertex_color;

    if ((ribbon->phase == TARGETED_RIBBON_START) &&
        (ribbon->ticks_left < 12)) {
        ribbon->phase++;
    }

    for (step = 1; step < RIBBON_LAST_SAMPLE; step++) {
        for (vertex_index = 0; vertex_index < RIBBON_EDGE_VERTICES; vertex_index++) {
            axis = 0;
            do {
                ribbon_vertices[ribbon->ribbon_index][step][vertex_index][axis] =
                    ribbon_vertices[ribbon->ribbon_index][0][vertex_index][axis] +
                    (ribbon_vertices[ribbon->ribbon_index][RIBBON_LAST_SAMPLE][vertex_index][axis] -
                     ribbon_vertices[ribbon->ribbon_index][0][vertex_index][axis]) *
                        step / RIBBON_SEGMENT_COUNT;
                axis++;
            } while (axis < 3);
        }
    }

    for (segment_index = 0; segment_index < RIBBON_SEGMENT_COUNT; segment_index++) {
        object = alloc_flagged_object_node(NODE_WITH_SPRITE | NODE_EVICTABLE);
        if (object != NULL) {
            segment = NODE_BODY(object);
            segment->ticks_left = 1;
            segment->unk_1A = 1;
            object->update_callback = expire_ribbon_segment;
            register_node(object, D_80166914);

            sprite = object->sprite;
            sprite->tpage_abr = BLEND_ADD;
            sprite->flags |= SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS;

            object_position = object->position;
            object_position->x.v = position->x.v;
            object_position->y.v = position->y.v;
            vertex_color = segment->colors;
            object_position->z.v = position->z.v;

            sprite = object->sprite;
            sprite->scale_x = sprite->scale_y = ONE;
            sprite->color.c.r = sprite->color.c.g = sprite->color.c.b = COLOR_NEUTRAL_LEVEL;

            for (step = 0; step < 4; step++) {
                vertex_color[step].c.r = source_sprite->color.c.r;
                vertex_color[step].c.g = source_sprite->color.c.g;
                vertex_color[step].c.b = source_sprite->color.c.b;
            }

            if (segment_index == RIBBON_FIRST_SEGMENT) {
                segment->colors[0].c.r = segment->colors[0].c.g = segment->colors[0].c.b =
                    segment->colors[1].c.r = segment->colors[1].c.g = segment->colors[1].c.b = 0;
            }
            if (segment_index == RIBBON_LAST_SEGMENT) {
                segment->colors[2].c.r = segment->colors[2].c.g = segment->colors[2].c.b =
                    segment->colors[3].c.r = segment->colors[3].c.g = segment->colors[3].c.b = 0;
            }

            sprite->depth_bias = 0;
            select_record_entry_and_value(sprite, ribbon_sprite_entries, 0);

            for (vertex_index = 0; vertex_index < RIBBON_EDGE_VERTICES; vertex_index++) {
                axis = 0;
                do {
                    segment->vertices[vertex_index][axis] =
                        ribbon_vertices[ribbon->ribbon_index][segment_index][vertex_index][axis];
                    segment->vertices[vertex_index + RIBBON_EDGE_VERTICES][axis] =
                        ribbon_vertices[ribbon->ribbon_index][segment_index + 1][vertex_index][axis];
                    axis++;
                } while (axis < 3);
            }
        }
    }

    ribbon->ticks_left--;
    if (ribbon->ticks_left <= 0) {
        NODE_MARK_REMOVE(ribbon);
    }
}
