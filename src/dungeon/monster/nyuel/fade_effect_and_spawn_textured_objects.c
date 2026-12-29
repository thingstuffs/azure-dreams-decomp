#include "shared/object_node.h"
#include "common.h"
#include "shared/object_flags.h"
#include "dungeon/monster/nyuel.h"
#include "dungeon/monster/flame/strip_piece.h"
#include "engine/node/registration.h"
#include "dungeon/effect/shade.h"

enum {
    NYUEL_FADE_IN = 0,
    NYUEL_HOLD_COLOR = 1,
    NYUEL_FADE_OUT = 2
};
enum { NYUEL_CYLINDER_BANDS = 4 };
enum { STRIP_VERTEX_COUNT = 4 };

/* Fades the effect color, spawns four textured objects, and expires the effect when its lifetime ends. */
void fade_effect_and_spawn_textured_objects(RingSegmentBody *body, ObjectPosition *position, SpriteFrameState *sprite)
{
    ObjectNodeHeader *object;
    FlameStripPiece *effect_data;
    SpriteFrameState *render;
    ObjectPosition *object_position;
    SpritePartTexture *texture;
    s16 object_index;
    s16 color_index;
    s16 row;
    s16 column;
    s16 next_offset;
    s16 current_offset;

    switch (body->phase) {
    case NYUEL_FADE_IN:
        sprite->color.c.r = body->red * (50 - body->remaining_ticks) / 10;
        sprite->color.c.g = body->green * (50 - body->remaining_ticks) / 10;
        sprite->color.c.b = body->blue * (50 - body->remaining_ticks) / 10;
        if (body->remaining_ticks < 41) {
            body->phase++;
        }
        break;
    case NYUEL_HOLD_COLOR:
        if (body->remaining_ticks < 12) {
            body->phase++;
        }
        break;
    case NYUEL_FADE_OUT:
        sprite->color.c.r = body->red * body->remaining_ticks / 10;
        sprite->color.c.g = body->green * body->remaining_ticks / 10;
        sprite->color.c.b = body->blue * body->remaining_ticks / 10;
        break;
    }

    body->texture_tick++;
    for (object_index = 0; object_index < NYUEL_CYLINDER_BANDS; object_index++) {
        object = allocate_flagged_object_node(NODE_WITH_SPRITE);
        if (object != 0) {
            effect_data = NODE_BODY(object);
            effect_data->remaining_ticks = 1;
            effect_data->unk_1C = 1;
            object->update_callback = tick_effect_lifetime;
            register_node(object, draw_linked_effect_quads);

            render = object->sprite;
            render->tpage_abr = BLEND_ADD;
            render->flags |= SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS;
            object_position = object->position;
            object_position->x.v = position->x.v;
            object_position->y.v = position->y.v;
            color_index = 0;
            object_position->z.v = position->z.v;
            render = object->sprite;
            render->scale_x = render->scale_y = ONE;
            render->color.c.r = render->color.c.g = render->color.c.b = COLOR_NEUTRAL_LEVEL;

            do {
                effect_data->colors[color_index].c.r = sprite->color.c.r;
                effect_data->colors[color_index].c.g = sprite->color.c.g;
                effect_data->colors[color_index].c.b = sprite->color.c.b;
                color_index++;
            } while (color_index < STRIP_VERTEX_COUNT);

            if (object_index == RING_STRIP_TOP) {
                effect_data->colors[0].c.r = effect_data->colors[0].c.g =
                    effect_data->colors[0].c.b = effect_data->colors[1].c.r =
                    effect_data->colors[1].c.g = effect_data->colors[1].c.b = 0;
            }

            render->depth_bias = 0;
            effect_data->texture_entry = nyuel_fade_object_sprite_source_template;
            row = 0;
            render->source = &effect_data->texture_entry;
            texture = render->source;
            texture->rect.u0 += body->texture_offset * RING_STRIP_COLUMN_STRIDE;
            texture = render->source;
            texture->rect.v0 += (body->texture_tick & 3) * RING_STRIP_ROW_STRIDE;

            do {
                for (column = 0; column < STRIP_COORD_COUNT; column++) {
                    effect_data->vertices[row][column] =
                        body->vertices[row][column];
                }
                row++;
            } while (row < STRIP_VERTEX_COUNT);

            next_offset = -((object_index + 1) * 0x10);
            current_offset = -(object_index * 0x10);
            effect_data->vertices[1][STRIP_COORD_Z] = next_offset;
            effect_data->vertices[0][STRIP_COORD_Z] = next_offset;
            effect_data->vertices[3][STRIP_COORD_Z] = current_offset;
            effect_data->vertices[2][STRIP_COORD_Z] = current_offset;
        }
    }

    body->remaining_ticks--;
    if (body->remaining_ticks <= 0) {
        NODE_MARK_REMOVE(body);
    }
}
