#include "shared/actor_status_flags.h"
#include "shared/sprite_frame_state.h"
#include "shared/actor_action_flags.h"
#include "dungeon/level/movement_limits.h"
#include "dungeon/monster/unicorn/advance_unicorn_attack.h"
#include "shared/sprite_frame_state.h"
#include "dungeon/actor.h"
#include "dungeon/effect/screen.h"
#include "dungeon/level/terrain_surface_height_api.h"

/* ActorRecord.action_phase of the attack. */
enum UnicornAttackPhase {
    UNICORN_ATTACK_LAUNCH = 0, /* leave the ground; off screen do the damage at once and go to RETURN */
    UNICORN_ATTACK_RISE = 1, /* rise for four ticks */
    UNICORN_ATTACK_BRAKE = 2, /* Slow for three ticks, stay still for four, then start forward on the eighth tick. */
    UNICORN_ATTACK_DROP = 3, /* drop for four ticks, then do the damage */
    UNICORN_ATTACK_LAND = 4, /* wait for the frames, then stand on the ground */
    UNICORN_ATTACK_RETURN = 0xFF, /* glide back to the tile centre, spend MP, give control back */
};

/* Run Unicorn's leaping attack: rise, lunge and strike on the way down (at once off screen), then return to its tile
 * center and spend 1 MP. */
void update_unicorn_attack(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor) {
    s32 direction_x;
    s32 direction_y;
    s32 direction;
    s32 launch_step_x;
    s32 launch_step_y;
    s32 velocity_x;
    s32 velocity_y;
    s32 velocity_z;
    s32 tile_origin_x;
    s32 current_origin_x;
    s32 tile_origin_y;
    s32 current_origin_y;

    direction = FACING_DIRECTION(actor->creature.facing);
    direction_x = dir_step_x[direction];
    direction_y = dir_step_y[direction];
    body->action_timer--;

    switch (body->action_phase) {
    case UNICORN_ATTACK_LAUNCH:
        if (sprite->flags & SPRITE_OFFSCREEN) {
            body->action_phase = UNICORN_ATTACK_RETURN;
            sprite->flags |= SPRITE_ANIM_DONE;
            resolve_attack_damage_and_effects(actor, sprite, actor->creature.facing, ATTACK_ADJACENT_TILE);
            return;
        }

        sprite->frameTable = unicorn_attack_launch_direction_frames;
        select_sprite_entry(
            sprite,
            *(unicorn_attack_launch_direction_frames +
              VIEW_DIRECTION(actor->creature.facing)),
            0);
        launch_step_x = direction_x << 19;
        position->velocity_x.v = (direction_x << 17) - launch_step_x;
        launch_step_y = direction_y << 19;
        position->velocity_y.v = (direction_y << 17) - launch_step_y;
        body->action_state_flags |= ACTION_NO_GRAVITY;
        actor->creature.state_flags &= ~ACTOR_GROUNDED;
        body->action_timer = 4;
        position->velocity_z.v = WORLD_UNITS(-4);
        body->action_phase++;
        return;

    case UNICORN_ATTACK_RISE:
        body->height_offset.value += position->velocity_z.v;
        position->velocity_z.v += position->velocity_z.v >> 2;
        if (body->action_timer > 0) {
            return;
        }

        sprite->frameTable = unicorn_attack_strike_direction_frames;
        select_sprite_entry(
            sprite,
            *(unicorn_attack_strike_direction_frames +
              VIEW_DIRECTION(actor->creature.facing)),
            0);
        body->action_timer = 8;
        body->action_phase++;
        return;

    case UNICORN_ATTACK_BRAKE:
        velocity_x = position->velocity_x.v;
        velocity_y = position->velocity_y.v;
        velocity_z = position->velocity_z.v;

        position->velocity_x.v = velocity_x - (velocity_x >> 3);
        position->velocity_y.v = velocity_y - (velocity_y >> 3);
        position->velocity_z.v = velocity_z - (velocity_z >> 3);
        if (body->action_timer == 4) {
            position->velocity_x.v = 0;
            position->velocity_y.v = 0;
            position->velocity_z.v = 0;
        }
        if (body->action_timer > 0) {
            return;
        }
        body->action_timer = 4;
        position->velocity_x.v = direction_x << 18;
        position->velocity_y.v = direction_y << 18;
        play_sound_if_enabled(AUDIO_MONSTER_STRIKE_3);
        body->action_phase++;
        return;

    case UNICORN_ATTACK_DROP:
        body->height_offset.value += 0xC0000;
        position->velocity_x.v += direction_x << 18;
        position->velocity_y.v += direction_y << 18;
        if (body->action_timer > 0) {
            return;
        }
        resolve_attack_damage_and_effects(actor, sprite, actor->creature.facing, ATTACK_ADJACENT_TILE);
        body->action_phase++;
        return;

    case UNICORN_ATTACK_LAND:
        body->height_offset.value += 0xC0000;
        if (!(sprite->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN))) {
            return;
        }
        sprite->frameTable = unicorn_attack_landing_direction_frames;
        select_sprite_entry(
            sprite,
            *(unicorn_attack_landing_direction_frames +
              VIEW_DIRECTION(actor->creature.facing)),
            0);
        position->velocity_z.v = 0;
        body->height_offset.value = 0;
        body->action_state_flags &= ~ACTION_NO_GRAVITY;
        actor->creature.state_flags |= ACTOR_GROUNDED;
        body->action_phase = UNICORN_ATTACK_RETURN;
        return;

    case UNICORN_ATTACK_RETURN:
        tile_origin_x = tile_origin(sprite->tile_x);
        current_origin_x = position->x.w.i - TILE_SIZE / 2;
        position->velocity_x.v = ((tile_origin_x - current_origin_x) << 15) >> 1;
        tile_origin_y = tile_origin(sprite->tile_y);
        current_origin_y = position->y.w.i - TILE_SIZE / 2;
        position->velocity_y.v = ((tile_origin_y - current_origin_y) << 15) >> 1;
        if (!(sprite->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN))) {
            return;
        }
        position->velocity_x.v = position->velocity_y.v = 0;
        set_record_integer_tile_center(position, sprite->tile_x, sprite->tile_y);
        spend_actor_mp(actor, MP_POINTS(1));
        body->action_callback.handler = dispatch_monster_actions_without_special_wait_on_level_up;
        g_dungeon_status.active_actor = NULL;
        advance_status_timers(actor);
        if (actor->creature.pending_turn_updates == 0) {
            actor->creature.action_flags &= ACTOR_ACTION_CLEAR_PENDING_MASK;
        } else {
            actor_update_node_cursor = NODE_HEADER(actor);
        }
    }
}
