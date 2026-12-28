#include "common.h"
#include "shared/game_state.h"
#include "dungeon/actor/effect.h"
#include "shared/sprite_frame_state.h"
#include "shared/sys_flags.h"
#include "shared/dungeon_status.h"
#include "dungeon/actor.h"
#include "dungeon/actor/status.h"

#include "dungeon/player/object.h"
#include "dungeon/actor/state.h"
#include "shared/object_node.h"
#include "dungeon/effect/screen.h"
#include "shared/actor_action_flags.h"
#include "shared/action_log_codes.h"
#include "shared/direction.h"
#include "dungeon.h"


/* ActorRecord.action_phase of the attack with the flames. */
enum FlameDivePhase {
    FLAME_DIVE_BEGIN = 0, /* save the facing; off screen do the damage at once and go to FINISH */
    FLAME_DIVE_RISE = 1, /* rise to height 0x80 */
    FLAME_DIVE_DIVE = 2, /* sink for eight ticks and turn red, then do the damage */
    FLAME_DIVE_RECOVER = 3, /* turn back to the saved facing, the colour going to 0x40 */
    FLAME_DIVE_FINISH = 4, /* stop at the tile centre, then end, or go back to choosing an action while cycles are left */
};

/* Runs a flame dive: rise, dive with Salam particles, strike and turn back (off screen it strikes at once). Defeat
 * follows the last dive. */
void update_salaman_dive_attack(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor) {
    s16 restore_ticks;
    s16 restore_ticks_left;
    s16 next_duration;
    s32 phase_or_ticks;
    s32 rotation_done;
    u8 fade_blue;
    s32 restore_blue;
    s32 fade_green;
    s32 restore_green;
    u8 restore_red;
    u8 red_2;
    void *effect_base;
    s32 green;

    switch (body->action_phase) {
    case FLAME_DIVE_BEGIN:
        body->tail.scratch.damage.fade_complete = 1;
        if (sprite->flags & SPRITE_OFFSCREEN) {
            resolve_attack_damage_and_effects(actor, sprite, actor->creature.facing, 0);
            body->action_phase = FLAME_DIVE_FINISH;
            return;
        }
        body->tail.scratch.damage.saved_facing = actor->creature.facing;
        body->action_phase++;
    /* fallthrough */
    case FLAME_DIVE_RISE:
        body->action_state_flags |= ACTION_NO_GRAVITY;
        body->action_work.parts.high += 0x10;
        if (body->action_work.parts.high < 0x81) {
            return;
        }
        phase_or_ticks = 0x80;
        body->action_work.parts.high = phase_or_ticks;
        phase_or_ticks = body->action_phase;
        next_duration = 8;
        body->action_timer = next_duration;
        body->action_phase = phase_or_ticks + 1;
        return;
    case FLAME_DIVE_DIVE:
        effect_base = NODE_HEADER(body);
        body->action_work.height -= body->action_work.height / body->action_timer;
        spawn_salam_particles(effect_base, actor->creature.facing, body->tail.scratch.damage.color.value);
        create_source_linked_fading_effect(effect_base, 1);
        red_2 = body->tail.scratch.damage.color.parts.mode;
        fade_green = body->tail.scratch.damage.color.parts.action_marker;
        body->tail.scratch.damage.color.parts.mode = red_2 + (0xE0 - red_2) / body->action_timer;
        fade_blue = body->tail.scratch.damage.color.parts.effect_state;
        body->tail.scratch.damage.color.parts.action_marker = fade_green + (8 - fade_green) / body->action_timer;
        body->tail.scratch.damage.color.parts.effect_state = fade_blue + (8 - fade_blue) / body->action_timer;
        if (--body->action_timer > 0) {
            return;
        }
        resolve_attack_damage_and_effects(actor, sprite, actor->creature.facing, 0);
        next_duration = 4;
        body->action_timer = next_duration; body->action_phase++;
        return;
    case FLAME_DIVE_RECOVER:
        if (body->tail.scratch.damage.saved_facing !=  actor->creature.facing) {
            actor->creature.facing += ANGLE_STEP;
            rotation_done = 0;
        } else {
            rotation_done = 1;
        }
        restore_ticks = body->action_timer;
        if (restore_ticks > 0) {
            restore_red = body->tail.scratch.damage.color.parts.mode;
            restore_green = body->tail.scratch.damage.color.parts.action_marker;
            restore_blue = body->tail.scratch.damage.color.parts.effect_state;
            body->tail.scratch.damage.color.parts.mode = restore_red + ((0x40 - restore_red) / restore_ticks);
            green = restore_green + ((0x40
                - restore_green) / body->action_timer);
            body->tail.scratch.damage.color.parts.action_marker = green;
            body->tail.scratch.damage.color.parts.effect_state = restore_blue + ((0x40
                - restore_blue) / body->action_timer);
        } else {
            body->action_timer = 0;
        }
        phase_or_ticks = (u16) body->action_timer;
        restore_ticks_left = phase_or_ticks - 1;
        phase_or_ticks = rotation_done;
        body->action_timer = restore_ticks_left;
        if (phase_or_ticks == 0) {
            return;
        }
        phase_or_ticks = restore_ticks_left << 0x10;
        if (phase_or_ticks > 0) {
            return;
        }
        body->action_state_flags &= ~ACTION_NO_GRAVITY;
        body->action_phase++;
    /* fallthrough */
    case FLAME_DIVE_FINISH:
        body->action_work.parts.high = 0;
        set_record_integer_tile_center(position, sprite->tile_x, sprite->tile_y);
        g_dungeon_status.active_actor = 0;
        actor->creature.action_flags &= ACTOR_ACTION_CLEAR_PENDING_MASK;
        advance_status_timers(actor);
        body->tail.scratch.damage.cycles_left--;
        if (body->tail.scratch.damage.cycles_left <= 0 || (GAME_STATE->log.head.flags & LOG_SCRIPTED_SCENE)) {
            begin_actor_defeat(body, position, sprite);
        } else {
            body->action_callback.handler = dispatch_actor_behavior_state;
        }
        return;
    default:
        return;
    }
}
