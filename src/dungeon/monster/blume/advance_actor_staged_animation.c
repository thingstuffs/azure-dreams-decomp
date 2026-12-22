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
#include "dungeon/actor/state_ids.h"





/* Advances the actor's staged animation sequence and handles completion. */
void advance_actor_staged_animation(ActorRecord *body, ObjectPosition *motion, SpriteFrameState *animation, ActorRecord *actor) {
    switch (body->action_phase) {
    case ACTOR_STAGED_ATTACK_WIND_UP:
        if (animation->flags & SPRITE_OFFSCREEN) {
            body->action_phase = ACTOR_STAGED_ATTACK_FINISH;
            animation->flags |= SPRITE_ANIM_DONE;
            resolve_attack_damage_and_effects(actor, animation, actor->facing, 1);
            return;
        }
        motion->velocity_x.v = motion->velocity_y.v = motion->velocity_z.v = 0;
        body->action_timer = 0; body->action_phase++;
        return;

    case ACTOR_STAGED_ATTACK_START:
        body->action_timer++;
        if ((s16) body->action_timer != 4 && !(animation->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN))) {
            return;
        }
        animation->frameTable = blume_strike_direction_frames;
        select_sprite_entry(animation, blume_strike_direction_frames[VIEW_DIRECTION(actor->facing)], 0);
        play_sound_if_enabled(0x808);
        body->action_timer = 0; body->action_phase++;
        return;

    case ACTOR_STAGED_ATTACK_STRIKE:
        body->action_timer++;
        if ((s16) body->action_timer != 4 && !(animation->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN))) {
            return;
        }
        resolve_attack_damage_and_effects(actor, animation, actor->facing, 1);
        body->action_timer = 0; body->action_phase++;
        return;

    case ACTOR_STAGED_ATTACK_FINISH:
        if (animation->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN)) {
            spend_actor_mp(actor, 0x100);
            body->action_callback.handler = dispatch_blume_actions;
            g_dungeon_status.active_actor = 0;
            advance_status_timers(actor);
            actor->action_flags &= ACTOR_ACTION_CLEAR_PENDING_MASK;
        }
    }
}
