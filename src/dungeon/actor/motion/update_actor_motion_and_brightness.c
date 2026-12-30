#include "slus.h"
#include "common.h"
#include "shared/direction.h"
#include "shared/sprite_frame_state.h"
#include "shared/dungeon_status.h"
#include "dungeon/level.h"
#include "dungeon/actor/motion.h"
#include "sdk/libgte.h"
#include "shared/actor_status_flags.h"
#include "dungeon/level/movement_limits.h"
#include "dungeon/actor/position.h"

/* Updates entity callbacks, motion, ground contact, and sprite brightness. */
void update_volcano_rock(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite) {
    ActorRecord *entity_ref = body;
    u16 motion_flags;
    u32 entity_flags;
    s16 ground_height;
    s16 ground_height_raw;
    s16 pulse_phase;
    s32 brightness;

    if (g_dungeon_status.flags & TURN_ACTORS_CHOOSE) {
        entity_ref->creature.movement_queue_state &= PATH_LENGTH_MASK;
        return;
    }
    if (entity_ref->action_callback.handler != NULL) {
        entity_ref->action_callback.handler(entity_ref, position, sprite, entity_ref);
    }
    actor_brightness_callbacks[entity_ref->action_id](entity_ref, position, sprite, entity_ref);
    if (!(sprite->flags & SPRITE_OFFSCREEN)) {
        if (!(sprite->flags & SPRITE_UPDATED_THIS_FRAME)) {
            advance_sprite_animation_and_textures(sprite);
        }
    }
    position->x.v += position->velocity_x.v;
    position->y.v += position->velocity_y.v;
    motion_flags = body->action_state_flags;
    if (motion_flags & ACTION_NO_GRAVITY) {
        body->fall_ticks = 0;
    } else {
        position->velocity_z.v += body->fall_ticks * FALL_SPEED_PER_TICK;
        body->fall_ticks++;
    }
    body->height_offset.value += position->velocity_z.v;
    if (!(body->action_state_flags & ACTION_NO_LANDING) &&
        (ground_height = (ground_height_raw = sample_terrain_surface_height(
                              position->x.w.i, position->y.w.i, (entity_ref->creature.ground_height) - HEIGHT_STEP))) <
            TERRAIN_NO_FLOOR) {
        if (body->height_offset.parts.high + entity_ref->creature.ground_height < ground_height) {
            /* Clears the bit in the 16-bit word action_state_flags, where it is not kept; no effect. */
            body->action_state_flags &= ~ACTOR_GROUNDED;
        } else {
            if (ground_height >= entity_ref->creature.ground_height) {
                body->height_offset.value = 0;
            } else {
                body->height_offset.parts.high = ground_height_raw - (entity_ref->creature.ground_height);
            }
            position->velocity_z.v = 0;
            entity_ref->creature.state_flags |= ACTOR_GROUNDED;
            body->fall_ticks = 0;
        }
        entity_flags = (entity_ref->creature.state_flags);
        if (entity_flags & ACTOR_REFRESH_GROUND) {
            entity_ref->creature.state_flags = entity_flags & ~ACTOR_REFRESH_GROUND;
            ground_height_raw = sample_terrain_surface_height(tile_center(sprite->tile_x),
                                                              tile_center(sprite->tile_y),
                                                              (entity_ref->creature.ground_height) - HEIGHT_STEP);
            body->height_offset.parts.high += (entity_ref->creature.ground_height) - ground_height_raw;
            entity_ref->creature.ground_height = ground_height_raw;
        }
    } else {
        entity_ref->creature.state_flags &= ~ACTOR_GROUNDED;
    }
    position->z.w.i = (entity_ref->creature.ground_height) +
                      body->height_offset.parts.high;
    pulse_phase = body->action_count;
    pulse_phase++;
    pulse_phase %= 96;
    body->action_count = pulse_phase;
    if (pulse_phase <= 24) {
        brightness = (rsin(pulse_phase * (ANGLE_HALF_TURN / 24)) >> 4) * 0x60;
        brightness = (brightness >> 8) + 0x80;
        sprite->color.c.r = sprite->color.c.g = sprite->color.c.b = brightness;
    } else {
        sprite->color.c.r = sprite->color.c.g = sprite->color.c.b = COLOR_NEUTRAL_LEVEL;
    }
    sprite->flags |= SPRITE_UPDATED_THIS_FRAME;
    entity_ref->creature.state_flags |= ACTOR_ASLEEP;
}
