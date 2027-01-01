#include "dungeon/effect/sprite.h"
#include "engine/graphics/select_sprite_entry_api.h"
#include "shared/audio_commands.h"
#include "shared/actor_status_flags.h"
#include "shared/object_node.h"
#include "common.h"
#include "shared/actor_action_flags.h"
#include "shared/def_table.h"
#include "shared/record_ptrs.h"
#include "shared/game_work.h"
#include "shared/dungeon_status.h"
#include "shared/dir_step.h"
#include "shared/entity.h"
#include "engine/cd.h"
#include "shared/sprite_frame_state.h"
#include "dungeon/actor/status.h"
#include "dungeon/player/object.h"
#include "dungeon/item.h"
#include "dungeon/actor.h"
#include "dungeon/monster/kid.h"
#include "sdk/libc.h"
#include "dungeon/system.h"
#include "dungeon/effect/particle.h"
#include "dungeon/monster/kid_frames.h"

#include "shared/dungeon_floor.h"
#include "shared/gpu_packets.h"
#include "dungeon/level/movement_limits.h"
#include "dungeon/level/terrain_surface_height_api.h"
#include "shared/spell_ids.h"

/* ActorRecord.action_phase of ACTOR_STATE_SPELL. */
enum KidSpellPhase {
    KID_SPELL_CAST = 0, /* start the spell, or end when the ability slot is empty */
    KID_SPELL_WAIT_CD = 1, /* wait until the CD queue is empty */
    KID_SPELL_RELEASE = 2, /* After the CD wait, release on expiry of the six-tick cast timer, at animation end
                            * or off screen. Skip recoil off screen. */
    KID_SPELL_RECOIL = 3, /* slide back */
    KID_SPELL_FINISH = 0x10, /* glide to the tile centre; when the spell has ended, give control back */
};

/* Starts a targeted spell and source effect, animates a backward step, then returns to its tile and
 * restores idle. */
