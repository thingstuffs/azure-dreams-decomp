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





#include "shared/dungeon_floor.h"
#include "shared/gpu_packets.h"
#include "dungeon/item/message/buffer.h"



/* Handles a timed fade-out and fade-in, then marks the effect complete. */
void fade_scene_for_message(GhoshFadeMessageBody *effect, ObjectPosition *unused_position, SpriteFrameState *unused_sprite) {
    s32 state;
    s32 state_arg;
    s16 frames;
    GameWork *fade_colors;
    void *result;
    void *first_result;
    u8 cur;

    state = (s16)effect->state;
    state_arg = effect->state;
    fade_colors = &g_game_work;

    switch (state) {
    case 0:
        if (fade_colors->view.tint.parts.r >= 0x65) {
            fade_colors->view.tint.parts.r -= 4;
            fade_colors->view.tint.parts.g -= 4; fade_colors->view.tint.parts.b -= 4;
            return;
        }
        effect->state = state_arg + 1;
        effect->timer = 0;
        result = get_unused_text_buffer();
        first_result = result;
        result = write_text_byte_and_advance(SCRIPT_OP_NEW_LINE, result);
        result = write_text_byte_and_advance(SCRIPT_OP_NEW_LINE, result);
        result = expand_text_control_codes(dungeon_ghosh_fight_banner_message, result);
        result = write_text_byte_and_advance(SCRIPT_OP_NEW_LINE, result);
        result = write_text_byte_and_advance(SCRIPT_OP_NEW_LINE, result);
        result = write_text_byte_and_advance(SCRIPT_OP_NEW_LINE, result);
        result = write_text_byte_and_advance(SCRIPT_OP_END_MESSAGE, result);
        clear_byte_and_advance(result);
        display_text_with_fullwidth_adjustment(first_result);
        return;

    case 1:
        frames = effect->timer++;
        if (frames < 0x3C) {
            return;
        }
        effect->timer = 0;
        effect->state++;
        return;

    case 2:
        cur = fade_colors->view.tint.parts.r;
        if (cur < COLOR_NEUTRAL_LEVEL) {
            fade_colors->view.tint.parts.r = cur + 4;
            fade_colors->view.tint.parts.g += 4; fade_colors->view.tint.parts.b += 4;
            return;
        }
        fade_colors->view.tint.parts.r = fade_colors->view.tint.parts.g =
            fade_colors->view.tint.parts.b = COLOR_NEUTRAL_LEVEL;
        g_dungeon_status.activity_counts.parts.pending_action_count--;
        NODE_MARK_REMOVE(effect);
        return;

    default:
        return;
    }
}
