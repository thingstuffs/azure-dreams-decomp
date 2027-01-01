#include "common.h"
#include "frontend/card.h"
#include "frontend/card/server_aliases.h"
#include "main/data.h"
#include "frontend/card/server_imports.h"

/* Builds the path of a card file from the selected channel's base path, the save file prefix and the name of the
 * given slot. */
void card_dev_build_slot_path(char *path, s32 entry_index) {
    const char **card_path;

    card_path = &dev_card_paths[0];
    if (card_selected_channel != DEV_CARD_PORT_ONE) {
        card_path = &dev_card_paths[0] + 1;
    }
    card_server_strcpy(path, *card_path);
    card_server_strcat(path, dev_card_save_file_prefix);
    card_server_strcat(path, dev_card_slot_names[entry_index]);
}
