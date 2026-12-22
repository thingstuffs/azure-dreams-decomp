#include "engine/graphics/select_sprite_entry_api.h"
#include "shared/record_ptrs.h"
#include "common.h"
#include "shared/game_work.h"
#include "shared/dungeon_status.h"
#include "dungeon/actor/status.h"

#include "dungeon/monster/stealth.h"
#include "dungeon/actor.h"
#include "dungeon/effect/screen.h"
#include "dungeon/player/object.h"
#include "dungeon/system.h"


#include "dungeon/actor/spend_actor_mp_api.h"
#include "shared/actor_action_flags.h"

/*
 * Starts Stealth's directional attack, resolves damage after two ticks, then recenters, spends MP,
 * and updates status.
 */
void perform_stealth_directional_attack(ActorRecord *action, ObjectPosition *motion, SpriteFrameState *animation,
    ActorRecord *actor) {
    u16 delay_ticks;
    s32 state;

    state = action->action_phase;
    switch (state) {
    case 0:
        action->action_phase = 1;
    /* fallthrough */
    case 1:
        if (animation->flags & SPRITE_OFFSCREEN) {
            action->action_phase = 3;
            animation->flags |= SPRITE_ANIM_DONE;
            resolve_attack_damage_and_effects(actor, animation, actor->facing, 1);
            return;
        }
        motion->velocity_z.v = 0;
        motion->velocity_y.v = 0;
        motion->velocity_x.v = 0;
        animation->frameTable = stealth_attack_direction_frames;
        select_sprite_entry(animation,
            stealth_attack_direction_frames[VIEW_DIRECTION(actor->facing)],
            0);
        action->action_timer = 0;
        action->action_phase++;
        return;
    case 2:
        delay_ticks = action->action_timer + 1;
        action->action_timer = delay_ticks;
        if ((s16)delay_ticks != 2) {
            return;
        }
        play_sound_if_enabled(0x804);
        resolve_attack_damage_and_effects(actor, animation, actor->facing, 1);
        action->action_phase++;
        return;
    case 3:
        if (!(animation->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN))) {
            return;
        }
        set_record_integer_tile_center(motion, animation->tile_x, animation->tile_y);
        spend_actor_mp(actor, 0x100);
        action->unk_8C.handler = stealth_behavior_entry;
        g_dungeon_status.active_actor = 0;
        advance_status_timers(actor);
        if (actor->pending_turn_updates == 0) {
            actor->action_flags &= ACTOR_ACTION_CLEAR_PENDING_MASK;
            return;
        }
        actor_update_node_cursor = NODE_HEADER(actor);
        return;
    default:
        return;
    }
}
