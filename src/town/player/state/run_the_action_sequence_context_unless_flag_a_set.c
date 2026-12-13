#include "shared/audio_commands.h"
#include "script_symbols.h"
#include "common.h"
#include "engine/object.h"
#include "slus.h"
#include "town/player.h"
#include "town/player/state.h"
#include "town/shop.h"

/*
 * Returns zero while F_minigame_tyu is set; otherwise plays sound 0x514, clears the two action
 * globals, and returns the created item-menu object, linked at list_head.
 */
ObjectNodeHeader *create_item_menu_unless_minigame(ObjectNodeHeader **list_head) {
    if (test_resident_bitmap_bit(F_minigame_tyu) != 0) {
        return 0;
    }
    SD_Call(AUDIO_ACCEPT);
    clear_action_globals();
    return create_item_menu_object(list_head);
}
