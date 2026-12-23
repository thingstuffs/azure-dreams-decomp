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
    case 0:
        if (sprite->flags & SPRITE_OFFSCREEN) {
            body->action_phase = 0xFF;
            sprite->flags |= SPRITE_ANIM_DONE;
            resolve_attack_damage_and_effects(actor, sprite, actor->facing, 1);
            return;
        }
        sprite->frameTable = kraken_charge_windup_direction_frames;
        select_sprite_entry(sprite,
            kraken_charge_windup_direction_frames[VIEW_DIRECTION(actor->facing)],
            0);
        body->action_phase++;
        return;
    case 1:
        if (sprite->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN)) {
            sprite->frameTable = kraken_frame_set_4;
            select_sprite_entry(sprite,
                kraken_frame_set_4[VIEW_DIRECTION(actor->facing)],
                0);
            motion->velocity_x.v = (dir_x << 18) + (dir_x << 17);
            motion->velocity_y.v = (dir_y << 18) + (dir_y << 17);
            body->action_timer = 8;
            play_sound_if_enabled(0x607);
            body->action_phase++;
        }
        return;
    case 2:
        if (ticks_left <= 0) {
            resolve_attack_damage_and_effects(actor, sprite, actor->facing, 1);
            body->action_phase = 0xFF;
        }
        return;
    case 0xFF:
        target_x = sprite->tile_x << 6;
        current_x = motion->x.w.i - TILE_SIZE / 2;
        motion->velocity_x.v = ((target_x - current_x) << 0xF) >> 1;
        target_y = sprite->tile_y << 6;
        current_y = motion->y.w.i - TILE_SIZE / 2;
        motion->velocity_y.v = ((target_y - current_y) << 0xF) >> 1;
        if (sprite->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN)) {
            motion->velocity_x.v = motion->velocity_y.v = 0;
            actor->flags1C |= ACTOR_HOVERING;
            set_record_integer_tile_center(motion, sprite->tile_x, sprite->tile_y);
            spend_actor_mp(actor, MP_POINTS(1));
            body->action_callback.address = kraken_action_resume_address;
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
