#include "shared/object_node.h"
#include "common.h"
#include "shared/object_flags.h"
#include "dungeon/monster/nyuel.h"
#include "dungeon/monster/flame/strip_piece.h"
#include "engine/node/registration.h"

extern u8 nyuel_fade_object_sprite_source_template[12];

/* Fades the effect color, spawns four textured objects, and expires the effect when its lifetime ends. */
void fade_effect_and_spawn_textured_objects(NyuelEffectBody *state, ObjectPosition *position, SpriteFrameState *sprite)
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

    switch (state->phase) {
    case 0:
        sprite->color.c.r = state->red * (50 - state->lifetime) / 10;
        sprite->color.c.g = state->green * (50 - state->lifetime) / 10;
        sprite->color.c.b = state->blue * (50 - state->lifetime) / 10;
        if (state->lifetime < 41) {
            state->phase++;
        }
        break;
    case 1:
        if (state->lifetime < 12) {
            state->phase++;
        }
        break;
    case 2:
        sprite->color.c.r = state->red * state->lifetime / 10;
        sprite->color.c.g = state->green * state->lifetime / 10;
        sprite->color.c.b = state->blue * state->lifetime / 10;
        break;
    }

    state->spawn_count++;
    for (object_index = 0; object_index < 4; object_index++) {
        object = allocate_flagged_object_node(0x12);
        if (object != 0) {
            effect_data = NODE_BODY(object);
            effect_data->remaining_ticks = 1;
            effect_data->unk_1C = 1;
            object->update_callback = D_80174108;
            register_node(object, D_801740B4);

            render = object->sprite;
            render->tpage_abr = 0x20;
            render->flags |= 0xC;
            object_position = object->position;
            object_position->x.v = position->x.v;
            object_position->y.v = position->y.v;
            color_index = 0;
            object_position->z.v = position->z.v;
            render = object->sprite;
            render->scale_y = 0x1000;
            render->scale_x = 0x1000;
            render->color.c.b = 0x80;
            render->color.c.g = 0x80;
            render->color.c.r = 0x80;

            do {
                effect_data->colors[color_index].c.r = sprite->color.c.r;
                effect_data->colors[color_index].c.g = sprite->color.c.g;
                effect_data->colors[color_index].c.b = sprite->color.c.b;
                color_index++;
            } while (color_index < 4);

            if (object_index == 3) {
                effect_data->colors[1].c.b = 0;
                effect_data->colors[1].c.g = 0;
                effect_data->colors[1].c.r = 0;
                effect_data->colors[0].c.b = 0;
                effect_data->colors[0].c.g = 0;
                effect_data->colors[0].c.r = 0;
            }

            render->depth_bias = 0;
            __builtin_memcpy(effect_data->texture_entry, nyuel_fade_object_sprite_source_template,
                             sizeof(effect_data->texture_entry));
            row = 0;
            render->source = effect_data->texture_entry;
            texture = render->source;
            texture[8] += state->grid_offset * 4;
            texture = render->source;
            texture[9] += (state->spawn_count & 3) * 8;

            do {
                column = 0;
                do {
                    effect_data->vertices[row][column] =
                        state->corners[row][column];
                    column++;
                } while (column < 3);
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

    state->lifetime--;
    if (state->lifetime <= 0) {
        NODE_HEADER(state)->flags |= NODE_REMOVE;
        object_flag_block.flags |= OBJECT_REMOVE_PENDING;
    }
}
