/* A second version of reset_and_release_beldo_effect_slots for the stale Beldo bank. It reads offset 0x397C of the fixed page 0x800E0000 where the other reads 0x3D7C, and uses that bank's data. */
#include "common.h"
#include "dungeon/stale_bank_imports.h"
#include "shared/game_state.h"
#include "dungeon/data.h"

#include "dungeon.h"
#include "shared/object_node.h"
#include "shared/entity.h"
#include "dungeon/monster/beldo/command_ticks_data.h"
#include "shared/action_log_codes.h"

/* The fixed page as the stale bank reads it. */
typedef struct StaleActorPage {
    u8 pad_00[0x397C];
    ActorRecord *player;
} StaleActorPage;

/* Resets state and processes occupied entries in the two-slot object table. */
void reset_and_release_beldo_effect_slots_variant(void) {
    GameState *game = GAME_STATE;
    ActorRecord *state = NODE_BODY(beldo_active_entity_stale_bank);
    s16 slot;

    state->tail.scratch.beldo.script_active = 1;
    beldo_command_ticks_stale_bank = 0;
    game->log.head.cursor = 0;
    game->log.head.repeat = 0;
    game->log.head.length = 0;
    game->log.head.flags = (game->log.head.flags | (LOG_SCRIPTED_SCENE | LOG_PLAYBACK)) & ~LOG_SCRIPT_ENDED;
    game->log.data = beldo_reset_log_data_pointer[0];
    beldo_effect_stream_stale_bank = beldo_effect_scripts_stale_bank[0];
    state->tail.scratch.beldo.script_index = 0;

    for (slot = 0; slot < 2; slot++) {
        StaleActorPage *page = (StaleActorPage *)0x800E0000;
        ActorRecord *familiar = page->player->tail.player.familiars[slot];

        if (familiar != 0) {
            ObjectNodeHeader *node;

            func_80098E28(familiar);
            node = NODE_HEADER(page->player->tail.player.familiars[slot]);
            *(u32 *)&node->update_callback |= 0x80000000;
        }
    }
}
