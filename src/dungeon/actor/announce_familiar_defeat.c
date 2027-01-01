#include "common.h"
#include "shared/game_state.h"
#include "shared/dungeon_status.h"
#include "dungeon/actor.h"
#include "dungeon/item.h"
#include "dungeon/item/message.h"
#include "dungeon/system.h"
#include "dungeon/data.h"
#include "shared/action_log_codes.h"

/* Shows the message that a familiar was defeated. Outside playback it also holds the turn until a button is pressed. */
void announce_familiar_defeat(ActorRecord *actor) {
    signed char *event_flag;
    ActorRecord *familiar;
    void *message_start;
    u8 *text_cursor;

    familiar = actor;
    if (!(GAME_STATE->log.head.flags & LOG_PLAYBACK)) {
        event_flag = &dungeon_event_pending_flag;
        *event_flag = 1;
        g_dungeon_status.activity_counts.parts.pending_action_count++;
    }
    message_start = get_unused_text_buffer();
    text_cursor =
        expand_text_control_codes(familiar_defeated_message, append_entity_display_text(familiar, message_start));
    if (!(GAME_STATE->log.head.flags & LOG_PLAYBACK)) {
        text_cursor = append_native_call_address(
            clear_counted_action_address,
            write_text_byte_and_advance(SCRIPT_OP_CALL_NATIVE,
                                        write_text_byte_and_advance(SCRIPT_OP_WAIT_BUTTON, text_cursor)));
    }
    clear_byte_and_advance(text_cursor);
    display_text_with_fullwidth_adjustment(message_start);
}
