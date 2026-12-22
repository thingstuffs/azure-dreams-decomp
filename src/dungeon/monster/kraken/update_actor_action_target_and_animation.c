#include "dungeon/effect/sprite.h"
#include "shared/audio_commands.h"
#include "shared/actor_status_flags.h"
#include "shared/object_node.h"
#include "common.h"
#include "dungeon/effect/particle/create_two_row_object_group.h"
#include "shared/actor_action_flags.h"
#include "shared/sprite_frame_state.h"
#include "shared/def_table.h"
#include "shared/record_ptrs.h"
#include "shared/game_work.h"
#include "shared/dungeon_status.h"
#include "shared/entity.h"
#include "records/Rec_D_80082E80.h"
#include "shared/object_links.h"
#include "shared/dungeon_moving_views.h"
#include "engine/cd.h"
#include "engine/graphics.h"
#include "dungeon/player/object.h"
#include "dungeon/system.h"
#include "dungeon/actor/status.h"
#include "dungeon/item.h"
#include "dungeon/actor.h"
#include "dungeon/monster/kraken.h"
#include "sdk/libc.h"
#include "dungeon/data.h"
#include "dungeon/actor/state_ids.h"

/* Sparse views for fields not covered by the existing record types. */


/* Updates an actor's action state, target selection, and animation. */
/* Starts a targeted Kraken spell with two effect groups, waits for loading and animation, then restores
 * vertical idle state. */
