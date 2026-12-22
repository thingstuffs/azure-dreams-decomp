#include "shared/entity.h"
#include "common.h"
#include "shared/sprite_frame_state.h"
#include "shared/object_flags.h"
#include "shared/dungeon_status.h"
#include "records/Rec_D_80082E80.h"
#include "dungeon/actor.h"
#include "dungeon/monster/mandara.h"
#include "dungeon/player/object.h"
#include "dungeon/system.h"



#include "dungeon/level/unlink_entity_node_api.h"
#include "dungeon/level/update_map_cell_flags_with_item_limit_api.h"
#include "shared/actor_property_flags.h"
#include "shared/actor_status_flags.h"

/* Fades out an entity, then removes it and updates its tile flags. */
void fade_remove_entity_and_update_tile(ActorRecord *fade_state, ObjectPosition *unused, SpriteFrameState *visual_data, ActorRecord *entity) {
    s32 state;
    s32 entity_flags;
    s32 tracked_entity;
    s32 tile_x;
    s32 tile_y;
    s32 tile_mask;
    u16 countdown;

    state = fade_state->action_phase;
    switch (state) {
    case 0:
        if ((s16)g_dungeon_status.activity_counts.parts.pending_action_count != 0) {
            return;
        }
        fade_state->action_phase = 1;
                        /* fallthrough */
    case 1:
        entity_flags = entity->flags14;
        if (entity_flags & ACTOR_PARTY_MEMBER) {
            if (!(entity_flags & 0x20000000)) {
                announce_familiar_defeat(entity);
            }
        }
        fade_state->action_timer = 6;
        fade_state->action_phase =
            (u8)(fade_state->action_phase + 1);
        visual_data->clut = 0xFF80;
                        /* fallthrough */
    case 2:
        entity->flags1C |= 0x10000000;
        countdown = fade_state->action_timer - 1;
        fade_state->action_timer = countdown;
        if ((countdown << 16) <= 0) {
            if (visual_data->color.c.r >= 0x10U) {
                visual_data->color.word += (s32)0xFFEFEFF0;
            }
            visual_data->tpage_abr = 0x20;
            visual_data->flags |= SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS;
        } else {
            visual_data->color.word = 0x00808080;
        }

        if (fade_state->action_timer == 0) {
            play_sound_if_enabled(0x805);
        }
        if (!(visual_data->flags & SPRITE_OFFSCREEN)) {
            if (visual_data->color.c.r >= 0x10U) {
                return;
            }
        }

        tracked_entity = ((s32)g_dungeon_status.pending_display_owner);
        if (tracked_entity == (s32)NODE_HEADER(entity)) {
            g_dungeon_status.pending_display_owner =
                tracked_entity & 0x7FFFFFFF;
        }
        distribute_experience_and_report_gains(entity);
        detach_record_and_update_slot_state(entity);

        tile_x = visual_data->tile_x;
        tile_y = visual_data->tile_y;
        tile_mask = 0x3000;
        if (entity->flags1C & ACTOR_PLAYER_SIDE) {
            tile_mask = 0x300;
        }
        update_map_cell_flags_with_item_limit(tile_x, tile_y, tile_mask);
        unlink_entity_node(entity);
        NODE_MARK_REMOVE(entity);
        break;
    default:
        return;
    }
}
