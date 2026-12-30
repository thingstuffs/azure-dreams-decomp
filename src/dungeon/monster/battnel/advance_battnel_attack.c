#include "shared/actor_status_flags.h"
#include "shared/record_ptrs.h"
#include "shared/object_node.h"
#include "common.h"
#include "shared/actor_action_flags.h"
#include "shared/sprite_frame_state.h"
#include "shared/game_work.h"
#include "shared/dungeon_status.h"
#include "shared/dir_step.h"
#include "shared/entity.h"
#include "dungeon/actor/status.h"
#include "dungeon/level.h"
#include "dungeon/player/object.h"
#include "dungeon/spell/casting_and_effect_loading.h"
#include "engine/graphics.h"
#include "dungeon/system.h"
#include "dungeon/actor.h"
#include "dungeon/effect/screen.h"
#include "dungeon/monster/battnel.h"

#include "dungeon/data.h"

/* ActorRecord.action_phase of the attack. */
enum BattnelAttackPhase {
    BATTNEL_ATTACK_BEGIN = 0, /* take the height above the target; off screen do the damage at once and go to RETURN */
    BATTNEL_ATTACK_RISE = 1, /* two ticks: ease toward that height on the first, then take a fixed height on the
                              * second */
    BATTNEL_ATTACK_APPROACH = 2, /* fly over the next tile for four ticks */
    BATTNEL_ATTACK_STRIKE = 3, /* hang over the target for ten ticks, do the damage when two are left */
    BATTNEL_ATTACK_RETURN = 0xFF, /* back off, then stand on the own tile, spend MP, give control back */
};

/* Advances the actor's movement sequence and, when the return animation ends or off screen, stops it on its own tile
 * and ends the turn step. */
void update_battnel_attack(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor) {
    s32 direction_index;
    s32 x_step;
    s32 y_step;
    s32 ticks_left;
    s32 state;
    s32 height_delta;

    direction_index = FACING_DIRECTION(actor->creature.facing);
    x_step = dir_step_x[direction_index];
    ticks_left = (u16)body->action_timer - 1;
    y_step = dir_step_y[direction_index];
    state = body->action_phase;
    body->action_timer = ticks_left;

    switch (state) {
    case BATTNEL_ATTACK_BEGIN:
        if (sprite->flags & SPRITE_OFFSCREEN) {
            body->action_phase = BATTNEL_ATTACK_RETURN;
            sprite->flags |= SPRITE_ANIM_DONE;
            resolve_attack_damage_and_effects(actor, sprite, actor->creature.facing, ATTACK_ADJACENT_TILE);
            return;
        }

        SELECT_VIEW_FRAMES(sprite, battnel_attack_direction_frames, actor->creature.facing);

        if (actor->creature.target != NULL) {
            ActorRecord *linked = actor->creature.target;
            ObjectPosition *height_entry = NODE_HEADER(linked)->position;
            body->action_data.halves.high = height_entry->z.w.i - 52;
        } else {
            body->action_data.halves.high = sample_terrain_surface_height(tile_origin(sprite->tile_x + x_step),
                                                                          tile_origin(sprite->tile_y + y_step),
                                                                          actor->creature.ground_height - 160) -
                                            52;
        }
        body->action_timer = 2;
        body->action_phase++;
        return;

    case BATTNEL_ATTACK_RISE:
        body->height_offset.parts.high +=
            (body->action_data.halves.high - position->z.w.i) / 3;
        if (body->action_timer > 0) {
            return;
        }

        body->action_state_flags |= ACTION_NO_GRAVITY;
        actor->creature.state_flags &= ~ACTOR_GROUNDED;
        body->height_offset.parts.high = -24;
        body->action_timer = 4;
        position->velocity_x.v =
            (x_step << 22) / body->action_timer;
        position->velocity_y.v = (y_step << 22) / body->action_timer;
        body->action_phase++;
        return;

    case BATTNEL_ATTACK_APPROACH:
        body->height_offset.value +=
            ((body->action_data.halves.high - position->z.w.i) / 3) << 16;
        if (body->action_timer > 0) {
            return;
        }
        position->velocity_x.v = position->velocity_y.v = 0;
        body->action_timer = 10;
        body->action_phase++;
        return;

    case BATTNEL_ATTACK_STRIKE:
        height_delta = ((ticks_left << 16) >> 4) + 0x2000;
        body->height_offset.value -= height_delta;
        if (body->action_timer == 6) {
            play_sound_if_enabled(AUDIO_MONSTER_STRIKE_1);
        }
        if (body->action_timer == 2) {
            resolve_attack_damage_and_effects(actor, sprite, actor->creature.facing, ATTACK_ADJACENT_TILE);
        }
        if (body->action_timer > 0) {
            return;
        }
        position->velocity_x.v = (0 - x_step) << 19;
        position->velocity_y.v = (0 - y_step) << 19;
        position->velocity_z.v = WORLD_UNITS(-8);
        body->action_phase = BATTNEL_ATTACK_RETURN;
        return;

    case BATTNEL_ATTACK_RETURN:
        position->velocity_z.v += WORLD_UNITS(3) / 2;
        if (!(sprite->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN))) {
            return;
        }
        position->velocity_x.v = position->velocity_y.v = position->velocity_z.v = 0;
        body->action_state_flags &= ~ACTION_NO_GRAVITY;
        actor->creature.state_flags |= ACTOR_GROUNDED;
        body->height_offset.value = 0;
        SELECT_VIEW_FRAMES(sprite, battnel_attack_recover_direction_frames, actor->creature.facing);
        set_record_integer_tile_center(position, sprite->tile_x, sprite->tile_y);
        spend_actor_mp(actor, MP_POINTS(1));
        body->action_callback.handler = update_battnel_turn;
        g_dungeon_status.active_actor = NULL;
        advance_status_timers(actor);
        if (actor->creature.pending_turn_updates == 0) {
            actor->creature.action_flags &= ACTOR_ACTION_CLEAR_PENDING_MASK;
        } else {
            actor_update_node_cursor = NODE_HEADER(actor);
        }

        return;
    }
}
