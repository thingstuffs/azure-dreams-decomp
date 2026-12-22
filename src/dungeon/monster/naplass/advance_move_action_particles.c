#include "engine/scene.h"
#include "engine/graphics/select_sprite_entry_api.h"
#include "dungeon/monster/action_continuations.h"
#include "shared/audio_commands.h"
#include "shared/actor_status_flags.h"
#include "common.h"
#include "dungeon/system/random.h"
#include "dungeon/monster/naplass.h"
#include "shared/sprite_frame_state.h"
#include "shared/dungeon_sprite_data.h"
#include "shared/def_table.h"
#include "shared/object_node.h"
#include "shared/record_ptrs.h"
#include "shared/slus_callbacks.h"
#include "shared/game_work.h"
#include "shared/dungeon_status.h"
#include "shared/dir_step.h"
#include "engine/cd.h"
#include "dungeon/actor/status.h"
#include "engine/node.h"
#include "engine/node/allocation.h"
#include "dungeon/player/object.h"
#include "dungeon/item.h"
#include "dungeon/actor.h"
#include "sdk/libc.h"
#include "dungeon/system.h"
#include "shared/actor_action_flags.h"
#include "dungeon/actor/state_ids.h"

/* Updates a move action, spawning particles and resetting state when it ends. */
/* Starts a targeted spell, emits batches of ten particles ahead during casting, then restores movement and
 * status. */
