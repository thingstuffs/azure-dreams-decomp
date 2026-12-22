#include "common.h"
#include "shared/entity.h"
#include "shared/sprite_frame_state.h"
#include "shared/dir_step.h"
#include "records/Rec_D_80082E80.h"
#include "dungeon/level.h"
#include "dungeon/player.h"


#include "dungeon/player/familiar_record_entry.h"
#include "dungeon/level/update_map_cell_flags_with_item_limit_api.h"
#include "dungeon/player/familiar_record.h"
#include "shared/actor_status_flags.h"


/* Check the forward tile and selected slot, then clear the actor action flags on success. */
s16 check_familiar_deployment_placement(void *actor_arg, void *unused, struct SpriteFrameState *sprite, s16 *out_x, s16 *out_y, DungeonItemEntry *item) {
    PlayerRecord *actor = actor_arg;
    s16 next_y;
    s16 saved_x;
    s16 saved_y;
    s16 next_x;
    s16 probe_result;
    s32 direction_offset;
    s32 blocked_result;
    ActorRecord *actor_base;
    ActorRecord *status;
    ActorRecord *selected_slot;

    actor_base = actor_arg;
    if (item != NULL) {
        D_800E3E48_Entry *record = familiar_record_slots[item->flags & 0x1F];

        blocked_result = 3;
        if (record->flags1C & 0x04000000) {
            return blocked_result;
        }
        direction_offset = ((u16) actor->actor.facing >> 8) & 0xE;
        next_x = sprite->tile_x + dir_step_x[direction_offset >> 1];
        next_y = sprite->tile_y + dir_step_y[direction_offset >> 1];
        if (((probe_result = find_valid_nearby_position(0, next_x, next_y, out_x, out_y)) == 0) ||
            ((actor->actor.flags1C & 0x100000) &&
             (status = actor->unk_124, (status != NULL)) &&
             ((s8)status->species > 0) && /* carried kind byte: -1 on a dropped-item body, read signed */
             (saved_x = *out_x, saved_y = *out_y,
              cycle_map_cell_flags(saved_x, saved_y, 0x8000),
              probe_result = find_valid_nearby_position(0, next_x, next_y, out_x, out_y),
              update_map_cell_flags_with_item_limit(saved_x, saved_y, 0x8000),
              (probe_result == 0)))) {
            return 1;
        }
    }
    selected_slot = ((ActorRecord *)(((actor_base->action_param * 4) + actor_arg)))->tail.scratch.common.unk_AC.address;
    if ((selected_slot != NULL) && !(selected_slot->flags1C & ACTOR_PLAYER_AWARE)) {
        return 2;
    }
    clear_player_linked_action_flags();
    return 0;
}
