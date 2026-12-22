#include "dungeon/player/saved_held_item_data.h"
#include "engine/graphics.h"
#include "shared/dungeon_actor_callbacks.h"
#include "shared/entity.h"
#include "shared/tile_object.h"
#include "common.h"
#include "dungeon/player/object/data.h"
#include "shared/dungeon_status.h"
#include "dungeon/level.h"
#include "dungeon/player.h"
#include "dungeon/player/object.h"
#include "dungeon/system.h"
#include "dungeon/player/held_item_kind_data.h"
#include "shared/actor_status_flags.h"

/* Initializes an actor action and completes it when the action flags are set. */
void update_put_down_carried_object(PlayerRecord *action, ObjectPosition *unused_position, SpriteFrameState *action_data, ActorRecord *actor) {
    u16 query_flags;
    s32 event_id;
    s32 state;
    s32 saved_value;
    ActorRecord *target;
    ActorRecord *target_flags;

    state = action->actor.action_phase;
    if (state != 1) {
        if (state >= 2) {
            return;
        }
        if (state == 0) {
            if (find_flagged_record_by_id(action_data->source, 0) == 0) {
                target = action->unk_124;
                player_put_down_target = target;
                /* The carried kind byte is -1 on a dropped-item body: read it signed. */
                if ((s8)target->species <= 0) {
                    player_put_down_target = 0;
                }
                target_flags = action->unk_124;
                target_flags->flags1C = (target_flags->flags1C & ACTOR_LIFTED_CLEAR_MASK);
                actor->flags1C = (actor->flags1C & ACTOR_CARRYING_CLEAR_MASK);
                get_offset_map_cell_value_and_flags(action_data->tile_x,
                    action_data->tile_y, (actor->facing >> 9) & 7, &query_flags);
                event_id = 0x50C;
                if (query_flags & 0x400) {
                    event_id = 0x517;
                }
                play_sound_if_enabled(event_id);
                saved_value = (*(s32 *)&held_item_record);
                (*(s32 *)&held_item_record) = 0;
                saved_held_item_word = saved_value;
                action->actor.action_phase++;
            }
        }
    } else {
        if (action_data->flags & SPRITE_ANIM_DONE) {
            action->actor.action_phase = 2U;
            g_dungeon_status.flags = (u16) (g_dungeon_status.flags | 0x412);
            process_unflagged_linked_entries_alt(actor->next_actor_header);
            process_unflagged_linked_entries(actor->next_actor_header);
            if (player_put_down_target != NULL) {
                player_put_down_target->pending_turn_updates = 0;
            }
            action->actor.unk_8C.handler = handle_player_input;
            g_dungeon_status.activity_counts.parts.pending_action_count = (u16) (g_dungeon_status.activity_counts.parts.pending_action_count - 1);
        }
    }
}
