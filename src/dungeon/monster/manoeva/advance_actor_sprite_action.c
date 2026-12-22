#include "common.h"
#include "dungeon/monster/manoeva/direction_frames.h"
#include "dungeon/monster/manoeva.h"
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


#include "dungeon/monster/manoeva/action_sprite_effect.h"
#include "shared/actor_action_flags.h"
#include "dungeon/actor/state_ids.h"


/* Advances an actor's animation sequence and handles its completion. */
void advance_actor_sprite_action(ActorRecord *body, ObjectPosition *motion, SpriteFrameState *sprite, ActorRecord *actor) {
    u16 sprite_flags;
    s32 state;

    state = body->action_phase;
    switch (state) {
    case ACTOR_ATTACK_STEP_ON:
        body->action_state_flags |= 1;
        body->action_phase++;
                        /* fall through */
    case ACTOR_ATTACK_WIND_UP:
        sprite_flags = sprite->flags;
        if (sprite_flags & SPRITE_OFFSCREEN) {
            body->action_phase = ACTOR_ATTACK_FINISH;
            sprite->flags |= SPRITE_ANIM_DONE;
            resolve_attack_damage_and_effects(actor, sprite, actor->facing, 1);
            return;
        }

        if (sprite_flags & SPRITE_ANIM_DONE) {
            motion->velocity_x.v =
                motion->velocity_y.v =
                motion->velocity_z.v = 0;
            sprite->frameTable = manoeva_stopped_action_frames;
            select_sprite_entry(sprite,
                manoeva_stopped_action_frames[VIEW_DIRECTION(actor->facing)],
                0);
            create_action_sprite_effect(NODE_HEADER(body));
            body->action_timer = 0;
            body->action_phase++;
            play_sound_if_enabled(0x804);
            return;
        }
        break;
    case ACTOR_ATTACK_STRIKE:
        body->action_timer++;

        if ((s16)body->action_timer == state ||
            (sprite->flags & SPRITE_OFFSCREEN)) {
            resolve_attack_damage_and_effects(actor, sprite, actor->facing, 1);
        }

        if (sprite->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN)) {
            sprite->frameTable = manoeva_frame_set_2;
            select_sprite_entry(sprite,
                manoeva_frame_set_2[VIEW_DIRECTION(actor->facing)],
                0);
            body->action_phase++;
            body->action_state_flags &= 0xFFFE;
            return;
        }
        break;
    case ACTOR_ATTACK_FINISH:
        if (sprite->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN)) {
            spend_actor_mp(actor, 0x100);
            body->action_callback.handler = manoeva_action_resume_address;
            g_dungeon_status.active_actor = 0;
            actor->action_flags &= ACTOR_ACTION_CLEAR_PENDING_MASK;
            advance_status_timers(actor);
        }
    }
}
