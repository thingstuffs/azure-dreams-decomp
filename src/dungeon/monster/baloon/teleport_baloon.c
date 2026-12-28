#include "dungeon/monster/baloon_frames.h"
#include "shared/actor_status_flags.h"
#include "dungeon/monster/baloon.h"
#include "common.h"
#include "shared/sprite_frame_state.h"
#include "shared/tile_object.h"
#include "shared/game_work.h"
#include "shared/dungeon_status.h"
#include "dungeon/level.h"
#include "dungeon/actor/spell_resource_ids_g01008.h"
#include "engine/graphics.h"
#include "dungeon/system.h"
#include "dungeon/actor.h"
#include "shared/entity.h"
#include "dungeon/actor/state.h"
#include "sdk/libc.h"
#include "dungeon/effect/sprite.h"






#include "dungeon/level/update_map_cell_flags_with_item_limit_api.h"
#include "shared/actor_action_flags.h"
#include "dungeon/level/tile.h"
#include "dungeon/level/movement_limits.h"
#include "dungeon/level/terrain_surface_height_api.h"

/* ActorRecord.action_phase of the teleport. */
enum BaloonTeleportPhase {
    BALOON_TELEPORT_WAIT_HEIGHT = 0, /* wait until the bob is at least seven units; off screen go to APPEAR */
    BALOON_TELEPORT_BEGIN = 1, /* set the first frames */
    BALOON_TELEPORT_WIND_UP = 2, /* hold them for nine ticks */
    BALOON_TELEPORT_BURST = 3, /* hold the burst frames for four ticks */
    BALOON_TELEPORT_WAIT_BURST = 4, /* wait twelve ticks, then throw particles */
    BALOON_TELEPORT_VANISH = 5, /* shoot up and leave rings and a copy behind for 47 ticks */
    BALOON_TELEPORT_RESTORE_HEIGHT = 6, /* take back the height */
    BALOON_TELEPORT_APPEAR = 7, /* choose a new tile, spend MP, give control back */
};

/* Advances the entity animation sequence and relocates it to a distant tile. */
/* Animates Baloon's rising effect, tries to relocate at least 33 tile steps from the player, then spends
 * MP and restores idle. */
