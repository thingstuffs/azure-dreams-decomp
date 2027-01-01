#include "shared/sprite_part_command.h"
#include "common.h"
#include "sdk/libgpu.h"
#include "shared/object_node.h"
#include "shared/sprite_frame_state.h"
#include "shared/slus_callbacks.h"
#include "shared/dungeon_moving_views.h"
#include "engine/node/allocation.h"
#include "dungeon/monster/kewne.h"
#include "engine/node.h"
#include "dungeon/data.h"
#include "engine/texture/sprite_part_list.h"

#define KEWNE_TRAIL_COUNT 3

/* Horizontal extent of the palette row loaded for Kewne trails. */
#define KEWNE_TRAIL_PALETTE_END_X 256 /* Stop copying palette blocks at the end of the trail row */

/* Creates three linked objects and initializes their shared palette data. */
void create_three_trail_objects(ObjectNodeHeader *parent, s16 *source_facing) {
    RECT palette_rect;
    s16 next_palette_x;
    s32 object_index;
    u16 source_x;
    u16 source_y;
    u16 source_z;
    u16 clut_id;
    SpritePartCommand *texture_entry;
    ObjectNodeHeader *object;
    SpriteTrailHistory *trail;
    SpriteFrameState *scale_state;
    SpriteFrameState *render_state;
    void (*object_callback)(SpriteTrailHistory *, ObjectPosition *, SpriteFrameState *);

    object_index = 0;
    object_callback = &update_effect_fade_and_history;
    while (object_index < KEWNE_TRAIL_COUNT) {
        object = alloc_list_node(NODE_WITH_SPRITE, &parent->next);
        if (object != NULL) {
            trail = NODE_BODY(object);
            object->update_callback = object_callback;
            trail->source_sprite = parent->sprite;
            trail->source_position = parent->position;
            source_x = parent->position->x.w.i;
            trail->x_history[0] = trail->x_history[1] = trail->x_history[2] =
                source_x;
            source_y = parent->position->y.w.i;
            trail->y_history[0] = trail->y_history[1] = trail->y_history[2] =
                source_y;
            source_z = parent->position->z.w.i;
            trail->source_facing = source_facing;
            trail->delay = object_index;
            trail->z_history[0] = trail->z_history[1] = trail->z_history[2] =
                source_z;
            scale_state = object->sprite;
            scale_state->scale_x = scale_state->scale_y = ONE;
            register_node(object, project_sprite_chain);
            if (object_index == 0) {
                texture_entry = parent->sprite->source;
                while (texture_entry->flags & SPRITE_PART_CALLBACK) {
                    texture_entry++;
                }
                clut_id = texture_entry->clut;
                palette_rect.h = 1;
                palette_rect.w = PALETTE_COLORS;
                palette_rect.x = 0;
                palette_rect.y = (u32)(((clut_id & CLUT_Y_MASK) - CLUT_ROWS(1)) & 0xFFFF) >> CLUT_Y_SHIFT;
                do {
                    LoadImage(&palette_rect, kewne_palette_colors);
                    next_palette_x = palette_rect.x + PALETTE_COLORS;
                    palette_rect.x = next_palette_x;
                } while (next_palette_x < KEWNE_TRAIL_PALETTE_END_X);
            }
            render_state = object->sprite;
            render_state->clut -= CLUT_ROWS(1);
            object->sprite->tpage_abr = BLEND_ADD;
        }
        object_index += 1;
    }
}

/* In create_three_trail_objects the palette is referred to through the external symbol kewne_palette_colors
 * to match the original. */
