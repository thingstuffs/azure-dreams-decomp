#include "dungeon/monster/kewne.h"
#include "common.h"
#include "shared/object_node.h"
#include "dungeon/monster/kewne_uncached.h"
#include "shared/actor_action_flags.h"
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

/* Updates the actor's staged movement, height, and directional animation. */
void update_staged_movement_height_and_animation(ActorRecord *body, ObjectPosition *motion, SpriteFrameState *sprite, ActorRecord *actor)
{
    u32 direction_offset;

    switch (body->action_phase) {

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
        motion->velocity_x.v -=
            (s32)dir_step_x[direction_offset >> 1] << 16;
        motion->velocity_y.v -=
            (s32)dir_step_y[direction_offset >> 1] << 16;
        if (sprite->flags & SPRITE_ANIM_DONE) {
            sprite->frameTable = kewne_uncached_ellipse_attack_rise_direction_frames;
            select_sprite_entry(
                sprite,
                kewne_uncached_ellipse_attack_rise_direction_frames[VIEW_DIRECTION(actor->facing)],
                0);
            body->action_phase++;
        }

    /* fallthrough */
    case 2:
        body->action_work.parts.high += 0x10;
        if ((s16)body->action_work.parts.high >= 0x31) {
            body->action_work.parts.high = 0x30;
            motion->velocity_x.v = motion->velocity_y.v = 0;
        }
        if (!(sprite->flags & SPRITE_ANIM_DONE)) {
            return;
        }
        motion->velocity_x.v = motion->velocity_y.v = motion->velocity_z.v = 0;
        if (body->action_work.parts.high < 0x30) {
            return;
        }

        body->action_timer = 0;
        if (body->action_phase == 0) {
            return;
        }
        play_sound_if_enabled(0x808);
        body->action_phase++;
        create_parent_attached_effect(NODE_HEADER(body), &actor->facing,
                      &body->action_phase);
        return;

    case 3:
    {
        short *direction_x = dir_step_x;
        short *direction_y = dir_step_y;

        motion->velocity_x.v +=
            (s32)direction_x[(actor->facing >> 9) & 7] << 17;

        motion->velocity_y.v +=
            (s32)direction_y[(actor->facing >> 9) & 7] << 17;

        body->action_work.height -= (s32)(body->action_timer) << 17;
        body->action_timer++;
        if ((s16)body->action_timer < 9) {
            return;
        }

        resolve_attack_damage_and_effects(actor, sprite, actor->facing, 1);
        sprite->frameTable = kewne_uncached_ellipse_attack_strike_direction_frames;
        select_sprite_entry(
            sprite,
            kewne_uncached_ellipse_attack_strike_direction_frames[VIEW_DIRECTION(actor->facing)],
            0);

        motion->velocity_x.v =
            -direction_x[(actor->facing >> 9) & 7] << 20;

        motion->velocity_y.v =
            -direction_y[(actor->facing >> 9) & 7] << 20;
        body->tail.scratch.kewne_uncached.velocity_step_x = motion->velocity_x.v / 6;
        body->tail.scratch.kewne_uncached.velocity_step_y = motion->velocity_y.v / 6;
        body->action_timer = 0;
        body->action_phase++;
        return;
    }

    case 4:
        motion->velocity_x.v -= body->tail.scratch.kewne_uncached.velocity_step_x;
        motion->velocity_y.v -= body->tail.scratch.kewne_uncached.velocity_step_y;
        body->action_work.height =
            rsin(body->action_timer * 146) * 160 + 0x100000;

    /* fallthrough */
    case 5:
        body->action_timer++;
        if ((s16)body->action_timer < 7 && !(sprite->flags & SPRITE_OFFSCREEN)) {
            return;
        }
        motion->velocity_x.v = motion->velocity_y.v = motion->velocity_z.v = 0;
        set_record_integer_tile_center(motion, sprite->tile_x, sprite->tile_y);
        spend_actor_mp(actor, 0x100);
        body->action_callback.handler = dispatch_kewne_uncached_actions;
        g_dungeon_status.active_actor = 0;
        advance_status_timers(actor);
        actor->action_flags &= ACTOR_ACTION_CLEAR_PENDING_MASK;
        break;
    default:
        return;
    }
}
