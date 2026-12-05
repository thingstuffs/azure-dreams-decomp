#include "shared/object_node.h"
#include "common.h"
#include "shared/object_flags.h"
#include "dungeon/monster/nyuel.h"

typedef struct EffectState {
    u8 pad00[4];
    u8 red;
    u8 green;
    u8 blue;
    u8 pad07[0x16 - 7];
    s16 phase;
    u8 pad18[2];
    s16 lifetime;
    u8 pad1C[2];
    s16 grid_offset;
    u16 spawn_count;
    u8 pad22[0x64 - 0x22];
    u16 grid[4][3];
} EffectState;

typedef struct RenderData {
    u8 pad00[6];
    s16 depth_bias;
    void *texture;
    u8 red;
    u8 green;
    u8 blue;
    u8 pad0F;
    s16 tpage_abr;
    u8 pad12[2];
    u16 flags;
    u8 pad16[6];
    s16 scale_y;
    s16 scale_x;
} RenderData;

typedef struct EffectObject {
    u8 pad00[8];
    ObjectPosition *position;
    RenderData *render;
    void *update;
    u8 pad14[0xC];
    u8 sub[0x80];
} EffectObject;

typedef struct Packed12 {
    u8 bytes[12];
} Packed12;

extern void register_node(void *object, void *callback);
extern Packed12 nyuel_fade_object_sprite_source_template;

/* Fades the effect color, spawns four textured objects, and expires the effect when its lifetime ends. */
void fade_effect_and_spawn_textured_objects(EffectState *state, ObjectPosition *position, SpriteFrameState *sprite)
{
    EffectObject *object;
    u8 *effect_data;
    RenderData *render;
    ObjectPosition *object_position;
    u8 *texture;
    u8 *color_entry;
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
            effect_data = object->sub;
            *(s16 *)(effect_data + 0x1A) = 1;
            *(s16 *)(effect_data + 0x1C) = 1;
            object->update = D_80174108;
            register_node(object, D_801740B4);

            render = object->render;
            render->tpage_abr = 0x20;
            render->flags |= 0xC;
            object_position = object->position;
            object_position->x.v = position->x.v;
            object_position->y.v = position->y.v;
            color_index = 0;
            object_position->z.v = position->z.v;
            render = object->render;
            render->scale_x = 0x1000;
            render->scale_y = 0x1000;
            render->blue = 0x80;
            render->green = 0x80;
            render->red = 0x80;

            do {
                color_entry = effect_data + color_index * 4;
                color_entry[4] = sprite->color.c.r;
                color_entry[5] = sprite->color.c.g;
                color_entry[6] = sprite->color.c.b;
                color_index++;
            } while (color_index < 4);

            if (object_index == 3) {
                effect_data[0xA] = 0;
                effect_data[9] = 0;
                effect_data[8] = 0;
                effect_data[6] = 0;
                effect_data[5] = 0;
                effect_data[4] = 0;
            }

            render->depth_bias = 0;
            *(Packed12 *)(effect_data + 0x28) = nyuel_fade_object_sprite_source_template;
            row = 0;
            render->texture = effect_data + 0x28;
            texture = render->texture;
            texture[8] += state->grid_offset * 4;
            texture = render->texture;
            texture[9] += (state->spawn_count & 3) * 8;

            do {
                column = 0;
                do {
                    ((EffectState *)effect_data)->grid[row][column] =
                        state->grid[row][column];
                    column++;
                } while (column < 3);
                row++;
            } while (row < 4);

            next_offset = -((object_index + 1) * 0x10);
            current_offset = -(object_index * 0x10);
            *(s16 *)(effect_data + 0x6E) = next_offset;
            *(s16 *)(effect_data + 0x68) = next_offset;
            *(s16 *)(effect_data + 0x7A) = current_offset;
            *(s16 *)(effect_data + 0x74) = current_offset;
        }
    }

    state->lifetime--;
    if (state->lifetime <= 0) {
        NODE_HEADER(state)->flags |= NODE_REMOVE;
        object_flag_block.flags |= OBJECT_REMOVE_PENDING;
    }
}
