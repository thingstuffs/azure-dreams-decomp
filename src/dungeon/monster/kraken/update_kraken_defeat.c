#include "dungeon/monster/kraken.h"
#include "dungeon/level/unlink_entity_node_api.h"
#include "dungeon/level.h"
#include "shared/dungeon_height_query.h"
#include "common.h"
#include "shared/object_flags.h"
#include "shared/object_node.h"
#include "shared/dungeon_status.h"
#include "shared/dir_step.h"
#include "shared/object_links.h"
#include "dungeon/actor.h"
#include "dungeon/system.h"
#include "dungeon/player/object.h"





#include "dungeon/level/update_map_cell_flags_with_item_limit_api.h"
#include "shared/actor_property_flags.h"
#include "shared/actor_status_flags.h"
#include "dungeon/actor/state_ids.h"
#include "dungeon/level/movement_limits.h"
#include "shared/audio_commands.h"
#include "shared/direction.h"


/* Advance an entity through motion, fading, and removal. */
void update_kraken_defeat(ActorRecord *body, ObjectPosition *motion, SpriteFrameState *sprite, ActorRecord *entity) {
    s32 tile_mask;
    s32 velocity_x;
    s32 velocity_y;
    s32 direction;
    s32 property_flags;
    u32 phase;
    u32 tile_x;
    u32 tile_y;
    u8 brightness;

    phase = body->action_phase;
    direction = FACING_DIRECTION(entity->creature.movement_facing);
    velocity_x = dir_step_x[direction];
    velocity_y = dir_step_y[direction];
    switch (phase) {
    case ACTOR_HOP_DEFEAT_JUMP:
    {
        ActorRecord *entity_view = entity;
        u32 entity_flags;

        body->action_state_flags |= ACTION_NO_GRAVITY;
        entity_flags = (entity_view->creature.state_flags);
        entity_flags &= ~ACTOR_GROUNDED;
        entity_flags &= ~ACTOR_HOVERING;
        entity_view->creature.state_flags = entity_flags;
        motion->velocity_x.v = velocity_x << 0x10;
        motion->velocity_y.v = velocity_y << 0x10;
        motion->velocity_z.v = WORLD_UNITS(-12);
        body->action_phase++;
    }
    /* fallthrough */
    case ACTOR_HOP_DEFEAT_FALL:
        motion->velocity_z.v += WORLD_UNITS(7) / 4;
        if (sample_terrain_surface_height(motion->x.w.i, motion->y.w.i, motion->z.w.i) >= TERRAIN_NO_FLOOR) {
            motion->velocity_x.v = motion->velocity_y.v = motion->velocity_z.v = 0;
        }
        if ((s16)g_dungeon_status.activity_counts.parts.pending_action_count != 0) {
            return;
        }
        body->action_phase++;
    /* fallthrough */
    case ACTOR_HOP_DEFEAT_ANNOUNCE:
        property_flags = entity->creature.property_flags;
        if (property_flags & ACTOR_PARTY_MEMBER) {
            if (!(property_flags & ACTOR_STAND_IN)) {
                announce_familiar_defeat(entity);
            }
        }
        play_sound_if_enabled(AUDIO_DEFEAT);
        sprite->tpage_abr = BLEND_ADD;
        sprite->flags |= SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS;
        sprite->clut -= CLUT_ROWS(SPRITE_STP_PALETTE_ROWS);
        body->action_phase++;
    /* fallthrough */
    case ACTOR_HOP_DEFEAT_PLAY_OUT:
        motion->velocity_z.v += WORLD_UNITS(7) / 4;
        if (!(sprite->flags & SPRITE_ANIM_DONE)) {
            return;
        }
        body->action_timer = COLOR_NEUTRAL_LEVEL;
        body->action_phase++;
        return;
    case ACTOR_HOP_DEFEAT_FADE_OUT:
    {
        ActorRecord *entity_view = entity;
        entity_view->creature.state_flags |= ACTOR_NO_STATUS_TINT;
        brightness = body->action_timer;
        sprite->color.c.r = sprite->color.c.g = sprite->color.c.b = brightness;
        body->action_timer -= 0x18;
        if (body->action_timer >= 0x18) {
            return;
        }
        if (g_dungeon_status.pending_display_owner == NODE_HEADER(entity)) {
            g_dungeon_status.pending_display_owner = DISPLAY_OWNER_DONE(g_dungeon_status.pending_display_owner);
        }
        distribute_experience_and_report_gains(entity);
        detach_record_and_update_slot_state(entity);
        tile_x = sprite->tile_x;
        tile_y = sprite->tile_y;
        tile_mask = TILE_OTHER_SIDE_COUNT_MASK;
        if (entity_view->creature.state_flags & ACTOR_PLAYER_SIDE) {
            tile_mask = TILE_PLAYER_SIDE_COUNT_MASK;
        }
        update_map_cell_flags_with_item_limit(tile_x, tile_y, tile_mask);
        unlink_entity_node(entity);
        NODE_MARK_REMOVE(entity);
        return;
    }
    }
}
