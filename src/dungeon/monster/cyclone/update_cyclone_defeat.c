#include "dungeon/level/unlink_entity_node_api.h"
#include "shared/actor_status_ids.h"
#include "shared/actor_property_flags.h"
#include "common.h"
#include "shared/dungeon_item_entries.h"
#include "dungeon/monster/cyclone.h"
#include "shared/object_flags.h"
#include "shared/dungeon_status.h"
#include "shared/entity.h"
#include "dungeon/actor.h"
#include "engine/entity.h"
#include "dungeon/effect.h"
#include "dungeon/player/object.h"
#include "dungeon/system.h"

#include "dungeon/level/update_map_cell_flags_with_item_limit_api.h"
#include "shared/actor_status_flags.h"
#include "dungeon/level/map_cell_flags.h"
#include "dungeon/actor/state_ids.h"
#include "shared/audio_commands.h"
#include "shared/item_ids.h"


/* Waits for other actions, fades and squashes the defeated actor, then gives experience and removes it; one not in
 * the party may drop its carried item. */
void update_cyclone_defeat(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *entity)
{
    u8 fade_phase;

    fade_phase = body->action_phase;
    switch (fade_phase) {
    case ACTOR_SHORT_DEFEAT_WAIT:
        if ((s16)g_dungeon_status.activity_counts.parts.pending_action_count != 0) {
            return;
        }

        body->action_phase = ACTOR_SHORT_DEFEAT_REMOVE;
        sprite->tpage_abr = BLEND_ADD;
        sprite->clut -= CLUT_ROWS(SPRITE_STP_PALETTE_ROWS);
        sprite->flags |= SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS;
        entity->creature.state_flags |= ACTOR_NO_STATUS_TINT;
        play_sound_if_enabled(AUDIO_DEFEAT);
        sprite->color.word = COLOR_NEUTRAL;
        body->action_timer = 0xC;
    /* fallthrough */
    case ACTOR_SHORT_DEFEAT_REMOVE:
        break;
    default:
        return;
    }

    sprite->color.c.r -= sprite->color.c.r / body->action_timer;
    sprite->color.c.g -= sprite->color.c.g / body->action_timer;
    sprite->color.c.b -= sprite->color.c.b / body->action_timer;

    sprite->scale_x >>= 2;
    sprite->scale_y >>= 1;
    sprite->scale_x *= 3;
    sprite->scale_y *= 3;

    body->action_timer--;
    if (body->action_timer > 0) {
        if ((sprite->flags & SPRITE_OFFSCREEN) == 0) {
            return;
        }
    }

    if ((entity->creature.property_flags & ACTOR_STAND_IN) == 0) {
        DungeonGlobalStatus *entity_tracker = &g_dungeon_status;
        if (entity_tracker->pending_display_owner == NODE_HEADER(entity)) {
            entity_tracker->pending_display_owner = DISPLAY_OWNER_DONE(entity_tracker->pending_display_owner);
        }
    }

    if ((entity->creature.property_flags & ACTOR_PARTY_MEMBER) == 0) {
        distribute_experience_and_report_gains(entity);
        detach_record_and_update_slot_state(entity);
        if (entity->creature.carried_item.kind != ITEM_KIND_NONE &&
            (entity->creature.carried_item.flags & ITEM_IN_USE) == 0) {
            create_item_drop_effect(position->x.w.i, position->y.w.i,
                          entity->creature.ground_height, &entity->creature.carried_item);
        }
        if (get_entity_effect_value(&entity->creature, STATUS_NO_TILE_OCCUPANCY) == 0) {
            s32 entity_flags = entity->creature.state_flags;
            s32 tile_x = sprite->tile_x;
            s32 tile_y = sprite->tile_y;
            s32 tile_mask = TILE_OTHER_SIDE_COUNT_MASK;
            if (entity_flags & ACTOR_PLAYER_SIDE) {
                tile_mask = TILE_PLAYER_SIDE_COUNT_MASK;
            }
            update_map_cell_flags_with_item_limit(tile_x, tile_y, tile_mask);
        }
        unlink_entity_node(entity);
        NODE_MARK_REMOVE(entity);
        return;
    }

    if ((entity->creature.property_flags & ACTOR_STAND_IN) == 0) {
        announce_familiar_defeat(entity);
    }
    distribute_experience_and_report_gains(entity);
    detach_record_and_update_slot_state(entity);
    if (get_entity_effect_value(&entity->creature, STATUS_NO_TILE_OCCUPANCY) == 0) {
        s32 entity_flags = entity->creature.state_flags;
        s32 tile_x = sprite->tile_x;
        s32 tile_y = sprite->tile_y;
        s32 tile_mask = TILE_OTHER_SIDE_COUNT_MASK;
        if (entity_flags & ACTOR_PLAYER_SIDE) {
            tile_mask = TILE_PLAYER_SIDE_COUNT_MASK;
        }
        update_map_cell_flags_with_item_limit(tile_x, tile_y, tile_mask);
    }
    unlink_entity_node(entity);
    NODE_MARK_REMOVE(entity);
    play_sound_if_enabled(AUDIO_FAMILIAR_DEFEAT);
}
