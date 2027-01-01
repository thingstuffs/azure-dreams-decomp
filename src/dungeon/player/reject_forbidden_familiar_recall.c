#include "common.h"
#include "shared/game_state.h"
#include "shared/record_ptrs.h"
#include "dungeon/player.h"
#include "dungeon/item.h"
#include "shared/dungeon_floor.h"
#include "shared/object_node.h"

/* Passes a nonzero table entry to display_message_after_actor_name in DUNGEON_MODE_FIRST_VISIT. */
s32 reject_forbidden_familiar_recall(s32 entry_index) {
    ActorRecord *familiar;

    familiar = dungeon_player_actor->actor.tail.player.familiars[(s16)entry_index];
    if (familiar != NULL) {
        if (GAME_STATE->dungeon_mode_state == DUNGEON_MODE_FIRST_VISIT) {
            display_message_after_actor_name(familiar, dungeon_familiar_recall_floor_forbidden_tail_message);
            return 1;
        }
    }
    return 0;
}
