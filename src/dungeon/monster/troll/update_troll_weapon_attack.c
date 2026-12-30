#include "shared/item_ids.h"
#include "common.h"
#include "dungeon/monster/troll.h"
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
#include "dungeon/data.h"

/* Run Troll's attack by its weapon: a sword or hammer strike, or a Bow Gun shot with its effects, then spend 1 MP and
 * return to its behavior. */
void update_troll_weapon_attack(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite,
                                ActorRecord *actor) {

    switch (body->action_phase) {

    case TROLL_ATTACK_BEGIN:
        position->velocity_z.v = 0;
        position->velocity_y.v = 0;
        position->velocity_x.v = 0;
        body->action_timer = 0;
        body->action_phase++;
        if (!(sprite->flags & SPRITE_OFFSCREEN)) {
            return;
        }

    /* fallthrough */
    case TROLL_ATTACK_WIND_UP:
        body->action_timer++;
        if ((body->action_timer != 4) && !(sprite->flags & SPRITE_OFFSCREEN)) {
            return;
        }
        body->action_timer = 0;
        body->action_phase++;
        switch (actor->creature.carried_item.subtype) {
        case ITEM_TROLL_SWORD:
            SELECT_VIEW_FRAMES(sprite, troll_sword_attack_direction_frames, actor->creature.facing);
            return;
        case ITEM_HAMMER:
            SELECT_VIEW_FRAMES(sprite, troll_hammer_attack_direction_frames, actor->creature.facing);
            return;
        case ITEM_BOW_GUN:
            SELECT_VIEW_FRAMES(sprite, troll_bow_gun_attack_direction_frames, actor->creature.facing);
            body->action_phase = TROLL_ATTACK_SHOOT;
            play_sound_if_enabled(AUDIO_TROLL_SHOOT);
            return;
        default:
            return;
        }

    case TROLL_ATTACK_STRIKE:
        body->action_timer++;
        if ((body->action_timer == 5) || (sprite->flags & SPRITE_OFFSCREEN)) {
            resolve_attack_damage_and_effects(actor, sprite, actor->creature.facing, ATTACK_ADJACENT_TILE);
            body->action_timer = 0;
            body->action_phase++;
        }
        if (body->action_timer == 3) {
            play_sound_if_enabled(AUDIO_MONSTER_STRIKE_2);
            return;
        }
        return;

    case TROLL_ATTACK_FINISH:
        if (sprite->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN)) {
            spend_actor_mp(actor, MP_POINTS(1));
            body->action_callback.handler = update_troll_turn;
            g_dungeon_status.active_actor = NULL;
            advance_status_timers(actor);
            actor->creature.action_flags &= ACTOR_ACTION_CLEAR_PENDING_MASK;
        }
        return;

    case TROLL_ATTACK_SHOOT:
        body->action_timer++;
        if ((body->action_timer == 10) || (sprite->flags & SPRITE_OFFSCREEN)) {
            sprite->flags |= SPRITE_ANIM_PAUSED;
            play_sound_if_enabled(AUDIO_MONSTER_STRIKE_2);
            create_targeted_motion_effect(body, position, sprite, actor);
            create_troll_ranged_target_effect(body, position, sprite, actor);
        }
        if ((body->action_timer == 12) ||
            (sprite->flags & SPRITE_OFFSCREEN)) {
            resolve_attack_damage_and_effects(actor, sprite, actor->creature.facing,
                                              body->tail.scratch.troll.travel_steps);
        }
        if ((body->action_timer == 20) ||
            (sprite->flags & SPRITE_OFFSCREEN)) {
            sprite->flags &= ~SPRITE_ANIM_PAUSED;
            body->action_timer = 0;
            body->action_phase = TROLL_ATTACK_FINISH;
        }
    /* fallthrough */
    case TROLL_ATTACK_UNUSED:
    default:
        return;
    }
}