void update_kid_spell_cast(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor) {
    u32 direction_index;
    ObjectNodeHeader *child_node;
    BlockSpriteBody *child;
    SpriteFrameState *child_sprite;
    ActorAbility *ability;
    ActorRecord *target;
    SpriteFrameState *target_sprite;
    s16 is_combined;
    s32 step_x;
    s32 step_y;
    ActorRecord *primary_actor;
    s32 target_x;
    s32 current_x;
    s32 target_y;
    s32 current_y;
    u8 *animation;
    u8 *next_animation;

    is_combined = SPELL_CAST_NORMAL;
    direction_index = FACING_DIRECTION(actor->creature.facing);

    child_node = body->action_data.nodes[0];
    child = NODE_BODY(child_node);
    step_x = dir_step_x[direction_index];
    step_y = dir_step_y[direction_index];
    child_sprite = child->entries;
    body->action_timer--;
    switch (body->action_phase) {
    case KID_SPELL_CAST:
        if (actor->creature.state_flags & ACTOR_PLAYER_SIDE) {
            switch (actor->creature.action_flags & ACTOR_ACTION_CODE_MASK) {
            case TURN_ACTION_COMBINED_3:
                is_combined = SPELL_CAST_COMBINED;
            /* fallthrough */
            case TURN_ACTION_ABILITY_3:
                ability = &actor->creature.abilities[2];
                break;
            case TURN_ACTION_COMBINED_2:
                is_combined = SPELL_CAST_COMBINED;
            /* fallthrough */
            case TURN_ACTION_ABILITY_2:
                ability = &actor->creature.abilities[1];
                break;
            case TURN_ACTION_COMBINED_1:
                is_combined = SPELL_CAST_COMBINED;
            /* fallthrough */
            case TURN_ACTION_ABILITY_1:
                ability = &actor->creature.abilities[0];
                break;
            default:
                ability = NULL;
                break;
            }
        } else {
            switch (actor->creature.action_flags & ACTOR_ACTION_CODE_MASK) {
            case TURN_ACTION_ABILITY_3:
                ability = &actor->creature.abilities[2];
                break;
            case TURN_ACTION_ABILITY_2:
                ability = &actor->creature.abilities[1];
                break;
            case TURN_ACTION_ABILITY_1:
                ability = &actor->creature.abilities[0];
                break;
            default:
                ability = NULL;
                break;
            }
        }
        if (ability->id != SPELL_NONE) {
            body->action_state_flags &= ~ACTION_SPELL_RELEASED;

            if (is_combined != SPELL_CAST_NORMAL) {
                target = primary_actor_record;
                actor->creature.target = target;
                target_sprite = NODE_HEADER(target)->sprite;
                actor->creature.target_tile_x = target_sprite->tile_x;
                actor->creature.target_tile_y = target_sprite->tile_y;
            } else {
                u8 spell_id = ability->id;

                if (spell_definitions[spell_id].aim == SPELL_AIM_TARGET) {
                    target = actor->creature.target;

                    if (target != NULL) {
                        target_sprite = NODE_HEADER(target)->sprite;
                        actor->creature.target_tile_x = target_sprite->tile_x;
                        actor->creature.target_tile_y = target_sprite->tile_y;
                    }
                } else {
                    target = scan_actor_along_heading(actor,
                                                      sprite->tile_x, sprite->tile_y,
                                                      actor->creature.facing, SPELL_CAST_SCAN_TILES);
                    actor->creature.target = target;
                    actor->creature.target_tile_x = abs(actor->creature.target_tile_x);
                    actor->creature.target_tile_y = abs(actor->creature.target_tile_y);
                }
            }

            child->flags &= ~BLOCK_SPRITES_HIDDEN;
            SELECT_VIEW_FRAMES(child_sprite, kid_child_display_direction_frames, actor->creature.facing);
            if (!create_actor_spell_effect(actor, ability, is_combined, &body->action_state_flags)) {
                return;
            }
            sprite->flags &= ~SPRITE_ANIM_PAUSED;
            create_scattered_sprite_spawner(position, 3);
            play_sound_if_enabled(AUDIO_SPELL_CAST);
            body->action_timer = 6;
            body->action_phase++;
            return;
        }
        position->velocity_x.v = position->velocity_y.v = position->velocity_z.v = 0;
        set_record_integer_tile_center(position, sprite->tile_x, sprite->tile_y);
        primary_actor = primary_actor_record;

        g_dungeon_status.active_actor = NULL;
        primary_actor->action_data.halves.high--;
        advance_status_timers(actor);
        actor->creature.pending_turn_updates--;
        body->action_callback.handler = update_kid_turn;
        actor->creature.target_tile_x = actor->creature.target_tile_y = 0;
        actor->creature.action_flags &= ACTOR_ACTION_CLEAR_PENDING_MASK;
        return;

    case KID_SPELL_WAIT_CD:
        if (get_cd_command_queue_depth()) {
            sprite->flags |= SPRITE_ANIM_PAUSED;
            return;
        }
        sprite->flags &= ~SPRITE_ANIM_PAUSED;
        body->action_phase++;

    /* fallthrough */
    case KID_SPELL_RELEASE:
        if (body->action_timer > 0 &&
            !(sprite->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN))) {
            return;
        }
        body->action_timer = 7;
        body->action_state_flags |= ACTION_SPELL_RELEASED;
        if (sprite->flags & SPRITE_OFFSCREEN) {
            body->action_phase = KID_SPELL_FINISH;
            return;
        }
        body->action_phase++;
        return;

    case KID_SPELL_RECOIL:
        if (body->action_timer < 4) {
            position->velocity_x.v = -step_x << 18;
            position->velocity_y.v = -step_y << 18;
        }
        if (body->action_timer > 0) {
            return;
        }
        body->action_timer = 4;
        body->action_phase = KID_SPELL_FINISH;
        return;

    case KID_SPELL_FINISH:
        target_x = tile_origin(sprite->tile_x);
        current_x = position->x.w.i - TILE_SIZE / 2;

        position->velocity_x.v = (target_x - current_x) << 14;
        target_y = tile_origin(sprite->tile_y);
        current_y = position->y.w.i - TILE_SIZE / 2;

        position->velocity_y.v = (target_y - current_y) << 14;
        if (!(child_sprite->flags & SPRITE_OFFSCREEN) &&
            body->action_timer > 0) {
            return;
        }
        position->velocity_x.v = position->velocity_y.v = position->velocity_z.v = 0;
        set_record_integer_tile_center(position, sprite->tile_x, sprite->tile_y);
        animation = sprite->frameTable;
        next_animation = kid_direction_frames;

        if (animation != kid_direction_frames) {
            u8 *alternate_animation = kid_alt_direction_frames;

            if (animation != alternate_animation && (sprite->flags & SPRITE_ANIM_DONE)) {
                child->flags |= BLOCK_SPRITES_HIDDEN;
                body->tail.scratch.kid.bob_frame = 0;
                if (sprite->frameTable == kid_spell_direction_frames) {
                    next_animation = alternate_animation;
                }
                SELECT_VIEW_FRAMES(sprite, next_animation, actor->creature.facing);
            }
        }

        if (g_dungeon_status.active_actor != NULL) {
            return;
        }
        g_dungeon_status.activity_counts.parts.pending_action_count--;
        sprite->flags &= ~SPRITE_ANIM_PAUSED;
        body->action_callback.handler = update_kid_turn;
        advance_status_timers(actor);
        if (actor->creature.pending_turn_updates > 0) {
            actor->creature.pending_turn_updates--;
        }
        actor->creature.target_tile_x = actor->creature.target_tile_y = 0;
        actor->creature.action_flags &= ACTOR_ACTION_CLEAR_PENDING_MASK;
        play_sound_if_enabled(AUDIO_FADE_CD_FAST);
    }
}
