#include "shared/audio_commands.h"
#include "common.h"
#include "shared/game_work.h"
#include "engine/menu.h"
#include "slus.h"
#include "shared/pad_state.h"

/* When Circle is pressed, plays the cancel sound and destroys the animated selection menu. */
void handle_animated_selection_menu_cancel(AnimatedSelectionMenuOwnerBody *payload)
{
    if (g_game_work.controller.pressed & PAD_CIRCLE) {
        SD_Call(AUDIO_CANCEL);
        destroy_animated_selection_menu_owner(payload);
    }
}