void advance_move_action_particles(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor)
{
    void (*particle_callback)(NaplassHomingParticleBody *, ObjectPosition *, SpriteFrameState *) = D_80173EC0;
    s32 direction_offset;
    u8 *move_slot;
    s32 phase;
    s32 is_special;
    SVECTOR origin;
    GteOffset attachment;
    s32 direction_x;
    s32 direction_y;
    SpriteSourceEntry *effect_base;
    s32 abs_x;
    s32 abs_y;
    SpriteFrameState *record;
    s32 counter;
    ObjectNodeHeader *particle;
    u16 source_x;
    u16 offset_x;
    u16 source_y;
    u16 offset_y;
    u16 source_z;
    u16 offset_z;
    s32 color;
    void *effect_value;
    NaplassHomingParticleBody *particle_fields;
    u32 heading;
    u8 *direction_x_ptr;
    is_special = 0;
    direction_x_ptr = dir_step_x;
    heading = ((u16)actor->facing);
    counter = heading >> 8;
    direction_offset = counter & 0xE;
    direction_x_ptr += direction_offset;
    direction_x = *(s16 *)direction_x_ptr;
    phase = body->action_phase;
    direction_y = dir_step_y[direction_offset >> 1];

    switch (phase) {
    case ACTOR_SPELL_CAST:
    {
        s32 move_kind;
        ActorRecord *move_object;
        s16 special_flag;

        if (actor->flags1C & ACTOR_PLAYER_SIDE) {
            switch (actor->action_flags & ACTOR_ACTION_CODE_MASK) {
            case TURN_ACTION_COMBINED_3:
                is_special = 1;
            /* fallthrough */
            case TURN_ACTION_ABILITY_3:
                move_slot = &actor->abilities[2].id;
                break;
            case TURN_ACTION_COMBINED_2:
                is_special = 1;
            /* fallthrough */
            case TURN_ACTION_ABILITY_2:
                move_slot = &actor->abilities[1].id;
                break;
            case TURN_ACTION_COMBINED_1:
                is_special = 1;
            /* fallthrough */
            case TURN_ACTION_ABILITY_1:
                move_slot = &actor->abilities[0].id;
                break;
            default:
                move_slot = 0;
            }
        } else {
            move_kind = actor->action_flags & ACTOR_ACTION_CODE_MASK;
            switch (move_kind) {
            case TURN_ACTION_ABILITY_3:
                move_slot = &actor->abilities[2].id;
                break;
            case TURN_ACTION_ABILITY_2:
                move_slot = &actor->abilities[1].id;
                break;
            case TURN_ACTION_ABILITY_1:
                move_slot = &actor->abilities[0].id;
                break;
            default:
                move_slot = 0;
            }
        }
        if (*move_slot != 0) {
            body->action_state_flags &= 0xFF7F;
            special_flag = is_special;
            if (special_flag != 0) {
                move_object = primary_actor_record;
                actor->target = move_object;
                record = NODE_HEADER(move_object)->sprite;
                actor->target_tile_x = record->tile_x;
                actor->target_tile_y = record->tile_y;
            } else if (item_action_definitions[*move_slot].kind == SPELL_AIM_TARGET) {
                move_object = actor->target;
                if (move_object != 0) {
                    record = NODE_HEADER(move_object)->sprite;
                    actor->target_tile_x = record->tile_x;
                    actor->target_tile_y = record->tile_y;
                }
            } else {
                actor->target = scan_actor_along_heading(
                    actor,
                    sprite->tile_x,
                    sprite->tile_y,
                    actor->facing,
                    0x10);
                abs_x = abs(actor->target_tile_x);
                abs_y = abs(actor->target_tile_y);
                actor->target_tile_x = abs_x;
                actor->target_tile_y = abs_y;
            }
            origin.vx = ((u16) position->x.w.i);
            origin.vy = ((u16) position->y.w.i);
            origin.vz = ((u16) position->z.w.i);
            if (create_actor_spell_effect(actor, move_slot, is_special,
                              &body->action_state_flags) == 0) {
                return;
            }
            sprite->flags &= ~SPRITE_ANIM_PAUSED;
            play_sound_if_enabled(0x703);
            body->tail.scratch.naplass.particle_ticks = -1;
            body->action_phase++;
            return;
        }

        position->velocity_x.v = position->velocity_y.v = position->velocity_z.v = 0;
        set_record_integer_tile_center(position, sprite->tile_x, sprite->tile_y);
        g_dungeon_status.active_actor = 0;
        primary_actor_record->action_data.halves.high--;
        advance_status_timers(actor);
        actor->pending_turn_updates--;
        body->action_callback.handler = naplass_action_continuation_address;
        actor->target_tile_x = actor->target_tile_y = 0;
        actor->action_flags &= ACTOR_ACTION_CLEAR_PENDING_MASK;
        return;
    }
    case ACTOR_SPELL_WAIT_CD:
        if (get_cd_command_queue_depth() != 0) {
            sprite->flags |= SPRITE_ANIM_PAUSED;
            return;
        }
        sprite->flags &= ~SPRITE_ANIM_PAUSED;
        body->action_phase++;
    /* fallthrough */
    case ACTOR_SPELL_FINISH:
        if (sprite->frame_index == 1 &&
            (sprite->flags & SPRITE_ANIM_STEPPED)) {
            body->tail.scratch.naplass.particle_ticks = 4;
        }
        if ((u32)(((u8)(sprite->frame_index)) - 1) < 2U &&
            sprite->frameTable != naplass_frame_set_1) {
            if (resolve_record_orientation_or_fallback(
                    sprite->source, sprite, &attachment.orientation, 1) == 0) {
                attachment.distance[0] = attachment.distance[1] = attachment.distance[2] = 0;
            }
            body->tail.scratch.naplass.particle_ticks--;
            if (body->tail.scratch.naplass.particle_ticks >= 0) {
                counter = 9;
                effect_base = &secondary_sprite;
                for (; counter >= 0; counter--) {
                    SpriteFrameState *particle_data;
                    particle = allocate_list_node(0x312, &scene_object_list_anchor.next);
                    if (particle != 0) {
                        s32 random_x;
                        s32 origin_x;
                        s32 particle_x;


                        register_node(particle, project_sprite_chain);
                        particle_data = particle->sprite;

                        particle->update_callback = particle_callback;

                        random_x = generate_random_value() & 0x3F;
                        origin_x = ((u16) position->x.w.i);
                        particle_x = attachment.distance[0];

                        origin_x += particle_x;
                        particle_x = direction_x << 6;
                        origin_x += particle_x;
                        origin_x += random_x;
                        particle->position->x.w.i =
                            origin_x - 0x1F;
                        particle->position->y.w.i =
                            ((u16) position->y.w.i) + attachment.distance[1] +
                            ((s32)direction_y << 6) + (generate_random_value() & 0x3F) - 0x1F;
                        particle->position->z.v =
                            position->z.v;
                        source_x = ((u16) position->x.w.i);
                        offset_x = attachment.distance[0];
                        particle_fields = NODE_BODY(particle);
                        particle_fields->target_x = source_x + offset_x;
                        source_y = ((u16) position->y.w.i);
                        offset_y = attachment.distance[1];
                        color = 0x700000;
                        particle_fields->target_y = source_y + offset_y;
                        source_z = ((u16) position->z.w.i);
                        offset_z = attachment.distance[2];
                        particle_fields->frames_left = 4;
                        particle_fields->target_z = source_z + offset_z;
                        particle_data->scale_x = particle_data->scale_y = 0x600;
                        particle_data->tpage_abr = 0x60;
                        particle_data->frame_entry = effect_base;
                        particle_data->flags |= SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS;
                        effect_value = effect_base->source;
                        color |= 0x7070;
                        particle_data->frame_index = 0;
                        particle_data->frame_ticks = 0;
                        particle_data->color.word = color;
                        particle_data->source = effect_value;
                        particle_fields->phase = 0;
                    }
                }
            }
        }
        if ((sprite->frame_index == 6 &&
             (sprite->flags & SPRITE_ANIM_STEPPED)) ||
            (sprite->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN))) {
            sprite->flags |= SPRITE_ANIM_PAUSED;
            body->action_timer = 3;
            body->action_state_flags |= 0x80;
        }
        body->action_timer--;
        if (body->action_timer <= 0) {
            body->action_timer = 0;
            sprite->flags &= ~SPRITE_ANIM_PAUSED;
        }
        if ((sprite->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN)) == 0) {
            return;
        }
        position->velocity_x.v = position->velocity_y.v = position->velocity_z.v = 0;
        set_record_integer_tile_center(position, sprite->tile_x, sprite->tile_y);
        if (sprite->frameTable != naplass_frame_set_1) {
            sprite->frameTable = naplass_frame_set_1;
            select_sprite_entry(
                sprite,
                naplass_frame_set_1[VIEW_DIRECTION(actor->facing)],
                0);
        }
        if (g_dungeon_status.active_actor != 0) {
            return;
        }
        g_dungeon_status.activity_counts.parts.pending_action_count--;
        sprite->flags &= ~SPRITE_ANIM_PAUSED;
        body->action_callback.handler = naplass_action_continuation_address;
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
