#include "shared/actor_status_flags.h"
#include "common.h"
#include "dungeon/monster/kraken.h"
#include "shared/sprite_frame_state.h"
#include "shared/object_node.h"
#include "shared/slus_callbacks.h"
#include "shared/game_work.h"
#include "shared/dungeon_status.h"
#include "shared/dir_step.h"
#include "shared/entity.h"
#include "shared/actor_action.h"
#include "shared/dungeon_projectile_views.h"
#include "engine/graphics.h"
#include "engine/node.h"
#include "engine/node/allocation.h"
#include "dungeon/player/object.h"
#include "dungeon/actor.h"
#include "sdk/libc.h"
#include "dungeon/monster/kraken_frames.h"
#include "dungeon/actor/state_ids.h"
#include "dungeon/level/movement_limits.h"

#define KRAKEN_RECOIL_PARTICLE_GROUP 0x2D

/* Apply Kraken's HP change and try to emit seven particles per slide update. If Kraken survives, return it to the
 * tile center and restore idle frames. */
void update_kraken_recoil(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor) {
    ObjectNodeHeader *particle;
    SpriteFrameState *particle_sprite;
    void (*particle_update)(KrakenParticleBody *, ObjectPosition *, SpriteFrameState *);
    s32 particle_or_dir_index;
    struct SpriteBundle **animation_resource;
    s16 state_timer;
    s32 velocity_x;
    s32 velocity_component;
    s32 speed_work;
    s32 flags_position_or_velocity;
    s32 clut;
    KrakenParticleBody *particle_work;

    if (body->action_phase == ACTOR_RECOIL_SLIDE) {
        particle_or_dir_index = 6;
        particle_update = update_linear_motion_effect;
        while (particle_or_dir_index >= 0) {
            particle = alloc_list_node(NODE_WITH_ANIMATION | NODE_EVICTABLE, &scene_object_list_anchor.next);
            if (particle != NULL) {
                particle_work = NODE_BODY(particle);
                register_node(particle, project_sprite_chain);
                particle_sprite = particle->sprite;
                particle->update_callback = particle_update;

                particle->position->x.w.i =
                    position->x.w.i + (rand() & 0xF) - 8;
                particle->position->y.w.i =
                    position->y.w.i + (rand() & 0xF) - 8;
                particle->position->z.w.i =
                    position->z.w.i + (rand() & 0xF) - 8;

                particle->position->velocity_x.v =
                    ((rand() & 0xFF) - 0x80) << 10;
                particle->position->velocity_y.v =
                    ((rand() & 0xFF) - 0x80) << 10;
                particle->position->velocity_z.v = (-4 - (rand() & 3)) << 16;

                particle_work->lifetime = 10;
                animation_resource = sprite->animation_resource;
                flags_position_or_velocity = particle_sprite->flags | (SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS);
                particle_sprite->scale_x = particle_sprite->scale_y = ONE * 3 / 2;
                particle_sprite->animation_resource = animation_resource;
                particle_sprite->flags = flags_position_or_velocity;
                clut = sprite->clut;
                particle_sprite->tpage_abr = BLEND_ADD;
                particle_sprite->clut = clut - CLUT_ROWS(SPRITE_STP_PALETTE_ROWS);
                select_sprite_entry(particle_sprite, KRAKEN_RECOIL_PARTICLE_GROUP, 0);
                particle_sprite->color.word = COLOR_NEUTRAL;
            }
            particle_or_dir_index--;
        }
    }

    particle_or_dir_index = FACING_DIRECTION(actor->creature.movement_facing);
    switch (body->action_phase) {
    case ACTOR_RECOIL_HIT:
        apply_actor_hp_delta(actor);
        if (actor->creature.hp == 0) {
            position->velocity_x.v = position->velocity_y.v = position->velocity_z.v = 0;
            begin_actor_defeat_with_frames(body, position, sprite, kraken_hurt_direction_frames);
            break;
        }
        if (sprite->flags & SPRITE_OFFSCREEN) {
            body->action_timer = 0;
            body->action_phase = ACTOR_RECOIL_SETTLE;
            break;
        }

        position->velocity_x.v = dir_step_x[particle_or_dir_index] << 18;
        position->velocity_y.v = dir_step_y[particle_or_dir_index] << 18;
        body->action_phase++;
        state_timer = RECOIL_WAIT_FOR_ANIMATION;
        if (actor->creature.state_flags & (ACTOR_MP_EMPTY | ACTOR_PARALYZED | ACTOR_ASLEEP)) {
            state_timer = ACTOR_RECOIL_FALLBACK_TICKS;
        }
        body->action_timer = state_timer;
        velocity_x = position->velocity_x.v;
        position->velocity_x.v = velocity_x - velocity_x / 4;
        velocity_component = position->velocity_y.v;
        position->velocity_y.v = velocity_component - velocity_component / 4;
        break;

    case ACTOR_RECOIL_SLIDE:
        position->velocity_x.v -= dir_step_x[particle_or_dir_index] << 14;
        position->velocity_y.v -= dir_step_y[particle_or_dir_index] << 14;
        if (body->action_timer > RECOIL_WAIT_DONE) {
            body->action_timer--;
        } else {
            if (sprite->flags & SPRITE_ANIM_DONE) {
                body->action_timer = RECOIL_WAIT_DONE;
            }
        }
        if (body->action_timer != RECOIL_WAIT_DONE) {
            break;
        }
        if (actor->creature.hp == 0) {
            body->action_phase = ACTOR_HOP_DEFEAT_JUMP;
            position->velocity_z.v = 0;
            position->velocity_y.v = 0;
            position->velocity_x.v = 0;
            begin_actor_defeat_with_frames(body, position, sprite, kraken_hurt_direction_frames);
            break;
        }
        body->action_timer = 8;
        body->action_phase++;
        break;

    case ACTOR_RECOIL_SETTLE:
        if (body->action_timer != 0) {
            speed_work = sprite->tile_x;
            flags_position_or_velocity = position->x.w.i;
            speed_work <<= TILE_SHIFT;
            flags_position_or_velocity -= TILE_SIZE / 2;
            speed_work -= flags_position_or_velocity;
            speed_work <<= 15;
            speed_work >>= 1;
            position->velocity_x.v = speed_work;

            speed_work = sprite->tile_y;
            flags_position_or_velocity = position->y.w.i;
            speed_work <<= TILE_SHIFT;
            flags_position_or_velocity -= TILE_SIZE / 2;
            speed_work -= flags_position_or_velocity;
            speed_work <<= 15;
            flags_position_or_velocity = position->velocity_x.v;
            speed_work >>= 1;
            position->velocity_y.v = speed_work;
            velocity_component = flags_position_or_velocity >> 1;
            flags_position_or_velocity += velocity_component;
            position->velocity_x.v = flags_position_or_velocity;
            flags_position_or_velocity = speed_work >> 1;
            speed_work += flags_position_or_velocity;
            position->velocity_y.v = speed_work;
        }
        body->action_timer--;
        if (body->action_timer <= 0) {
            position->velocity_x.v = position->velocity_y.v = position->velocity_z.v = 0;
            set_record_integer_tile_center(position, sprite->tile_x, sprite->tile_y);
            SELECT_VIEW_FRAMES(sprite, kraken_direction_frames, actor->creature.facing);
            if (g_dungeon_status.pending_display_owner == NODE_HEADER(actor)) {
                g_dungeon_status.pending_display_owner = DISPLAY_OWNER_DONE(g_dungeon_status.pending_display_owner);
            }
            body->action_callback.handler = update_kraken_turn;
        }
    }
}
