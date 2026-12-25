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

static inline s32 grayscale_step(s32 step) {
    return step + ((step << 8) + (step << 16));
}

/* Updates effect brightness and rotation and spawns ten visual elements. */
void update_settings_effect(SettingsVisualEffectBody *effect) {
    SettingsMenuBody *owner = effect->owner;
    SpritePartCommand *sources[10] = {
        &settings_effect_sprite_entries[0], &settings_effect_sprite_entries[10], &settings_effect_sprite_entries[7],
        &settings_effect_sprite_entries[8], &settings_effect_sprite_entries[9], &settings_effect_sprite_entries[14],
        &settings_effect_sprite_entries[13], &settings_effect_sprite_entries[12], &settings_effect_sprite_entries[17],
        &settings_effect_sprite_entries[16]
    };
    s16 radii[10] = { 100, 100, 60, 50, 20, -15, -40, -50, -80, -100 };
    s32 masks[10] = {
        0xFFFFFF, 0xFF, 0xFF0000, 0xFF0000, 0xFF0000, 0xFF, 0xFF, 0xFF, 0xFF00, 0xFF00
    };
    s16 phase_frame;
    s32 color_step_or_index;
    s32 brighten_rgb;
    s32 fade_rgb;
    s32 axis_offset;
    s32 x_product;
    s32 y_product;
    ObjectNodeHeader *element;
    SettingsElementBody *element_state;
    SpriteFrameState *sprite;
    void (*callback)(unsigned short *);

    if (owner->flags & 1) {
        effect->phase = 0xFF;
    }
    if (owner->state >= 2) {
        effect->phase = 0xFF;
        return;
    }
    switch (effect->phase) {
    case 0:
        effect->color += 0x20202;
        if (owner->state == 1) {
            effect->phase++;
        }
        break;
    case 1:
        phase_frame = ++effect->ticks;
        if (phase_frame < 0x80) {
            if (!(phase_frame & 3)) {
                effect->color += 0x10101;
            }
        } else if (phase_frame < 0x91) {
            brighten_rgb = effect->color;
            color_step_or_index = (~brighten_rgb & 0xFF) >> 1;
            color_step_or_index = grayscale_step(color_step_or_index);
            effect->color = brighten_rgb + color_step_or_index;
        } else if (phase_frame < 0xA0) {
            fade_rgb = effect->color;
            color_step_or_index = (fade_rgb & 0xFF) >> 3;
            color_step_or_index = grayscale_step(color_step_or_index);
            effect->color = fade_rgb - color_step_or_index;
        } else {
            effect->phase = 0xFF;
            effect->color = 0;
        }
        effect->angle -= 12;
        break;
    case 0xFF:
        NODE_MARK_REMOVE(effect);
        return;
    default:
        break;
    }
    color_step_or_index = 9;
    callback = mark_node_for_removal;
    while (color_step_or_index >= 0) {
        element = allocate_flagged_object_node(NODE_WITH_PLAIN_SPRITE | NODE_ANIMATION);
        if (element != NULL) {
            sprite = element->sprite;
            element->update_callback = callback;
            register_node(element, draw_linked_sprites);
            x_product = rcos(effect->angle) * radii[color_step_or_index];
            axis_offset = x_product >> 0xC;
            element->position->x.w.i =
                ((axis_offset - (x_product >> 0xD)) + 0xA0);
            element_state = NODE_BODY(element);
            y_product = rsin(effect->angle) * radii[color_step_or_index];
            axis_offset = y_product >> 0xC;
            element->position->y.w.i =
                ((axis_offset + (y_product >> 0xE)) + 0x78);
            sprite->scale_x = sprite->scale_y = ONE;
            if (color_step_or_index == 0) {
                sprite->angle_z = effect->angle;
            } else if (color_step_or_index == 1) {
                sprite->angle_z = -effect->angle;
            }
            sprite->tpage_abr = BLEND_ADD_QUARTER;
            sprite->flags = sprite->flags | (SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS);
            sprite->source = sources[color_step_or_index];
            sprite->frame_index = 0;
            sprite->frame_ticks = 0;
            sprite->color.word =
                effect->color & masks[color_step_or_index];
            element_state->index = color_step_or_index;
        }
        color_step_or_index -= 1;
    }
}
