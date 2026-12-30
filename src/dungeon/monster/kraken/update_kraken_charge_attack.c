#include "common.h"
#include "shared/record_ptrs.h"
#include "dungeon/monster/kraken.h"
#include "shared/actor_action_flags.h"
#include "shared/sprite_frame_state.h"
#include "shared/game_work.h"
#include "shared/dungeon_status.h"
#include "shared/dir_step.h"
#include "shared/entity.h"
#include "dungeon/actor/status.h"
#include "dungeon/player/object.h"
#include "dungeon/spell/casting_and_effect_loading.h"
#include "engine/graphics.h"
#include "dungeon/system.h"
#include "dungeon/actor.h"
#include "dungeon/effect/screen.h"
#include "dungeon/monster/kraken_frames.h"
#include "shared/actor_status_flags.h"
#include "dungeon/level/movement_limits.h"
#include "dungeon/level/terrain_surface_height_api.h"

/* ActorRecord.action_phase of the attack with a charge. */
enum KrakenChargePhase {
    KRAKEN_CHARGE_BEGIN = 0, /* set the first frames; off screen do the damage at once and go to RETURN */
    KRAKEN_CHARGE_WIND_UP = 1, /* wait for their end, then start forward */
    KRAKEN_CHARGE_CHARGE = 2, /* move for eight ticks, then do the damage */
    KRAKEN_CHARGE_RETURN = 0xFF, /* glide to the tile centre, spend MP, give control back */
};

/* Runs Kraken's charge attack: winds up, rushes the way it faces and strikes, returns to its tile center, then spends
 * 1 MP. */
void update_kraken_charge_attack(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite,
                                 ActorRecord *actor) {
    s32 dir_x;
    s32 dir_y;
    s32 direction_index;
    s16 ticks_left;
    s32 state;

    direction_index = FACING_DIRECTION(actor->creature.facing);
    dir_x = dir_step_x[direction_index];
    dir_y = dir_step_y[direction_index];
    state = body->action_phase;
    ticks_left = (u16)body->action_timer - 1;
    body->action_timer = ticks_left;

    switch (state) {
    case KRAKEN_CHARGE_BEGIN:
        if (sprite->flags & SPRITE_OFFSCREEN) {
            body->action_phase = KRAKEN_CHARGE_RETURN;
            sprite->flags |= SPRITE_ANIM_DONE;
            resolve_attack_damage_and_effects(actor, sprite, actor->creature.facing, ATTACK_ADJACENT_TILE);
            return;
        }
        SELECT_VIEW_FRAMES(sprite, kraken_charge_windup_direction_frames, actor->creature.facing);
        body->action_phase++;
        return;
    case KRAKEN_CHARGE_WIND_UP:
        if (sprite->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN)) {
            SELECT_VIEW_FRAMES(sprite, kraken_charge_direction_frames, actor->creature.facing);
            position->velocity_x.v = (dir_x << 18) + (dir_x << 17);
            position->velocity_y.v = (dir_y << 18) + (dir_y << 17);
            body->action_timer = 8;
            play_sound_if_enabled(AUDIO_KRAKEN_CHARGE);
            body->action_phase++;
        }
        return;
    case KRAKEN_CHARGE_CHARGE:
        if (ticks_left <= 0) {
            resolve_attack_damage_and_effects(actor, sprite, actor->creature.facing, ATTACK_ADJACENT_TILE);
            body->action_phase = KRAKEN_CHARGE_RETURN;
        }
        return;
    case KRAKEN_CHARGE_RETURN:
        position->velocity_x.v = (distance_to_tile_center(sprite->tile_x, position->x.w.i) << 15) >> 1;
        position->velocity_y.v = (distance_to_tile_center(sprite->tile_y, position->y.w.i) << 15) >> 1;
        if (sprite->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN)) {
            position->velocity_x.v = position->velocity_y.v = 0;
            actor->creature.state_flags |= ACTOR_HOVERING;
            set_record_integer_tile_center(position, sprite->tile_x, sprite->tile_y);
            spend_actor_mp(actor, MP_POINTS(1));
            body->action_callback.handler = update_kraken_turn;
            g_dungeon_status.active_actor = NULL;
            advance_status_timers(actor);
            if (actor->creature.pending_turn_updates == 0) {
                actor->creature.action_flags &= ACTOR_ACTION_CLEAR_PENDING_MASK;
            } else {
                actor_update_node_cursor = NODE_HEADER(actor);
            }
        }
    }
}
