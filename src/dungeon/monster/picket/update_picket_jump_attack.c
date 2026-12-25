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
#include "dungeon/actor/spell_resource_ids_g01008.h"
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

/* Updates movement animation and settles the actor at its target tile. */
void update_picket_jump_attack(ActorRecord *body, ObjectPosition *motion, SpriteFrameState *sprite, ActorRecord *actor)
{
    s32 state;
    s32 direction_offset;
    s32 direction_x;
    s32 direction_y;
    s32 target_x;
    s32 current_x;
    s32 target_y;
    s32 current_y;

    direction_offset = (actor->facing >> 8) & 0xE;
    direction_x = dir_step_x[direction_offset >> 1];
    direction_y = dir_step_y[direction_offset >> 1];
    state = body->action_phase;
    switch (state) {
    case PICKET_ATTACK_BEGIN:
        if (sprite->flags & SPRITE_OFFSCREEN) {
            body->action_phase = PICKET_ATTACK_RETURN;
            sprite->flags |= SPRITE_ANIM_DONE;
            resolve_attack_damage_and_effects(actor, sprite, actor->facing, 1);
            return;
        }

        sprite->frameTable = picket_frame_set_7;
        select_sprite_entry(sprite,
            *(picket_frame_set_7 +
              VIEW_DIRECTION(actor->facing)),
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
            motion->velocity_z.v = -0xB0000;
            body->action_timer = 4;
            motion->velocity_x.v = (direction_x << 23) / 5;
            motion->velocity_y.v = (direction_y << 23) / 5;
            body->action_phase++;
        }
        return;
    case PICKET_ATTACK_STRIKE:
        body->action_timer--;
        if (body->action_timer == 3) {
            resolve_attack_damage_and_effects(actor, sprite, actor->facing, 1);
        }

        motion->velocity_z.v += (5 - body->action_timer) << 16;
        if (body->action_timer < 3) {
            motion->velocity_z.v = 0;
        }
        motion->velocity_x.v -= (motion->velocity_x.v << 2) / 5;
        motion->velocity_y.v -= (motion->velocity_y.v << 2) / 5;
        if (body->action_timer > 0) {
            return;
        }
        motion->velocity_z.v = 0;
        body->action_phase = PICKET_ATTACK_RETURN;
        body->action_state_flags &= ~ACTION_NO_GRAVITY;
        return;
    case PICKET_ATTACK_RETURN:
        target_x = tile_origin(sprite->tile_x);
        current_x = motion->x.w.i - TILE_SIZE / 2;

        motion->velocity_x.v = (target_x - current_x) << 14;
        target_y = tile_origin(sprite->tile_y);
        current_y = motion->y.w.i - TILE_SIZE / 2;

        motion->velocity_y.v = (target_y - current_y) << 14;
        if (!(sprite->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN))) {
            return;
        }
        motion->velocity_x.v = motion->velocity_y.v = 0;
        set_record_integer_tile_center(motion, sprite->tile_x, sprite->tile_y);
        spend_actor_mp(actor, MP_POINTS(1));
        body->action_callback.handler = update_picket_behavior;
        g_dungeon_status.active_actor = 0;
        advance_status_timers(actor);
        if (actor->pending_turn_updates == 0) {
            actor->action_flags &= ACTOR_ACTION_CLEAR_PENDING_MASK;
        } else {
            actor_update_node_cursor = NODE_HEADER(actor);
        }
        return;
    default:
        return;
    }
}
