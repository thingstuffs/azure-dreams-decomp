#include "shared/entity.h"
#include "common.h"
#include "shared/sprite_frame_state.h"
#include "shared/object_flags.h"
#include "shared/dungeon_status.h"
#include "dungeon/actor.h"
#include "dungeon/monster/mandara.h"
#include "dungeon/player/object.h"
#include "dungeon/system.h"



#include "dungeon/level/unlink_entity_node_api.h"
#include "dungeon/level/update_map_cell_flags_with_item_limit_api.h"
#include "shared/actor_property_flags.h"
#include "shared/actor_status_flags.h"
#include "dungeon/level/map_cell_flags.h"
#include "dungeon/actor/state_ids.h"
#include "shared/audio_commands.h"

/* Fade the defeated Mandara on screen, distribute experience and update its tile occupancy before unlinking it and
 * marking it for removal. */
void update_mandara_defeat(ActorRecord *body, ObjectPosition *unused_position, SpriteFrameState *visual_data, ActorRecord *entity) {
    s32 entity_flags;
    ObjectNodeHeader *owner_node;
    s32 tile_x;
    s32 tile_y;
    s32 tile_mask;

    switch (body->action_phase) {
    case ACTOR_FADE_DEFEAT_WAIT:
        if ((s16)g_dungeon_status.activity_counts.parts.pending_action_count != 0) {
            return;
        }
        body->action_phase = ACTOR_FADE_DEFEAT_BEGIN;
                        /* fallthrough */
    case ACTOR_FADE_DEFEAT_BEGIN:
        entity_flags = entity->creature.property_flags;
        if (entity_flags & ACTOR_PARTY_MEMBER) {
            if (!(entity_flags & ACTOR_STAND_IN)) {
                announce_familiar_defeat(entity);
            }
        }
        body->action_timer = 6;
        body->action_phase++;
        visual_data->clut = -CLUT_ROWS(SPRITE_STP_PALETTE_ROWS);
                        /* fallthrough */
    case ACTOR_FADE_DEFEAT_FADE_OUT:
        entity->creature.state_flags |= ACTOR_NO_STATUS_TINT;
        body->action_timer--;
        if (body->action_timer <= 0) {
            if (visual_data->color.c.r >= 0x10U) {
                visual_data->color.word += 0xFFEFEFF0;
            }
            visual_data->tpage_abr = BLEND_ADD;
            visual_data->flags |= SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS;
        } else {
            visual_data->color.word = COLOR_NEUTRAL;
        }

        if (body->action_timer == 0) {
            play_sound_if_enabled(AUDIO_DEFEAT);
        }
        if (!(visual_data->flags & SPRITE_OFFSCREEN)) {
            if (visual_data->color.c.r >= 0x10U) {
                return;
            }
        }

        owner_node = g_dungeon_status.pending_display_owner;
        if (owner_node == NODE_HEADER(entity)) {
            g_dungeon_status.pending_display_owner = DISPLAY_OWNER_DONE(owner_node);
        }
        distribute_experience_and_report_gains(entity);
        detach_record_and_update_slot_state(entity);

        tile_x = visual_data->tile_x;
        tile_y = visual_data->tile_y;
        tile_mask = TILE_OTHER_SIDE_COUNT_MASK;
        if (entity->creature.state_flags & ACTOR_PLAYER_SIDE) {
            tile_mask = TILE_PLAYER_SIDE_COUNT_MASK;
        }
        update_map_cell_flags_with_item_limit(tile_x, tile_y, tile_mask);
        unlink_entity_node(entity);
        NODE_MARK_REMOVE(entity);
        break;
    default:
        return;
    }
}
