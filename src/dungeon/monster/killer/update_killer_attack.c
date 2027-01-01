#include "common.h"
#include "shared/record_ptrs.h"
#include "dungeon/monster/killer.h"
#include "shared/actor_action_flags.h"
#include "shared/sprite_frame_state.h"
#include "shared/game_work.h"
#include "shared/dungeon_status.h"
#include "shared/entity.h"
#include "dungeon/actor/status.h"
#include "dungeon/spell/casting_and_effect_loading.h"
#include "engine/graphics.h"
#include "dungeon/system.h"
#include "dungeon/actor.h"
#include "dungeon/effect/screen.h"
#include "dungeon/player/object.h"

/* ActorRecord.action_phase of the attack. */
enum KillerAttackPhase {
    KILLER_ATTACK_BEGIN = 0, /* set the attack frames; off screen go to STRIKE, which then does the damage at once */
    KILLER_ATTACK_STRIKE = 1, /* do the damage after seven ticks (off screen at once); when the frames end, spend MP
                               * and give control back */
};

/* Start with seven ticks, or one off screen. On subsequent updates strike at zero or off screen.
 * At animation end or off screen, apply the base cost of 1 MP and resume taking turns. */
void update_killer_attack(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor) {
    switch (body->action_phase) {
    case KILLER_ATTACK_BEGIN:
        if (sprite->flags & SPRITE_OFFSCREEN) {
            body->action_phase = KILLER_ATTACK_STRIKE;
            sprite->flags |= SPRITE_ANIM_DONE;
            body->action_timer = 1;
            break;
        }
        body->action_timer = 7;
        SELECT_VIEW_FRAMES(sprite, killer_attack_direction_frames, actor->creature.facing);
        body->action_phase++;
        break;

    case KILLER_ATTACK_STRIKE:
        body->action_timer--;
        if ((body->action_timer == 0) || (sprite->flags & SPRITE_OFFSCREEN)) {
            resolve_attack_damage_and_effects(actor, sprite, actor->creature.facing, ATTACK_ADJACENT_TILE);
            play_sound_if_enabled(AUDIO_MONSTER_STRIKE_2);
        }
        if (sprite->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN)) {
            set_record_integer_tile_center(position, sprite->tile_x, sprite->tile_y);
            spend_actor_mp(actor, MP_POINTS(1));
            body->action_callback.handler = update_killer_turn;
            g_dungeon_status.active_actor = NULL;
            advance_status_timers(actor);
            if (actor->creature.pending_turn_updates == 0) {
                actor->creature.action_flags &= ACTOR_ACTION_CLEAR_PENDING_MASK;
            } else {
                actor_update_node_cursor = NODE_HEADER(actor);
            }
        }
        break;
    }
}
