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
void update_staged_movement_height_and_animation(ActorRecord *motion, ObjectPosition *velocity, SpriteFrameState *sprite, ActorRecord *actor)
{
    u8 state;
    u32 direction_offset;
    u16 height;
    u16 frame_2;

    state = motion->action_phase;
    switch (state) {

    case 0:
        if (!(sprite->flags & SPRITE_OFFSCREEN)) {
            play_sound_if_enabled(0x80E);
        }
        motion->action_phase++;

    /* fallthrough */
    case 1:
        if (sprite->flags & SPRITE_OFFSCREEN) {
            motion->action_timer = 0x100;
            motion->action_phase = 5;
            resolve_attack_damage_and_effects(actor, sprite, actor->facing, 1);
            return;
        }

        sprite->frame_ticks -= 2;
        direction_offset = (actor->facing >> 8) & 0xE;
        velocity->velocity_x.v -=
            (s32)dir_step_x[direction_offset >> 1] << 16;
        velocity->velocity_y.v -=
            (s32)dir_step_y[direction_offset >> 1] << 16;
        if (sprite->flags & SPRITE_ANIM_DONE) {
            sprite->frameTable = kewne_uncached_ellipse_attack_rise_direction_frames;
            select_sprite_entry(
                sprite,
                kewne_uncached_ellipse_attack_rise_direction_frames[VIEW_DIRECTION(actor->facing)],
                0);
            motion->action_phase++;
        }

    /* fallthrough */
    case 2:
        height = motion->unk_A0.parts.high + 0x10;

        motion->unk_A0.parts.high = height;
        if ((s16)height >= 0x31) {
            motion->unk_A0.parts.high = 0x30;
            velocity->velocity_y.v = 0;
            velocity->velocity_x.v = 0;
        }
        if (!(sprite->flags & SPRITE_ANIM_DONE)) {
            return;
        }
        velocity->velocity_z.v = 0;
        velocity->velocity_y.v = 0;
        velocity->velocity_x.v = 0;
        if (motion->unk_A0.parts.high < 0x30) {
            return;
        }

        motion->action_timer = 0;
        if (motion->action_phase == 0) {
            return;
        }
        play_sound_if_enabled(0x808);
        motion->action_phase++;
        create_parent_attached_effect(NODE_HEADER(motion), &actor->facing,
                      &motion->action_phase);
        return;

    case 3:
    {
        short *direction_x = dir_step_x;
        short *direction_y = dir_step_y;
        u16 frame;

        velocity->velocity_x.v +=
            (s32)direction_x[(actor->facing >> 9) & 7] << 17;

        velocity->velocity_y.v +=
            (s32)direction_y[(actor->facing >> 9) & 7] << 17;

        motion->unk_A0.value -= (s32)(motion->action_timer) << 17;
        frame = motion->action_timer + 1;
        motion->action_timer = frame;
        if ((s16)frame < 9) {
            return;
        }

        resolve_attack_damage_and_effects(actor, sprite, actor->facing, 1);
        sprite->frameTable = kewne_uncached_ellipse_attack_strike_direction_frames;
        select_sprite_entry(
            sprite,
            kewne_uncached_ellipse_attack_strike_direction_frames[VIEW_DIRECTION(actor->facing)],
            0);

        velocity->velocity_x.v =
            -direction_x[(actor->facing >> 9) & 7] << 20;

        velocity->velocity_y.v =
            -direction_y[(actor->facing >> 9) & 7] << 20;
        motion->tail.scratch.kewne_uncached.velocity_step_x = velocity->velocity_x.v / 6;
        motion->tail.scratch.kewne_uncached.velocity_step_y = velocity->velocity_y.v / 6;
        motion->action_timer = 0;
        motion->action_phase++;
        return;
    }

    case 4:
        velocity->velocity_x.v -= motion->tail.scratch.kewne_uncached.velocity_step_x;
        velocity->velocity_y.v -= motion->tail.scratch.kewne_uncached.velocity_step_y;
        motion->unk_A0.value =
            rsin((motion->action_timer) * 146) * 160 + 0x100000;

    /* fallthrough */
    case 5:
        frame_2 = motion->action_timer + 1;

        motion->action_timer = frame_2;
        if ((s16)frame_2 < 7 && !(sprite->flags & SPRITE_OFFSCREEN)) {
            return;
        }
        velocity->velocity_z.v = 0;
        velocity->velocity_y.v = 0;
        velocity->velocity_x.v = 0;
        set_record_integer_tile_center(velocity, sprite->tile_x, sprite->tile_y);
        spend_actor_mp(actor, 0x100);
        motion->unk_8C.handler = dispatch_kewne_uncached_actions;
        g_dungeon_status.active_actor = 0;
        advance_status_timers(actor);
        actor->action_flags &= ACTOR_ACTION_CLEAR_PENDING_MASK;
        break;
    default:
        return;
    }
}
