#include "shared/audio_commands.h"
#include "dungeon/monster/tyrant_frames.h"
#include "dungeon/monster/tyrant/update_tyrant_actor.h"
#include "shared/actor_status_flags.h"
#include "shared/object_node.h"
#include "common.h"
#include "shared/actor_action_flags.h"
#include "shared/record_ptrs.h"
#include "shared/game_work.h"
#include "shared/dungeon_status.h"
#include "shared/entity.h"
#include "engine/cd.h"
#include "shared/sprite_frame_state.h"
#include "engine/graphics.h"
#include "dungeon/player/object.h"
#include "dungeon/system.h"
#include "dungeon/actor/status.h"
#include "dungeon/item.h"
#include "dungeon/actor.h"
#include "dungeon/effect/particle.h"
#include "sdk/libc.h"
#include "dungeon/actor/state_ids.h"


/* Run Tyrant's spell: take the ability of its turn action, target the player or look ahead, cast and release it, then
 * return to its behavior. */
void advance_tyrant_spell_action(ActorRecord *body, ObjectPosition *motion, SpriteFrameState *sprite, ActorRecord *actor) {
    SVECTOR position;
    ActorAbility *ability;
    s16 reuse_target;
    s32 reuse_test;
    s32 state;
    s32 anim_kind;
    ActorRecord *target_root;
    SpriteFrameState *target_source;
    void *new_target;
    s32 abs_x;
    s32 abs_y;
    state = body->action_phase;
    reuse_target = 0;
    switch (state) {
    case ACTOR_SPELL_CAST:
        if (actor->creature.state_flags & ACTOR_PLAYER_SIDE) {
            switch (actor->creature.action_flags & ACTOR_ACTION_CODE_MASK) {
            case TURN_ACTION_COMBINED_3:
                reuse_target = 1;
                /* fall through */
            case TURN_ACTION_ABILITY_3:
                ability = &actor->creature.abilities[2];
                break;
            case TURN_ACTION_COMBINED_2:
                reuse_target = 1;
                /* fall through */
            case TURN_ACTION_ABILITY_2:
                ability = &actor->creature.abilities[1];
                break;
            case TURN_ACTION_COMBINED_1:
                reuse_target = 1;
                /* fall through */
            case TURN_ACTION_ABILITY_1:
                ability = &actor->creature.abilities[0];
                break;
            case TURN_ACTION_UNUSED:
            default:
                ability = 0;
                break;
            }
        } else {
            anim_kind = actor->creature.action_flags & ACTOR_ACTION_CODE_MASK;
            switch (anim_kind) {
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
                ability = 0;
                break;
            }
        }

        if (ability->id != 0) {
            body->action_state_flags &= ~ACTION_SPELL_RELEASED;
            reuse_test = reuse_target;
            if (reuse_test != 0) {
                target_root = primary_actor_record;
                actor->creature.target = target_root;
                target_source = NODE_HEADER(target_root)->sprite;
                actor->creature.target_tile_x = target_source->tile_x;
                actor->creature.target_tile_y = target_source->tile_y;
            } else {
                new_target = scan_actor_along_heading(
                    actor, sprite->tile_x, sprite->tile_y,
                    actor->creature.facing, SPELL_CAST_SCAN_TILES);
                actor->creature.target = new_target;
                abs_x = abs(actor->creature.target_tile_x);
                abs_y = abs(actor->creature.target_tile_y);
                actor->creature.target_tile_x = abs_x;
                actor->creature.target_tile_y = abs_y;
            }
            position.vx = motion->x.w.i;
            position.vy = motion->y.w.i;
            position.vz = motion->z.w.i;
            if (create_actor_spell_effect(actor, ability, reuse_target, &body->action_state_flags) != 0) {
                sprite->flags &= ~SPRITE_ANIM_PAUSED;
                play_sound_if_enabled(AUDIO_SPELL_CAST);
                create_two_row_object_group(&position, (ability->id - 1) % 3);
                body->action_phase++;
                return;
            }
            return;
        }
        motion->velocity_x.v = motion->velocity_y.v = motion->velocity_z.v = 0;
        set_record_integer_tile_center(motion, sprite->tile_x, sprite->tile_y);
        g_dungeon_status.active_actor = 0;
        primary_actor_record->action_data.halves.high--;
        advance_status_timers(actor);
        actor->creature.pending_turn_updates--;
        body->action_callback.handler = update_dungeon_actor_behavior;
        actor->creature.target_tile_x = actor->creature.target_tile_y = 0;
        actor->creature.action_flags &= ACTOR_ACTION_CLEAR_PENDING_MASK;
        return;

    case ACTOR_SPELL_WAIT_CD:
        if (get_cd_command_queue_depth() != 0) {
            sprite->flags |= SPRITE_ANIM_PAUSED;
            return;
        }
        sprite->flags &= ~SPRITE_ANIM_PAUSED;
        body->action_phase++;

        /* fall through */
    case ACTOR_SPELL_FINISH:
        if ((sprite->frame_index == 8 &&
             (sprite->flags & SPRITE_ANIM_STEPPED)) ||
            (sprite->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN))) {
            sprite->flags |= SPRITE_ANIM_PAUSED;
            body->action_timer = 3;
            body->action_state_flags |= ACTION_SPELL_RELEASED;
        }
        body->action_timer--;
        if (body->action_timer <= 0) {
            body->action_timer = 0;
            sprite->flags &= ~SPRITE_ANIM_PAUSED;
        }
        if (sprite->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN)) {
            motion->velocity_x.v = motion->velocity_y.v = motion->velocity_z.v = 0;
            set_record_integer_tile_center(motion, sprite->tile_x, sprite->tile_y);
            if (sprite->frameTable != tyrant_direction_frames) {
                SELECT_VIEW_FRAMES(sprite, tyrant_direction_frames, actor->creature.facing);
            }
            if (g_dungeon_status.active_actor == 0) {
                g_dungeon_status.activity_counts.parts.pending_action_count--;
                sprite->flags &= ~SPRITE_ANIM_PAUSED;
                body->action_callback.handler = update_dungeon_actor_behavior;
                advance_status_timers(actor);
                if (actor->creature.pending_turn_updates > 0) {
                    actor->creature.pending_turn_updates--;
                }
                actor->creature.target_tile_x = actor->creature.target_tile_y = 0;
                actor->creature.action_flags &= ACTOR_ACTION_CLEAR_PENDING_MASK;
                play_sound_if_enabled(AUDIO_FADE_CD_FAST);
            }
        }

        return;
    }
}
