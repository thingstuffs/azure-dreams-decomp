#include "engine/scene.h"
#include "engine/graphics/select_sprite_entry_api.h"
#include "dungeon/actor.h"
#include "shared/audio_commands.h"
#include "shared/slus_callbacks.h"
#include "shared/actor_status_flags.h"
#include "common.h"
#include "dungeon/monster/ifrit.h"
#include "shared/actor_action_flags.h"
#include "shared/def_table.h"
#include "shared/object_node.h"
#include "shared/record_ptrs.h"
#include "shared/game_work.h"
#include "shared/dungeon_status.h"
#include "shared/entity.h"
#include "engine/cd.h"
#include "dungeon/actor/status.h"
#include "engine/node.h"
#include "engine/node/allocation.h"
#include "dungeon/player/object.h"
#include "dungeon/effect/particle.h"
#include "sdk/libc.h"

#include "dungeon/item.h"
#include "dungeon/system.h"

#include "shared/dungeon_floor.h"
#include "shared/gpu_packets.h"

/* Updates actor action states, movement, and impact effects. */
/* Starts a targeted spell with two rows of effects, emits impact particles at the sprite attachment, then
 * restores idle. */
void advance_item_use_with_impact_effect(ActorRecord *body, ObjectPosition *motion, SpriteFrameState *sprite, ActorRecord *actor)
{
    u16 pos[3];
    SVECTOR delta;
    s32 state;
    u32 anim_id;
    u32 action_kind;
    u32 dispatch_index;
    s16 special_mode;
    s32 special_test;
    s32 particle_count;
    s32 current_state;
    u8 *anim;
    u16 timer;
    ObjectNodeHeader *effect;
    ActorImpactEffectBody *effect_state;
    struct SpriteFrameState *target_sprite;
    void (*callback)(ActorImpactEffectBody *, ObjectPosition *, SpriteFrameState *);
    ActorRecord *player_state;
    ActorRecord *special_target;
    s32 offset_x;
    s32 abs_x;
    s32 abs_y;
    s32 offset_y;
    s32 flags;

    special_mode = 0;
    state = body->action_phase;
    switch (state) {
    case 0:
        if (actor->flags1C & ACTOR_PLAYER_SIDE) {
            action_kind = actor->action_flags & ACTOR_ACTION_CODE_MASK;
            dispatch_index = action_kind - 1;
            switch (dispatch_index) {
            case 6:
                special_mode = 1;
            /* fallthrough */
            case 2:
                anim = &actor->abilities[2].id;
                break;
            case 5:
                special_mode = 1;
            /* fallthrough */
            case 1:
                anim = &actor->abilities[1].id;
                break;
            case 4:
                special_mode = 1;
            /* fallthrough */
            case 0:
                anim = &actor->abilities[0].id;
                break;
            default:
                anim = 0;
                break;
            }
        } else {
            switch (actor->action_flags & ACTOR_ACTION_CODE_MASK) {
            case 3:
                anim = &actor->abilities[2].id;
                break;
            case 2:
                anim = &actor->abilities[1].id;
                break;
            case 1:
                anim = &actor->abilities[0].id;
                break;
            default:
                anim = 0;
                break;
            }
        }
        if (*anim != 0) {
            body->action_state_flags &= 0xFF7F;
            special_test = special_mode;
            if (special_test != 0) {
                special_target = primary_actor_record;
                actor->target = special_target;
                target_sprite = NODE_HEADER(special_target)->sprite;
                actor->target_tile_x = target_sprite->tile_x;
                actor->target_tile_y = target_sprite->tile_y;
            } else {
                anim_id = *anim;
                if (item_action_definitions[anim_id].kind == 2) {
                    if (actor->target != 0) {
                        target_sprite = NODE_HEADER(actor->target)->sprite;
                        actor->target_tile_x = target_sprite->tile_x;
                        actor->target_tile_y = target_sprite->tile_y;
                    }
                } else {
                    actor->target = scan_actor_along_heading(
                        actor, sprite->tile_x, sprite->tile_y,
                        actor->facing, 0x10);
                    abs_x = abs(actor->target_tile_x);
                    abs_y = abs(actor->target_tile_y);
                    actor->target_tile_x = abs_x;
                    actor->target_tile_y = abs_y;
                }
            }

            pos[0] = ((u16)motion->x.w.i);
            pos[1] = ((u16)motion->y.w.i);
            pos[2] = ((u16)motion->z.w.i);
            if (create_actor_spell_effect(actor, anim, special_mode, &body->action_state_flags) != 0) {
                sprite->flags &= ~SPRITE_ANIM_PAUSED;
                play_sound_if_enabled(0x703);
                create_two_row_object_group(pos, (s16)((*anim - 1) % 3));
                current_state = body->action_phase;
                body->action_timer = 30000;
                body->action_phase = current_state + 1;
                return;
            }
            return;
        } else {
            motion->velocity_z.v = 0;
            motion->velocity_y.v = 0;
            motion->velocity_x.v = 0;
            set_record_integer_tile_center(motion, sprite->tile_x, sprite->tile_y);
            player_state = primary_actor_record;
            g_dungeon_status.active_actor = 0;
            player_state->unk_A4.halves.high--;
            advance_status_timers(actor);
            actor->pending_turn_updates--;
            body->unk_8C.address = ifrit_action_resume_address;
            actor->target_tile_y = 0;
            actor->target_tile_x = 0;
            actor->action_flags &= ACTOR_ACTION_CLEAR_PENDING_MASK;
            return;
        }
    case 1:
        if (get_cd_command_queue_depth() != 0) {
            sprite->flags |= SPRITE_ANIM_PAUSED;
            return;
        }
        sprite->flags &= ~SPRITE_ANIM_PAUSED;
        body->action_phase++;
    /* fallthrough */
    case 2:
        if (resolve_record_orientation_or_fallback(sprite->source, sprite, &delta, 0) == 0) {
            delta.vx = delta.vy = delta.vz = 0;
        }
        if ((sprite->frame_index == 3 && (sprite->flags & SPRITE_ANIM_STEPPED)) ||
            (sprite->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN))) {
            sprite->flags |= SPRITE_ANIM_PAUSED;
            body->action_timer = 6;
            body->action_state_flags |= 0x80;
            if (!(sprite->flags & SPRITE_OFFSCREEN)) {
                flags = body->action_state_flags;
                body->action_state_flags = flags | 0x8000;
                effect = allocate_list_node(0x112, &scene_object_list_anchor.next);
                if (effect != 0) {
                    register_node(effect, project_sprite_chain);
                    effect_state = NODE_BODY(effect);
                    effect->update_callback = tick_object_motion_and_expire;
                    effect->position->x.w.i =
                        ((u16)motion->x.w.i) + delta.vx;
                    effect->position->y.w.i =
                        ((u16)motion->y.w.i) + delta.vy;
                    effect->position->z.w.i =
                        ((u16)motion->z.w.i) + delta.vz;
                    effect_state->color_step = 0;
                    effect_state->lifetime = 4;
                    target_sprite = effect->sprite;
                    target_sprite->animation_resource = sprite->animation_resource;
                    target_sprite->scale_y = 0x1000;
                    target_sprite->scale_x = 0x1000;
                    target_sprite->flags = sprite->flags;
                    target_sprite->clut = sprite->clut;
                    target_sprite->color.word = sprite->color.word;
                    select_sprite_entry(target_sprite, 0x2D, 0);
                }
            }
        }

        timer = body->action_timer - 1;
        body->action_timer = timer;
        if ((s32)(timer << 16) <= 0) {
            body->action_state_flags &= 0x7FFF;
            sprite->flags &= ~SPRITE_ANIM_PAUSED;
        }

        if (body->action_state_flags & 0x8000) {
            particle_count = 7;
            callback = tick_object_motion_and_expire;
            do {
                effect = allocate_list_node(0x112, &scene_object_list_anchor.next);
                if (effect != 0) {
                    register_node(effect, project_sprite_chain);
                    effect->update_callback = callback;
                    effect->position->x.w.i =
                        ((u16)motion->x.w.i) + delta.vx + (rand() & 0xF) - 8;
                    effect->position->y.w.i =
                        ((u16)motion->y.w.i) + delta.vy + (rand() & 0xF) - 8;
                    effect->position->z.w.i =
                        ((u16)motion->z.w.i) + delta.vz + (rand() & 0xF) - 8;
                    effect->position->velocity_x.v =
                        ((rand() & 0xFF) - 0x80) << 11;
                    effect->position->velocity_y.v =
                        ((rand() & 0xFF) - 0x80) << 11;
                    effect->position->velocity_z.v =
                        -(rand() & 0xFF) << 12;
                    effect_state = NODE_BODY(effect);
                    effect_state->color_step = 0;
                    effect_state->lifetime = 7;
                    target_sprite = effect->sprite;
                    target_sprite->animation_resource = sprite->animation_resource;
                    target_sprite->scale_y = 0x1000;
                    target_sprite->scale_x = 0x1000;
                    target_sprite->flags = sprite->flags;
                    target_sprite->clut = sprite->clut - 0x80;
                    target_sprite->tpage_abr = 0x60;
                    target_sprite->color.word = 0x00808080;
                    target_sprite->flags |= SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS;
                    select_sprite_entry(target_sprite, 0x2F, 0);
                }
                particle_count--;
            } while (particle_count >= 0);
        }

        if (sprite->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN)) {
            sprite->flags &= ~SPRITE_ANIM_PAUSED;
            sprite->frameTable = ifrit_item_use_direction_frames;
            select_sprite_entry(
                sprite,
                ifrit_item_use_direction_frames[VIEW_DIRECTION(actor->facing)],
                0);
            body->action_phase = body->action_phase + 1;
            return;
        }
        return;
    case 3:
        if (!(sprite->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN))) {
            return;
        }
        motion->velocity_z.v = 0;
        motion->velocity_y.v = 0;
        motion->velocity_x.v = 0;
        set_record_integer_tile_center(motion, sprite->tile_x, sprite->tile_y);
        if (sprite->frameTable != ifrit_direction_frames) {
            sprite->frameTable = ifrit_direction_frames;
            select_sprite_entry(
                sprite,
                ifrit_direction_frames[VIEW_DIRECTION(actor->facing)],
                0);
        }
        if ((g_dungeon_status.active_actor) == 0) {
            g_dungeon_status.activity_counts.parts.pending_action_count--;
            sprite->flags &= ~SPRITE_ANIM_PAUSED;
            body->unk_8C.address = ifrit_action_resume_address;
            advance_status_timers(actor);
            if (actor->pending_turn_updates > 0) {
                actor->pending_turn_updates--;
            }
            actor->target_tile_y = 0;
            actor->target_tile_x = 0;
            actor->action_flags &= ACTOR_ACTION_CLEAR_PENDING_MASK;
            play_sound_if_enabled(AUDIO_FADE_CD_FAST);
        }

        return;
    default:
        return;
    }
}
