#include "shared/object_node.h"
#include "common.h"
#include "shared/object_flags.h"
#include "dungeon/monster/nyuel.h"
#include "dungeon/monster/flame/strip_piece.h"
#include "engine/node/registration.h"
#include "dungeon/monster/flame.h"
#include "dungeon/effect/shade.h"

/* Fades the effect color, spawns four textured objects, and expires the effect when its lifetime ends. */
void fade_effect_and_spawn_textured_objects(NyuelEffectBody *body, ObjectPosition *position, SpriteFrameState *sprite)
{
    ObjectNodeHeader *object;
    FlameStripPiece *effect_data;
    SpriteFrameState *render;
    ObjectPosition *object_position;
    u8 *texture;
    s16 object_index;
    s16 color_index;
    s16 row;
    s16 column;
    s16 next_offset;
    s16 current_offset;

    switch (body->phase) {
    case 0:
        sprite->color.c.r = body->red * (50 - body->lifetime) / 10;
        sprite->color.c.g = body->green * (50 - body->lifetime) / 10;
        sprite->color.c.b = body->blue * (50 - body->lifetime) / 10;
        if (body->lifetime < 41) {
            body->phase++;
        }
        break;
    case 1:
        if (body->lifetime < 12) {
            body->phase++;
        }
        break;
    case 2:
        sprite->color.c.r = body->red * body->lifetime / 10;
        sprite->color.c.g = body->green * body->lifetime / 10;
        sprite->color.c.b = body->blue * body->lifetime / 10;
        break;
    }

    body->spawn_count++;
    for (object_index = 0; object_index < 4; object_index++) {
        object = allocate_flagged_object_node(NODE_WITH_SPRITE);
        if (object != 0) {
            effect_data = NODE_BODY(object);
            effect_data->remaining_ticks = 1;
            effect_data->unk_1C = 1;
            object->update_callback = tick_effect_lifetime;
            register_node(object, draw_linked_depth_sliced_quads);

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
            } while (color_index < 4);

            if (object_index == 3) {
                effect_data->colors[0].c.r = effect_data->colors[0].c.g =
                    effect_data->colors[0].c.b = effect_data->colors[1].c.r =
                    effect_data->colors[1].c.g = effect_data->colors[1].c.b = 0;
            }

            render->depth_bias = 0;
            __builtin_memcpy(effect_data->texture_entry, nyuel_fade_object_sprite_source_template,
                             sizeof(effect_data->texture_entry));
            row = 0;
            render->source = effect_data->texture_entry;
            texture = render->source;
            texture[8] += body->grid_offset * 4;
            texture = render->source;
            texture[9] += (body->spawn_count & 3) * 8;

            do {
                for (column = 0; column < 3; column++) {
                    effect_data->vertices[row][column] =
                        body->corners[row][column];
                }
                row++;
            } while (row < 4);

            next_offset = -((object_index + 1) * 0x10);
            current_offset = -(object_index * 0x10);
            effect_data->vertices[1][2] = next_offset;
            effect_data->vertices[0][2] = next_offset;
            effect_data->vertices[3][2] = current_offset;
            effect_data->vertices[2][2] = current_offset;
        }
    }

    body->lifetime--;
    if (body->lifetime <= 0) {
        NODE_MARK_REMOVE(body);
    }
}
