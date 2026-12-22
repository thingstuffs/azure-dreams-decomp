#include "shared/audio_commands.h"
#include "shared/actor_status_flags.h"
#include "common.h"
#include "shared/sprite_frame_state.h"
#include "engine/cd.h"
#include "dungeon/actor/status.h"
#include "engine/node.h"
#include "engine/node/allocation.h"
#include "dungeon/player/object.h"
#include "engine/scene.h"
#include "engine/graphics.h"
#include "dungeon/system.h"
#include "dungeon/item/actor_target.h"
#include "sdk/libc.h"
#include "shared/def_table.h"
#include "shared/object_node.h"
#include "shared/record_ptrs.h"
#include "shared/slus_callbacks.h"
#include "shared/game_work.h"
#include "shared/dungeon_status.h"
#include "records/Rec_D_80082E80.h"
#include "shared/entity.h"
#include "dungeon/monster/saber_action_frames.h"

#include "dungeon/monster/saber.h"
#include "dungeon/item.h"
#include "dungeon/actor.h"
#include "shared/actor_action_flags.h"


/* Advances item use, its visual effect, and the actor's recovery animation. */
/* Starts a targeted spell, creates an attached sprite effect and briefly changes the actor's palette, then
 * restores idle. */
void advance_item_use_and_recovery(ActorRecord *body, ObjectPosition *motion, SpriteFrameState *sprite, ActorRecord *actor)
{
    SelectedItemActionEffectBody *effect_state;
    SpriteFrameState *target_sprite;
    ObjectNodeHeader *effect_handle;
    s16 special_or_effect;
    GteOffset effect_offset;
    ObjectNodeHeader *action_object;
    s32 next_state;
    u8 state;
    ActorRecord *item_target;
    s16 timer_2;

    special_or_effect = 0;
    action_object = NODE_HEADER(body);
    state = body->action_phase;
    if ((u32)state >= 5) {
        return;
    }
    switch (state) {
    case 0: {
        ActorAbility *ability;

        if (actor->flags1C & ACTOR_PLAYER_SIDE) {
            switch (actor->action_flags & ACTOR_ACTION_CODE_MASK) {
            case 7:
                special_or_effect = 1;
                /* fallthrough */
            case 3:
                ability = &actor->abilities[2];
                break;
            case 6:
                special_or_effect = 1;
                /* fallthrough */
            case 2:
                ability = &actor->abilities[1];
                break;
            case 5:
                special_or_effect = 1;
                /* fallthrough */
            case 1:
                ability = &actor->abilities[0];
                break;
            default:
                ability = 0;
                break;
            }
        } else {
            switch (actor->action_flags & ACTOR_ACTION_CODE_MASK) {
            case 3:
                ability = &actor->abilities[2];
                break;
            case 2:
                ability = &actor->abilities[1];
                break;
            case 1:
                ability = &actor->abilities[0];
                break;
            default:
                ability = 0;
                break;
            }
        }

        if (ability->id != 0) {
            body->action_state_flags &= 0xFF7F;
            if ((s16)special_or_effect != 0) {
                item_target = primary_actor_record;
                actor->target = item_target;
                target_sprite = NODE_HEADER(item_target)->sprite;
                actor->target_tile_x = target_sprite->tile_x;
                actor->target_tile_y = target_sprite->tile_y;
            } else {
                u8 item_id = ability->id;
                if (item_action_definitions[item_id].kind == 2) {
                    item_target = actor->target;
                    if (item_target != 0) {
                        target_sprite = NODE_HEADER(item_target)->sprite;
                        actor->target_tile_x = target_sprite->tile_x;
                        actor->target_tile_y = target_sprite->tile_y;
                    }
                } else {
                    s32 dx;
                    s32 dy;

                    actor->target = scan_actor_along_heading(
                        actor, sprite->tile_x, sprite->tile_y,
                        actor->facing, 0x10);
                    dx = abs(actor->target_tile_x);
                    dy = abs(actor->target_tile_y);
                    actor->target_tile_x = dx;
                    actor->target_tile_y = dy;
                }
            }

            if (create_actor_spell_effect(actor, ability, special_or_effect, &body->action_state_flags) == 0) {
                return;
            }
            body->action_timer = 0x11;
            body->action_phase++;
            return;
        }

        motion->velocity_z.v = 0;
        motion->velocity_y.v = 0;
        motion->velocity_x.v = 0;
        set_record_integer_tile_center(motion, sprite->tile_x, sprite->tile_y);
        g_dungeon_status.active_actor = 0;
        primary_actor_record->unk_A4.halves.high--;
        advance_status_timers(actor);
        actor->pending_turn_updates = actor->pending_turn_updates - 1;
        body->unk_8C.handler = saber_behavior_entry;
        actor->target_tile_y = 0;
        actor->target_tile_x = 0;
        actor->action_flags &= ACTOR_ACTION_CLEAR_PENDING_MASK;
        return;
    }

    case 1:
        if (get_cd_command_queue_depth()) {
            sprite->flags |= SPRITE_ANIM_PAUSED;
            return;
        }
        sprite->flags &= ~SPRITE_ANIM_PAUSED;
        body->action_phase++;
        play_sound_if_enabled(0x703);

    /* fallthrough */
    case 2:
        timer_2 = body->action_timer - 1;
        body->action_timer = timer_2;
        if (timer_2 == 0xB || (sprite->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN))) {
            effect_handle = allocate_list_node(0x112, &scene_object_list_anchor.next);
            if (effect_handle != 0) {
                SpriteFrameState *actor_model;
                SpriteFrameState *item_sprite;
                ObjectPosition *item_position;
                u8 animation_id;

                effect_state = NODE_BODY(effect_handle);
                effect_state->ticks_remaining = 9;
                effect_handle->update_callback = D_80171020;
                effect_state->reference_position = motion;
                effect_state->facing = actor->facing;
                item_sprite = effect_handle->sprite;
                *item_sprite = *sprite;
                item_sprite->scale_y = 0x1000;
                item_sprite->scale_x = 0x1000;
                item_sprite->color.c.b = 0x80;
                item_sprite->color.c.g = 0x80;
                item_sprite->color.c.r = 0x80;
                register_node(effect_handle, project_sprite_chain);
                animation_id = saber_item_effect_frames[0];
                item_sprite->frameTable = saber_item_effect_frames;
                select_sprite_entry(item_sprite, animation_id, 0);
                item_sprite->tpage_abr = 0x20;
                item_sprite->clut = 0xFF80;
                item_sprite->flags |= SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS;

                actor_model = action_object->sprite;
                item_position = effect_handle->position;
                if (resolve_record_orientation_or_fallback(
                        actor_model->source, actor_model, &effect_offset.orientation, 1) != 0) {
                    item_position->x.w.i = ((u16)motion->x.w.i);
                    item_position->y.w.i = ((u16)motion->y.w.i);
                    item_position->z.w.i = ((u16)motion->z.w.i);
                    item_position->x.w.i += effect_offset.distance[0];
                    item_position->y.w.i += effect_offset.distance[1];
                    item_position->z.w.i += effect_offset.distance[2];
                }
            }
        }

        if (body->action_timer == 0xB ||
            (sprite->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN))) {
            sprite->flags |= SPRITE_ANIM_PAUSED;
        }
        if (body->action_timer == 0 ||
            (sprite->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN))) {
            sprite->flags &= ~SPRITE_ANIM_PAUSED;
        }
        if (body->action_timer <= 0 ||
            (sprite->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN))) {
            next_state = body->action_phase + 1;
            body->action_phase = next_state;
        }
        return;

    case 3:
        if ((sprite->frame_index == 3 &&
             (sprite->flags & SPRITE_ANIM_STEPPED)) ||
            (sprite->flags & SPRITE_OFFSCREEN)) {
            sprite->flags |= SPRITE_ANIM_PAUSED;
            body->action_timer = 0x14;
            body->action_state_flags |= 0x80;
            sprite->flags |= SPRITE_OWN_CLUT;
            body->tail.scratch.saber.saved_clut = sprite->clut;
            sprite->clut = 0x7E80;
            body->action_phase++;
        }

    /* fallthrough */
    case 4:
        {
            s16 timer;

            if ((g_dungeon_status.active_actor) == 0) {
                body->action_timer = 0;
            }
            timer = body->action_timer - 1;
            body->action_timer = timer;
            if (timer <= 0) {
                body->action_timer = 0;
                sprite->flags &= ~SPRITE_ANIM_PAUSED;
            }
            if (body->action_timer == 0x12) {
                sprite->flags &= ~SPRITE_OWN_CLUT;
                sprite->clut = body->tail.scratch.saber.saved_clut;
            }
            if (!(sprite->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN))) {
                return;
            }

            motion->velocity_z.v = 0;
            motion->velocity_y.v = 0;
            motion->velocity_x.v = 0;
            set_record_integer_tile_center(motion, sprite->tile_x, sprite->tile_y);
            sprite->flags &= ~SPRITE_OWN_CLUT;
            sprite->clut = body->tail.scratch.saber.saved_clut;

            if (sprite->frameTable != saber_direction_frames) {
                u8 *animations;
                s32 direction;

                animations = saber_direction_frames;
                sprite->frameTable = animations;
                direction = VIEW_DIRECTION(actor->facing);
                select_sprite_entry(sprite, animations[direction], 0);
                sprite->flags &= ~SPRITE_ANIM_PAUSED;
            }
            if ((g_dungeon_status.active_actor) != 0) {
                return;
            }
            g_dungeon_status.activity_counts.parts.pending_action_count--;
            body->unk_8C.handler = saber_behavior_entry;
            advance_status_timers(actor);
            actor->target_tile_y = 0;
            actor->target_tile_x = 0;
            actor->pending_turn_updates = actor->pending_turn_updates - 1;
            actor->action_flags &= ACTOR_ACTION_CLEAR_PENDING_MASK;
            play_sound_if_enabled(AUDIO_FADE_CD_FAST);
        }
    }
}