void update_actor_action_target_and_animation(ActorRecord *body, ObjectPosition *motion, SpriteFrameState *sprite, ActorRecord *actor) {
    u8 *anim_table;
    ObjectNodeHeader *visual_base;
    s32 special_slot;
    s32 slot;
    SpriteFrameState *target_sprite;
    s16 is_special;
    s32 abs_x;
    s32 abs_y;
    u8 *entry;
    s32 state;
    BlockSpriteBody *visual;
    SpriteFrameState *effect_sprite;
    void *target_owner;

    is_special = 0;
    visual_base = body->action_data.address;
    state = body->action_phase;
    visual = NODE_BODY(visual_base);
    effect_sprite = visual->entries;
    switch (state) {
    case ACTOR_HELD_SPELL_CAST:
        if (actor->flags1C & ACTOR_PLAYER_SIDE) {
            special_slot = actor->action_flags & ACTOR_ACTION_CODE_MASK;
            switch (special_slot) {
            case TURN_ACTION_COMBINED_3:
                is_special = 1;
                /* fallthrough */
            case TURN_ACTION_ABILITY_3:
                entry = &actor->abilities[2].id;
                break;
            case TURN_ACTION_COMBINED_2:
                is_special = 1;
                /* fallthrough */
            case TURN_ACTION_ABILITY_2:
                entry = &actor->abilities[1].id;
                break;
            case TURN_ACTION_COMBINED_1:
                is_special = 1;
                /* fallthrough */
            case TURN_ACTION_ABILITY_1:
                entry = &actor->abilities[0].id;
                break;
            default:
                entry = 0;
                break;
            }
        } else {
            slot = actor->action_flags & ACTOR_ACTION_CODE_MASK;
            switch (slot) {
            case TURN_ACTION_ABILITY_3:
                entry = &actor->abilities[2].id;
                break;
            case TURN_ACTION_ABILITY_2:
                entry = &actor->abilities[1].id;
                break;
            case TURN_ACTION_ABILITY_1:
                entry = &actor->abilities[0].id;
                break;
            default:
                entry = 0;
                break;
            }
        }
        if (*entry != 0) {
            s32 special_check;

            body->action_state_flags &= 0xFF7F;

            special_check = is_special;
            if (special_check != 0) {
                void *owner;

                target_owner = primary_actor_record;
                actor->target = target_owner;
                owner = target_owner;

                target_sprite = NODE_HEADER(owner)->sprite;
                actor->target_tile_x = target_sprite->tile_x;
                actor->target_tile_y = target_sprite->tile_y;
            } else if (item_action_definitions[*entry].kind == SPELL_AIM_TARGET) {
                target_owner = actor->target;
                if (target_owner != 0) {
                    void *owner = target_owner;

                    target_sprite = NODE_HEADER(owner)->sprite;
                    actor->target_tile_x = target_sprite->tile_x;
                    actor->target_tile_y = target_sprite->tile_y;
                }
            } else {
                void *spawned_owner;

                spawned_owner = scan_actor_along_heading(actor, sprite->tile_x, sprite->tile_y,
                    actor->facing, 0x10);
                actor->target = spawned_owner;
                abs_x = abs(actor->target_tile_x);
                abs_y = abs(actor->target_tile_y);
                actor->target_tile_x = abs_x;
                actor->target_tile_y = abs_y;
            }
            anim_table = kraken_item_use_direction_frames;
            visual->flags &= 0x7FFF;
            effect_sprite->frameTable = anim_table;
            select_sprite_entry(effect_sprite, anim_table[VIEW_DIRECTION(actor->facing)], 0);
            if (create_actor_spell_effect(actor, entry, is_special, &body->action_state_flags) == 0) {
                return;
            }
            sprite->flags &= ~SPRITE_ANIM_PAUSED;
            create_two_effect_groups(motion, sprite, actor, 0xA);
            play_sound_if_enabled(0x703);
            state = 6;

            body->action_timer = state; body->action_phase++;
            return;
        }
        motion->velocity_x.v = motion->velocity_y.v = motion->velocity_z.v = 0;
        set_record_integer_tile_center(motion, sprite->tile_x, sprite->tile_y);
        g_dungeon_status.active_actor = 0;
        primary_actor_record->action_data.halves.high--;
        advance_status_timers(actor);
        actor->pending_turn_updates--;
        body->action_callback.handler = &update_actor_animation_and_dispatch;
        actor->target_tile_x = actor->target_tile_y = 0;
        actor->action_flags &= ACTOR_ACTION_CLEAR_PENDING_MASK;
        return;

    case ACTOR_HELD_SPELL_WAIT_CD:
        if (get_cd_command_queue_depth() != 0) {
            sprite->flags |= SPRITE_ANIM_PAUSED;
            return;
        }
        sprite->flags &= ~SPRITE_ANIM_PAUSED;
        body->action_phase++;

    /* fallthrough */
    case ACTOR_HELD_SPELL_RELEASE:
        body->action_timer--;
        if ((s16)body->action_timer > 0) {
            if (!(sprite->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN))) {
                return;
            }
        }
        body->action_state_flags |= 0x80;
        if (!(sprite->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN))) {
            return;
        }
        sprite->frameTable = kraken_frame_set_5;
        select_sprite_entry(sprite, kraken_frame_set_5[VIEW_DIRECTION(actor->facing)], 0);
        body->action_phase++;
        return;

    case ACTOR_HELD_SPELL_FINISH:
        if (!(sprite->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN))) {
            return;
        }
        motion->velocity_x.v = motion->velocity_y.v = motion->velocity_z.v = 0;
        set_record_integer_tile_center(motion, sprite->tile_x, sprite->tile_y);
        if (sprite->frameTable != kraken_frame_set_1) {
            if (sprite->flags & SPRITE_ANIM_DONE) {
                visual->flags |= 0x8000;
                body->tail.scratch.kraken.unk_A8 = 0;
                sprite->frameTable = kraken_frame_set_1;
                select_sprite_entry(sprite, kraken_frame_set_1[VIEW_DIRECTION(actor->facing)], 0);
            }
        }
        if (g_dungeon_status.active_actor != 0) {
            return;
        }
        g_dungeon_status.activity_counts.parts.pending_action_count--;
        sprite->flags &= ~SPRITE_ANIM_PAUSED;
        body->action_callback.handler = &update_actor_animation_and_dispatch;
        advance_status_timers(actor);
        if (actor->pending_turn_updates > 0) {
            actor->pending_turn_updates--;
        }
        actor->target_tile_x = actor->target_tile_y = 0;
        actor->action_flags &= ACTOR_ACTION_CLEAR_PENDING_MASK;
        play_sound_if_enabled(AUDIO_FADE_CD_FAST);
        return;
    default:
        return;
    }
}
