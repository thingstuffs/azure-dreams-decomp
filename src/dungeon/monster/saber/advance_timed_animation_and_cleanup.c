#include "common.h"
#include "shared/actor_action_flags.h"
#include "shared/sprite_frame_state.h"
#include "shared/game_work.h"
#include "shared/dungeon_status.h"
#include "records/Rec_D_80082E80.h"
#include "shared/entity.h"
#include "dungeon/actor/status.h"
#include "dungeon/actor/spell_resource_ids_g01008.h"
#include "engine/graphics.h"
#include "dungeon/system.h"

#include "dungeon/monster/saber.h"
#include "dungeon/actor.h"
#include "dungeon/effect/screen.h"
#include "dungeon/monster/saber_action_frames.h"




/* Advances an actor's timed animation sequence and performs its final cleanup. */
void advance_timed_animation_and_cleanup(ActorRecord *sequence, ObjectPosition *motion, SpriteFrameState *sprite, ActorRecord *actor) {
    u8 state;

    state = sequence->action_phase;
    switch (state) {
    case 0:
        if (sprite->flags & SPRITE_OFFSCREEN) {
            sequence->action_phase = 4;
            sprite->flags |= SPRITE_ANIM_DONE;
            resolve_attack_damage_and_effects(actor, sprite, actor->facing, 1);
            return;
        }
        motion->velocity_z.v = 0;
        motion->velocity_y.v = 0;
        motion->velocity_x.v = 0;
        sequence->action_timer = 0;
        sequence->action_phase++;
        return;

    case 1:
        if (++sequence->action_timer == 4 ||
            (sprite->flags & SPRITE_OFFSCREEN)) {
            sprite->frameTable = saber_timed_action_direction_frames;
            select_sprite_entry(sprite,
                saber_timed_action_direction_frames[VIEW_DIRECTION(actor->facing)],
                0);
            sequence->action_timer = 0;
            sequence->action_phase++;
            return;
        }
        return;

    case 2:
        if (++sequence->action_timer == 9 ||
            (sprite->flags & SPRITE_OFFSCREEN)) {
            resolve_attack_damage_and_effects(actor, sprite, actor->facing, 1);
            sequence->action_timer = 0;
            sequence->action_phase++;
        }
        if (sequence->action_timer == 6) {
            play_sound_if_enabled(0x808);
            return;
        }
        return;

    case 3:
        if (++sequence->action_timer == 6) {
            sprite->flags |= SPRITE_ANIM_PAUSED;
        }
        if (sequence->action_timer == 15 ||
            (sprite->flags & SPRITE_OFFSCREEN)) {
            sprite->flags &= ~SPRITE_ANIM_PAUSED;
            sequence->action_timer = 0;
            sequence->action_phase++;
            return;
        }
        return;

    case 4:
        if (sprite->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN)) {
            spend_actor_mp(actor, 0x100);
            sequence->unk_8C.handler = saber_behavior_entry;
            g_dungeon_status.active_actor = 0;
            advance_status_timers(actor);
            actor->action_flags &= ACTOR_ACTION_CLEAR_PENDING_MASK;
        }
    /* fallthrough */
    default:
        return;
    }
}
