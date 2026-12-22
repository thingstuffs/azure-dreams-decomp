#include "shared/dungeon_status.h"
#include "engine/graphics/select_sprite_entry_api.h"
#include "common.h"
#include "dungeon/monster/glacier.h"
#include "shared/sprite_frame_state.h"
#include "shared/game_work.h"
#include "records/Rec_D_80082E80.h"
#include "dungeon/actor/status.h"
#include "dungeon/actor.h"
#include "dungeon/effect/screen.h"
#include "dungeon/system.h"
#include "dungeon/monster/glacier/direction_frames.h"



#include "dungeon/actor/spend_actor_mp_api.h"
#include "shared/actor_action_flags.h"


/* Advances a timed actor animation sequence and resets its action on completion. */
void advance_attack_animation(ActorRecord *action, ObjectPosition *motion, SpriteFrameState *animation, ActorRecord *actor_ptr)
{
    ActorRecord *actor;
    s32 state;
    u8 current_state;
    u16 timer;
    u32 work;
    void *call_actor;

    state = action->action_phase;
    actor = actor_ptr;
    switch (state) {
    case 0:
        if (animation->flags & SPRITE_OFFSCREEN) {
            action->action_phase = 3;
            animation->flags |= SPRITE_ANIM_DONE;
            resolve_attack_damage_and_effects(actor, animation, actor->facing, 1);
            return;
        }
        motion->velocity_z.v = 0;
        motion->velocity_y.v = 0;
        motion->velocity_x.v = 0;
        current_state = action->action_phase;
        action->action_timer = 0;
        action->action_phase = current_state + 1;
        return;
    case 1:
        timer = action->action_timer + 1;
        action->action_timer = timer;
        if (((s16)timer == 4) || (animation->flags & SPRITE_OFFSCREEN)) {
            animation->frameTable = glacier_attack_direction_frames;
            work = g_game_work.view.camera_rotation.parts.viewAngle + actor->facing + 0x100;
            work = ((s32)work >> 9) & 7;
            work += (u32)glacier_attack_direction_frames;
            select_sprite_entry(animation, *(u8 *)work, 0); /* BYTES: the offset is added to the table address by hand; indexing the table adds them in the other order. */
            play_sound_if_enabled(0x809);
            current_state = action->action_phase;
            action->action_timer = 0;
            action->action_phase = current_state + 1;
            return;
        }
        return;
    case 2:
        timer = action->action_timer + 1;
        action->action_timer = timer;
        if (((s16)timer == 4) || (animation->flags & SPRITE_OFFSCREEN)) {
            resolve_attack_damage_and_effects(actor, animation, actor->facing, 1);
            current_state = action->action_phase;
            action->action_timer = 0;
            action->action_phase = current_state + 1;
            return;
        }
        return;
    case 3:
        if (animation->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN)) {
            spend_actor_mp(actor, 0x140);
            call_actor = actor;
            action->unk_8C.handler = update_glacier_actor_behavior;
            g_dungeon_status.active_actor = 0;
            advance_status_timers(call_actor);
            actor->action_flags &= ACTOR_ACTION_CLEAR_PENDING_MASK;
        }
        return;
    default:
        return;
    }
}
