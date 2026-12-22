#include "shared/entity.h"
#include "common.h"
#include "engine/node/registration.h"
#include "shared/object_node.h"
#include "shared/sprite_frame_state.h"
#include "shared/game_work.h"
#include "shared/dungeon_status.h"
#include "shared/dungeon_moving_views.h"
#include "dungeon/system.h"
#include "dungeon/level.h"
#include "engine/node/allocation.h"
#include "dungeon/data.h"
#include "dungeon/item/begin_familiar_restoration_effects_g01015.h"
#include "dungeon/monster/u_boat.h"
#include "engine/graphics.h"
#include "shared/actor_action_flags.h"

/* Updates the actor's height offset, spawns an effect, and advances its animation phases. */
void enter_actor_aura_mode(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor) {
    void *allocation_head_address;
    ObjectNodeHeader **allocation_head;
    s16 target_offset;
    u16 next_offset;
    u16 phase_ticks;
    u16 first_delay;
    u16 second_delay;
    s32 phase;
    SpriteFrameState *effect_sprite;
    ObjectNodeHeader *effect;
    UBoatAuraEffectBody *effect_state;
    ObjectPosition *effect_position;

    phase = body->action_phase;
    switch (phase) {
    case 0:
        position->velocity_z.v = 0;
        position->velocity_y.v = 0;
        position->velocity_x.v = 0;
        target_offset = sample_terrain_surface_height(((u16) position->x.w.i), ((u16) position->y.w.i),
                                actor->ground_height - 0x20)
        - actor->ground_height;
        if (body->height_offset.parts.high < target_offset) {
            next_offset = body->height_offset.parts.high + 0xC;
            body->height_offset.parts.high = next_offset;
            if (target_offset < (s16)next_offset) {
                body->height_offset.parts.high = target_offset;
            }
        } else {
            body->height_offset.parts.high = target_offset;
        }
        if (sprite->flags & SPRITE_OFFSCREEN) {
            body->height_offset.parts.high = 0;
        }
        phase_ticks = body->action_timer + 1;
        body->action_timer = phase_ticks;
        if (((s16)phase_ticks == 1) || (sprite->flags & SPRITE_OFFSCREEN)) {
            body->tail.scratch.u_boat.aura_active = 1;
            allocation_head_address = NODE_HEADER(body);
            allocation_head = allocation_head_address;
            effect = allocate_list_node(0x12,allocation_head);
            if (effect != NULL) {
                body->tail.scratch.u_boat.effect = effect;
                effect->update_callback = D_80170CEC;
                register_node(effect, clipped_sprite_renderer_address);
                effect_state = NODE_BODY(effect);
                effect_state->duration = 5;
                effect_state->owner = body;
                effect_state->source = position;
                effect_sprite = effect->sprite;
                effect_sprite->tpage_abr = 0x40;
                effect_sprite->flags |= SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS;
                effect_position = effect->position;
                effect_position->x.w.i = ((u16) position->x.w.i);
                effect_position->y.w.i = ((u16) position->y.w.i);
                effect_position->z.w.i = actor->ground_height;
                effect_sprite = effect->sprite;
                effect_sprite->scale_y = 0xA00;
                effect_sprite->scale_x = 0xA00;
                effect_sprite->color.c.b = 0;
                effect_sprite->color.c.g = 0;
                effect_sprite->color.c.r = 0;
                effect_sprite->source = uboat_aura_sprite_data;
            }
        }
        if (body->height_offset.parts.high == 0) {
            (sprite->frameTable) = uboat_aura_start_frames;
            select_sprite_entry(sprite,
                          uboat_aura_start_frames[VIEW_DIRECTION(actor->facing)],
                          0);
            body->action_timer = 2;
            body->action_phase++;
            if (!(sprite->flags & SPRITE_OFFSCREEN)) {
                play_sound_if_enabled(0x800);
            }
        }
        if (!(sprite->flags & SPRITE_OFFSCREEN)) {
            return;
        }

    /* fallthrough */
    case 1:
        first_delay = body->action_timer - 1;
        body->action_timer = first_delay;
        if (((first_delay << 0x10) <= 0) || (sprite->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN))) {
            (sprite->frameTable) = uboat_aura_later_frames;
            select_sprite_entry(sprite,
                          uboat_aura_later_frames[VIEW_DIRECTION(actor->facing)],
                          0);
            body->action_timer = 3;
            body->action_phase++;
        }
        if (!(sprite->flags & SPRITE_OFFSCREEN)) {
            return;
        }
    /* fallthrough */
    case 2:
        second_delay = body->action_timer - 1;
        body->action_timer = second_delay;
        if (((second_delay << 0x10) <= 0) || (sprite->flags & SPRITE_OFFSCREEN)) {
            body->action_timer = 0x1E;
            body->tail.scratch.u_boat.ticks = 0;
            body->tail.scratch.u_boat.step = 0;
            body->tail.scratch.u_boat.substep = 0;
            body->tail.scratch.u_boat.mode = 0;
            body->tail.scratch.u_boat.phase = 0;
            body->action_phase++;
            body->action_state_flags &= 0xFFF7;
            sprite->depth_bias = 0;
            body->unk_8C.handler = update_actor_turn_and_action;
            g_dungeon_status.active_actor = 0;
            actor->action_flags &= ACTOR_ACTION_CLEAR_PENDING_MASK;
        }
        return;
    default:
        return;
    }
}
