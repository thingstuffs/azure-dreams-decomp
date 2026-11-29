#include "common.h"
#include "slus.h"
#include "town/scene.h"
#include "town/menu/window.h"
#include "shared/game_state.h"

/* sn_namewin_open: Open the name window and store its handle. */
s32 sn_namewin_open(void) {
    active_item_view = create_item_view_without_event(0, (unsigned long)GAME_STATE->player_name);
    return 0;
}
