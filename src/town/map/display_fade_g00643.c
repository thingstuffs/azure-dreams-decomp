/* Display fade. */
/* Original-file evidence: inferred (adjacency/recipe/locality), inferred-strong - CL:town/func_800BEA7C, PD:town/engine:80111FB0. */
#include "shared/object_node.h"
#include "town/map/display_fade_g00643.h"
#include "shared/object_flags.h"
#include "town/map.h"
#include "engine/audio/sequence.h"
#include "main/data.h"

/* Advances a timed color fade and sets completion flags when it finishes. */
void fade_timed_color_object(TimedColorFadeObject *fade_state, s32 unused, SpriteFrameState *visual)
{
    s32 ticks_left;

    ticks_left = fade_state->timer - 1;
    fade_state->timer = ticks_left;

    switch (fade_state->state) {
    case 0:
        if ((ticks_left << 16) <= 0) {
            visual->flags = 12;
            visual->color.word = 0xC0C0C0;
            fade_state->timer = 12;
            fade_state->state++;
        }
        break;

    case 1:
    {
        s32 color;
        s32 color_step;

        if (visual->color.c.r >= 0x10U) {
            color = visual->color.word;
            color_step = 0xFFEFEFF0;
            color = color + color_step;
            visual->color.word = color;
        }
        if ((s16)fade_state->timer <= 0) {
            noop_release_notification(banner_decoded_glyph_buffer);
            fade_state->state++;
        }
        break;
    }

    case 2:
        NODE_HEADER(fade_state)->flags |= NODE_REMOVE;
        object_flag_block.flags |= OBJECT_REMOVE_PENDING;
        break;
    }
}

/* Advance a timed state sequence, decrease its value, and set completion flags. */
void decay_timed_display_object(TimedDisplayDecayBody *object)
{
    s32 state;
    s32 timer;
    s32 decay_value;
    u16 prior_state;

    state = object->state;
    timer = object->timer.u - 1;
    object->timer.u = timer;
    switch (state) {
    case 0:
        if ((timer << 16) > 0) {
            return;
        }
        object->timer.u = 12;
        object->panel.blend_mode = 3;
        object->state++;
        return;

    case 1:
        decay_value = object->panel.color;
        if (decay_value > 0) {
            object->panel.color = decay_value + (s32)0xFFF7FBFC;
        }
        if (object->timer.s > 0) {
            return;
        }
        prior_state = object->state;
        object->state = prior_state + 1;
        return;

    case 2:
        NODE_HEADER(object)->flags = NODE_HEADER(object)->flags | NODE_REMOVE;
        object_flag_block.flags |= OBJECT_REMOVE_PENDING;
        return;
    }
}

/* Builds two display entries and initializes a display object. */
void create_two_text_display_entries(void *data_id, s32 position_offset)
{
    TownBannerPositions layout;
    ObjectNodeHeader *display_obj;
    TimedDisplayDecayBody *display_data;

    layout = text_banner_entry_positions;
    noop_display_setup_hook();
    layout.text.x += (s32)(position_offset << 16) >> 14;
    create_positioned_callback_object(&layout.text, D_800BC290,
                  decode_fullwidth_text(banner_decoded_glyph_buffer, data_id, 0));
    create_positioned_callback_object(&layout.sprite, D_800BC290, banner_sprite_commands);

    display_obj = allocate_flagged_object_node(1);
    if (display_obj != 0) {
        display_obj->update_callback = decay_timed_display_object;
        display_data = NODE_BODY(display_obj);
        register_node(display_obj, &display_registration_tag);
        display_data->panel.x = 0x64;
        display_data->panel.y = 0x34;
        display_data->panel.width = 0x7C;
        display_data->panel.height = 0x18;
        display_data->panel.flags = 1;
        display_data->panel.color = 0x402020;
        display_data->timer.u = 0x1E;
    }
}
