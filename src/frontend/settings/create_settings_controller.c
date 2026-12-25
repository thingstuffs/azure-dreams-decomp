#include "frontend/settings/controller_body.h"
#include "engine/menu.h"
#include "modules/main_title_callbacks.h"
#include "shared/sprite_frame_state.h"
#include "shared/object_node.h"
#include "common.h"
#include "engine/graphics.h"
#include "engine/node.h"
#include "frontend/settings.h"
#include "main/data.h"
#include "slus/animation_tick_data.h"
#include "slus.h"
#include "frontend/card.h"

/* Creates a controller and its linked sprites and effect objects. */
void create_settings_controller(void) {
    SettingsVisualEffectBody *visual;
    SettingsMenuBody *parent_state = NULL;
    SpritePartCommand *sources[3] = {
        &settings_effect_sprite_entries[21], &settings_effect_sprite_entries[20], &settings_effect_sprite_entries[22]
    };
    s32 child_index;
    s32 sprite_y;
    s32 start_delay;
    s32 unit_scale;
    void *sprite_source;
    SettingsEffectObjectBody *child_state;
    SpriteFrameState *sprite;
    ObjectNodeHeader *object;
    MenuLineBody *effect_state;

    animation_tick_scale = 1;
    object = allocate_flagged_object_node(NODE_WITH_PLAIN_SPRITE);
    if (object != NULL) {
        parent_state = NODE_BODY(object);
        object->update_callback = update_settings_menu_animation;
        register_node(object, queue_settings_sprite_grid);
        parent_state->counter = 0x708;
        object->position->y.w.i = 0xF0;
        parent_state->fade.elapsed_frames = 0;
        parent_state->fade.param = 0x40;
    }
    child_index = 2;
    start_delay = 0x3C;
    sprite_y = 0xC8;
    unit_scale = ONE;
    do {
        object = allocate_flagged_object_node(NODE_WITH_PLAIN_SPRITE | NODE_ANIMATION);
        /* BUG: The allocation above is not checked. With the node pool exhausted, retail stores through the null parent pointer
         * here; the low 64 KB is mapped on the console, so the store does not fault. */
        parent_state->slotsA[child_index] = object;
        if (object != NULL) {
            child_state = NODE_BODY(object);
            sprite = object->sprite;
            object->update_callback = update_settings_effect_object;
            register_node(object, &draw_linked_sprites);
            object->position->x.w.i = -0x40;
            object->position->y.w.i = sprite_y;
            object->position->velocity_x.v = 0x150000;
            sprite->scale_x = sprite->scale_y = unit_scale;
            sprite_source = sources[child_index];
            sprite->frame_index = 0;
            sprite->frame_ticks = 0;
            sprite->color.word = COLOR_NEUTRAL;
            sprite->source = sprite_source;
            child_state->owner = parent_state;
            child_state->index = child_index;
            child_state->ticks = start_delay;
        }
        start_delay -= 0x1E;
        sprite_y -= 0x10;
        child_index -= 1;
    } while (child_index >= 0);
    object = allocate_flagged_object_node(NODE_PLAIN_SPRITE);
    if (object != NULL) {
        object->update_callback = sync_settings_object_with_child;
        register_node(object, build_menu_line_tile_packets);
        effect_state = NODE_BODY(object);
        effect_state->panel.x = 0x60;
        effect_state->panel.y = -0x100;
        effect_state->panel.width = 0x80;
        effect_state->panel.height = 0x10;
        effect_state->panel.blend_mode = 0;
        effect_state->panel.flags = 3;
        effect_state->panel.color = 0x606060;
        effect_state->state = 0;
        effect_state->owner = parent_state;
    }
    for (child_index = 1; child_index >= 0; child_index--) {
        object = allocate_flagged_object_node(NODE_WITH_PLAIN_SPRITE | NODE_ANIMATION);
        parent_state->slotsB[child_index] = object;
        if (object != NULL) {
            child_state = NODE_BODY(object);
            sprite = object->sprite;
            object->update_callback = update_settings_phase_motion;
            register_node(object, &draw_linked_sprites);
            object->position->y.w.i = 0xE9;
            if (child_index != 0) {
                object->position->x.w.i = -0x15;
                object->position->velocity_x.v = 0x160000;
                select_record_entry_and_value(sprite, settings_phase_left_child_frames, 0);
            } else {
                object->position->x.w.i = 0x155;
                object->position->velocity_x.v = -0x160000;
                select_record_entry_and_value(sprite, settings_phase_right_child_frames, 0);
            }
            object->position->velocity_y.v = -0x80000;
            sprite->scale_x = sprite->scale_y = ONE;
            sprite->color.word = COLOR_NEUTRAL;
            child_state->owner = parent_state;
            child_state->index = child_index;
        }
    }
    object = allocate_flagged_object_node(NODE_PLAIN_SPRITE);
    if (object != NULL) {
        object->update_callback = update_settings_effect;
        visual = NODE_BODY(object);
        visual->owner = parent_state;
        visual->angle = 0xE00;
    }
}
