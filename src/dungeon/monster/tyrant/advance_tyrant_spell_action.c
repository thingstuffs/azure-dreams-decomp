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


/* Advance the actor animation state and reset movement when it finishes. */
void advance_tyrant_spell_action(ActorRecord *body, ObjectPosition *motion, SpriteFrameState *sprite, ActorRecord *actor) {
    u16 position[3];
    u8 *animation;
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
        if (actor->flags1C & ACTOR_PLAYER_SIDE) {
            anim_kind = (actor->action_flags & ACTOR_ACTION_CODE_MASK) - 1;
            switch (anim_kind) {
            case TURN_ACTION_COMBINED_3 - 1:
                reuse_target = 1;
                /* fall through */
            case TURN_ACTION_ABILITY_3 - 1:
                animation = &actor->abilities[2].id;
                break;
            case TURN_ACTION_COMBINED_2 - 1:
                reuse_target = 1;
                /* fall through */
            case TURN_ACTION_ABILITY_2 - 1:
                animation = &actor->abilities[1].id;
                break;
            case TURN_ACTION_COMBINED_1 - 1:
                reuse_target = 1;
                /* fall through */
            case TURN_ACTION_ABILITY_1 - 1:
                animation = &actor->abilities[0].id;
                break;
            case TURN_ACTION_UNUSED - 1:
            default:
                animation = 0;
                break;
            }
        } else {
            anim_kind = actor->action_flags & ACTOR_ACTION_CODE_MASK;
            switch (anim_kind) {
            case TURN_ACTION_ABILITY_3:
                animation = &actor->abilities[2].id;
                break;
            case TURN_ACTION_ABILITY_2:
                animation = &actor->abilities[1].id;
                break;
            case TURN_ACTION_ABILITY_1:
                animation = &actor->abilities[0].id;
                break;
            default:
                animation = 0;
                break;
            }
        }

        if (*animation != 0) {
            body->action_state_flags &= ~ACTION_SPELL_RELEASED;
            reuse_test = reuse_target;
            if (reuse_test != 0) {
                target_root = primary_actor_record;
                actor->target = target_root;
                target_source = NODE_HEADER(target_root)->sprite;
                actor->target_tile_x = target_source->tile_x;
                actor->target_tile_y = target_source->tile_y;
            } else {
                new_target = scan_actor_along_heading(
                    actor, sprite->tile_x, sprite->tile_y,
                    actor->facing, 0x10);
                actor->target = new_target;
                abs_x = abs(actor->target_tile_x);
                abs_y = abs(actor->target_tile_y);
                actor->target_tile_x = abs_x;
                actor->target_tile_y = abs_y;
            }
            position[0] = motion->x.w.i;
            position[1] = motion->y.w.i;
            position[2] = motion->z.w.i;
            if (create_actor_spell_effect(actor, animation, reuse_target, &body->action_state_flags) != 0) {
                sprite->flags &= ~SPRITE_ANIM_PAUSED;
                play_sound_if_enabled(0x703);
                create_two_row_object_group(position, (*animation - 1) % 3);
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
        actor->pending_turn_updates--;
        body->action_callback.handler = tyrant_action_resume_address;
        actor->target_tile_x = actor->target_tile_y = 0;
        actor->action_flags &= ACTOR_ACTION_CLEAR_PENDING_MASK;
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
                sprite->frameTable = tyrant_direction_frames;
                select_sprite_entry(
                    sprite,
                    tyrant_direction_frames[VIEW_DIRECTION(actor->facing)],
                    0);
            }
            if (g_dungeon_status.active_actor == 0) {
                g_dungeon_status.activity_counts.parts.pending_action_count--;
                sprite->flags &= ~SPRITE_ANIM_PAUSED;
                body->action_callback.handler = tyrant_action_resume_address;
                advance_status_timers(actor);
                if (actor->pending_turn_updates > 0) {
                    actor->pending_turn_updates--;
                }
                actor->target_tile_x = actor->target_tile_y = 0;
                actor->action_flags &= ACTOR_ACTION_CLEAR_PENDING_MASK;
                play_sound_if_enabled(AUDIO_FADE_CD_FAST);
            }
        }

        return;
    }
}
