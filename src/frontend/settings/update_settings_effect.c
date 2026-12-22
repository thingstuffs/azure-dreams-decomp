#include "shared/object_node.h"
#include "modules/main_title_callbacks.h"
#include "engine/graphics.h"
#include "shared/object_links.h"
#include "shared/sprite_frame_state.h"
#include "common.h"
#include "shared/object_flags.h"
#include "engine/node.h"
#include "frontend/settings.h"
#include "frontend/settings/controller_body.h"
#include "main/data.h"
#include "sdk/libgte.h"
#include "frontend/card.h"

typedef struct SettingsVisualLookup {
    void *sources[10];
    s16 radii[10];
    u8 pad_3C[4];
    s32 masks[10];
} SettingsVisualLookup;

/* Updates effect brightness and rotation and spawns ten visual elements. */
void update_settings_effect(SettingsVisualEffectBody *effect) {
    SettingsVisualLookup effect_tables;
    void **source;
    void **source_dst;
    s32 *mask;
    s32 *mask_dst;
    s16 phase_frame;
    s32 phase;
    s32 color_step_or_index;
    s32 brighten_rgb;
    s32 fade_rgb;
    s32 axis_offset;
    s32 x_product;
    s32 y_product;
    ObjectNodeHeader *element;
    SettingsElementBody *element_state;
    SpriteFrameState *sprite;
    SettingsMenuBody *owner;
    void (*callback)(unsigned short *);

    source_dst = effect_tables.sources;
    source = settings_effect_element_sprite_sources;
    owner = effect->owner;
    do {
        __builtin_memcpy(source_dst, source, 4 * sizeof(*source));
        source += 4;
        source_dst += 4;
    } while (source != &settings_effect_element_sprite_sources[8]);
    __builtin_memcpy(source_dst, source, 2 * sizeof(*source));
    __builtin_memcpy(effect_tables.radii, settings_effect_element_radii, sizeof(effect_tables.radii));
    mask_dst = effect_tables.masks;
    mask = settings_effect_color_masks;
    do {
        __builtin_memcpy(mask_dst, mask, 4 * sizeof(*mask));
        mask += 4;
        mask_dst += 4;
    } while (mask != &settings_effect_color_masks[8]);
    __builtin_memcpy(mask_dst, mask, 2 * sizeof(*mask));
    if (owner->flags & 1) {
        effect->phase = 0xFF;
    }
    if (owner->state >= 2) {
        effect->phase = 0xFF;
        return;
    }
    phase = effect->phase;
    switch (phase) {
    case 0:
        effect->color = (s32)(effect->color + 0x20202);
        if (owner->state == 1) {
            effect->phase++;
        }
        break;
    case 1:
        phase_frame = effect->ticks + 1;
        effect->ticks = (u16) phase_frame;
        if (phase_frame < 0x80) {
            if (!(phase_frame & 3)) {
                effect->color += 0x10101;
            }
        } else if (phase_frame < 0x91) {
            brighten_rgb = effect->color;
            color_step_or_index = ((s32) (~brighten_rgb & 0xFF) >> 1);
            color_step_or_index = ((color_step_or_index << 8) + (color_step_or_index << 16)) + color_step_or_index;
            effect->color = brighten_rgb + color_step_or_index;
        } else if (phase_frame < 0xA0) {
            fade_rgb = effect->color;
            color_step_or_index = ((s32) (fade_rgb & 0xFF) >> 3);
            color_step_or_index = ((color_step_or_index << 8) + (color_step_or_index << 16)) + color_step_or_index;
            effect->color = fade_rgb - color_step_or_index;
        } else {
            effect->phase = 0xFF;
            effect->color = 0;
        }
        effect->angle -= 12;
        break;
    case 0xFF:
        NODE_HEADER(effect)->flags = (u16) (NODE_HEADER(effect)->flags | NODE_REMOVE);
        object_flag_block.flags |= OBJECT_REMOVE_PENDING;
        return;
    default:
        break;
    }
    color_step_or_index = 9;
    callback = mark_node_for_removal;
    do {
        element = allocate_flagged_object_node(0x111);
        if (element != NULL) {
            sprite = element->sprite;
            element->update_callback = callback;
            register_node(element, draw_linked_sprites);
            x_product = rcos(effect->angle) * effect_tables.radii[color_step_or_index];
            axis_offset = x_product >> 0xC;
            element->position->x.w.i =
                (s16) ((axis_offset - (x_product >> 0xD)) + 0xA0);
            element_state = NODE_BODY(element);
            y_product = rsin(effect->angle) * effect_tables.radii[color_step_or_index];
            axis_offset = y_product >> 0xC;
            element->position->y.w.i =
                (s16) ((axis_offset + (y_product >> 0xE)) + 0x78);
            sprite->scale_y = 0x1000;
            sprite->scale_x = 0x1000;
            if (color_step_or_index == 0) {
                sprite->angle_z = effect->angle;
            } else if (color_step_or_index == 1) {
                sprite->angle_z = -effect->angle;
            }
            sprite->tpage_abr = 0x60;
            sprite->flags = (u16) (sprite->flags | (SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS));
            sprite->source = effect_tables.sources[color_step_or_index];
            sprite->frame_index = 0;
            sprite->frame_ticks = 0;
            sprite->color.word =
                (s32)(effect->color & effect_tables.masks[color_step_or_index]);
            element_state->index = color_step_or_index;
        }
        color_step_or_index -= 1;
    } while (color_step_or_index >= 0);
}
