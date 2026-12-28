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


extern u8 animation_tick_scale[];


/* Runs the title screen: scrolls the picture, takes the choice, starts a demo after 1,800 ticks without input. */
void update_title_menu(TitleMenuBody *obj, ObjectPosition *position) {
    s16 frames_left;
    int slot;
    TitleMenuSpriteBody *entry;
    u16 next_state;
    ObjectNodeHeader *child;
    GameWork *input = &g_game_work;
    u16 flags_2;

    frames_left = obj->counter - 1;
    obj->counter = frames_left;

    switch (obj->state) {
    case TITLE_FADE_IN:
        if (input->pressed_buttons != 0) {
            obj->state = TITLE_SKIP_BEGIN;
            return;
        }
        if (render_screen_fade_decreasing_intensity(&obj->fade)) {
            obj->flags &= ~1;
            obj->state = TITLE_PICTURE_SLIDES;
        }
        return;

    case TITLE_PICTURE_SLIDES:
        if (input->buttons != 0) {
            obj->state = TITLE_SKIP_BEGIN;
            return;
        }
        position->y.v += WORLD_UNITS(-5) / 4;
        if (position->y.w.i >= 0) {
            return;
        }
        position->y.v = 0;
        obj->counter = 105;
        obj->state = TITLE_PICTURE_WAITS;
        return;

    case TITLE_PICTURE_WAITS:
        if (input->buttons != 0) {
            obj->state = TITLE_SHOW_ENTRIES;
            return;
        }
        if (frames_left > 0) {
            return;
        }
        for (slot = 2; slot >= 0; slot--) {
            entry = NODE_BODY(obj->items[slot]);
            entry->state = TITLE_ENTRY_SLIDES;
        }
        for (slot = 1; slot >= 0; slot--) {
            entry = NODE_BODY(obj->cursors[slot]);
            entry->state = TITLE_MARK_FLIES_IN;
        }
        obj->counter = 95;
        obj->state = TITLE_ENTRIES_SLIDE;
        return;

    case TITLE_ENTRIES_SLIDE:
        if (input->buttons != 0) {
            obj->state = TITLE_SHOW_ENTRIES;
        }
        if ((s16) obj->counter > 0) {
            return;
        }
        obj->counter = 1800;
        obj->state = TITLE_CHOOSE;
        return;

    case TITLE_CHOOSE:
        if (input->buttons != 0) {
            obj->counter = 1800;
        }
        if (input->pressed_buttons & PAD_UP) {
            obj->selected_item = (obj->selected_item + 2) % 3;
        } else if (input->pressed_buttons & PAD_DOWN) {
            obj->selected_item = (obj->selected_item + 1) % 3;
        }
        if (input->pressed_buttons & (PAD_CROSS | PAD_START)) {
            SD_Call(obj->selected_item == 2 ? 1314 : 1306);
            obj->counter = 96;
            obj->state = TITLE_CHOSEN;
            return;
        }
        if ((s16) obj->counter > 0) {
            return;
        }
        obj->state = TITLE_START_DEMO;
        return;

    case TITLE_SKIP_BEGIN:
        obj->fade.elapsed_frames = 0;
        obj->fade.duration = 8;
        obj->state = TITLE_SKIP_FADE_OUT;
                        /* fallthrough */
    case TITLE_SKIP_FADE_OUT:
        if (render_screen_fade_increasing_intensity(&obj->fade)) {
            position->y.v = 0;
            obj->fade.elapsed_frames = 0;
            obj->state = TITLE_SKIP_FADE_IN;
        }
        return;

    case TITLE_SKIP_FADE_IN:
        if (render_screen_fade_decreasing_intensity(&obj->fade)) {
            obj->fade.elapsed_frames = 0;
            obj->state = TITLE_SHOW_ENTRIES;
        }
        return;

    case TITLE_SHOW_ENTRIES:
        for (slot = 2; slot >= 0; slot--) {
            entry = NODE_BODY(obj->items[slot]);
            entry->state = TITLE_ENTRY_STANDS;
        }
        for (slot = 1; slot >= 0; slot--) {
            entry = NODE_BODY(obj->cursors[slot]);
            entry->state = TITLE_MARK_AT_ENTRY;
        }
        obj->counter = 1800;
        obj->state = TITLE_CHOOSE;
        return;

    case TITLE_CHOSEN:
        if (frames_left > 0) {
            return;
        }
        flags_2 = obj->flags;
        animation_tick_scale[0] = 2;
        obj->flags = flags_2 | 1;
        switch (obj->selected_item) {
        case 0:
            child = allocate_flagged_object_node(NODE_ANIMATION);
            if (child == NULL) {
                next_state = TITLE_DONE;
                obj->state = next_state;
                break;
            }
            child->update_callback = start_title_menu_after_transition;
            obj->state = TITLE_CLOSE;
            break;
        case 1:
        {
            u16 mode_value;
            u16 phase_value;
            GameState *gs = GAME_STATE;
            mode_value = 5;
            phase_value = 2;
            reset_game_state_preserving_session_fields();
            gs->familiar_direction[0] = mode_value;
            gs->message_speed = 0;
            gs->familiar_ai_mode[0] = phase_value;
            request_scene_dispatch_state(SCENE_TOWN_ENTRY);
            next_state = TITLE_DONE;
            obj->state = next_state;
            break;
        }
        case 2:
            obj->state = TITLE_CLOSE;
            func_80089c24();
            break;
        default:
            next_state = TITLE_DONE;
            obj->state = next_state;
            break;
        }
        return;

    case TITLE_CLOSE:
        animation_tick_scale[0] = 2;
        NODE_MARK_REMOVE(obj);
        return;

    case TITLE_START_DEMO:
    {
        u8 next_demo;
        u16 flags;
        u8 demo_index;
        animation_tick_scale[0] = 2;
        demo_index = attract_scene_index[0];
        switch (demo_index & 7) {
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
        flags = obj->flags;
        obj->state = TITLE_DONE;
        next_demo = (next_demo + 1) & 7;
        flags |= 1;
        attract_scene_index[0] = next_demo;
        obj->flags = flags;
        return;
    }

    case TITLE_DONE:
        break;

    default:
        return;
    }
}
