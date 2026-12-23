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



/* Updates actor movement, emits particles, and settles the actor onto its tile. */
/* Applies Kraken's pending HP change, emits seven particles while recoiling, then returns it to its tile
 * and idle frames. */
void update_actor_movement_and_emit_particles(ActorRecord *actor, ObjectPosition *motion, SpriteFrameState *sprite, ActorRecord *entity) {
    ObjectNodeHeader *particle;
    SpriteFrameState *particle_sprite;
    void (*particle_update)(KrakenParticleBody *, ObjectPosition *, SpriteFrameState *);
    s32 particle_or_dir_index;
    s32 unused_value2;
    struct SpriteBundle **sprite_flags;
    s16 state_timer;
    s32 velocity_x;
    s32 velocity_y;
    s32 speed_work;
    s32 component_work;
    s32 clut;
    KrakenParticleBody *particle_work;

    if (actor->action_phase == ACTOR_RECOIL_SLIDE) {
        particle_or_dir_index = 6;
        particle_update = update_linear_motion_effect;
        while (particle_or_dir_index >= 0) {
            particle = allocate_list_node(0x312, &scene_object_list_anchor.next);
            if (particle != 0) {
                particle_work = NODE_BODY(particle);
                register_node(particle, project_sprite_chain);
                particle_sprite = particle->sprite;
                particle->update_callback = particle_update;

                particle->position->x.w.i =
                    motion->x.w.i + (rand() & 0xF) - 8;
                particle->position->y.w.i =
                    motion->y.w.i + (rand() & 0xF) - 8;
                particle->position->z.w.i =
                    motion->z.w.i + (rand() & 0xF) - 8;

                particle->position->velocity_x.v =
                    ((rand() & 0xFF) - 0x80) << 10;
                particle->position->velocity_y.v =
                    ((rand() & 0xFF) - 0x80) << 10;
                particle->position->velocity_z.v = (-4 - (rand() & 3)) << 16;

                particle_work->lifetime = 10;
                sprite_flags = sprite->animation_resource;
                component_work = particle_sprite->flags | (SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS);
                particle_sprite->scale_x = particle_sprite->scale_y = 0x1800;
                particle_sprite->animation_resource = sprite_flags;
                particle_sprite->flags = component_work;
                clut = sprite->clut;
                particle_sprite->tpage_abr = BLEND_ADD;
                particle_sprite->clut = clut - 0x80;
                select_sprite_entry(particle_sprite, 0x2D, 0);
                particle_sprite->color.word = COLOR_NEUTRAL;
            }
            particle_or_dir_index--;
        }
    }

    particle_or_dir_index = FACING_DIRECTION(entity->movement_facing);
    switch (actor->action_phase) {
    case ACTOR_RECOIL_HIT:
        apply_clamped_actor_value_delta(entity);
        if (entity->hp == 0) {
            motion->velocity_x.v = motion->velocity_y.v = motion->velocity_z.v = 0;
            begin_actor_display_action(actor, motion, sprite, kraken_frame_set);
            break;
        }
        if (sprite->flags & SPRITE_OFFSCREEN) {
            actor->action_timer = 0;
            actor->action_phase = ACTOR_RECOIL_SETTLE;
            break;
        }

        motion->velocity_x.v = dir_step_x[particle_or_dir_index] << 18;
        motion->velocity_y.v = dir_step_y[particle_or_dir_index] << 18;
        actor->action_phase++;
        state_timer = -1;
        if (entity->flags1C & (ACTOR_MP_EMPTY | ACTOR_PARALYZED | ACTOR_ASLEEP)) {
            state_timer = 8;
        }
        actor->action_timer = state_timer;
        velocity_x = motion->velocity_x.v;
        motion->velocity_x.v = velocity_x - velocity_x / 4;
        velocity_y = motion->velocity_y.v;
        motion->velocity_y.v = velocity_y - velocity_y / 4;
        break;

    case ACTOR_RECOIL_SLIDE:
        motion->velocity_x.v -= dir_step_x[particle_or_dir_index] << 14;
        motion->velocity_y.v -= dir_step_y[particle_or_dir_index] << 14;
        if (actor->action_timer > 0) {
            actor->action_timer--;
        } else {
            if (sprite->flags & SPRITE_ANIM_DONE) {
                actor->action_timer = 0;
            }
        }
        if (actor->action_timer != 0) {
            break;
        }
        if (entity->hp == 0) {
            actor->action_phase = 0;
            motion->velocity_z.v = 0;
            motion->velocity_y.v = 0;
            motion->velocity_x.v = 0;
            begin_actor_display_action(actor, motion, sprite, kraken_frame_set);
            break;
        }
        actor->action_timer = 8;
        actor->action_phase++;
        break;

    case ACTOR_RECOIL_SETTLE:
        if (actor->action_timer != 0) {
            speed_work = sprite->tile_x;
            component_work = motion->x.w.i;
            speed_work <<= 6;
            component_work -= TILE_SIZE / 2;
            speed_work -= component_work;
            speed_work <<= 15;
            speed_work >>= 1;
            motion->velocity_x.v = speed_work;

            speed_work = sprite->tile_y;
            component_work = motion->y.w.i;
            speed_work <<= 6;
            component_work -= TILE_SIZE / 2;
            speed_work -= component_work;
            speed_work <<= 15;
            component_work = motion->velocity_x.v;
            speed_work >>= 1;
            motion->velocity_y.v = speed_work;
            velocity_y = component_work >> 1;
            component_work += velocity_y;
            motion->velocity_x.v = component_work;
            component_work = speed_work >> 1;
            speed_work += component_work;
            motion->velocity_y.v = speed_work;
        }
        actor->action_timer--;
        if (actor->action_timer <= 0) {
            motion->velocity_x.v = motion->velocity_y.v = motion->velocity_z.v = 0;
            set_record_integer_tile_center(motion, sprite->tile_x, sprite->tile_y);
            sprite->frameTable = kraken_frame_set_1;
            select_sprite_entry(sprite,
                          kraken_frame_set_1[VIEW_DIRECTION(entity->facing)],
                          0);
            if (g_dungeon_status.pending_display_owner == NODE_HEADER(entity)) {
                *(s32 *)&g_dungeon_status.pending_display_owner &= ~DISPLAY_OWNER_BUSY;
            }
            actor->action_callback.address = kraken_action_resume_address;
        }
    }
}
