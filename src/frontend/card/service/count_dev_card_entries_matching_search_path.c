#include "common.h"
#include "frontend/card/service.h"
#include "frontend/card/server_aliases.h"
#include "main/data.h"
#include "frontend/card/server_imports.h"

/* Collects entries matching the selected search path and returns their count. */
s32 count_dev_card_entries_matching_search_path(void) {
    char search_path[32];
    const char **path_prefix;
    MainCardDirectoryEntry *entry;
    s32 entry_count;

    entry_count = 0;
    entry = dev_card_directory;
    path_prefix = &dev_card_paths[0];
    if (card_selected_channel != DEV_CARD_PORT_ONE) {
        path_prefix = &dev_card_paths[0] + 1;
    }
    card_server_strcpy(search_path, *path_prefix);
    card_server_strcat(search_path, dev_card_directory_wildcard);
    if (card_server_firstfile2(search_path, entry) != 0) {
        do {
            entry_count += 1;
            entry++;
        } while (card_server_nextfile(entry) == entry);
    }
    return entry_count;
}
