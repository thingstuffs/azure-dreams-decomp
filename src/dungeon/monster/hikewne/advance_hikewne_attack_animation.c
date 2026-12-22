#include "engine/graphics/select_sprite_entry_api.h"
#include "common.h"
#include "dungeon/monster/hikewne.h"
#include "shared/sprite_frame_state.h"
#include "shared/game_work.h"
#include "shared/dungeon_status.h"
#include "records/Rec_D_80082E80.h"
#include "dungeon/actor/status.h"
#include "dungeon/actor.h"
#include "dungeon/effect/screen.h"
#include "dungeon/system.h"
#include "dungeon/data.h"

#include "dungeon/actor/spend_actor_mp_api.h"
#include "shared/actor_action_flags.h"

/* Advances a timed action through animation setup, execution, and cleanup. */
void advance_hikewne_attack_animation(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor_data)
{
    u8 state;
    u16 timer;

    state = body->action_phase;
    if ((u32)state >= 5) {
        return;
    }
    switch (state) {
    case 0:
        timer = body->action_timer++;
        if ((s16)timer < 4 && !(sprite->flags & SPRITE_OFFSCREEN)) {
            return;
        }
        body->action_timer = 0; body->action_phase++;
        return;

    case 1:
        if (body->action_work.parts.high != 0 &&
            !(sprite->flags & SPRITE_OFFSCREEN)) {
            return;
        }
        sprite->frameTable = hikewne_frame_set_16;
        select_sprite_entry(
            sprite,
            hikewne_frame_set_16[VIEW_DIRECTION(actor_data->facing)],
            0);
        state = body->action_phase;
        body->action_timer = 0;
        body->action_work.parts.high = 0;
        body->action_count = 0;
        body->action_phase = state + 1;
        return;

    case 2:
        body->action_timer++;
        if ((s16)body->action_timer == 9 || (sprite->flags & SPRITE_OFFSCREEN)) {
            resolve_attack_damage_and_effects(actor_data, sprite, actor_data->facing, 1);
            body->action_timer = 0;
            body->action_phase++;
        }
        if (body->action_timer != 6) {
            return;
        }
        play_sound_if_enabled(0x808);
        return;

    case 3:
        body->action_timer = 0; body->action_phase++;
    /* fallthrough */
    case 4:
        if (!(sprite->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN))) {
            return;
        }
        spend_actor_mp(actor_data, 0x100);
        body->action_callback.handler = update_hikewne_actor_behavior;
        g_dungeon_status.active_actor = 0;
        advance_status_timers(actor_data);
        actor_data->action_flags &= ACTOR_ACTION_CLEAR_PENDING_MASK;

        return;
    }
}
