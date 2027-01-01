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
#include "dungeon/level/map_cell_flags.h"
#include "dungeon/actor/state_ids.h"
#include "shared/audio_commands.h"

/* Wait for pending actions. Once the animation loops or ends, or the sprite is offscreen,
 * award any experience due and remove Battnel from the floor. */
void remove_defeated_battnel(ActorRecord *body, ObjectPosition *unused_position, SpriteFrameState *sprite,
                             ActorRecord *actor) {
    s32 property_flags;
    s32 state_flags;
    s32 tile_mask;
    s32 x;
    s32 y;

    switch (body->action_phase) {
    case ACTOR_SHORT_DEFEAT_WAIT:
        if ((s16)g_dungeon_status.activity_counts.parts.pending_action_count != 0) {
            return;
        }
        property_flags = actor->creature.property_flags;
        if (property_flags & ACTOR_PARTY_MEMBER) {
            if (!(property_flags & ACTOR_STAND_IN)) {
                announce_familiar_defeat(actor);
            }
        }

        body->action_phase++;
        play_sound_if_enabled(AUDIO_DEFEAT);
        /* fall through */
    case ACTOR_SHORT_DEFEAT_REMOVE:
        if (sprite->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN)) {
            if (g_dungeon_status.pending_display_owner == NODE_HEADER(actor)) {
                g_dungeon_status.pending_display_owner = DISPLAY_OWNER_DONE(g_dungeon_status.pending_display_owner);
            }

            distribute_experience_and_report_gains(actor);
            detach_record_and_update_slot_state(actor);

            state_flags = actor->creature.state_flags;
            x = sprite->tile_x;
            y = sprite->tile_y;
            tile_mask = TILE_OTHER_SIDE_COUNT_MASK;
            if (state_flags & ACTOR_PLAYER_SIDE) {
                tile_mask = TILE_PLAYER_SIDE_COUNT_MASK;
            }
            update_map_cell_flags_with_item_limit(x, y, tile_mask);
            unlink_entity_node(actor);

            NODE_MARK_REMOVE(actor);
        }
        break;
    }
}
