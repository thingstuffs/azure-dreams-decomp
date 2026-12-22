#include "engine/graphics/select_sprite_entry_api.h"
#include "shared/record_ptrs.h"
#include "common.h"
#include "dungeon/monster/garuda.h"
#include "shared/game_work.h"
#include "shared/dungeon_status.h"
#include "dungeon/actor/status.h"
#include "dungeon/actor.h"
#include "dungeon/effect/screen.h"
#include "dungeon/player/object.h"
#include "dungeon/system.h"



#include "dungeon/actor/spend_actor_mp_api.h"
#include "dungeon/monster/garuda/direction_frames.h"
#include "shared/actor_action_flags.h"

/* Advances the actor animation sequence and resets its action state on completion. */
void complete_garuda_attack_animation(ActorRecord *body, ObjectPosition *motion, SpriteFrameState *sprite,
    ActorRecord *actor) {
    u16 delay_ticks;

    switch (body->action_phase) {
    case 0:
        body->action_phase = 1;
    /* fallthrough */
    case 1:
        if (sprite->flags & SPRITE_OFFSCREEN) {
            body->action_phase = 3;
            sprite->flags |= SPRITE_ANIM_DONE;
            resolve_attack_damage_and_effects(actor, sprite, actor->facing, 1);
            break;
        }
        motion->velocity_z.v = 0;
        motion->velocity_y.v = 0;
        motion->velocity_x.v = 0;
        sprite->frameTable = garuda_attack_stop_frames;
        select_sprite_entry(sprite,
            garuda_attack_stop_frames[VIEW_DIRECTION(actor->facing)],
            0);
        body->action_phase++;
        body->action_timer = 0;
        break;
    case 2:
        delay_ticks = body->action_timer + 1;
        body->action_timer = delay_ticks;
        if ((s16)delay_ticks != 2) {
            break;
        }
        play_sound_if_enabled(0x808);
        resolve_attack_damage_and_effects(actor, sprite, actor->facing, 1);
        body->action_phase++;
        break;
    case 3:
        if (!(sprite->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN))) {
            break;
        }
        set_record_integer_tile_center(motion, sprite->tile_x, sprite->tile_y);
        spend_actor_mp(actor, 0x100);
        body->unk_8C.handler = update_creature_animation_action;
        g_dungeon_status.active_actor = 0;
        advance_status_timers(actor);
        if (actor->pending_turn_updates == 0) {
            actor->action_flags &= ACTOR_ACTION_CLEAR_PENDING_MASK;
            break;
        }
        actor_update_node_cursor = NODE_HEADER(actor);
        break;
    }
}
