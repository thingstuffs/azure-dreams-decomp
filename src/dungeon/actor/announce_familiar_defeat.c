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
    void *saved_input;
    void *initial_result;
    void *result;

    saved_input = actor;
    if (!(GAME_STATE->log.head.flags & LOG_PLAYBACK)) {
        event_flag = &dungeon_event_pending_flag;
        *event_flag = 1; g_dungeon_status.activity_counts.parts.pending_action_count++;
    }
    initial_result = get_unused_text_buffer();
    result = expand_text_control_codes(familiar_defeated_message, append_entity_display_text(saved_input, initial_result));
    if (!(GAME_STATE->log.head.flags & LOG_PLAYBACK)) {
        result = copy_four_text_bytes(clear_counted_action_address,
            write_text_byte_and_advance(SCRIPT_OP_CALL_NATIVE, write_text_byte_and_advance(SCRIPT_OP_WAIT_BUTTON, result)));
    }
    clear_byte_and_advance(result);
    display_text_with_fullwidth_adjustment(initial_result);
}

