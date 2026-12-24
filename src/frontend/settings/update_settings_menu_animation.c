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


/* Updates menu animation, selection, and idle demo transitions. */
void update_settings_menu_animation(SettingsMenuBody *obj, ObjectPosition *position) {
    s16 frames_left;
    int slot;
    SettingsEffectObjectBody *entry;
    u16 next_state;
    ObjectNodeHeader *child;
    GameWork *input = &g_game_work;
    u16 flags_2;

    frames_left = obj->counter - 1;
    obj->counter = frames_left;

    switch (obj->state) {
    case 0:
        if (input->pressed_buttons != 0) {
            obj->state = 16;
            return;
        }
        if (render_screen_fade_decreasing_intensity(&obj->fade)) {
            obj->flags &= ~1;
            obj->state = 1;
        }
        return;

    case 1:
        if (input->buttons != 0) {
            obj->state = 16;
            return;
        }
        position->y.v += -0x14000;
        if (position->y.w.i >= 0) {
            return;
        }
        position->y.v = 0;
        obj->counter = 105;
        obj->state = 2;
        return;

    case 2:
        if (input->buttons != 0) {
            obj->state = 19;
            return;
        }
        if (frames_left > 0) {
            return;
        }
        for (slot = 2; slot >= 0; slot--) {
            entry = NODE_BODY(obj->slotsA[slot]);
            entry->state = 1;
        }
        for (slot = 1; slot >= 0; slot--) {
            entry = NODE_BODY(obj->slotsB[slot]);
            entry->state = 1;
        }
        obj->counter = 95;
        obj->state = 3;
        return;

    case 3:
        if (input->buttons != 0) {
            obj->state = 19;
        }
        if ((s16) obj->counter > 0) {
            return;
        }
        obj->counter = 1800;
        obj->state = 4;
        return;

    case 4:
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
            obj->state = 32;
            return;
        }
        if ((s16) obj->counter > 0) {
            return;
        }
        obj->state = 254;
        return;

    case 16:
        obj->fade.elapsed_frames = 0;
        obj->fade.param = 8;
        obj->state = 17;
                        /* fallthrough */
    case 17:
        if (render_screen_fade_increasing_intensity(&obj->fade)) {
            position->y.v = 0;
            obj->fade.elapsed_frames = 0;
            obj->state = 18;
        }
        return;

    case 18:
        if (render_screen_fade_decreasing_intensity(&obj->fade)) {
            obj->fade.elapsed_frames = 0;
            obj->state = 19;
        }
        return;

    case 19:
        for (slot = 2; slot >= 0; slot--) {
            entry = NODE_BODY(obj->slotsA[slot]);
            entry->state = 16;
        }
        for (slot = 1; slot >= 0; slot--) {
            entry = NODE_BODY(obj->slotsB[slot]);
            entry->state = 2;
        }
        obj->counter = 1800;
        obj->state = 4;
        return;

    case 32:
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
                next_state = 255;
                obj->state = next_state;
                break;
            }
            child->update_callback = start_settings_after_transition;
            obj->state = 253;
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
            request_scene_dispatch_state(6);
            next_state = 255;
            obj->state = next_state;
            break;
        }
        case 2:
            obj->state = 253;
            func_80089c24();
            break;
        default:
            next_state = 255;
            obj->state = next_state;
            break;
        }
        return;

    case 253:
        animation_tick_scale[0] = 2;
        NODE_MARK_REMOVE(obj);
        return;

    case 254:
    {
        u8 next_demo;
        u16 flags;
        u8 demo_index;
        animation_tick_scale[0] = 2;
        demo_index = attract_scene_index[0];
        switch (demo_index & 7) {
        case 0:
        case 4:
            request_scene_dispatch_state(30);
            break;
        case 2:
        case 6:
            request_scene_dispatch_state(32);
            break;
        case 1:
            request_scene_dispatch_state(18);
            break;
        case 3:
            request_scene_dispatch_state(19);
            break;
        case 5:
            request_scene_dispatch_state(20);
            break;
        case 7:
            request_scene_dispatch_state(21);
            break;
        }
        next_demo = attract_scene_index[0];
        flags = obj->flags;
        obj->state = 255;
        next_demo = (next_demo + 1) & 7;
        flags |= 1;
        attract_scene_index[0] = next_demo;
        obj->flags = flags;
        return;
    }

    case 255:
        break;

    default:
        return;
    }
}
