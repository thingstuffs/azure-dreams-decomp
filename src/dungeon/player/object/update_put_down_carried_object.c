#include "dungeon/player/saved_held_item_data.h"
#include "engine/graphics.h"
#include "shared/dungeon_actor_callbacks.h"
#include "shared/entity.h"
#include "shared/tile_object.h"
#include "common.h"
#include "dungeon/player/object/data.h"
#include "shared/dungeon_status.h"
#include "m2c_compat.h"
#include "dungeon/level.h"
#include "dungeon/player/object.h"
#include "dungeon/system.h"
#include "dungeon/player/held_item_kind_data.h"




typedef struct S_8008F878_3 {
    u8 pad_00[0x13];
    s8 unk_13;
} S_8008F878_3;

/* Initializes an actor action and completes it when the action flags are set. */
void update_put_down_carried_object(PlayerRecord *action, void *unused, TileObject *action_data, ActorRecord *actor) {
    u16 query_flags;
    s32 event_id;
    s32 state;
    s32 saved_value;
    S_8008F878_3 *target;
    ActorRecord *target_flags;

    state = action->actor.action_phase;
    if (state != 1) {
        if (state >= 2) {
            return;
        }
        if (state == 0) {
            if (find_flagged_record_by_id((SpriteAttachmentEntry *)(unsigned long)action_data->sprite_source, 0) == 0) {
                target = action->unk_124;
                player_put_down_target = target;
                if (target->unk_13 <= 0) {
                    player_put_down_target = 0;
                }
                target_flags = action->unk_124;
                target_flags->flags1C = (target_flags->flags1C & 0xFFF7FFFF);
                actor->flags1C = (actor->flags1C & 0xFFEFFFFF);
                get_offset_map_cell_value_and_flags(action_data->tile_position.parts.tile_x,
                    action_data->tile_position.parts.tile_y, (actor->facing >> 9) & 7, &query_flags);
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
        if (action_data->sprite_flags & 0x6000) {
            action->actor.action_phase = 2U;
            g_dungeon_status.flags = (u16) (g_dungeon_status.flags | 0x412);
            process_unflagged_linked_entries_alt(actor->next_actor_header);
            process_unflagged_linked_entries(actor->next_actor_header);
            if (player_put_down_target != NULL) {
                ((ActorRecord *)player_put_down_target)->pending_turn_updates = 0;
            }
            action->actor.unk_8C.handler = handle_player_input;
            g_dungeon_status.activity_counts.parts.pending_action_count = (u16) (g_dungeon_status.activity_counts.parts.pending_action_count - 1);
        }
    }
}
