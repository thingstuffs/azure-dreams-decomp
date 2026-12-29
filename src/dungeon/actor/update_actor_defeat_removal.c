#include "dungeon/level/unlink_entity_node_api.h"
#include "shared/actor_status_ids.h"
#include "common.h"
#include "shared/dungeon_item_entries.h"
#include "engine/entity/effect_slots.h"
#include "shared/entity_objects.h"
#include "shared/object_flags.h"
#include "shared/dungeon_status.h"
#include "shared/entity.h"
#include "dungeon/actor.h"
#include "dungeon/actor/state.h"
#include "dungeon/effect.h"
#include "dungeon/player/object.h"
#include "sdk/libgte.h"
#include "dungeon/system.h"



#include "dungeon/level/update_map_cell_flags_with_item_limit_api.h"
#include "shared/actor_property_flags.h"
#include "shared/actor_status_flags.h"
#include "dungeon/level/map_cell_flags.h"
#include "shared/monster_ids.h"
#include "dungeon/actor/state_ids.h"
#include "shared/audio_commands.h"
#include "shared/item_ids.h"




/* Fades or spirals an entity away, then removes it and updates dungeon state. */
s32 update_actor_defeat_removal(ActorRecord *body, ObjectPosition *position, struct SpriteFrameState *sprite, ActorRecord *entity_data) {
    s32 sound_id;
    s32 tile_x;
    s32 tile_y;
    s32 tile_mask;
    s32 party_occupancy_mask;
    s16 spiral_ticks;
    s32 state_flags;
    s32 property_flags;
    s32 orbit_offset;
    s32 finished;
    s16 pending_actions;
    u16 scale_y;
    u16 scale_x;
    u8 blue;
    u8 entity_type;
    u8 red;
    u8 green;
    ActorRecord *entity = entity_data;
    s32 orbit_lift;

    switch (body->action_phase) {
    case ACTOR_FADE_DEFEAT_WAIT:
        if ((pending_actions = g_dungeon_status.activity_counts.parts.pending_action_count) != 0) {
            return 0;
        }
        body->action_phase = ACTOR_FADE_DEFEAT_BEGIN;
    /* fallthrough */
    case ACTOR_FADE_DEFEAT_BEGIN:
        sprite->tpage_abr = BLEND_ADD;
        sprite->clut -= CLUT_ROWS(SPRITE_STP_PALETTE_ROWS);
        sprite->flags = sprite->flags | (SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS);
        entity->creature.state_flags = entity->creature.state_flags | ACTOR_NO_STATUS_TINT;
        entity_type = entity->creature.species;
        if ((entity_type == MONSTER_IFRIT) || (sound_id = AUDIO_DEFEAT, (entity_type == MONSTER_MANOEVA))) {
            sound_id = AUDIO_DEFEAT_2;
        }
        play_sound_if_enabled(sound_id);
        sprite->color.word = COLOR_NEUTRAL;
        body->action_timer = 0x10;
        body->action_phase++;
    /* fallthrough */
    case ACTOR_FADE_DEFEAT_FADE_OUT:
        red = (u8) sprite->color.word;
        sprite->color.c.r = red + ((0x20
            - red) / body->action_timer);
        green = sprite->color.c.g;
        blue = sprite->color.c.b;
        sprite->color.c.g = green + ((0x20
            - green) / body->action_timer);
        sprite->color.c.b = blue + ((0x20
            - blue) / body->action_timer);
        body->action_timer--;
        if ((body->action_timer <= 0) || (finished = 0, (sprite->flags & SPRITE_OFFSCREEN) != 0)) {
            if (!(entity->creature.property_flags & ACTOR_STAND_IN)) {
                DungeonGlobalStatus *shared_state = &g_dungeon_status;
                if (shared_state->pending_display_owner == NODE_HEADER(entity)) {
                    shared_state->pending_display_owner = DISPLAY_OWNER_DONE(shared_state->pending_display_owner);
                }
            }
            property_flags = entity->creature.property_flags;
            if (!(property_flags & ACTOR_PARTY_MEMBER)) {
                distribute_experience_and_report_gains(entity);
                detach_record_and_update_slot_state(entity);
                if (entity->creature.carried_item.kind != ITEM_KIND_NONE && !(entity->creature.carried_item.flags & ITEM_IN_USE)) {
                    create_item_drop_effect(position->x.w.i, position->y.w.i,
                        entity->creature.ground_height, &entity->creature.carried_item);
                }
                break;
            }
            if (!(property_flags & ACTOR_STAND_IN)) {
                announce_familiar_defeat(entity);
            }
            distribute_experience_and_report_gains(entity);
            detach_record_and_update_slot_state(entity);
            if (get_entity_effect_value(&entity->creature, STATUS_NO_TILE_OCCUPANCY) == 0) {
                state_flags = entity->creature.state_flags;
                tile_x = sprite->tile_x;
                tile_y = sprite->tile_y;
                party_occupancy_mask = TILE_OTHER_SIDE_COUNT_MASK;
                if (state_flags & ACTOR_PLAYER_SIDE) {
                    party_occupancy_mask = TILE_PLAYER_SIDE_COUNT_MASK;
                }
                update_map_cell_flags_with_item_limit(tile_x, tile_y, party_occupancy_mask);
            }
            unlink_entity_node(entity);
            NODE_MARK_REMOVE(entity);
            play_sound_if_enabled(AUDIO_FAMILIAR_DEFEAT);
            return 1;
        }
        return finished;

    case ACTOR_FADE_DEFEAT_SPIRAL:
        orbit_offset = (body->action_timer * rcos(sprite->movement_index << 7)) << 5;
        position->x.v += (view_reference_entity.x.v + orbit_offset
            - position->x.v) >> 2;
        orbit_offset = (body->action_timer * rsin(sprite->movement_index << 7)) << 5;
        position->y.v += (view_reference_entity.y.v + orbit_offset
            - position->y.v) >> 2;

        orbit_lift = rsin(body->action_timer * 8) >> 6;
        entity->creature.ground_height = entity->creature.ground_height +
            ((view_reference_entity.z.w.i - orbit_lift - entity->creature.ground_height)
                >> 4);
        scale_x = sprite->scale_x;
        scale_y = sprite->scale_y;
        sprite->scale_x = scale_x
            - (scale_x / body->action_timer);
        sprite->scale_y = scale_y
            - (scale_y / body->action_timer);
        sprite->movement_index++;
        spiral_ticks = --body->action_timer;
        finished = 0;
        if (spiral_ticks <= 0) {
            DungeonGlobalStatus *shared_state = &g_dungeon_status;

            pending_actions = shared_state->activity_counts.parts.pending_action_count;
            pending_actions--;
            shared_state->activity_counts.parts.pending_action_count = pending_actions;
            distribute_experience_and_report_gains(entity);
            detach_record_and_update_slot_state(entity);
        } else {
            return finished;
        }
        break;
    default:
        return 0;
    }
    if (get_entity_effect_value(&entity->creature, STATUS_NO_TILE_OCCUPANCY) == 0) {
        state_flags = entity->creature.state_flags;
        tile_x = sprite->tile_x;
        tile_y = sprite->tile_y;
        tile_mask = TILE_OTHER_SIDE_COUNT_MASK;
        if (state_flags & ACTOR_PLAYER_SIDE) {
            tile_mask = TILE_PLAYER_SIDE_COUNT_MASK;
        }
        update_map_cell_flags_with_item_limit(tile_x, tile_y, tile_mask);
    }
    unlink_entity_node(entity);
    NODE_HEADER(entity)->flags |= NODE_REMOVE;
    finished = 1;
    object_flag_block.flags |= OBJECT_REMOVE_PENDING;
    return finished;
}
