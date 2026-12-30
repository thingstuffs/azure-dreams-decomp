#include "shared/audio_commands.h"
#include "script_symbols.h"
#include "common.h"
#include "engine/object.h"
#include "slus.h"
#include "town/player.h"
#include "town/player/state.h"
#include "town/shop.h"

/* Return null during a minigame. Otherwise play the accept sound, clear action globals and return the new item menu
 * or null on failure. */
ObjectNodeHeader *create_item_menu_unless_minigame(ObjectNodeHeader **list_head) {
    if (test_resident_bitmap_bit(F_minigame_tyu) != 0) {
        return NULL;
    }
    SD_Call(AUDIO_ACCEPT);
    clear_action_globals();
    return create_item_menu_object(list_head);
}
