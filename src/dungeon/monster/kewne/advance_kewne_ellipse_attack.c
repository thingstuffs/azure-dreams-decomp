#include "common.h"
#include "shared/object_node.h"
#include "dungeon/monster/kewne.h"
#include "shared/sprite_frame_state.h"
#include "shared/game_work.h"
#include "shared/dungeon_status.h"
#include "shared/dir_step.h"
#include "records/Rec_D_80082E80.h"
#include "shared/entity.h"
#include "dungeon/actor/status.h"
#include "dungeon/player/object.h"
#include "dungeon/actor/spell_resource_ids_g01008.h"
#include "engine/graphics.h"
#include "dungeon/system.h"
#include "dungeon/actor.h"
#include "dungeon/effect/screen.h"
#include "sdk/libgte.h"
#include "shared/actor_action_flags.h"




/* Updates the actor's staged movement, animation, and return to idle. */
void advance_kewne_ellipse_attack(ActorRecord *body, ObjectPosition *movement, SpriteFrameState *sprite, ActorRecord *actor)
{
    u8 state;
    u32 direction_offset;
    u16 height;
    u16 timer_2;

    state = body->action_phase;
    switch (state) {
    case 0:
        if (!(sprite->flags & SPRITE_OFFSCREEN)) {
            play_sound_if_enabled(0x80E);
        }
        body->action_phase++;

    /* fallthrough */
    case 1:
        if (sprite->flags & SPRITE_OFFSCREEN) {
            body->action_timer = 0x100;
            body->action_phase = 5;
            resolve_attack_damage_and_effects(actor, sprite, actor->facing, 1);
            return;
        }

        sprite->frame_ticks -= 2;
        direction_offset = (actor->facing >> 8) & 0xE;
        movement->velocity_x.v -=
            (s32)dir_step_x[direction_offset >> 1] << 16;
        movement->velocity_y.v -=
            (s32)dir_step_y[direction_offset >> 1] << 16;
        if (sprite->flags & SPRITE_ANIM_DONE) {
            sprite->frameTable = kewne_ellipse_attack_rise_direction_frames;
            select_sprite_entry(
                sprite,
                kewne_ellipse_attack_rise_direction_frames[VIEW_DIRECTION(actor->facing)],
                0);
            body->action_phase++;
        }

    /* fallthrough */
    case 2:
        height = body->unk_A0.parts.high + 0x10;

        body->unk_A0.parts.high = height;
        if ((s16)height >= 0x31) {
            body->unk_A0.parts.high = 0x30;
            movement->velocity_y.v = 0;
            movement->velocity_x.v = 0;
        }
        if (!(sprite->flags & SPRITE_ANIM_DONE)) {
            return;
        }
        movement->velocity_z.v = 0;
        movement->velocity_y.v = 0;
        movement->velocity_x.v = 0;
        if (body->unk_A0.parts.high < 0x30) {
            return;
        }

        body->action_timer = 0;
        if (body->action_phase == 0) {
            return;
        }
        play_sound_if_enabled(0x808);
        body->action_phase++;
        create_ellipse_ring_effect(NODE_HEADER(body), &actor->facing,
                      &body->action_phase);
        return;

    case 3:
    {
        short *direction_x = dir_step_x;
        short *direction_y = dir_step_y;
        u16 timer;

        movement->velocity_x.v +=
            (s32)direction_x[(actor->facing >> 9) & 7] << 17;

        movement->velocity_y.v +=
            (s32)direction_y[(actor->facing >> 9) & 7] << 17;

        body->unk_A0.value -= (s32)body->action_timer << 17;
        timer = body->action_timer + 1;
        body->action_timer = timer;
        if ((s16)timer < 9) {
            return;
        }

        resolve_attack_damage_and_effects(actor, sprite, actor->facing, 1);
        sprite->frameTable = kewne_ellipse_attack_strike_direction_frames;
        select_sprite_entry(
            sprite,
            kewne_ellipse_attack_strike_direction_frames[VIEW_DIRECTION(actor->facing)],
            0);

        movement->velocity_x.v =
            -direction_x[(actor->facing >> 9) & 7] << 20;

        movement->velocity_y.v =
            -direction_y[(actor->facing >> 9) & 7] << 20;
        body->tail.scratch.kewne.velocity_step_x = movement->velocity_x.v / 6;
        body->tail.scratch.kewne.velocity_step_y = movement->velocity_y.v / 6;
        body->action_timer = 0;
        body->action_phase++;
        return;
    }

    case 4:
        movement->velocity_x.v -= body->tail.scratch.kewne.velocity_step_x;
        movement->velocity_y.v -= body->tail.scratch.kewne.velocity_step_y;
        body->unk_A0.value =
            rsin(body->action_timer * 146) * 160 + 0x100000;

    /* fallthrough */
    case 5:
        timer_2 = body->action_timer + 1;

        body->action_timer = timer_2;
        if ((s16)timer_2 < 7 && !(sprite->flags & SPRITE_OFFSCREEN)) {
            return;
        }
        movement->velocity_z.v = 0;
        movement->velocity_y.v = 0;
        movement->velocity_x.v = 0;
        set_record_integer_tile_center(movement, sprite->tile_x, sprite->tile_y);
        spend_actor_mp(actor, 0x100);
        body->unk_8C.handler = kewne_action_resume_address;
        g_dungeon_status.active_actor = 0;
        actor->action_flags &= ACTOR_ACTION_CLEAR_PENDING_MASK;
        body->action_state_flags &= 0xFFF7;
        advance_status_timers(actor);
    }
}
