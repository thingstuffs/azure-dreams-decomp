#include "frontend/settings/controller_body.h"
#include "engine/menu.h"
#include "frontend/settings/title_and_settings_callbacks.h"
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

enum { TITLE_PART_NEW_GAME = 20 };
enum { TITLE_PART_SETTINGS = 22 };
enum { TITLE_PART_TRANSITION = 21 };

/* Makes the title screen: picture, three menu items, the bar behind the chosen one, two cursors, the lens flare. */
void create_title_menu(void) {
    TitleLensFlareBody *visual;
    TitleMenuBody *parent_state = NULL;
    SpritePartCommand *sources[TITLE_ITEM_COUNT] = {
        &title_screen_sprite_parts[TITLE_PART_TRANSITION], &title_screen_sprite_parts[TITLE_PART_NEW_GAME], &title_screen_sprite_parts[TITLE_PART_SETTINGS]
    };
    s32 child_index;
    s32 sprite_y;
    s32 start_delay;
    s32 unit_scale;
    void *sprite_source;
    TitleMenuSpriteBody *child_state;
    SpriteFrameState *sprite;
    ObjectNodeHeader *object;
    MenuLineBody *selection_bar;

    animation_tick_scale = 1;
    object = allocate_flagged_object_node(NODE_WITH_PLAIN_SPRITE);
    if (object != NULL) {
        parent_state = NODE_BODY(object);
        object->update_callback = update_title_menu;
        register_node(object, draw_title_background);
        parent_state->counter = 0x708;
        object->position->y.w.i = 0xF0;
        parent_state->fade.elapsed_frames = 0;
        parent_state->fade.duration = 0x40;
    }
    child_index = TITLE_LAST_ITEM;
    start_delay = 0x3C;
    sprite_y = 0xC8;
    unit_scale = ONE;
    do {
        object = allocate_flagged_object_node(NODE_WITH_PLAIN_SPRITE | NODE_ANIMATION);
        /* BUG: Nothing here asks whether the parent was allocated. With the node pool exhausted, retail stores
         * through the null parent pointer here; the low 64 KB is mapped on the console, so the store does not fault. */
        parent_state->items[child_index] = object;
        if (object != NULL) {
            child_state = NODE_BODY(object);
            sprite = object->sprite;
            object->update_callback = update_title_menu_item;
            register_node(object, &draw_linked_sprites);
            object->position->x.w.i = -0x40;
            object->position->y.w.i = sprite_y;
            object->position->velocity_x.v = WORLD_UNITS(21);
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
        object->update_callback = update_title_menu_highlight;
        register_node(object, build_menu_line_tile_packets);
        selection_bar = NODE_BODY(object);
        selection_bar->panel.x = 0x60;
        selection_bar->panel.y = -0x100;
        selection_bar->panel.width = 0x80;
        selection_bar->panel.height = 0x10;
        selection_bar->panel.blend_mode = BLEND_RATE_HALF;
        selection_bar->panel.flags = MENU_LINE_SEMI_TRANS | MENU_LINE_HIDDEN;
        selection_bar->panel.color = 0x606060;
        selection_bar->state = 0;
        selection_bar->owner = parent_state;
    }
    for (child_index = TITLE_CURSOR_LEFT; child_index >= 0; child_index--) {
        object = allocate_flagged_object_node(NODE_WITH_PLAIN_SPRITE | NODE_ANIMATION);
        parent_state->cursors[child_index] = object;
        if (object != NULL) {
            child_state = NODE_BODY(object);
            sprite = object->sprite;
            object->update_callback = update_title_menu_cursor;
            register_node(object, &draw_linked_sprites);
            object->position->y.w.i = 0xE9;
            if (child_index != TITLE_CURSOR_RIGHT) {
                object->position->x.w.i = -0x15;
                object->position->velocity_x.v = WORLD_UNITS(22);
                select_record_entry_and_value(sprite, title_cursor_left_frames, 0);
            } else {
                object->position->x.w.i = 0x155;
                object->position->velocity_x.v = WORLD_UNITS(-22);
                select_record_entry_and_value(sprite, title_cursor_right_frames, 0);
            }
            object->position->velocity_y.v = WORLD_UNITS(-8);
            sprite->scale_x = sprite->scale_y = ONE;
            sprite->color.word = COLOR_NEUTRAL;
            child_state->owner = parent_state;
            child_state->index = child_index;
        }
    }
    object = allocate_flagged_object_node(NODE_PLAIN_SPRITE);
    if (object != NULL) {
        object->update_callback = update_title_lens_flare;
        visual = NODE_BODY(object);
        visual->owner = parent_state;
        visual->angle = 0xE00;
    }
}
