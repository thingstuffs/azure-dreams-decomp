#include "dungeon/actor/status.h"
#include "dungeon/player/object.h"
#include "dungeon/actor/spell_resource_ids_g01008.h"
#include "engine/graphics.h"
#include "dungeon/system.h"

struct SpriteFrameState;
#include "common.h"
#include "dungeon/monster/cyclone.h"
#include "shared/sprite_frame_state.h"
#include "shared/game_work.h"
#include "shared/dungeon_status.h"
#include "shared/entity.h"
#include "records/Rec_D_80082E80.h"
#include "dungeon/actor.h"
#include "dungeon/effect/screen.h"
#include "sdk/libgte.h"
#include "dungeon/monster/cyclone_frames.h"
#include "shared/actor_action_flags.h"

/* Updates a timed backward-then-forward movement sequence and handles animation completion. */
void advance_cyclone_lunge_attack(ActorRecord *action, ObjectPosition *motion, SpriteFrameState *animation, ActorRecord *actor) {
    u16 timer;
    s32 state;

    state = action->action_phase;
    switch (state) {
    case 0:
        action->tail.scratch.cyclone.timer = 6;
        motion->velocity_x.v =
            -(((rcos(actor->facing) >> 4) << 13) /
              action->tail.scratch.cyclone.timer);
        motion->velocity_y.v =
            -(((rsin(actor->facing) >> 4) << 13) /
              action->tail.scratch.cyclone.timer);
        action->action_phase++;

    /* fallthrough */
    case 1:
        if (animation->flags & SPRITE_OFFSCREEN) {
            action->action_phase = 3;
            motion->velocity_x.v =
                motion->velocity_y.v =
                    motion->velocity_z.v = 0;
            animation->flags |= SPRITE_ANIM_DONE;
            resolve_attack_damage_and_effects(actor, animation, actor->facing, 1);
            return;
        }

        timer = action->tail.scratch.cyclone.timer - 1;
        action->tail.scratch.cyclone.timer = timer;
        if ((s16)timer < 0) {
            motion->velocity_x.v =
                motion->velocity_y.v =
                    motion->velocity_z.v = 0;
        }

        if (animation->flags & SPRITE_ANIM_DONE) {
            u8 *direction_anims = cyclone_attack_frames;

            animation->frameTable = direction_anims;
            select_sprite_entry(
                animation,
                direction_anims[VIEW_DIRECTION(actor->facing)],
                0);
            action->tail.scratch.cyclone.timer = 6;
            motion->velocity_x.v =
                ((rcos(actor->facing) >> 4) << 14) /
                action->tail.scratch.cyclone.timer;
            motion->velocity_y.v =
                ((rsin(actor->facing) >> 4) << 14) /
                action->tail.scratch.cyclone.timer;
            action->tail.scratch.cyclone.timer--;
            create_directional_effect(action, motion, animation);
            create_offset_directional_effect(action, motion, animation);
            play_sound_if_enabled(0x80E);
            action->action_phase++;
            action->action_timer = 0;
        }
        return;

    case 2:
        timer = action->tail.scratch.cyclone.timer - 1;
        action->tail.scratch.cyclone.timer = timer;
        if ((s16)timer < 0) {
            motion->velocity_x.v =
                motion->velocity_y.v =
                    motion->velocity_z.v = 0;
        }

        timer = action->action_timer + 1;
        action->action_timer = timer;
        if (((s16)timer == 5) || (animation->flags & SPRITE_OFFSCREEN)) {
            resolve_attack_damage_and_effects(actor, animation, actor->facing, 1);
            play_sound_if_enabled(0x808);
        }

    /* fallthrough */
    case 3:
        if (animation->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN)) {
            spend_actor_mp(actor, 0x100);
            set_record_integer_tile_center(motion, animation->tile_x, animation->tile_y);
            motion->velocity_x.v =
                motion->velocity_y.v =
                    motion->velocity_z.v = 0;
            action->unk_8C.handler = dispatch_cyclone_actions;
            g_dungeon_status.active_actor = 0;
            (actor->action_flags) &= ACTOR_ACTION_CLEAR_PENDING_MASK;
            advance_status_timers(actor);
        }
    }
}
