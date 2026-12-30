#include "common.h"
#include "shared/object_node.h"
#include "shared/record_ptrs.h"
#include "dungeon/monster/picket.h"
#include "dungeon/monster/picket_frames.h"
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
#include "dungeon/level/movement_limits.h"
#include "dungeon/level/terrain_surface_height_api.h"

typedef struct Node Node;

/* ActorRecord.action_phase of the attack. */
enum PicketAttackPhase {
    PICKET_ATTACK_BEGIN = 0, /* set the frames; off screen do the damage at once and go to RETURN */
    PICKET_ATTACK_LEAP = 1, /* leap at frame 1; off screen at once */
    PICKET_ATTACK_STRIKE = 2, /* fly for four ticks, do the damage at the first */
    PICKET_ATTACK_RETURN = 0xFF, /* glide back to the tile centre, spend MP, give control back */
};

/* Runs Picket's leaping attack: it leaps forward, strikes, glides back to its own tile and spends 1 MP. Off screen it
 * strikes at once. */
void update_picket_jump_attack(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite,
                               ActorRecord *actor) {
    s32 state;
    s32 direction;
    s32 direction_x;
    s32 direction_y;
    s32 target_x;
    s32 current_x;
    s32 target_y;
    s32 current_y;

    direction = FACING_DIRECTION(actor->creature.facing);
    direction_x = dir_step_x[direction];
    direction_y = dir_step_y[direction];
    state = body->action_phase;
    switch (state) {
    case PICKET_ATTACK_BEGIN:
        if (sprite->flags & SPRITE_OFFSCREEN) {
            body->action_phase = PICKET_ATTACK_RETURN;
            sprite->flags |= SPRITE_ANIM_DONE;
            resolve_attack_damage_and_effects(actor, sprite, actor->creature.facing, ATTACK_ADJACENT_TILE);
            return;
        }

        sprite->frameTable = picket_attack_direction_frames;
        select_sprite_entry(sprite,
                            *(picket_attack_direction_frames +
                              VIEW_DIRECTION(actor->creature.facing)),
                            0);
        body->action_phase++;
        return;
    case PICKET_ATTACK_LEAP:
        if ((sprite->frame_index == state &&
             (sprite->flags & SPRITE_ANIM_STEPPED)) ||
            (sprite->flags & SPRITE_OFFSCREEN)) {
            play_sound_if_enabled(AUDIO_MONSTER_STRIKE_1);
            body->height_offset.value = 0;
            body->action_state_flags |= ACTION_NO_GRAVITY;
            position->velocity_z.v = WORLD_UNITS(-11);
            body->action_timer = 4;
            position->velocity_x.v = (direction_x << 23) / 5;
            position->velocity_y.v = (direction_y << 23) / 5;
            body->action_phase++;
        }
        return;
    case PICKET_ATTACK_STRIKE:
        body->action_timer--;
        if (body->action_timer == 3) {
            resolve_attack_damage_and_effects(actor, sprite, actor->creature.facing, ATTACK_ADJACENT_TILE);
        }

        position->velocity_z.v += (5 - body->action_timer) << 16;
        if (body->action_timer < 3) {
            position->velocity_z.v = 0;
        }
        position->velocity_x.v -= (position->velocity_x.v << 2) / 5;
        position->velocity_y.v -= (position->velocity_y.v << 2) / 5;
        if (body->action_timer > 0) {
            return;
        }
        position->velocity_z.v = 0;
        body->action_phase = PICKET_ATTACK_RETURN;
        body->action_state_flags &= ~ACTION_NO_GRAVITY;
        return;
    case PICKET_ATTACK_RETURN:
        target_x = tile_origin(sprite->tile_x);
        current_x = position->x.w.i - TILE_SIZE / 2;

        position->velocity_x.v = (target_x - current_x) << 14;
        target_y = tile_origin(sprite->tile_y);
        current_y = position->y.w.i - TILE_SIZE / 2;

        position->velocity_y.v = (target_y - current_y) << 14;
        if (!(sprite->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN))) {
            return;
        }
        position->velocity_x.v = position->velocity_y.v = 0;
        set_record_integer_tile_center(position, sprite->tile_x, sprite->tile_y);
        spend_actor_mp(actor, MP_POINTS(1));
        body->action_callback.handler = update_picket_turn;
        g_dungeon_status.active_actor = NULL;
        advance_status_timers(actor);
        if (actor->creature.pending_turn_updates == 0) {
            actor->creature.action_flags &= ACTOR_ACTION_CLEAR_PENDING_MASK;
        } else {
            actor_update_node_cursor = NODE_HEADER(actor);
        }
        return;
    default:
        return;
    }
}
