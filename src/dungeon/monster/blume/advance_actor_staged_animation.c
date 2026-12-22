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
#include "dungeon/actor.h"
#include "dungeon/effect/screen.h"
#include "dungeon/monster/blume.h"





/* Advances the actor's staged animation sequence and handles completion. */
void advance_actor_staged_animation(ActorRecord *action_data, ObjectPosition *motion, SpriteFrameState *animation, ActorRecord *actor) {
    ActorRecord *action;
    u16 phase_value;
    u16 elapsed_ticks;
    s32 phase;
    action = action_data;

    phase = action->action_phase;
    switch (phase) {
    case 0:
        if (animation->flags & SPRITE_OFFSCREEN) {
            action->action_phase = 3U;
            animation->flags = (u16) (animation->flags | SPRITE_ANIM_DONE);
            resolve_attack_damage_and_effects(actor, animation, actor->facing, 1);
            return;
        }
        motion->velocity_z.v = 0;
        motion->velocity_y.v = 0;
        motion->velocity_x.v = 0;
        phase_value = action->action_phase;
        action->action_timer = 0U;
        action->action_phase = (u8) (phase_value + 1);
        return;

    case 1:
        elapsed_ticks = action->action_timer + 1;
        action->action_timer = elapsed_ticks;
        if ((s16) elapsed_ticks != 4 && !(animation->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN))) {
            return;
        }
        animation->frameTable = blume_strike_direction_frames;
        select_sprite_entry(animation, blume_strike_direction_frames[VIEW_DIRECTION(actor->facing)], 0);
        play_sound_if_enabled(0x808);
        phase_value = action->action_phase;
        action->action_timer = 0U;
        action->action_phase = (u8) (phase_value + 1);
        return;

    case 2:
        phase_value = action->action_timer + 1;
        action->action_timer = phase_value;
        if ((s16) phase_value != 4 && !(animation->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN))) {
            return;
        }
        resolve_attack_damage_and_effects(actor, animation, actor->facing, 1);
        phase_value = action->action_phase;
        action->action_timer = 0U;
        action->action_phase = (u8) (phase_value + 1);
        return;

    case 3:
        if (animation->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN)) {
            spend_actor_mp(actor, 0x100);
            action->unk_8C.handler = dispatch_blume_actions;
            g_dungeon_status.active_actor = 0;
            advance_status_timers(actor);
            actor->action_flags = (u16) (actor->action_flags & ACTOR_ACTION_CLEAR_PENDING_MASK);
        }
    }
}
