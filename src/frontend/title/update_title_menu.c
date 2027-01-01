#include "frontend/settings/controller_body.h"
#include "shared/game_state.h"
#include "frontend/settings/title_and_settings_callbacks.h"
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
#define ATTRACT_INDEX_MASK 7

/* What the attract loop shows, attract_scene_index[0]. */
enum AttractSlot {
    /* Play the first attract movie at the start of the cycle, then advance to the first floor demo */
    ATTRACT_MOVIE_ONE_FIRST = 0,
    ATTRACT_FLOOR_ONE = 1, /* Request the first recorded floor demo and advance to the first showing of movie two */
    /* Play the second attract movie for the first time, then advance to the second floor demo */
    ATTRACT_MOVIE_TWO_FIRST = 2,
    ATTRACT_FLOOR_TWO = 3, /* Request the second recorded floor demo and advance to the repeat of movie one */
    ATTRACT_MOVIE_ONE_REPEAT = 4, /* Play the first attract movie again, then advance to the third floor demo */
    ATTRACT_FLOOR_THREE = 5, /* Request the third recorded floor demo and advance to the repeat of movie two */
    ATTRACT_MOVIE_TWO_REPEAT = 6, /* Play the second attract movie again, then advance to the fourth floor demo */
    ATTRACT_FLOOR_FOUR = 7, /* Request the fourth recorded floor demo and wrap the cycle back to movie one */
};

