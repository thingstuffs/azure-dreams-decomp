#include "frontend/card/save_image.h"
#include "shared/game_state.h"
#include "common.h"
#include "engine/town.h"
#include "frontend/libcard.h"
#include "main/data.h"
#include "sdk/libc.h"

/* Writes the save's card title: its number (index + 1), the player's name, a dungeon or town mark and the tower entry
 * count. */
void card_boot_build_save_description(CardSaveImage *save, s32 index) {
    u8 number_buffer[16];
    CardSaveDescriptionParts *text_fragments;
    char *output_text_target;
    char *suffix_text_target;
    char *append_target;
    char *selected_text;
    s32 tower_entry_count;

    output_text_target = save->title_and_reserved;
    text_fragments = &card_save_description_fragments;
    strcpy(output_text_target, text_fragments->slot_prefix);
    format_fullwidth_decimal(index + 1, number_buffer);
    strcat(output_text_target, number_buffer);
    strcat(output_text_target, text_fragments->name_separator);
    strcat(output_text_target, GAME_STATE->player_name);
    strcat(output_text_target, text_fragments->name_separator);

    append_target = output_text_target;
    if (GAME_STATE->dungeon_save_marker != 0) {
        selected_text = text_fragments->dungeon;
    } else {
        selected_text = text_fragments->town;
    }
    strcat(append_target, selected_text);

    suffix_text_target = save->title_and_reserved;
    strcat(suffix_text_target, card_save_description_fragment_3_alias);
    tower_entry_count = GAME_STATE->tower_entry_count;
    format_fullwidth_decimal(tower_entry_count, number_buffer);
    strcat(suffix_text_target, number_buffer);
}
