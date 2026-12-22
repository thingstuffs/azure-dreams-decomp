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


/* Advances an actor action through animation setup, a delay, and completion. */
void complete_dreamin_attack_animation(ActorRecord *body, ObjectPosition *motion, SpriteFrameState *sprite, ActorRecord *actor)
{
    s32 phase;
    s32 loaded_phase;
    u16 delay_ticks;

    phase = body->action_phase;
    switch (phase) {
    case 0:
        if (sprite->flags & SPRITE_OFFSCREEN) {
            body->action_phase = 2;
            sprite->flags |= SPRITE_ANIM_DONE;
            resolve_attack_damage_and_effects(actor, sprite, actor->facing, 1);
            return;
        }

        motion->velocity_z.v = 0;
        motion->velocity_y.v = 0;
        motion->velocity_x.v = 0;
        sprite->frameTable = dreamin_attack_direction_frames;
        select_sprite_entry(sprite,
            dreamin_attack_direction_frames[VIEW_DIRECTION(actor->facing)],
            0);
        loaded_phase = body->action_phase;
        body->action_timer = 0;
        body->action_phase = loaded_phase + 1;
        return;

    case 1:
        delay_ticks = body->action_timer + 1;
        body->action_timer = delay_ticks;
        if ((s16)delay_ticks != 10) {
            return;
        }
        play_sound_if_enabled(0x808);
        resolve_attack_damage_and_effects(actor, sprite, actor->facing, 1);
        loaded_phase = body->action_phase;

        body->action_phase = loaded_phase + 1;
        return;

    case 2:
        if (!(sprite->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN))) {
            return;
        }
        set_record_integer_tile_center(motion, sprite->tile_x, sprite->tile_y);
        spend_actor_mp(actor, 0x100);
        body->unk_8C.handler = dreamin_action_continuation_address;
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
