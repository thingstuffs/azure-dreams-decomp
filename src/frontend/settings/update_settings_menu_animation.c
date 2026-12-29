#include "frontend/settings/controller_body.h"
#include "shared/game_state.h"
#include "modules/main_title_callbacks.h"
#include "common.h"
#include "shared/game_work.h"
#include "shared/object_flags.h"
#include "frontend/settings.h"
#include "engine/effect/screen_fade.h"
#include "main/data.h"
#include "engine/resource.h"
#include "engine/scene.h"
#include "slus.h"
#include "frontend/settings/initialization.h"
#include "shared/pad_state.h"
#include "slus/animation_tick_data.h"

enum {
    TITLE_CHOICE_TRANSITION = 0,
    TITLE_CHOICE_NEW_GAME = 1,
    TITLE_CHOICE_SETTINGS = 2
};
enum { ATTRACT_INDEX_MASK = 7 };

/* Runs the title screen: scrolls the picture, takes the choice, starts a demo after 1,800 ticks without input. */
void update_title_menu(TitleMenuBody *menu, ObjectPosition *position) {
    s16 frames_left;
    int slot;
    TitleMenuSpriteBody *item_body;
    TitleMenuSpriteBody *cursor_body;
    ObjectNodeHeader *child;
    GameWork *input = &g_game_work;
    u16 menu_flags;

    frames_left = menu->counter - 1;
    menu->counter = frames_left;

    switch (menu->state) {
    case TITLE_FADE_IN:
        if (input->controller.pressed != 0) {
            menu->state = TITLE_SKIP_BEGIN;
            return;
        }
        if (render_screen_fade_decreasing_intensity(&menu->fade)) {
            menu->flags &= ~1;
            menu->state = TITLE_PICTURE_SLIDES;
        }
        return;

    case TITLE_PICTURE_SLIDES:
        if (input->controller.held != 0) {
            menu->state = TITLE_SKIP_BEGIN;
            return;
        }
        position->y.v += WORLD_UNITS(-5) / 4;
        if (position->y.w.i >= 0) {
            return;
        }
        position->y.v = 0;
        menu->counter = 105;
        menu->state = TITLE_PICTURE_WAITS;
        return;

    case TITLE_PICTURE_WAITS:
        if (input->controller.held != 0) {
            menu->state = TITLE_SHOW_ENTRIES;
            return;
        }
        if (frames_left > 0) {
            return;
        }
        for (slot = 2; slot >= 0; slot--) {
            item_body = NODE_BODY(menu->items[slot]);
            item_body->state = TITLE_ENTRY_SLIDES;
        }
        for (slot = 1; slot >= 0; slot--) {
            cursor_body = NODE_BODY(menu->cursors[slot]);
            cursor_body->state = TITLE_MARK_FLIES_IN;
        }
        menu->counter = 95;
        menu->state = TITLE_ENTRIES_SLIDE;
        return;

    case TITLE_ENTRIES_SLIDE:
        if (input->controller.held != 0) {
            menu->state = TITLE_SHOW_ENTRIES;
        }
        if ((s16) menu->counter > 0) {
            return;
        }
        menu->counter = 1800;
        menu->state = TITLE_CHOOSE;
        return;

    case TITLE_CHOOSE:
        if (input->controller.held != 0) {
            menu->counter = 1800;
        }
        if (input->controller.pressed & PAD_UP) {
            menu->selected_item = (menu->selected_item + 2) % 3;
        } else if (input->controller.pressed & PAD_DOWN) {
            menu->selected_item = (menu->selected_item + 1) % 3;
        }
        if (input->controller.pressed & (PAD_CROSS | PAD_START)) {
            SD_Call(menu->selected_item == TITLE_CHOICE_SETTINGS ? 1314 : 1306);
            menu->counter = 96;
            menu->state = TITLE_CHOSEN;
            return;
        }
        if ((s16) menu->counter > 0) {
            return;
        }
        menu->state = TITLE_START_DEMO;
        return;

    case TITLE_SKIP_BEGIN:
        menu->fade.elapsed_frames = 0;
        menu->fade.duration = 8;
        menu->state = TITLE_SKIP_FADE_OUT;
        /* fallthrough */
    case TITLE_SKIP_FADE_OUT:
        if (render_screen_fade_increasing_intensity(&menu->fade)) {
            position->y.v = 0;
            menu->fade.elapsed_frames = 0;
            menu->state = TITLE_SKIP_FADE_IN;
        }
        return;

    case TITLE_SKIP_FADE_IN:
        if (render_screen_fade_decreasing_intensity(&menu->fade)) {
            menu->fade.elapsed_frames = 0;
            menu->state = TITLE_SHOW_ENTRIES;
        }
        return;

    case TITLE_SHOW_ENTRIES:
        for (slot = 2; slot >= 0; slot--) {
            item_body = NODE_BODY(menu->items[slot]);
            item_body->state = TITLE_ENTRY_STANDS;
        }
        for (slot = 1; slot >= 0; slot--) {
            cursor_body = NODE_BODY(menu->cursors[slot]);
            cursor_body->state = TITLE_MARK_AT_ENTRY;
        }
        menu->counter = 1800;
        menu->state = TITLE_CHOOSE;
        return;

    case TITLE_CHOSEN:
        if (frames_left > 0) {
            return;
        }
        menu_flags = menu->flags;
        animation_tick_scale = 2;
        menu->flags = menu_flags | 1;
        switch (menu->selected_item) {
        case TITLE_CHOICE_TRANSITION:
            child = allocate_flagged_object_node(NODE_ANIMATION);
            if (child == NULL) {
                break;
            }
            child->update_callback = start_title_menu_after_transition;
            menu->state = TITLE_CLOSE;
            return;
        case TITLE_CHOICE_NEW_GAME:
        {
            GameState *gs = GAME_STATE;
            reset_game_state_preserving_session_fields();
            gs->familiar_direction[0] = 5;
            gs->message_speed = 0;
            gs->familiar_ai_mode[0] = FAMILIAR_SUPPORTS;
            request_scene_dispatch_state(SCENE_TOWN_ENTRY);
            break;
        }
        case TITLE_CHOICE_SETTINGS:
            menu->state = TITLE_CLOSE;
            func_80089c24();
            return;
        }
        menu->state = TITLE_DONE;
        return;

    case TITLE_CLOSE:
    {
        /* BYTES: NODE_MARK_REMOVE written through a flags pointer keeps the byte store before the halfword one. */
        u16 *flags = &NODE_HEADER(menu)->flags;

        animation_tick_scale = 2;
        *flags |= NODE_REMOVE;
        object_flag_block.flags |= OBJECT_REMOVE_PENDING;
        return;
    }

    case TITLE_START_DEMO:
    {
        u8 next_demo;
        u16 flags;
        animation_tick_scale = 2;
        switch (attract_scene_index[0] & 7) {
        case 0:
        case 4:
            request_scene_dispatch_state(SCENE_ATTRACT_MOVIE_1);
            break;
        case 2:
        case 6:
            request_scene_dispatch_state(SCENE_ATTRACT_MOVIE_2);
            break;
        case 1:
            request_scene_dispatch_state(SCENE_DEMO_FLOOR_1);
            break;
        case 3:
            request_scene_dispatch_state(SCENE_DEMO_FLOOR_2);
            break;
        case 5:
            request_scene_dispatch_state(SCENE_DEMO_FLOOR_3);
            break;
        case 7:
            request_scene_dispatch_state(SCENE_DEMO_FLOOR_4);
            break;
        }
        next_demo = attract_scene_index[0];
        flags = menu->flags;
        menu->state = TITLE_DONE;
        next_demo = (next_demo + 1) & ATTRACT_INDEX_MASK;
        flags |= 1;
        attract_scene_index[0] = next_demo;
        menu->flags = flags;
        return;
    }

    case TITLE_DONE:
        break;

    default:
        return;
    }
}
