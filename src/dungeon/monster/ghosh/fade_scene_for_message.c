#include "shared/object_node.h"
#include "dungeon/item/message/text.h"
#include "common.h"
#include "shared/game_work.h"
#include "shared/object_flags.h"
#include "shared/dungeon_status.h"
#include "dungeon/item.h"
#include "dungeon/monster/ghosh.h"
#include "dungeon/monster/ghosh/fade_message.h"
#include "dungeon/system.h"


void *get_unused_text_buffer(); /* K&R: this retail call passes three ignored arguments. */



#include "shared/dungeon_floor.h"
#include "shared/gpu_packets.h"



/* Handles a timed fade-out and fade-in, then marks the effect complete. */
void fade_scene_for_message(GhoshFadeMessageBody *effect_arg) {
    GhoshFadeMessageBody *effect = effect_arg;
    s32 state;
    s32 state_arg;
    u16 frames;
    u8 fade_green;
    u8 fade_blue;
    GameWork *fade_colors;
    void *result;
    void *first_result;
    u8 cur;

    state = ((s16)effect->state);
    state_arg = effect->state;
    fade_colors = &g_game_work;

    switch (state) {
    case 0:
        if (fade_colors->view.tint.parts.tint_r >= 0x65) {
            fade_colors->view.tint.parts.tint_r -= 4;
            fade_green = fade_colors->view.tint.parts.tint_g - 4;
            fade_blue = fade_colors->view.tint.parts.tint_b - 4;
            fade_colors->view.tint.parts.tint_g = fade_green;
            fade_colors->view.tint.parts.tint_b = fade_blue;
            return;
        }
        effect->state = state_arg + 1;
        effect->timer = 0;
        result = get_unused_text_buffer(state_arg, fade_colors, effect);
        first_result = result;
        result = write_text_byte_and_advance(0xA, result);
        result = write_text_byte_and_advance(0xA, result);
        result = expand_text_control_codes(dungeon_ghosh_fight_banner_message, result);
        result = write_text_byte_and_advance(0xA, result);
        result = write_text_byte_and_advance(0xA, result);
        result = write_text_byte_and_advance(0xA, result);
        result = write_text_byte_and_advance(1, result);
        clear_byte_and_advance(result);
        display_text_with_fullwidth_adjustment(first_result);
        return;

    case 1:
        frames = effect->timer;
        effect->timer = frames + 1;
        if ((s16)frames < 0x3C) {
            return;
        }
        effect->timer = 0;
        effect->state++;
        return;

    case 2:
        cur = fade_colors->view.tint.parts.tint_r;
        if (cur < 0x80) {
            fade_colors->view.tint.parts.tint_r = cur + 4;
            fade_green = fade_colors->view.tint.parts.tint_g + 4;
            fade_blue = fade_colors->view.tint.parts.tint_b + 4;
            fade_colors->view.tint.parts.tint_g = fade_green;
            fade_colors->view.tint.parts.tint_b = fade_blue;
            return;
        }
        fade_colors->view.tint.parts.tint_b = 0x80;
        fade_colors->view.tint.parts.tint_g = 0x80;
        fade_colors->view.tint.parts.tint_r = 0x80;
        g_dungeon_status.activity_counts.parts.pending_action_count--;
        NODE_HEADER(effect)->flags |= NODE_REMOVE;
        object_flag_block.flags |= OBJECT_REMOVE_PENDING;
        return;

    default:
        return;
    }
}
