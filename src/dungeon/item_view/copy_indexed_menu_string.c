#include "dungeon/item_view/name_entry_menu.h"
#include "dungeon/menu.h"
#include "engine/resource.h"
#include "engine/texture.h"
#include "sdk/strcpy.h"

char *copy_indexed_menu_string(char *buffer, s32 index, s32 unused_data, s32 unused_size) {
    strcpy(buffer, name_entry_character_pages[index]);
    return buffer;
}