void teleport_baloon(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor)
{
    s32 particle_index;
    s32 tries_left;
    s32 burst_x;
    s32 scatter_x;
    s16 random_y;
    s16 ground_z;
    s16 tile_result;
    s32 height_offset;
    s32 dx;
    s32 dy;
    u8 old_x;
    u8 old_y;
    u8 *animations;

    switch (body->action_phase) {
    case BALOON_TELEPORT_WAIT_HEIGHT:
        position->velocity_x.v = position->velocity_y.v = position->velocity_z.v = 0;
        if (sprite->flags & SPRITE_OFFSCREEN) {
            body->action_phase = BALOON_TELEPORT_APPEAR;
            sprite->flags |= SPRITE_ANIM_DONE;
            return;
        }
        if (body->action_work.height <= 0x6FFFF) {
            return;
        }
        body->action_state_flags |= ACTION_NO_GRAVITY;
        actor->creature.state_flags &= ~ACTOR_HOVERING;
        body->action_work.height = 0;
        body->height_offset.parts.high -= 8;
        body->action_phase++;
        body->tail.scratch.baloon.height =
            position->z.w.i + body->height_offset.parts.high;
        return;

    case BALOON_TELEPORT_BEGIN:
        SELECT_VIEW_FRAMES(sprite, baloon_teleport_start_direction_frames, actor->creature.facing);
        body->action_timer = 0;
        body->action_phase++;
        return;

    case BALOON_TELEPORT_WIND_UP:
        if ((++body->action_timer) < 9) {
            return;
        }
        SELECT_VIEW_FRAMES(sprite, baloon_teleport_burst_direction_frames, actor->creature.facing);
        body->action_timer = 0;
        body->action_phase++;
        return;

    case BALOON_TELEPORT_BURST:
        if ((body->action_timer++) < 3) {
            return;
        }
        body->action_timer = 0;
        body->action_phase++;
        return;

    case BALOON_TELEPORT_WAIT_BURST:
        if ((body->action_timer++) < 0xB) {
            return;
        }
        particle_index = 0;
        body->action_timer = 0;
        body->action_phase++;
        position->velocity_z.v = 0;
        body->tail.scratch.baloon.motion.value = 0;
        do {
            burst_x = (s16)(random_below_limit(0x2C) - 0x16);
            random_y = random_below_limit(0x2C) - 0x16;
            create_timed_collision_effect(body, position, sprite, burst_x, random_y, 0x1E);
            particle_index++;
        } while (particle_index < 6);
        create_radial_effect_segments(body, position, sprite, actor);
        return;

    case BALOON_TELEPORT_VANISH:
        switch (body->action_timer) {
        case 0:
            position->velocity_z.v = WORLD_UNITS(-20);
            body->tail.scratch.baloon.motion.value = 0x30000;
            break;
        case 6:
            position->velocity_z.v = WORLD_UNITS(-24);
            body->tail.scratch.baloon.motion.value = -0x10000;
            break;
        case 12:
            body->tail.scratch.baloon.motion.value = -0x20000;
            break;
        }
        position->velocity_z.v += body->tail.scratch.baloon.motion.value;

        if (body->action_timer < 2) {
            for (particle_index = 0; particle_index < 4; particle_index++) {
                scatter_x = (s16)((rand() & 0x1F) - 0x10);
                random_y = (rand() & 0x1F) - 0x10;
                create_timed_collision_effect(body, position, sprite, scatter_x, random_y, 0x1E);
            }
        }
        if (body->action_timer == 1) {
            create_anchored_directional_object(body, position, sprite, actor, 1);
            play_sound_if_enabled(0x80A);
        }
        if (body->action_timer == 2) {
            create_baloon_translucent_copy(body, position, sprite, actor);
        }
        if (body->action_timer == 6) {
            create_anchored_directional_object(body, position, sprite, actor, 0x1A);
            play_sound_if_enabled(AUDIO_TELEPORT);
        }
        if ((body->action_timer++) < 0x2E) {
            return;
        }
        body->action_timer = 0;
        body->action_phase++;
        return;

    case BALOON_TELEPORT_RESTORE_HEIGHT:
        position->z.w.i = body->tail.scratch.baloon.height;

        body->action_timer = 0;
        body->action_phase++;
        return;

    case BALOON_TELEPORT_APPEAR:
        update_map_cell_flags_with_item_limit(sprite->tile_x, sprite->tile_y,
            (actor->creature.state_flags & ACTOR_PLAYER_SIDE) ? TILE_PLAYER_SIDE_COUNT_MASK : TILE_OTHER_SIDE_COUNT_MASK);
        tries_left = 0x20;
        old_x = sprite->tile_x;
        old_y = sprite->tile_y;
        for (;;) {
            do {
                tile_result = select_dungeon_spawn_tile(&sprite->tile_x, &sprite->tile_y);
            } while (tile_result < 0);

            dx = abs(reference_tile_object.tile_x - sprite->tile_x);
            dy = abs(reference_tile_object.tile_y - sprite->tile_y);
            if (dx + dy >= 0x21) {
                break;
            }
            if (--tries_left < 0) {
                sprite->tile_x = old_x;
                sprite->tile_y = old_y;
                break;
            }
        }

        position->x.w.i = tile_center(sprite->tile_x);
        position->y.w.i = tile_center(sprite->tile_y);
        ground_z = sample_terrain_surface_height(position->x.w.i, position->y.w.i,
            -0x200);
        ground_z -= 0x11;
        height_offset = HOVER_HEIGHT;
        position->z.w.i = ground_z;
        body->height_offset.parts.high = height_offset;
        body->action_work.height = 0;
        actor->creature.ground_height = -0x200;
        ground_z = sample_terrain_surface_height(tile_center(sprite->tile_x), tile_center(sprite->tile_y),
            -0x200);
        actor->creature.ground_height = ground_z;

        set_tile_flags_or_count_occupant(sprite->tile_x, sprite->tile_y,
            (actor->creature.state_flags & ACTOR_PLAYER_SIDE) ? TILE_PLAYER_SIDE_COUNT_MASK : TILE_OTHER_SIDE_COUNT_MASK);
        refresh_actor_proximity_state(actor);
        spend_actor_mp(actor, MP_POINTS(16));
        body->action_callback.handler = update_baloon_turn_action;
        g_dungeon_status.active_actor = 0;
        position->velocity_z.v = 0;
        position->velocity_y.v = 0;
        position->velocity_x.v = 0;
        body->height_offset.parts.high = height_offset;
        actor->creature.state_flags |= ACTOR_HOVERING;
        body->action_state_flags |= ACTION_NO_GRAVITY;

        animations = baloon_default_frames;
        if (sprite->frameTable != animations) {
            SELECT_VIEW_FRAMES(sprite, animations, actor->creature.facing);
            sprite->frame_ticks = 1;
            body->action_work.parts.high = 0;
            body->action_count = 0;
        }
        actor->creature.action_flags &= ACTOR_ACTION_CLEAR_PENDING_MASK;

    /* fallthrough */
    default:
        return;
    }
}

#undef FIELD
