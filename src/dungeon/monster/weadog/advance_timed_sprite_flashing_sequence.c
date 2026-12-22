#include "dungeon/monster/weadog_frames.h"
#include "common.h"
#include "shared/actor_action_flags.h"
#include "shared/sprite_frame_state.h"
#include "shared/game_work.h"
#include "shared/dungeon_status.h"
#include "records/Rec_D_80082E80.h"
#include "shared/entity.h"
#include "shared/position_views.h"
#include "dungeon/actor/status.h"
#include "dungeon/actor/spell_resource_ids_g01008.h"
#include "engine/graphics.h"
#include "dungeon/system.h"
#include "dungeon/actor.h"
#include "dungeon/effect/screen.h"
#include "dungeon/monster/weadog.h"


/* Advance a timed sprite flashing sequence and clean up the actor when it finishes. */
/* Times Weadog's attack animation and damage around sprite pauses, then spends MP and restores the action
 * callback. */
void advance_timed_sprite_flashing_sequence(ActorRecord *action, ObjectPosition *motion, SpriteFrameState *sprite, ActorRecord *actor) {
    u8 state;
    ActorRecord *call_actor;
    SpriteFrameState *call_sprite;

    state = action->action_phase;
    switch (state) {
    default:
        return;

    case 0:
    {
        call_actor = actor;
        if (sprite->flags & SPRITE_OFFSCREEN) {
            action->action_phase = 4;
            call_sprite = sprite;
            call_sprite->flags |= SPRITE_ANIM_DONE;
            resolve_attack_damage_and_effects(call_actor, call_sprite, call_actor->facing, 1);
            return;
        }
        motion->velocity_z.v = 0;
        motion->velocity_y.v = 0;
        motion->velocity_x.v = 0;
        sprite->frameTable = weadog_frame_set_2;
        select_sprite_entry(sprite,
            weadog_frame_set_2[VIEW_DIRECTION(actor->facing)],
            0);
        action->action_timer = 0;
        action->action_phase++;
        return;
    }

    case 1:
        if (++action->action_timer == 5) {
            action->action_timer = 0;
            action->action_phase++;
            sprite->flags |= SPRITE_ANIM_PAUSED;
            return;
        }
        return;

    case 2:
        if (++action->action_timer == 6 ||
            (sprite->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN))) {
            action->action_timer = 0;
            action->action_phase++;
            sprite->flags &= ~SPRITE_ANIM_PAUSED;
            play_sound_if_enabled(0x804);
            return;
        }
        return;

    case 3:
        if (++action->action_timer == 5 ||
            (sprite->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN))) {
            sprite->flags |= SPRITE_ANIM_PAUSED;
        }
        if (action->action_timer == 12 ||
            (sprite->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN))) {
            action->action_timer = 0;
            action->action_phase++;
            sprite->flags &= ~SPRITE_ANIM_PAUSED;
        }
        call_actor = actor;
        if (action->action_timer == 1 ||
            (sprite->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN))) {
            call_sprite = sprite;
            resolve_attack_damage_and_effects(call_actor, call_sprite, call_actor->facing, 1);
            return;
        }
        return;

    case 4:
        if (sprite->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN)) {
            spend_actor_mp(actor, 0x100);
            action->unk_8C.handler = weadog_action_resume_address;
            g_dungeon_status.active_actor = 0;
            advance_status_timers(actor);
            actor->action_flags &= ACTOR_ACTION_CLEAR_PENDING_MASK;
        }
    }
}
