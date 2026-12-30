#include "common.h"
#include "shared/game_state.h"
#include "dungeon/system.h"
#include "dungeon/menu.h"
#include "sdk/libc.h"
#include "shared/item_ids.h"

/* Stores a text record in the circular table unless it matches an existing entry. */
void store_unique_text_record(char *text, s32 type, s32 item_index) {
    GameState *game_state;
    s32 cursor;
    s32 write_slot, *next_slot;

    if (type == ITEM_KIND_FAMILIAR) {
        for (cursor = 0; cursor < FAMILIAR_PRESET_COUNT; cursor++) {
            if (strncmp(text, get_name_entry_preset_name(item_index, cursor), TEXT_RECORD_COPY_BYTES) == 0) {
                return;
            }
        }
    }

    for (cursor = 0; cursor < TEXT_RECORD_COUNT; cursor++) {
        if (GAME_STATE->text_records[cursor].type == type &&
            strncmp(text, GAME_STATE->text_records[cursor].text, TEXT_RECORD_COPY_BYTES) == 0) {
            return;
        }
    }
    next_slot = &GAME_STATE->text_record_next;
    write_slot = *next_slot;
    *next_slot = write_slot + 1;
    game_state = GAME_STATE;
    if (game_state->text_record_next == TEXT_RECORD_COUNT) {
        game_state->text_record_next = 0;
    }

    strncpy(GAME_STATE->text_records[write_slot].text, text, TEXT_RECORD_COPY_BYTES);
    if (type == ITEM_KIND_FAMILIAR) {
        game_state->text_records[write_slot].subtype = item_index;
    }
    game_state->text_records[write_slot].type = type;
}