/* Runs the title screen: scrolls the picture, takes the choice, starts a demo after 1,800 ticks without input. */
void update_title_menu(TitleMenuBody *menu, ObjectPosition *position) {
    s16 frames_left;
    int slot;
    TitleMenuSpriteBody *item_body;
    TitleMenuSpriteBody *cursor_body;
    ObjectNodeHeader *child;
    GameWork *input = &g_game_work;
    u16 menu_flags;

    frames_left = menu->frames_remaining - 1;
    menu->frames_remaining = frames_left;

    switch (menu->state) {
    case TITLE_FADE_IN:
        if (input->controller.pressed != 0) {
            menu->state = TITLE_SKIP_BEGIN;
            return;
        }
        if (draw_screen_fade_decreasing_intensity(&menu->fade)) {
            menu->flags &= ~TITLE_REMOVE_CHILDREN;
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
        menu->frames_remaining = 105;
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
        for (slot = TITLE_LAST_ITEM; slot >= 0; slot--) {
            item_body = NODE_BODY(menu->items[slot]);
            item_body->state = TITLE_ENTRY_SLIDES;
        }
        for (slot = TITLE_CURSOR_LEFT; slot >= 0; slot--) {
            cursor_body = NODE_BODY(menu->cursors[slot]);
            cursor_body->state = TITLE_MARK_FLIES_IN;
        }
        menu->frames_remaining = 95;
        menu->state = TITLE_ENTRIES_SLIDE;
        return;

    case TITLE_ENTRIES_SLIDE:
        if (input->controller.held != 0) {
            menu->state = TITLE_SHOW_ENTRIES;
        }
        if ((s16)menu->frames_remaining > 0) {
            return;
        }
        menu->frames_remaining = 1800;
        menu->state = TITLE_CHOOSE;
        return;

    case TITLE_CHOOSE:
        if (input->controller.held != 0) {
            menu->frames_remaining = 1800;
        }
        if (input->controller.pressed & PAD_UP) {
            menu->selected_item = (menu->selected_item + TITLE_LAST_ITEM) % TITLE_ITEM_COUNT;
        } else if (input->controller.pressed & PAD_DOWN) {
            menu->selected_item = (menu->selected_item + 1) % TITLE_ITEM_COUNT;
        }
        if (input->controller.pressed & (PAD_CROSS | PAD_START)) {
            SD_Call(menu->selected_item == TITLE_CHOICE_SETTINGS ? 1314 : AUDIO_TITLE_CONFIRM);
            menu->frames_remaining = 96;
            menu->state = TITLE_CHOSEN;
            return;
        }
        if ((s16)menu->frames_remaining > 0) {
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
        if (draw_screen_fade_increasing_intensity(&menu->fade)) {
            position->y.v = 0;
            menu->fade.elapsed_frames = 0;
            menu->state = TITLE_SKIP_FADE_IN;
        }
        return;

    case TITLE_SKIP_FADE_IN:
        if (draw_screen_fade_decreasing_intensity(&menu->fade)) {
            menu->fade.elapsed_frames = 0;
            menu->state = TITLE_SHOW_ENTRIES;
        }
        return;

    case TITLE_SHOW_ENTRIES:
        for (slot = TITLE_LAST_ITEM; slot >= 0; slot--) {
            item_body = NODE_BODY(menu->items[slot]);
            item_body->state = TITLE_ENTRY_STANDS;
        }
        for (slot = TITLE_CURSOR_LEFT; slot >= 0; slot--) {
            cursor_body = NODE_BODY(menu->cursors[slot]);
            cursor_body->state = TITLE_MARK_AT_ENTRY;
        }
        menu->frames_remaining = 1800;
        menu->state = TITLE_CHOOSE;
        return;

    case TITLE_CHOSEN:
        if (frames_left > 0) {
            return;
        }
        menu_flags = menu->flags;
        animation_tick_scale = ANIMATION_TWO_FIELDS;
        menu->flags = menu_flags | TITLE_REMOVE_CHILDREN;
        switch (menu->selected_item) {
        case TITLE_CHOICE_TRANSITION:
            child = alloc_flagged_object_node(NODE_ANIMATION);
            if (child == NULL) {
                break;
            }
            child->update_callback = start_title_menu_after_transition;
            menu->state = TITLE_CLOSE;
            return;
        case TITLE_CHOICE_NEW_GAME: {
            GameState *gs = GAME_STATE;
            reset_game_state_preserving_session_fields();
            gs->familiar_direction[COLLAR_SLOT_RED] = 5;
            gs->message_speed = 0;
            gs->familiar_ai_mode[COLLAR_SLOT_RED] = FAMILIAR_SUPPORTS;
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
        /* BYTES: The scale is stored before the mark. With NODE_MARK_REMOVE the mark comes first. */
        animation_tick_scale = ANIMATION_TWO_FIELDS;
        NODE_SET_REMOVE(menu);
        object_flag_block.flags |= OBJECT_REMOVE_PENDING;
        return;

    case TITLE_START_DEMO: {
        u8 next_demo;
        u16 title_flags;
        animation_tick_scale = ANIMATION_TWO_FIELDS;
        switch (attract_scene_index[0] & ATTRACT_INDEX_MASK) {
        case ATTRACT_MOVIE_ONE_FIRST:
        case ATTRACT_MOVIE_ONE_REPEAT:
            request_scene_dispatch_state(SCENE_ATTRACT_MOVIE_1);
            break;
        case ATTRACT_MOVIE_TWO_FIRST:
        case ATTRACT_MOVIE_TWO_REPEAT:
            request_scene_dispatch_state(SCENE_ATTRACT_MOVIE_2);
            break;
        case ATTRACT_FLOOR_ONE:
            request_scene_dispatch_state(SCENE_DEMO_FLOOR_1);
            break;
        case ATTRACT_FLOOR_TWO:
            request_scene_dispatch_state(SCENE_DEMO_FLOOR_2);
            break;
        case ATTRACT_FLOOR_THREE:
            request_scene_dispatch_state(SCENE_DEMO_FLOOR_3);
            break;
        case ATTRACT_FLOOR_FOUR:
            request_scene_dispatch_state(SCENE_DEMO_FLOOR_4);
            break;
        }
        next_demo = attract_scene_index[0];
        title_flags = menu->flags;
        menu->state = TITLE_DONE;
        next_demo = (next_demo + 1) & ATTRACT_INDEX_MASK;
        title_flags |= TITLE_REMOVE_CHILDREN;
        attract_scene_index[0] = next_demo;
        menu->flags = title_flags;
        return;
    }

    case TITLE_DONE:
        break;

    default:
        return;
    }
}
