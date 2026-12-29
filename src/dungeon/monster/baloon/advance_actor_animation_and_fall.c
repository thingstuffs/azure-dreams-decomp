#include "common.h"
#include "dungeon/monster/baloon.h"
#include "shared/actor_action_flags.h"
#include "shared/sprite_frame_state.h"
#include "shared/game_work.h"
#include "shared/dungeon_status.h"
#include "shared/entity.h"
#include "dungeon/actor/status.h"
#include "dungeon/level.h"
#include "dungeon/actor/spell_resource_ids_g01008.h"
#include "engine/graphics.h"
#include "dungeon/system.h"
#include "dungeon/actor.h"
#include "dungeon/effect/screen.h"
#include "dungeon/data.h"
#include "shared/actor_status_flags.h"
#include "dungeon/level/movement_limits.h"


/* ActorRecord.action_phase of the attack. */
enum BaloonAttackPhase {
    BALOON_ATTACK_SINK = 0, /* wait until it is on the ground; off screen do the damage at once and go to FINISH */
    BALOON_ATTACK_START = 1, /* set the attack frames */
    BALOON_ATTACK_STRIKE = 2, /* do the damage */
    BALOON_ATTACK_RISE = 3, /* wait, then rise again */
    BALOON_ATTACK_FINISH = 4, /* wait for the animation to end or the sprite to be off screen, spend MP and give
                               * control back */
};

/* Run Baloon's attack: once sunk to the floor it strikes, rises to hover height, spends 1 MP and returns to choosing
 * actions. */
void update_baloon_attack(ActorRecord *body, ObjectPosition *motion, SpriteFrameState *sprite, ActorRecord *actor) {
    u8 state;

    state = body->action_phase;
    if (state > BALOON_ATTACK_FINISH) {
        return;
    }
    switch (state) {
    case BALOON_ATTACK_SINK:
        motion->velocity_x.v = motion->velocity_y.v = motion->velocity_z.v = 0;
        if (sprite->flags & SPRITE_OFFSCREEN) {
            body->action_phase = BALOON_ATTACK_FINISH;
            sprite->flags |= SPRITE_ANIM_DONE;
            resolve_attack_damage_and_effects(actor, sprite, actor->creature.facing, ATTACK_ADJACENT_TILE);
            return;
        }
        if (body->height_offset.parts.high !=
            (s16)(sample_terrain_surface_height(motion->x.w.i, motion->y.w.i,
                                actor->creature.ground_height - HEIGHT_STEP) -
                  actor->creature.ground_height)) {
            return;
        }
        body->action_phase++;
        sprite->tpage_abr = BLEND_ADD;
        sprite->flags = sprite->flags | (SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS);
        return;

    case BALOON_ATTACK_START:
        SELECT_VIEW_FRAMES(sprite, baloon_attack_strike_direction_frames, actor->creature.facing);
        body->action_timer = 0;
        body->action_phase++;
        return;

    case BALOON_ATTACK_STRIKE:
        {
            s32 duration = 10;
            u16 timer = ++body->action_timer;
            if ((s16)timer == duration || (sprite->flags & SPRITE_OFFSCREEN)) {
                resolve_attack_damage_and_effects(actor, sprite, actor->creature.facing, ATTACK_ADJACENT_TILE);
                body->action_timer = duration;
                body->action_phase++;
                sprite->flags |= SPRITE_ANIM_PAUSED;
            }
            if (body->action_timer == 9) {
                play_sound_if_enabled(AUDIO_MONSTER_STRIKE_3);
                return;
            }
            return;
        }

    case BALOON_ATTACK_RISE:
        if (body->action_timer > 0) {
            u16 timer = --body->action_timer;
            if ((timer << 16) != 0) {
                return;
            }
            sprite->flags &= ~SPRITE_ANIM_PAUSED;
            body->action_state_flags |= ACTION_NO_GRAVITY;
            SELECT_VIEW_FRAMES(sprite, baloon_rise_direction_frames, actor->creature.facing);
            return;
        }

        if (body->height_offset.parts.high > HOVER_HEIGHT) {
            body->height_offset.parts.high -= 4;
            return;
        }
        body->action_phase++;
    /* fallthrough */
    case BALOON_ATTACK_FINISH:
        if (!(sprite->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN))) {
            return;
        }
        spend_actor_mp(actor, MP_POINTS(1));
        body->action_callback.handler = update_baloon_turn_action;
        g_dungeon_status.active_actor = 0;
        advance_status_timers(actor);
        actor->creature.action_flags &= ACTOR_ACTION_CLEAR_PENDING_MASK;
        actor->creature.state_flags |= ACTOR_HOVERING;
        body->action_state_flags |= ACTION_NO_GRAVITY;
        sprite->flags = sprite->flags & (~(SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS));
    }
}
