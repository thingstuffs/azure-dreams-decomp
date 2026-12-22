#include "shared/entity.h"
#include "shared/sprite_frame_state.h"
#include "common.h"
#include "shared/object_flags.h"
#include "shared/dungeon_status.h"
#include "dungeon/actor.h"
#include "dungeon/player/object.h"
#include "dungeon/system.h"
#include "dungeon/monster/battnel.h"

#include "dungeon/level/unlink_entity_node_api.h"
#include "dungeon/level/update_map_cell_flags_with_item_limit_api.h"
#include "shared/actor_property_flags.h"
#include "shared/actor_status_flags.h"

/* Advance the action phase and process the actor when the tile flags are set. */
void remove_defeated_battnel(ActorRecord *action, ObjectPosition *unused, SpriteFrameState *tile, ActorRecord *actor) {
    s32 status_flags;
    s32 actor_flags;
    s32 strength;
    s32 x;
    s32 y;
    u8 phase;

    phase = action->action_phase;
    switch (phase) {
    case 0:
        if ((s16)g_dungeon_status.activity_counts.parts.pending_action_count != 0) {
            return;
        }
        status_flags = actor->flags14;
        if (status_flags & ACTOR_PARTY_MEMBER) {
            if (!(status_flags & 0x20000000)) {
                announce_familiar_defeat(actor);
            }
        }

        action->action_phase++;
        play_sound_if_enabled(0x805);
        /* fall through */
    case 1:
        if (tile->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN)) {
            if (g_dungeon_status.pending_display_owner == NODE_HEADER(actor)) {
                *(s32 *)&g_dungeon_status.pending_display_owner &= 0x7FFFFFFF;
            }

            distribute_experience_and_report_gains(actor);
            detach_record_and_update_slot_state(actor);

            actor_flags = actor->flags1C;
            x = tile->tile_x;
            y = tile->tile_y;
            strength = 0x3000;
            if (actor_flags & ACTOR_PLAYER_SIDE) {
                strength = 0x300;
            }
            update_map_cell_flags_with_item_limit(x, y, strength);
            unlink_entity_node(actor);

            NODE_MARK_REMOVE(actor);
        }
        break;
    }
}
