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

enum {
    GHOSH_BANNER_DIM_AND_SHOW = 0,
    GHOSH_BANNER_HOLD = 1,
    GHOSH_BANNER_RESTORE = 2
};

/* Dims the view, shows Ghosh's fight banner for a while, brightens back to neutral, then releases the pending action
 * and removes itself. */
void fade_scene_for_message(GhoshFadeMessageBody *effect, ObjectPosition *unused_position,
                            SpriteFrameState *unused_sprite) {
    s32 state;
    s32 state_arg;
    s16 frames;
    GameWork *fade_colors;
    u8 *text_cursor;
    void *message_start;
    u8 red;

    state = (s16)effect->state;
    state_arg = effect->state;
    fade_colors = &g_game_work;

    switch (state) {
    case GHOSH_BANNER_DIM_AND_SHOW:
        if (fade_colors->view.tint.parts.r >= 0x65) {
            fade_colors->view.tint.parts.r -= 4;
            fade_colors->view.tint.parts.g -= 4;
            fade_colors->view.tint.parts.b -= 4;
            return;
        }
        effect->state = state_arg + 1;
        effect->timer = 0;
        text_cursor = get_unused_text_buffer();
        message_start = text_cursor;
        text_cursor = write_text_byte_and_advance(SCRIPT_OP_NEW_LINE, text_cursor);
        text_cursor = write_text_byte_and_advance(SCRIPT_OP_NEW_LINE, text_cursor);
        text_cursor = expand_text_control_codes(dungeon_ghosh_fight_banner_message, text_cursor);
        text_cursor = write_text_byte_and_advance(SCRIPT_OP_NEW_LINE, text_cursor);
        text_cursor = write_text_byte_and_advance(SCRIPT_OP_NEW_LINE, text_cursor);
        text_cursor = write_text_byte_and_advance(SCRIPT_OP_NEW_LINE, text_cursor);
        text_cursor = write_text_byte_and_advance(SCRIPT_OP_END_MESSAGE, text_cursor);
        clear_byte_and_advance(text_cursor);
        display_text_with_fullwidth_adjustment(message_start);
        return;

    case GHOSH_BANNER_HOLD:
        frames = effect->timer++;
        if (frames < 60) {
            return;
        }
        effect->timer = 0;
        effect->state++;
        return;

    case GHOSH_BANNER_RESTORE:
        red = fade_colors->view.tint.parts.r;
        if (red < COLOR_NEUTRAL_LEVEL) {
            fade_colors->view.tint.parts.r = red + 4;
            fade_colors->view.tint.parts.g += 4;
            fade_colors->view.tint.parts.b += 4;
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
