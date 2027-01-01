/* Display fade. */
#include "shared/object_node.h"
#include "engine/menu.h"
#include "town/map/fading_text_banner.h"
#include "shared/object_flags.h"
#include "town/map.h"
#include "engine/audio/sequence.h"
#include "main/data.h"
#include "engine/text.h"

enum {
    BANNER_WAIT = 0,
    BANNER_FADE = 1,
    BANNER_REMOVE = 2
};

/* Advances a timed color fade and sets completion flags when it finishes. */
void fade_timed_color_object(TimedColorFadeObject *fade_state, s32 unused, SpriteFrameState *visual) {
    s16 ticks_left;

    ticks_left = fade_state->timer - 1;
    fade_state->timer = ticks_left;

    switch (fade_state->state) {
    case BANNER_WAIT:
        if (ticks_left <= 0) {
            visual->flags = SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS;
            visual->color.word = COLOR_BRIGHT_GRAY;
            fade_state->timer = 12;
            fade_state->state++;
        }
        break;

    case BANNER_FADE: {
        s32 color;
        s32 color_step;

        if (visual->color.c.r >= 0x10U) {
            color = visual->color.word;
            color_step = 0xFFEFEFF0;
            color += color_step;
            visual->color.word = color;
        }
        if (fade_state->timer <= 0) {
            noop_release_notification(banner_decoded_glyph_buffer);
            fade_state->state++;
        }
        break;
    }

    case BANNER_REMOVE:
        NODE_MARK_REMOVE(fade_state);
        break;
    }
}

/* Advance a timed state sequence, decrease its value, and set completion flags. */
void decay_timed_display_object(TimedDisplayDecayBody *body) {
    s32 state;
    s16 timer;
    s32 color;

    state = body->fade.state;
    timer = body->fade.timer - 1;
    body->fade.timer = timer;
    switch (state) {
    case BANNER_WAIT:
        if (timer > 0) {
            return;
        }
        body->fade.timer = 12;
        body->panel.blend_mode = BLEND_RATE_ADD_QUARTER;
        body->fade.state++;
        return;

    case BANNER_FADE:
        color = body->panel.color;
        if (color > 0) {
            body->panel.color = color + 0xFFF7FBFC;
        }
        if (body->fade.timer > 0) {
            return;
        }
        body->fade.state++;
        return;

    case BANNER_REMOVE:
        NODE_MARK_REMOVE(body);
        return;
    }
}

/* Creates the town map banner: the text, moved sideways by position_offset, a fixed graphic and a translucent panel,
 * which later fade. */
void create_fading_text_banner(const char *text, s32 position_offset) {
    TownBannerPositions layout = { { 233, 184 }, { 160, 48 } };
    ObjectNodeHeader *display_obj;
    TimedDisplayDecayBody *display_data;

    noop_display_setup_hook();
    layout.text.x += (position_offset << 16) >> 14;
    create_positioned_callback_object(
        &layout.text, fade_timed_color_object,
        &decode_fullwidth_text(banner_decoded_glyph_buffer, text, GLYPH_BASE_STYLE)->part);
    create_positioned_callback_object(&layout.sprite, fade_timed_color_object, banner_sprite_commands);

    display_obj = alloc_flagged_object_node(NODE_PLAIN_SPRITE);
    if (display_obj != NULL) {
        display_obj->update_callback = decay_timed_display_object;
        display_data = NODE_BODY(display_obj);
        register_node(display_obj, build_menu_line_tile_packets);
        display_data->panel.x = 100;
        display_data->panel.y = 52;
        display_data->panel.width = 124;
        display_data->panel.height = 24;
        display_data->panel.flags = MENU_LINE_SEMI_TRANS;
        display_data->panel.color = 0x402020;
        display_data->fade.timer = 30;
    }
}
