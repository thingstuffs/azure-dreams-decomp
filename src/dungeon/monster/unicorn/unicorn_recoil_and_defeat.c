#include "shared/actor_status_flags.h"
/* Unicorn directional movement, tile recentering, and sprite removal. */
#include "shared/dungeon_status.h"
#include "dungeon/monster/unicorn/unicorn_recoil_and_defeat.h"
#include "shared/object_flags.h"
#include "dungeon/actor/state_ids.h"
#include "dungeon/level/map_cell_flags.h"
#include "dungeon/level/movement_limits.h"
#include "shared/direction.h"
#include "shared/audio_commands.h"
#include "shared/sprite_frame_state.h"
#include "dungeon/actor.h"
#include "dungeon/monster/unicorn.h"
#include "dungeon/system.h"
#include "dungeon/level/terrain_surface_height_api.h"

/* Unicorn takes a hit: applies the HP change, makes it slide and returns it to its tile, or starts its defeat at
 * zero HP. */
void update_unicorn_recoil(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor) {
    s16 timer;
    s32 direction;
    ObjectNodeHeader *owner_node;

    direction = FACING_DIRECTION(actor->creature.movement_facing);
    switch (body->action_phase) {
    case ACTOR_RECOIL_HIT:
        apply_actor_hp_delta(actor);
        position->velocity_x.v =
            dir_step_x[direction] << 19;
        position->velocity_y.v =
            dir_step_y[direction] << 19;
        body->action_phase++;

        if (actor->creature.hp == 0) {
            position->velocity_x.v = position->velocity_y.v = position->velocity_z.v = 0;
            begin_actor_defeat_with_frames(body, position, sprite, unicorn_defeat_direction_frames);
            return;
        }
        if (sprite->flags & SPRITE_OFFSCREEN) {
            body->action_timer = 0;
            body->action_phase = ACTOR_RECOIL_SETTLE;
            return;
        }
        if (actor->creature.state_flags & (ACTOR_MP_EMPTY | ACTOR_PARALYZED | ACTOR_ASLEEP)) {
            timer = ACTOR_RECOIL_FALLBACK_TICKS;
        } else {
            timer = RECOIL_WAIT_FOR_ANIMATION;
        }
        body->action_timer = timer;
        position->velocity_x.v -= position->velocity_x.v / 4;
        position->velocity_y.v -= position->velocity_y.v / 4;
                        /* fall through */

    case ACTOR_RECOIL_SLIDE:
        position->velocity_x.v -=
            dir_step_x[direction] << 14;
        position->velocity_y.v -=
            dir_step_y[direction] << 14;
        if (body->action_timer > RECOIL_WAIT_DONE) {
            body->action_timer--;
        } else if (sprite->flags & SPRITE_ANIM_DONE) {
            body->action_timer = RECOIL_WAIT_DONE;
        }
        if (body->action_timer != RECOIL_WAIT_DONE) {
            return;
        }
        if (actor->creature.hp == 0) {
            position->velocity_x.v = position->velocity_y.v = position->velocity_z.v = 0;
            begin_actor_defeat_with_frames(body, position, sprite, unicorn_defeat_direction_frames);
            return;
        }
        body->action_timer = 8;
        body->action_phase++;
        return;

    case ACTOR_RECOIL_SETTLE:
        if (body->action_timer != 0) {
            s32 target_x;
            s32 current_x;
            s32 target_y;
            s32 current_y;

            target_x = tile_origin(sprite->tile_x);
            current_x = position->x.w.i - TILE_SIZE / 2;
            position->velocity_x.v =
                ((target_x - current_x) << 15) >> 1;

            target_y = tile_origin(sprite->tile_y);
            current_y = position->y.w.i - TILE_SIZE / 2;
            position->velocity_y.v =
                ((target_y - current_y) << 15) >> 1;
        }
        body->action_timer--;
        if (body->action_timer > 0) {
            return;
        }
        position->velocity_x.v = position->velocity_y.v = position->velocity_z.v = 0;
        set_record_integer_tile_center(position, sprite->tile_x, sprite->tile_y);

        owner_node = g_dungeon_status.pending_display_owner;
        if (owner_node == NODE_HEADER(actor)) {
            g_dungeon_status.pending_display_owner = DISPLAY_OWNER_DONE(owner_node);
        }
        body->action_callback.handler = dispatch_monster_actions_without_special_wait_on_level_up;
        return;

    default:
        return;
    }
}

/* Fade the defeated Unicorn on screen, distribute experience and update its tile occupancy before unlinking it and
 * marking it for removal. */
void update_unicorn_defeat(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor) {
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
        entity_flags = actor->creature.property_flags;
        if (entity_flags & ACTOR_PARTY_MEMBER) {
            if (!(entity_flags & ACTOR_STAND_IN)) {
                announce_familiar_defeat(actor);
            }
        }
        play_sound_if_enabled(AUDIO_DEFEAT);
        body->action_timer = 4;
        body->action_phase++;
        sprite->clut -= CLUT_ROWS(SPRITE_STP_PALETTE_ROWS);
                        /* fallthrough */
    case ACTOR_FADE_DEFEAT_FADE_OUT:
        break;
    default:
        return;
    }

    actor->creature.state_flags |= ACTOR_NO_STATUS_TINT;
    body->action_timer--;
    if (body->action_timer <= 0) {
        if (sprite->color.c.r >= 0x10) {
            sprite->color.word += 0xFFEFEFF0;
        }
        sprite->tpage_abr = BLEND_ADD;
        sprite->flags |= SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS;
    } else {
        sprite->color.word = COLOR_NEUTRAL;
    }

    if (!(sprite->flags & SPRITE_OFFSCREEN)) {
        if (sprite->color.c.r >= 0x10) {
            return;
        }
    }

    owner_node = g_dungeon_status.pending_display_owner;
    if (owner_node == NODE_HEADER(actor)) {
        g_dungeon_status.pending_display_owner = DISPLAY_OWNER_DONE(owner_node);
    }
    distribute_experience_and_report_gains(actor);
    detach_record_and_update_slot_state(actor);

    tile_x = sprite->tile_x;
    tile_y = sprite->tile_y;
    tile_mask = TILE_OTHER_SIDE_COUNT_MASK;
    if (actor->creature.state_flags & ACTOR_PLAYER_SIDE) {
        tile_mask = TILE_PLAYER_SIDE_COUNT_MASK;
    }
    update_map_cell_flags_with_item_limit(tile_x, tile_y, tile_mask);
    unlink_entity_node(actor);
    NODE_MARK_REMOVE(actor);

}
