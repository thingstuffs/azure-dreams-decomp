#include "common.h"
#include "dungeon/monster/action_continuations.h"
#include "shared/record_ptrs.h"
#include "shared/sprite_frame_state.h"
#include "shared/game_work.h"
#include "shared/dungeon_status.h"
#include "dungeon/actor/status.h"
#include "dungeon/player/object.h"
#include "dungeon/actor/spell_resource_ids_g01008.h"
#include "engine/graphics.h"
#include "dungeon/system.h"
#include "dungeon/actor.h"
#include "dungeon/effect/screen.h"
#include "dungeon/monster/dreamin.h"
#include "shared/actor_action_flags.h"
#include "dungeon/actor/state_ids.h"


/* Advances an actor action through animation setup, a delay, and completion. */
void complete_dreamin_attack_animation(ActorRecord *body, ObjectPosition *motion, SpriteFrameState *sprite, ActorRecord *actor)
{
    switch (body->action_phase) {
    case ACTOR_QUICK_ATTACK_WIND_UP:
        if (sprite->flags & SPRITE_OFFSCREEN) {
            body->action_phase = ACTOR_QUICK_ATTACK_FINISH;
            sprite->flags |= SPRITE_ANIM_DONE;
            resolve_attack_damage_and_effects(actor, sprite, actor->facing, 1);
            return;
        }

        motion->velocity_x.v = motion->velocity_y.v = motion->velocity_z.v = 0;
        sprite->frameTable = dreamin_attack_direction_frames;
        select_sprite_entry(sprite,
            dreamin_attack_direction_frames[VIEW_DIRECTION(actor->facing)],
            0);
        body->action_timer = 0; body->action_phase++;
        return;

    case ACTOR_QUICK_ATTACK_STRIKE:
        body->action_timer++;
        if (body->action_timer != 10) {
            return;
        }
        play_sound_if_enabled(0x808);
        resolve_attack_damage_and_effects(actor, sprite, actor->facing, 1);
        body->action_phase++;
        return;

    case ACTOR_QUICK_ATTACK_FINISH:
        if (!(sprite->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN))) {
            return;
        }
        set_record_integer_tile_center(motion, sprite->tile_x, sprite->tile_y);
        spend_actor_mp(actor, MP_POINTS(1));
        body->action_callback.handler = dreamin_action_continuation_address;
        g_dungeon_status.active_actor = 0;
        advance_status_timers(actor);
        if (actor->pending_turn_updates == 0) {
            actor->action_flags &= ACTOR_ACTION_CLEAR_PENDING_MASK;
        } else {
            actor_update_node_cursor = NODE_HEADER(actor);
        }

        return;
    }
}
