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
#include "dungeon/actor/spell_resource_ids_g01008.h"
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

/* Updates directional movement and animation, then settles the actor on its destination tile. */
void update_directional_movement_and_settle(ActorRecord *body, ObjectPosition *motion, SpriteFrameState *sprite, ActorRecord *actor) {
    s32 dir_x;
    s32 dir_y;
    s32 dir_offset;
    s16 ticks_left;
    s32 state;
    s32 target_x;
    s32 current_x;
    s32 target_y;
    s32 current_y;

    dir_offset = (actor->facing >> 8) & 0xE;
    dir_x = dir_step_x[dir_offset >> 1];
    dir_y = dir_step_y[dir_offset >> 1];
    state = body->action_phase;
    ticks_left = (u16)body->action_timer - 1;
    body->action_timer = ticks_left;

    switch (state) {
    case KRAKEN_CHARGE_BEGIN:
        if (sprite->flags & SPRITE_OFFSCREEN) {
            body->action_phase = KRAKEN_CHARGE_RETURN;
            sprite->flags |= SPRITE_ANIM_DONE;
            resolve_attack_damage_and_effects(actor, sprite, actor->facing, 1);
            return;
        }
        SELECT_VIEW_FRAMES(sprite, kraken_charge_windup_direction_frames, actor->facing);
        body->action_phase++;
        return;
    case KRAKEN_CHARGE_WIND_UP:
        if (sprite->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN)) {
            SELECT_VIEW_FRAMES(sprite, kraken_frame_set_4, actor->facing);
            motion->velocity_x.v = (dir_x << 18) + (dir_x << 17);
            motion->velocity_y.v = (dir_y << 18) + (dir_y << 17);
            body->action_timer = 8;
            play_sound_if_enabled(0x607);
            body->action_phase++;
        }
        return;
    case KRAKEN_CHARGE_CHARGE:
        if (ticks_left <= 0) {
            resolve_attack_damage_and_effects(actor, sprite, actor->facing, 1);
            body->action_phase = KRAKEN_CHARGE_RETURN;
        }
        return;
    case KRAKEN_CHARGE_RETURN:
        target_x = tile_origin(sprite->tile_x);
        current_x = motion->x.w.i - TILE_SIZE / 2;
        motion->velocity_x.v = ((target_x - current_x) << 0xF) >> 1;
        target_y = tile_origin(sprite->tile_y);
        current_y = motion->y.w.i - TILE_SIZE / 2;
        motion->velocity_y.v = ((target_y - current_y) << 0xF) >> 1;
        if (sprite->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN)) {
            motion->velocity_x.v = motion->velocity_y.v = 0;
            actor->flags1C |= ACTOR_HOVERING;
            set_record_integer_tile_center(motion, sprite->tile_x, sprite->tile_y);
            spend_actor_mp(actor, MP_POINTS(1));
            body->action_callback.address = update_actor_animation_and_dispatch;
            g_dungeon_status.active_actor = 0;
            advance_status_timers(actor);
            if (actor->pending_turn_updates == 0) {
                actor->action_flags &= ACTOR_ACTION_CLEAR_PENDING_MASK;
            } else {
                actor_update_node_cursor = NODE_HEADER(actor);
            }
        }
    }
}
